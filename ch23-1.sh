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
