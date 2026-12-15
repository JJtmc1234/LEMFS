# ch24-1.sh: GNU make 3.82, compiled by our TinyCC 0.9.27 with a hand-written config.h
cd ~/lemfs/mes
set -e
. ./env.sh
X=$B/x86
U=$X/usr
export PATH=$U/bin:$PATH

# 1. The source, hash-checked
cd $X
rm -rf make-3.82 && mkdir make-3.82 && cd make-3.82
wget -q -O make-3.82.tar.bz2 https://ftp.gnu.org/gnu/make/make-3.82.tar.bz2
echo 'e2c1a73f179c40c71e2fe8abf8a8a0688b8499538512984da4a76958d0402966  make-3.82.tar.bz2' | sha256sum -c -
tar xjf make-3.82.tar.bz2
cd make-3.82

# 2. The config.h that ./configure would have written. We cannot run configure
#    (it needs a real shell toolbox we have not built), so we state the facts by hand.
cat > config.h <<'CONF'
#define HAVE_ANSI_COMPILER 1
#define STDC_HEADERS 1
#define HAVE_STDARG_H 1
#define HAVE_STDLIB_H 1
#define HAVE_STRING_H 1
#define HAVE_UNISTD_H 1
#define HAVE_FCNTL_H 1
#define HAVE_LIMITS_H 1
#define HAVE_SYS_TYPES_H 1
#define HAVE_SYS_STAT_H 1
#define HAVE_SYS_WAIT_H 1
#define HAVE_SYS_TIME_H 1
#define HAVE_DIRENT_H 1
#define HAVE_ALLOCA 1
#define HAVE_ALLOCA_H 1
#define HAVE_SA_RESTART 1
#define HAVE_STRERROR 1
#define HAVE_STRDUP 1
#define HAVE_DUP2 1
#define HAVE_GETCWD 1
#define HAVE_FORK 1
#define HAVE_PIPE 1
#define HAVE_WAITPID 1
#define HAVE_SETVBUF 1
#define HAVE_FILENO 1
#define HAVE_FDOPEN 1
#define HAVE_MEMMOVE 1
#define HAVE_ATEXIT 1
#define HAVE_VPRINTF 1
#define HAVE_GETTIMEOFDAY 1
#define HAVE_STRCASECMP 1
#define HAVE_STRNCASECMP 1
#define HAVE_MKTEMP 1
#define FILE_TIMESTAMP_HI_RES 0
#define RETSIGTYPE void
#define vfork fork
#define PACKAGE "make"
#define PACKAGE_NAME "GNU make"
#define PACKAGE_VERSION "3.82"
#define VERSION "3.82"
#define MAKE_HOST "i686-pc-linux-gnu"
#define PATH_SEPARATOR_CHAR ':'
#define SCCS_GET "get"
#define MAKE_JOBSERVER 1
#define LIBDIR "/usr/lib"
#define LOCALEDIR "/usr/share/locale"
#define INCLUDEDIR "/usr/include"
CONF

# 3. Compile every source file, one at a time (this is what a Makefile will do for us soon)
for s in ar arscan commands default dir expand file function getopt getopt1 \
         implicit job main misc read remake rule signame strcache variable \
         version vpath hash remote-stub getloadavg; do
  tcc -c -DHAVE_CONFIG_H -I . -I glob -o $s.o $s.c 2>&1 | grep -v '^In file' || true
done
for s in fnmatch glob; do
  tcc -c -DHAVE_CONFIG_H -I . -I glob -o glob-$s.o glob/$s.c 2>&1 | grep -v '^In file' || true
done

# 4. Link, install, and ask it who it is
tcc -static -o make *.o -lgetopt
cp make $U/bin/make-3.82 && cp make $U/bin/make
chmod 755 $U/bin/make
sha256sum $U/bin/make
make --version | head -1

# 5. Checkpoint: make reads a Makefile, builds, notices nothing changed, then rebuilds
mkdir -p $X/mt && cd $X/mt
cat > hello.c <<'SRC'
#include <stdio.h>
int main (void) { puts ("built by make 3.82 + tcc"); return 0; }
SRC
cat > Makefile <<'MK'
CC = tcc
hello: hello.o
	$(CC) -static -o $@ hello.o
hello.o: hello.c
	$(CC) -c -o $@ hello.c
MK
rm -f hello hello.o
make
./hello
make                                   # nothing to do
sleep 1; touch hello.c                 # make counts whole seconds only (see the book)
make -j2
