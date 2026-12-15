---
title: "Chapter 23: A Newer TinyCC, and Our First Fixed Point"
slug: 27-ch23-a-newer-tinycc-and-our-first-fixed-point
kind: chapter
order: 27
part: 3
---

# Chapter 23: A Newer TinyCC, and Our First Fixed Point

We have a working 32-bit TinyCC, version 0.9.26, built by a compiler written in Scheme. It is a miracle, but it is also a fairly old one. This chapter asks that compiler to build the next release, 0.9.27, and then asks the result to build itself until it stops changing. Whatever we build after this uses 0.9.27.

The whole chapter takes about four seconds of computer time. Writing it down took longer.

### 23.1 What a Fixed Point Is (5 min)

Imagine a copying machine that can copy itself. Machine A (built by someone else's tools) makes machine B. B makes machine C. If B and C are exactly the same, down to the last byte, then the compiler has reached a **fixed point**: it makes itself, and the result makes itself again, and nothing changes. That is a good sign: the compiler is stable under its own cooking. (It is not a proof of anything, and we will not pretend otherwise.)

Notice that A and B are *allowed* to differ. A came out of a different compiler (our 0.9.26), so it may be arranged differently inside. The test is B against C.

The script builds three generations (`gen1`, `gen2`, `gen3`) and compares `gen2` with `gen3`. Then it rebuilds the C library with the new compiler, and does the climb a second time against that library (`fin1`, `fin2`, `fin3`), because a compiler built against a different library is a different binary. Only when `fin2` and `fin3` match does it install anything.

### 23.2 Build It (5 min)

Same listing rules as always: paste the whole block, and it writes `ch23-1.sh` and runs it. It needs the same host tools as Chapter 22 (`wget`, `tar`, `bzip2`, `sha256sum`); the source tarball is hash-checked before anything is unpacked.

```sh
cd ~/lemfs
set +H
cat > ch23-1.sh <<'EOF'
# ch23-1.sh: TinyCC 0.9.27, built by our 0.9.26, until it reproduces itself
cd ~/lemfs/mes
set -e
. ./env.sh
X=$B/x86
U=$X/usr
LIBDIR=$U/lib/mes
INCDIR=$U/include/mes
export PATH=$U/bin:$PATH
export MES_PREFIX=$X/mes-0.28

# 1. The new sources, hash-checked, in a fresh directory
cd $X
rm -rf build27 && mkdir build27 && cd build27
wget -q -O tcc-0.9.27.tar.bz2 https://download.savannah.gnu.org/releases/tinycc/tcc-0.9.27.tar.bz2
echo 'de23af78fca90ce32dff2dd45b3432b2334740bb9bb7b05bf60fdbfc396ceb9c  tcc-0.9.27.tar.bz2' | sha256sum -c -
tar xjf tcc-0.9.27.tar.bz2
cd tcc-0.9.27
: > config.h                               # tcc.h wants a config.h, an empty one will do

# 2. One function that builds TinyCC with whatever compiler you hand it
CFG="-D CONFIG_TCCDIR=\"$LIBDIR/tcc\" -D CONFIG_TCC_CRTPREFIX=\"$LIBDIR\" \
 -D CONFIG_TCC_ELFINTERP=\"/mes/loader\" -D CONFIG_TCC_SYSINCLUDEPATHS=\"$INCDIR\" \
 -D CONFIG_TCC_LIBPATHS=\"$LIBDIR:$LIBDIR/tcc\" -D TCC_LIBGCC=\"$LIBDIR/libc.a\" \
 -D CONFIG_TCC_STATIC=1 -D CONFIG_USE_LIBGCC=1 -D TCC_VERSION=\"0.9.27\" \
 -D ONE_SOURCE=1 -D TCC_TARGET_I386=1"
build_tcc() {        # usage: build_tcc <compiler> <output name>
  $1 -g -static -o $2 -D BOOTSTRAP=1 -D HAVE_BITFIELD=1 -D HAVE_FLOAT=1 \
     -D HAVE_LONG_LONG=1 -D HAVE_SETJMP=1 -D __SIZEOF_LONG_LONG__=8 \
     -I . -I $INCDIR $CFG -L . -L $LIBDIR tcc.c
}

# 3. The climb: our 0.9.26 builds gen1, gen1 builds gen2, gen2 builds gen3
build_tcc tcc gen1
build_tcc ./gen1 gen2
build_tcc ./gen2 gen3
sha256sum gen1 gen2 gen3
cmp gen2 gen3 && echo "gen2 and gen3 are identical: the compiler reproduces itself"
./gen3 -version

# 4. Remake the C library and the helper library with the new compiler.
#    (0.9.27 ships its own libtcc1.c, with the long-long helpers the new code needs)
NEW=$PWD/gen3
MES28=$X/build/mes-0.28
for f in crt1 crti crtn; do
  $NEW -c -D HAVE_CONFIG_H=1 -I $MES28/include -I $MES28/include/linux/x86 \
       -o $LIBDIR/$f.o $MES28/lib/linux/x86-mes-gcc/$f.c
done
(cd $MES28
 $NEW -c -D HAVE_CONFIG_H=1 -I include -I include/linux/x86 -o unified-libc.o unified-libc.c
 $NEW -ar cr $LIBDIR/libc.a unified-libc.o
 $NEW -c -D HAVE_CONFIG_H=1 -I include -I include/linux/x86 -o getopt.o lib/posix/getopt.c
 $NEW -ar cr $LIBDIR/libgetopt.a getopt.o)
(cd lib
 $NEW -c -I $INCDIR -I .. -D TCC_TARGET_I386=1 -o libtcc1.o libtcc1.c
 $NEW -c -o alloca86.o alloca86.S
 $NEW -c -o alloca86-bt.o alloca86-bt.S
 $NEW -ar cr $LIBDIR/tcc/libtcc1.a libtcc1.o alloca86.o alloca86-bt.o)

# 5. One more lap, now linked against the new libraries, then install
build_tcc ./gen3 fin1
build_tcc ./fin1 fin2
build_tcc ./fin2 fin3
cmp fin2 fin3 && echo "fin2 and fin3 are identical"
cp fin3 $U/bin/tcc-0.9.27
cp fin3 $U/bin/tcc
chmod 755 $U/bin/tcc-0.9.27 $U/bin/tcc
sha256sum $U/bin/tcc

# 6. Checkpoint: the new compiler compiles and links a program
cat > $X/hi27.c <<'SRC'
#include <stdio.h>
int main (int argc, char **argv)
{
  printf ("Hello from tcc 0.9.27! argc=%d\n", argc);
  return 7;
}
SRC
tcc -version
tcc -static -o $X/hi27 $X/hi27.c
$X/hi27 || echo "exit code: $?"
EOF
sh ch23-1.sh
```

**Checkpoint:** you should see `tcc-0.9.27.tar.bz2: OK`, three hashes where the last two are identical, then `gen2 and gen3 are identical: the compiler reproduces itself`, then `tcc version 0.9.27 (i386 Linux)`, then `fin2 and fin3 are identical`, a hash for `tcc`, `tcc version 0.9.27 (i386 Linux)` again, and finally `Hello from tcc 0.9.27! argc=1` with `exit code: 7`. The two `SYS_exit redefined` and `SYS_write redefined` warnings are expected, same as Chapter 22. In the author's sandbox the whole script takes about four seconds, and a second run gives the same final hash.

Do not compare the hash of `tcc` itself with mine. The compiler has your home directory baked into it (that is where it looks for its libraries), so yours will differ if your path differs. The "identical" lines are the real check.

### 23.3 Two Things That Went Wrong First (3 min)

Neither made it into the final script as a surprise, but you should know what they were, because you will meet the same kind of problem again.

**The compiler could not read its own source.** The first self-build died with an error about `Elf32_Xword` in `elf.h`. Mes's `stdint.h` only defines `uint64_t` when the compiler says `__SIZEOF_LONG_LONG__ == 8`, and TinyCC 0.9.27 does not say that by itself. The fix is `-D __SIZEOF_LONG_LONG__=8` on the command line, which is the `build_tcc` function's job now.

**The old helper library was missing a function.** After the first library rebuild, linking even a hello-world failed with `undefined symbol '__fixdfdi'`. That is a helper the compiler calls to turn a `double` into a `long long`. The `libtcc1.c` we used in Chapter 22 came from Mes and lacks it; TinyCC 0.9.27 ships its own `lib/libtcc1.c`, which has it, so step 4 builds the helper library from that instead (plus the two small `alloca86` assembly files, which TinyCC assembles itself).

**Honest note.** Unlike the Chapter 22 libraries, nobody publishes reference hashes for this stage that I know of. The fixed point (a compiler that reproduces itself) is our evidence here, and it is good evidence, but it is a different kind of evidence than "matches the published hash".

**Next:** Chapter 24. GNU make, which is the first thing we build with the new compiler.
