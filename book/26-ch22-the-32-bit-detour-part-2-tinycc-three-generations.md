---
title: "Chapter 22: The 32-bit Detour, Part 2: TinyCC, Three Generations"
slug: 26-ch22-the-32-bit-detour-part-2-tinycc-three-generations
kind: chapter
order: 26
part: 3
---

# Chapter 22: The 32-bit Detour, Part 2: TinyCC, Three Generations

Now the climb that stalled in Chapter 20. `tcc-mes` (TinyCC compiled by MesCC) compiles the Mes C library as one big file and then compiles TinyCC again, giving `tcc-boot0`. `boot0` rebuilds the library and compiles `boot1`; `boot1` does the same for `boot2`. After three generations every compiler from boot0 on has been compiled by a TinyCC instead of by MesCC, which is about as close as a C compiler gets to a pedigree. The result is installed as `tcc`.

The script has more going on than any so far, so here is its shape: fetch and patch TinyCC (hash-checked), paste the whole C library into one file, build `tcc-mes` with MesCC, then loop through `rebuild_libs` and `build_tcc` three times.

### 22.1 Build the Chain (10 min)

A note on noise: you will see `warning: SYS_exit redefined` and `SYS_write redefined` lines go by. They are harmless; the C library defines those names twice.

```sh
cd ~/lemfs
set +H
cat > ch22-1.sh <<'EOF'
# ch22-1.sh: TinyCC 0.9.26 in 32-bit, from mes-m2 up through three generations
cd ~/lemfs/mes
set -e
. ./env.sh
X=$B/x86
U=$X/usr
LIBDIR=$U/lib/mes
INCDIR=$U/include/mes
export PATH=$U/bin:$PATH
export MES_PREFIX=$X/mes-0.28            # the finished mes tree from Chapter 21
export GUILE_LOAD_PATH=$MES_PREFIX/mes/module:$MES_PREFIX/module:$B/nyacc-1.00.2/module
export MES_ARENA=30000000 MES_MAX_ARENA=30000000
MES=$U/bin/mes-m2

# 1. Fresh sources: TinyCC (hash-checked) and a second, untouched Mes tree
cd $X
rm -rf build && mkdir build && cd build
wget -q -O tcc.tar.gz https://lilypond.org/janneke/tcc/tcc-0.9.26-1147-gee75a10c.tar.gz
echo '6b8cbd0a5fed0636d4f0f763a603247bc1935e206e1cc5bda6a2818bab6e819f  tcc.tar.gz' | sha256sum -c -
tar xzf tcc.tar.gz
tar xzf $B/mes-0.28.tar.gz
: > mes-0.28/include/mes/config.h        # TinyCC's Mes wants an empty config.h
: > tcc-0.9.26-1147-gee75a10c/config.h

# 2. The same one-line patch as Chapter 20 (move tcc's "ar" fopen block down)
python3 - <<'PY'
t = open('tcc-0.9.26-1147-gee75a10c/tcctools.c').read()
block = """    if ((fh = fopen(argv[i_lib], "wb")) == NULL)
    {
        fprintf(stderr, "tcc: ar: can't open file %s \\n", argv[i_lib]);
        goto the_end;
    }
"""
assert block + "\n" in t
t = t.replace(block + "\n", "", 1)
t = t.replace("    // write header", block + "\n    // write header", 1)
open('tcc-0.9.26-1147-gee75a10c/tcctools.c', 'w').write(t)
PY

# 3. The C library again, but as ONE big file (every .c pasted together, in this order)
cat > unified.list <<'LIST'
ctype/isalnum.c ctype/isalpha.c ctype/isascii.c ctype/iscntrl.c ctype/isdigit.c ctype/isgraph.c
ctype/islower.c ctype/isnumber.c ctype/isprint.c ctype/ispunct.c ctype/isspace.c ctype/isupper.c
ctype/isxdigit.c ctype/tolower.c ctype/toupper.c dirent/closedir.c dirent/__getdirentries.c dirent/opendir.c
linux/readdir.c linux/access.c linux/brk.c linux/chdir.c linux/chmod.c linux/clock_gettime.c
linux/close.c linux/dup2.c linux/dup.c linux/execve.c linux/fcntl.c linux/fork.c
linux/fsync.c linux/fstat.c linux/_getcwd.c linux/getdents.c linux/getegid.c linux/geteuid.c
linux/getgid.c linux/getpid.c linux/getppid.c linux/getrusage.c linux/gettimeofday.c linux/getuid.c
linux/ioctl.c linux/ioctl3.c linux/kill.c linux/link.c linux/lseek.c linux/lstat.c
linux/malloc.c linux/mkdir.c linux/mknod.c linux/nanosleep.c linux/_open3.c linux/pipe.c
linux/_read.c linux/readlink.c linux/rename.c linux/rmdir.c linux/setgid.c linux/settimer.c
linux/setuid.c linux/signal.c linux/sigprogmask.c linux/symlink.c linux/stat.c linux/time.c
linux/unlink.c linux/waitpid.c linux/wait4.c linux/x86-mes-gcc/_exit.c linux/x86-mes-gcc/syscall.c linux/x86-mes-gcc/_write.c
math/ceil.c math/fabs.c math/floor.c mes/abtod.c mes/abtol.c mes/__assert_fail.c
mes/assert_msg.c mes/__buffered_read.c mes/__init_io.c mes/cast.c mes/dtoab.c mes/eputc.c
mes/eputs.c mes/fdgetc.c mes/fdgets.c mes/fdputc.c mes/fdputs.c mes/fdungetc.c
mes/globals.c mes/itoa.c mes/ltoab.c mes/ltoa.c mes/__mes_debug.c mes/mes_open.c
mes/ntoab.c mes/oputc.c mes/oputs.c mes/search-path.c mes/ultoa.c mes/utoa.c
posix/alarm.c posix/buffered-read.c posix/execl.c posix/execlp.c posix/execv.c posix/execvp.c
posix/getcwd.c posix/getenv.c posix/isatty.c posix/mktemp.c posix/open.c posix/pathconf.c
posix/raise.c posix/sbrk.c posix/setenv.c posix/sleep.c posix/unsetenv.c posix/wait.c
posix/write.c stdio/clearerr.c stdio/fclose.c stdio/fdopen.c stdio/feof.c stdio/ferror.c
stdio/fflush.c stdio/fgetc.c stdio/fgets.c stdio/fileno.c stdio/fopen.c stdio/fprintf.c
stdio/fputc.c stdio/fputs.c stdio/fread.c stdio/freopen.c stdio/fscanf.c stdio/fseek.c
stdio/ftell.c stdio/fwrite.c stdio/getc.c stdio/getchar.c stdio/perror.c stdio/printf.c
stdio/putc.c stdio/putchar.c stdio/remove.c stdio/snprintf.c stdio/sprintf.c stdio/sscanf.c
stdio/ungetc.c stdio/vfprintf.c stdio/vfscanf.c stdio/vprintf.c stdio/vsnprintf.c stdio/vsprintf.c
stdio/vsscanf.c stdlib/abort.c stdlib/abs.c stdlib/alloca.c stdlib/atexit.c stdlib/atof.c
stdlib/atoi.c stdlib/atol.c stdlib/calloc.c stdlib/__exit.c stdlib/exit.c stdlib/free.c
stdlib/mbstowcs.c stdlib/puts.c stdlib/qsort.c stdlib/realloc.c stdlib/strtod.c stdlib/strtof.c
stdlib/strtol.c stdlib/strtold.c stdlib/strtoll.c stdlib/strtoul.c stdlib/strtoull.c string/bcmp.c
string/bcopy.c string/bzero.c string/index.c string/memchr.c string/memcmp.c string/memcpy.c
string/memmem.c string/memmove.c string/memset.c string/rindex.c string/strcat.c string/strchr.c
string/strcmp.c string/strcpy.c string/strcspn.c string/strdup.c string/strerror.c string/strlen.c
string/strlwr.c string/strncat.c string/strncmp.c string/strncpy.c string/strpbrk.c string/strrchr.c
string/strspn.c string/strstr.c string/strupr.c stub/atan2.c stub/bsearch.c stub/chown.c
stub/__cleanup.c stub/cos.c stub/ctime.c stub/exp.c stub/fpurge.c stub/freadahead.c
stub/frexp.c stub/getgrgid.c stub/getgrnam.c stub/getlogin.c stub/getpgid.c stub/getpgrp.c
stub/getpwnam.c stub/getpwuid.c stub/gmtime.c stub/ldexp.c stub/localtime.c stub/log.c
stub/mktime.c stub/modf.c stub/mprotect.c stub/pclose.c stub/popen.c stub/pow.c
stub/putenv.c stub/rand.c stub/realpath.c stub/rewind.c stub/setbuf.c stub/setgrent.c
stub/setlocale.c stub/setvbuf.c stub/sigaction.c stub/sigaddset.c stub/sigblock.c stub/sigdelset.c
stub/sigemptyset.c stub/sigsetmask.c stub/sin.c stub/sys_siglist.c stub/system.c stub/sqrt.c
stub/strftime.c stub/times.c stub/ttyname.c stub/umask.c stub/utime.c x86-mes-gcc/setjmp.c
LIST
cd mes-0.28/lib
catm ../unified-libc.c $(cat ../../unified.list)
cd ../../tcc-0.9.26-1147-gee75a10c

# 4. tcc-mes: TinyCC compiled by MesCC (32-bit this time)
CFG="-D CONFIG_TCCDIR=\"$LIBDIR/tcc\" -D CONFIG_TCC_CRTPREFIX=\"$LIBDIR\" \
 -D CONFIG_TCC_ELFINTERP=\"/mes/loader\" -D CONFIG_TCC_SYSINCLUDEPATHS=\"$INCDIR\" \
 -D TCC_LIBGCC=\"$LIBDIR/libc.a\" -D CONFIG_TCCBOOT=1 -D CONFIG_TCC_STATIC=1 \
 -D CONFIG_USE_LIBGCC=1 -D TCC_VERSION=\"0.9.26\" -D ONE_SOURCE=1 -D TCC_TARGET_I386=1"
$MES --no-auto-compile -e main $U/bin/mescc.scm -- -S -o tcc.s \
  -I $INCDIR -D BOOTSTRAP=1 -D HAVE_LONG_LONG=0 -I . -D inline= \
  -D CONFIG_SYSROOT=\"/\" -D CONFIG_TCC_LIBTCC1_MES=0 $CFG tcc.c > ../tcc-mescc.log 2>&1
$MES --no-auto-compile -e main $U/bin/mescc.scm -- --base-address 0x08048000 \
  -o tcc-mes -L $LIBDIR tcc.s -l c+tcc
cp tcc-mes $U/bin/
$U/bin/tcc-mes -version

# 5. Two helpers: (a) rebuild the C library with a given tcc, (b) build tcc with a given tcc
mkdir -p $LIBDIR/tcc
rebuild_libs() {          # usage: rebuild_libs <compiler>
  (cd $X/build/mes-0.28
   $1 -c -D HAVE_CONFIG_H=1 -I include -I include/linux/x86 -o $LIBDIR/crt1.o lib/linux/x86-mes-gcc/crt1.c
   $1 -c -D HAVE_CONFIG_H=1 -I include -I include/linux/x86 -o $LIBDIR/crtn.o lib/linux/x86-mes-gcc/crtn.c
   $1 -c -D HAVE_CONFIG_H=1 -I include -I include/linux/x86 -o $LIBDIR/crti.o lib/linux/x86-mes-gcc/crti.c
   $1 -c -D HAVE_CONFIG_H=1 -D HAVE_LONG_LONG=1 -D HAVE_FLOAT=1 -I include -I include/linux/x86 -o libtcc1.o lib/libtcc1.c
   $1 -ar cr $LIBDIR/tcc/libtcc1.a libtcc1.o
   $1 -c -D HAVE_CONFIG_H=1 -I include -I include/linux/x86 -o unified-libc.o unified-libc.c
   $1 -ar cr $LIBDIR/libc.a unified-libc.o)
}
build_tcc() {             # usage: build_tcc <compiler> <output name>
  $1 -g -v -static -o $2 -D BOOTSTRAP=1 -D HAVE_FLOAT=1 -D HAVE_BITFIELD=1 \
     -D HAVE_LONG_LONG=1 -D HAVE_SETJMP=1 -I . -I $INCDIR $CFG \
     -D CONFIG_TCC_LIBPATHS=\"$LIBDIR:$LIBDIR/tcc\" -D TCC_LIBTCC1=\"libtcc1.a\" \
     -L . -L $LIBDIR tcc.c > ../$2.log 2>&1
  cp $2 $U/bin/ && chmod 755 $U/bin/$2
  $U/bin/$2 -version
}

# 6. The climb. Each generation rebuilds the C library and then the next compiler.
rebuild_libs tcc-mes                 # libc made by tcc-mes ...
build_tcc tcc-mes tcc-boot0          # ... boot0: TinyCC built by TinyCC-built-by-MesCC
rebuild_libs tcc-boot0
build_tcc tcc-boot0 tcc-boot1
rebuild_libs tcc-boot1
build_tcc tcc-boot1 tcc-boot2
rebuild_libs tcc-boot2
cp $U/bin/tcc-boot2 $U/bin/tcc && cp $U/bin/tcc $U/bin/tcc-0.9.26

# 7. getopt, which nothing links against until later
(cd $X/build/mes-0.28
 tcc -c -D HAVE_CONFIG_H=1 -I include -I include/linux/x86 lib/posix/getopt.c
 tcc -ar cr $LIBDIR/libgetopt.a getopt.o)

# 8. Checkpoint 1: live-bootstrap publishes the hashes of these library files
cd $LIBDIR
cat > $X/tcc-x86.sums <<'SUMS'
a6172e528e296086517dde85ec44dbec00cccedf391fe78859be6ed7c23eb6bb  libc.a
12c07ae103e7e3b390150a79e5c600d88de14e9bb73a066f6342582729ef5a3f  libgetopt.a
76d280e0733f2c84aad180968167d789a825ac56526bddba4f100d6d74851027  crt1.o
09d4f9821a2566f7e56381a19259c41bd97f3c5ed83f490705acbfd1139a7736  crti.o
461ca1494737fab86fe1c1d3addeaf9d0ece413e353abcdea8674db3f700cda3  crtn.o
136f97c356445ef95c35ae1b6fb2f7a0546e3cf47b45cb4ee79d0a8f29cd04b4  tcc/libtcc1.a
SUMS
sha256sum -c $X/tcc-x86.sums

# 9. Checkpoint 2: the final tcc compiles and links a real program by itself
cat > $X/hi.c <<'SRC'
#include <stdio.h>
int main (int argc, char **argv)
{
  printf ("Hello from tcc! argc=%d\n", argc);
  return 7;
}
SRC
tcc -static -o $X/hi-tcc $X/hi.c
$X/hi-tcc || echo "exit code: $?"
EOF
sh ch22-1.sh
```

**Checkpoint:** four lines reading `tcc version 0.9.26 (i386 Linux)` (i386 is the old name for 32-bit x86; one per generation, each followed by the harmless warnings), then six `OK` lines from `sha256sum` (`libc.a`, `libgetopt.a`, `crt1.o`, `crti.o`, `crtn.o`, `tcc/libtcc1.a`), then `Hello from tcc! argc=1` and `exit code: 7`. Those six hashes are live-bootstrap's own, so matching them means our TinyCC compiled the C library to exactly the same bytes as theirs.

The compilers themselves (`tcc-boot0` to `tcc`) will not match published hashes, because TinyCC bakes its install paths into itself and ours is `~/lemfs/mes/x86/usr`, not `/usr`. The libraries contain no paths, so they are the right thing to compare.

**Next:** Chapter 23. A newer TinyCC, and our first fixed point.
