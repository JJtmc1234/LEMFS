---
title: "Chapter 28: gawk, and Fixing the C Library’s Arithmetic"
slug: 32-ch28-gawk-and-fixing-the-c-library-s-arithmetic
kind: chapter
order: 32
part: 3
---

# Chapter 28: gawk, and Fixing the C Library’s Arithmetic

### 28.1 What We Are Building (4 min)

A real `gawk` 3.1.8. It is the first program in the book that does arithmetic on fractions, and that is exactly where Mes’s C library falls over. Our first attempt printed `3.14159` as `1418.9`, summed `2.5 + 4.75` as `14`, and said `sqrt(144)` is `0`.

So this chapter is half detective story. The culprits, in order of embarrassment:

- **`va_arg`.** Mes’s `stdarg.h` moves 4 bytes per argument. A `double` is 8 bytes, so every float handed to `printf` arrives scrambled.
- **`strtod`.** Mes reads most decimal fractions wrong. This includes **TinyCC itself**, which reads `3.14159` in source code with the same broken function. Our compiler has been miscompiling decimal constants since Chapter 20 and nobody noticed, because nothing needed one.
- **Math.** `sqrt`, `pow`, `exp`, `log`, `sin`, `cos`, `atan2` and `modf` are stubs. `floor` of a negative number is garbage. `fmod` is not even declared in Mes’s `math.h`, so callers assume it returns an `int`.

The fix is three small commented C files (`printf`, `strtod`, `math`), a TinyCC that reads decimals correctly, and a `libc.a` rebuilt with our files in place of Mes’s. Then gawk builds without a single trick.

### 28.2 Build It (5 min)

The three C files total about 1,100 lines, so they live in the book’s repo instead of this page. The script downloads them and checks their SHA-256 sums. `wget` and `sha256sum` are host glue, as ever. Read the files if you are curious; every function has a comment saying what it does and where it cuts corners.

```bash
cd ~/lemfs
set +H
cat > ch28-1.sh <<'EOF'
# ch28-1.sh: fix the C library's numbers, rebuild TinyCC, then build gawk 3.1.8
#
# Part A fetches three C files (printf, strtod, math), hash-checked.
# Part B rebuilds TinyCC so it reads decimal constants correctly.
# Part C rebuilds the C library with the three files in place of Mes's,
#         then laps the compiler until it reproduces itself.
# Part D builds gawk and checks it.
cd ~/lemfs/mes
set -e
. ./env.sh
X=$B/x86
U=$X/usr
LIBDIR=$U/lib/mes
INCDIR=$U/include/mes
export PATH=$U/bin:$PATH
export MES_PREFIX=$X/mes-0.28
W=$X/tools28
rm -rf $W && mkdir -p $W && cd $W

# ------------------------------------------------------------------ Part A
R=https://raw.githubusercontent.com/JJtmc1234/LEMFS/main/src
wget -q $R/lemfs_printf.c $R/lemfs_strtod.c $R/lemfs_math.c
cat > files.sums <<'SUMS'
83151d6d1e000f4cfe4c7f4d6633ca07317f821a21bed6ffd490830e8644e2d7  lemfs_printf.c
0a64f9d0514b477dd449b19bd7d470ebc98b5136e028cd4581b054672e5d6875  lemfs_strtod.c
f475958730edcc78a6a1bd037c39292d875bf70fda23d228993ef8fc3314a95b  lemfs_math.c
SUMS
sha256sum -c files.sums

# ------------------------------------------------------------------ Part B
# A TinyCC that reads decimal numbers properly.
#  1. compile our strtod with the old tcc (it only uses 1.0 and 10.0),
#  2. rename it with -D so it does not clash with the strtod inside libc.a,
#  3. link it into a new TinyCC, "gen4".
T=$X/build27/tcc-0.9.27
cd $T
CFG="-D CONFIG_TCCDIR=\"$LIBDIR/tcc\" -D CONFIG_TCC_CRTPREFIX=\"$LIBDIR\" \
 -D CONFIG_TCC_ELFINTERP=\"/mes/loader\" -D CONFIG_TCC_SYSINCLUDEPATHS=\"$INCDIR\" \
 -D CONFIG_TCC_LIBPATHS=\"$LIBDIR:$LIBDIR/tcc\" -D TCC_LIBGCC=\"$LIBDIR/libc.a\" \
 -D CONFIG_TCC_STATIC=1 -D CONFIG_USE_LIBGCC=1 -D TCC_VERSION=\"0.9.27\" \
 -D ONE_SOURCE=1 -D TCC_TARGET_I386=1"
build_tcc() {        # usage: build_tcc <compiler> <output name> [extra args]
  out=$2; cc=$1; shift 2
  $cc -static -o $out -D BOOTSTRAP=1 -D HAVE_BITFIELD=1 -D HAVE_FLOAT=1 \
      -D HAVE_LONG_LONG=1 -D HAVE_SETJMP=1 -D __SIZEOF_LONG_LONG__=8 \
      -I . -I $INCDIR $CFG -L . -L $LIBDIR "$@" tcc.c
}
RENAMES='-Dstrtod=lf_strtod -Dstrtof=lf_strtof -Dstrtold=lf_strtold -Datof=lf_atof'
tcc -c $RENAMES -o $W/lemfs_strtod.o $W/lemfs_strtod.c
build_tcc tcc gen4 $RENAMES $W/lemfs_strtod.o

# Test: wrong answers if the compiler misreads decimals.
cat > $W/lit.c <<'SRC'
#include <stdio.h>
int main (void)
{
  double a = 3.14159, b = 1e-5, c = 0.999999;
  printf ("%d %d %d\n", (int) (a * 100000), (int) (b * 1000000000), (int) (c * 1000000));
  return 0;
}
SRC
echo "old tcc (wrong answers expected):"
tcc -static -o $W/lit-old $W/lit.c && $W/lit-old
echo "gen4  (must print 314159 10000 999999):"
./gen4 -static -o $W/lit-new $W/lit.c && $W/lit-new | tee $W/lit.out
test "$(cat $W/lit.out)" = "314159 10000 999999"

# ------------------------------------------------------------------ Part C
# Rebuild the C library with our files in place of Mes's.
M=$X/build/mes-0.28
cp -n $LIBDIR/libc.a $LIBDIR/libc.a.mes            # keep the original, once
mkdir -p $M/lib/lemfs
cp $W/lemfs_printf.c $M/lib/lemfs/printf.c
cp $W/lemfs_strtod.c $M/lib/lemfs/strtod.c
cp $W/lemfs_math.c   $M/lib/lemfs/math.c

# The Mes files that make up libc.a, minus the ones we replace, plus our three.
DROP="math/ceil.c math/fabs.c math/floor.c
stdio/snprintf.c stdio/sprintf.c stdio/vsnprintf.c stdio/vsprintf.c stdio/vfprintf.c
stdlib/atof.c stdlib/strtod.c stdlib/strtof.c stdlib/strtold.c
stub/atan2.c stub/cos.c stub/exp.c stub/frexp.c stub/ldexp.c stub/log.c
stub/modf.c stub/pow.c stub/sin.c stub/sqrt.c"
tr ' ' '\n' < $X/build/unified.list | grep -v '^$' > $W/list.all
for f in $DROP; do grep -qx "$f" $W/list.all || { echo "not in list: $f"; exit 1; }; done
echo "$DROP" | tr ' ' '\n' | grep -v '^$' > $W/list.drop
grep -v -x -F -f $W/list.drop $W/list.all > $W/list.new
printf '%s\n' lemfs/printf.c lemfs/strtod.c lemfs/math.c >> $W/list.new
wc -l $W/list.all $W/list.new

(cd $M/lib && catm ../unified-libc.c $(cat $W/list.new))
cd $M
$T/gen4 -c -D HAVE_CONFIG_H=1 -I include -I include/linux/x86 -o unified-libc.o unified-libc.c
rm -f $LIBDIR/libc.a
$T/gen4 -ar cr $LIBDIR/libc.a unified-libc.o

# Mes's math.h forgets to declare fmod and frexp. Without a declaration a
# call to fmod() assumes it returns an int, and gawk's % operator breaks.
grep -q fmod $INCDIR/math.h || sed -i \
  's|^double floor (double x);|double floor (double x);\ndouble fmod (double x, double y);\ndouble frexp (double x, int *exponent);|' \
  $INCDIR/math.h

# Checkpoint: printf, strtod and math, all through the new libc.
cat > $W/t1.c <<'SRC'
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
int main (void)
{
  char b[80];
  sprintf (b, "%.3f %e %g", 3.14159, 12345.678, 0.0001234);
  puts (b);
  printf ("%g %g %g %g\n", sqrt (144.0), pow (2.0, 0.5), floor (-7.9), fmod (10.0, 3.0));
  printf ("%g %g\n", atof ("4.75"), strtod ("1e-5", 0));
  return 0;
}
SRC
$T/gen4 -static -o $W/t1 $W/t1.c
$W/t1 | tee $W/t1.out
cat > $W/t1.want <<'WANT'
3.142 1.234568e+04 0.0001234
12 1.41421 -8 1
4.75 1e-05
WANT
cmp $W/t1.out $W/t1.want && echo "libc numbers: OK"

# The compiler laps again: no renames, no extra objects, because the new
# libc already has the right strtod inside it.
cd $T
build_tcc ./gen4 gen5
build_tcc ./gen5 gen6
sha256sum gen5 gen6
cmp gen5 gen6 && echo "gen5 and gen6 are identical: the compiler reproduces itself again"
cp gen6 $U/bin/tcc && cp gen6 $U/bin/tcc-0.9.27 && chmod 755 $U/bin/tcc $U/bin/tcc-0.9.27
hash -r
tcc -static -o $W/lit-final $W/lit.c && test "$($W/lit-final)" = "314159 10000 999999" \
  && echo "installed tcc reads decimals correctly"

# ------------------------------------------------------------------ Part D
# gawk 3.1.8
cd $X
rm -rf build28 && mkdir build28 && cd build28
wget -q -O gawk-3.1.8.tar.gz https://ftp.gnu.org/gnu/gawk/gawk-3.1.8.tar.gz
echo '2146b3cc7a2d2b16a9457e73f14a3cb51a4292575425ed8f16f7e0a5e4f1a50d  gawk-3.1.8.tar.gz' | sha256sum -c -
gzip -dc gawk-3.1.8.tar.gz | tar xf -               # our gzip, our tar
cd gawk-3.1.8

CC='tcc -static' sh ./configure --disable-nls > ../configure.log 2>&1
tail -2 ../configure.log

# Four small fixes to the configuration:
sed -i 's|^#define HAVE_LOCALE_H 1|/* #undef HAVE_LOCALE_H */|' config.h   # Mes has no usable struct lconv
sed -i 's|^LIBOBJS = .*|LIBOBJS =|' Makefile                                  # use libc's mktime, not gawk's copy
grep -q 'define HAVE_MKTIME' config.h || echo '#define HAVE_MKTIME 1' >> config.h
sed -i 's|^#define DYNAMIC 1|/* #undef DYNAMIC */|' config.h                  # no dlopen in Mes libc

# libc mentions two time variables that Mes never defines.
cat > lemfs_stub.c <<'SRC'
long timezone = 0;
int daylight = 0;
SRC
tcc -c -o lemfs_stub.o lemfs_stub.c

# awkgram.c redeclares malloc (so name it), and strcoll is missing (so use
# strcmp: fine for the C locale, which is the only one we have).
make CFLAGS="-DYYMALLOC=malloc -DYYFREE=free -Dstrcoll=strcmp" LIBS=lemfs_stub.o \
  > ../make.log 2>&1 || true                        # the extra "pwcat" tool fails; gawk itself is fine
test -x gawk
cp gawk $U/bin/gawk && chmod 755 $U/bin/gawk
hash -r

# Checkpoint: the things that were wrong before.
gawk 'BEGIN { print 3.14159, 1/3, 1e-5, 0.1+0.2, 2^0.5, sqrt(144), int(-7.9), 10%3, 2^31 }' | tee $W/g1.out
echo "3.14159 0.333333 1e-05 0.3 1.41421 12 -7 1 2147483648" > $W/g1.want
cmp $W/g1.out $W/g1.want && echo "gawk numbers: OK"
printf '1.5 a\n2.5 b\n3.25 c\n' | gawk '{ s += $1 } END { printf "sum=%.2f avg=%.4f n=%d\n", s, s/NR, NR }' | tee $W/g2.out
test "$(cat $W/g2.out)" = "sum=7.25 avg=2.4167 n=3"
echo "foo bar baz" | gawk '{ gsub(/a/, "A"); print NF, $0 }' | grep -qx '3 foo bAr bAz'
echo "gawk 3.1.8 is installed: $(gawk --version | head -1)"
EOF
sh ch28-1.sh
```

About 15 seconds on the author’s sandbox. The script stops at the first failed check (`set -e`), so if it ends without the last line, the line above the silence is your clue.

### 28.3 Checkpoint (2 min)

The last lines must be:

```
libc numbers: OK
gen5 and gen6 are identical: the compiler reproduces itself again
installed tcc reads decimals correctly
...
gawk numbers: OK
gawk 3.1.8 is installed: GNU Awk 3.1.8
```

The old `tcc` line near the top (“wrong answers expected”) should print different, wrong numbers. If it prints `314159 10000 999999` already, great, you are better off than we were.

**Hash note.** The Chapter 23 checkpoint compared `libc.a` against live-bootstrap’s published hash. From here on, `libc.a` is deliberately different, because it contains our `printf`, `strtod` and math. Don’t re-run that checkpoint. The original library is kept as `libc.a.mes` next to it.

### 28.4 What Is Different From the Real Ones (2 min)

Honesty list:

- **Digits.** `printf` of a `double` is exact to about 15 to 17 significant digits; past that the digits are close, not the exact binary expansion glibc prints. `%#g` of 999999.5 gives `1.00000e+06` (correct C) where glibc gives `1.e+06`. `%p` of NULL prints `0`. Checked against glibc on 712 format cases: 2 differences, those.
- **strtod.** Correctly rounded for the common cases (up to 19 digits, powers of ten up to 22). The largest doubles, such as `1.7976931348623157e308`, can be off in the last digit.
- **Math.** Textbook series (Newton for `sqrt`, Taylor for `exp`, `sin`, `cos`, `atanh`-style for `log`). Relative error was at most about 1e-15, except `sin`/`cos`, which lose accuracy for arguments in the thousands and up because we reduce by subtracting multiples of 2 pi without extra precision. Good enough for awk, not for a navigation system.
- **gawk** has no NLS, no dynamic extensions, and the C locale only. `strcoll` is `strcmp`. The `pwcat` helper that ships with gawk is not built.
- **tcc `-g`.** The rebuilt tcc crashes when linking a large program with `-g` (found while linking gawk). We leave `-g` off from here on. It is a bug to chase later.
- **Still the 32-bit route.** The 64-bit `tcc-mes` crash from Chapter 20 is unsolved.
- Tested in the author’s sandbox, not yet on lemfs-host.

**Next:** Chapter 29. Not written yet. Plan: a real shell (bash 2.05b, built by TinyCC), then the make/gcc ladder of Part 4.

Chapters 16 to 28 are written; Chapter 29 (a real shell) is next. Chapter 28 builds gawk 3.1.8 and, on the way, replaces Mes's broken printf, strtod and math library and teaches TinyCC to read decimal numbers. Chapters 23 to 28 have been run in the author's sandbox but not yet on lemfs-host. The book is written the way the first two parts were: one stage at a time, each one run before the next is allowed to use it.
