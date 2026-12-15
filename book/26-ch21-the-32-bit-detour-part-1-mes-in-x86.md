---
title: "Chapter 21: The 32-bit Detour, Part 1: Mes in x86"
slug: 26-ch21-the-32-bit-detour-part-1-mes-in-x86
kind: chapter
order: 26
part: 3
---

# Chapter 21: The 32-bit Detour, Part 1: Mes in x86

Chapter 20 ended with a TinyCC that can parse C and write object files but crashes as soon as it must emit a function call. The published, tested route runs the same recipe as **32-bit x86 programs**. A 64-bit Linux kernel runs 32-bit programs happily, so nothing about the machine changes. What changes is the word size (32 or 64 bits, how wide the program's native numbers are) of the tools we are building *right now*. Once we have a working 32-bit TinyCC, it is a perfectly good C compiler for building bigger things.

This chapter repeats Chapters 17 to 19 for `x86`. Same tarballs, same `M2-Planet`, same nyacc tables (the parser tables do not care about word size), same recipe. It is a single script, because the interesting parts are the differences and you have already seen the rest.

### 21.1 Mes, 32-bit (5 min)

The differences from before: `kaem.x86` instead of `kaem.x86_64`, `x86` directory names, and the library file lists are Chapter 19's with `x86_64` changed to `x86` by `sed`. At the end the script installs everything into a little private `/usr` (`~/lemfs/mes/x86/usr`), which is the layout the next chapter expects. It also checks the results against live-bootstrap's published x86 hashes.

```sh
cd ~/lemfs
set +H
cat > ch21-1.sh <<'EOF'
# ch21-1.sh: the 32-bit detour, part 1: mes-m2, MesCC and the Mes library, built as x86
cd ~/lemfs/mes
set -e
. ./env.sh                       # gives us $B, M2-Planet on PATH, and nyacc's tables
X=$B/x86
U=$X/usr                         # the little /usr this 32-bit world will live in

# 1. A fresh Mes tree, prepared exactly like Chapter 17, but for x86
rm -rf $X && mkdir -p $X && cd $X
tar xzf $B/mes-0.28.tar.gz
cd mes-0.28
printf '#undef SYSTEM_LIBC\n#define MES_VERSION "0.28"\n' > include/mes/config.h
sed -i 's/0x1000000/0x8048000/' kaem.run
mkdir -p include/arch
cp include/linux/x86/kernel-stat.h include/linux/x86/signal.h include/linux/x86/syscall.h include/arch/
rm -f mes/module/mes/psyntax.pp mes/module/mes/psyntax.pp.header

# 2. mes-m2, 32-bit edition: same build script, different architecture file
kaem --verbose --strict --file kaem.x86 > ../mes-m2.log 2>&1 || { tail -20 ../mes-m2.log; exit 1; }
tail -1 ../mes-m2.log
file bin/mes-m2 | cut -c1-70

# 3. Point Mes at this tree, then write mescc.scm for the little /usr
export MES_PREFIX=$X/mes-0.28
export GUILE_LOAD_PATH=$MES_PREFIX/mes/module:$MES_PREFIX/module:$B/nyacc-1.00.2/module
export MES_ARENA=20000000 MES_MAX_ARENA=20000000
MES=$MES_PREFIX/bin/mes-m2
sed -e "s|@prefix@|$U|g" -e "s|@VERSION@|0.28|g" \
    -e "s|@mes_cpu@|x86|g" -e "s|@mes_kernel@|linux|g" \
    scripts/mescc.scm.in > bin/mescc.scm
mescc() { $MES -e main bin/mescc.scm -D HAVE_CONFIG_H=1 \
          -I include -I include/linux/x86 -c "$@"; }
L=lib/x86-mes
C=lib/linux/x86-mes-mescc

# 4. The same library recipe as Chapter 19. The file lists are Chapter 19's,
#    with x86_64 changed to x86 by sed.
mescc $C/crt1.c -o $L/crt1.o
catm libc-mini.c lib/mes/__init_io.c lib/mes/eputs.c lib/mes/oputs.c \
  lib/mes/globals.c lib/stdlib/exit.c $C/_exit.c $C/_write.c \
  lib/stdlib/puts.c lib/string/strlen.c
mescc libc-mini.c && cp libc-mini.o $L/libc-mini.a && cp libc-mini.s $L/libc-mini.s
catm libmescc.c lib/mes/globals.c $C/syscall-internal.c
mescc libmescc.c && cp libmescc.o $L/libmescc.a && cp libmescc.s $L/libmescc.s
sed 's/x86_64/x86/g' $B/libc.list > ../libc32.list
sed 's/x86_64/x86/g' $B/libctcc.list > ../libctcc32.list
catm libc.c $(cat ../libc32.list)
mescc libc.c
catm $L/libc.a $L/libc-mini.a libc.o
catm $L/libc.s $L/libc-mini.s libc.s
catm libc+tcc.c $(cat ../libctcc32.list)
mescc libc+tcc.c
catm $L/libc+tcc.a $L/libc.a libc+tcc.o
catm $L/libc+tcc.s $L/libc.s libc+tcc.s

# 5. Checkpoint 1: the published SHA-256s for the x86 library files
cat > ../mes-0.28-x86.sums <<'SUMS'
234c264965116a24583dd569050adc766d7cc2da83b1db38085210f26031b70c  lib/x86-mes/crt1.s
494f184a87175abc485a898c250c3831b2b5dcf5aead46591e00b39d1c5529fc  lib/x86-mes/crt1.o
8afe05c3e1e8848b6f3e8de751524de5f69818eb8524659827918e3fddde3e1e  lib/x86-mes/x86.M1
28b254fead40753e9f4f098eeee5013784c42fa366ea47465e45a4eb64d2bae4  lib/x86-mes/libmescc.s
1eee93e8321c43635c12ce504bf8d0fcffe128e45c5e7f3d7e225387f96b43ce  lib/x86-mes/libc+tcc.s
b88bf572e56377bf5c7a4f9a82bc81cfad574bcc9235bcf843318c9c2225ad7d  lib/x86-mes/libc.s
58c2111bb5997d592de58595f6d60e3bfb326fc7edf9811b49f50f837db35293  lib/x86-mes/libmescc.a
26e1255401eb8313d6cb38eed52d73ebd4429573f1d151d62f15d6b4cdd50145  lib/x86-mes/libc+tcc.a
cd4469a62040ad19cfc06ad664da9119b271402d215405758a816438ab0a5216  lib/x86-mes/libc.a
SUMS
sha256sum -c ../mes-0.28-x86.sums

# 6. Install: the layout TinyCC's build expects (headers flat, libs in two places)
mkdir -p $U/bin $U/lib/mes $U/lib/x86-mes $U/lib/linux/x86-mes $U/include/mes
cp bin/mes-m2 bin/mescc.scm $U/bin/
cp $L/libc.a $L/libc+tcc.a $L/libmescc.a $L/libc.s $L/libc+tcc.s $L/libmescc.s \
   $L/x86.M1 $L/crt1.o $L/crt1.s $U/lib/x86-mes/
cp lib/linux/x86-mes/elf32-header.hex2 lib/linux/x86-mes/elf32-footer-single-main.hex2 \
   $U/lib/linux/x86-mes/
cp -r include/. $U/include/mes/
: > $U/include/mes/mes/config.h       # TinyCC's world wants this one empty

# 7. Checkpoint 2: MesCC links a 32-bit program, and the kernel runs it
cat > ../hi.c <<'SRC'
#include <stdio.h>
int main (int argc, char **argv)
{
  puts ("Hello from 32-bit MesCC!");
  return 42;
}
SRC
$MES -e main bin/mescc.scm -D HAVE_CONFIG_H=1 -I include -I include/linux/x86 \
     -L lib -L $L ../hi.c -o ../hi
file ../hi | cut -c1-60
../hi || echo "exit code: $?"
EOF
sh ch21-1.sh
```

**Checkpoint:** `bin/mes-m2: ELF 32-bit LSB executable, Intel 80386`, nine `OK` lines, then `../hi: ELF 32-bit LSB executable, Intel 80386`, `Hello from 32-bit MesCC!` and `exit code: 42`. About three minutes.

One honest oddity: for x86, live-bootstrap's published hash for `mes-m2` itself does not match ours, while all nine library files do. We did not chase it, since the libraries are produced *by* `mes-m2`, and getting them bit-identical is the stronger proof that it works.

**Next:** Chapter 22. TinyCC, take two.
