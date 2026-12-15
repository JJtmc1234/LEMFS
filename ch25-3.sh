# ch25-3.sh: sed 4.0.9, gzip 1.2.4 and tar 1.12, built by TinyCC 0.9.27
cd ~/lemfs/mes
set -e
. ./env.sh
X=$B/x86
U=$X/usr
export PATH=$U/bin:$PATH
W=$X/tools25
rm -rf $W && mkdir -p $W && cd $W

# A little helper: download, then refuse to go on unless the hash matches
fetch() {   # usage: fetch <file> <url> <sha256>
  wget -q -O $1 $2
  echo "$3  $1" | sha256sum -c -
}
fetch sed-4.0.9.tar.gz  https://ftp.gnu.org/gnu/sed/sed-4.0.9.tar.gz   c365874794187f8444e5d22998cd5888ffa47f36def4b77517a808dec27c0600
fetch gzip-1.2.4.tar.gz https://ftp.gnu.org/gnu/gzip/gzip-1.2.4.tar.gz 1ca41818a23c9c59ef1d5e1d00c0d5eaa2285d931c0fb059637d7c0cc02ad967
fetch tar-1.12.tar.gz   https://ftp.gnu.org/gnu/tar/tar-1.12.tar.gz    c6c37e888b136ccefab903c51149f4b7bd659d69d4aea21245f61053a57aa60a

# ---------------------------------------------------------------- sed
tar xzf sed-4.0.9.tar.gz
cd sed-4.0.9
# One patch. In Mes's C library a FILE* is just a file number, so stdin is 0, which
# looks exactly like NULL. sed asks "is there an open file?" and gets the wrong answer
# for piped input. Opening a copy of file 0 gives it a non-zero FILE*.
sed -i 's|input->fp = stdin;|input->fp = fdopen (dup (0), "r");|' sed/execute.c
cat > config.h <<'CONF'
#define PACKAGE "sed"
#define VERSION "4.0.9"
#define SED_FEATURE_VERSION "4.0"
#define BOOTSTRAP 1
#define HAVE_UNISTD_H 1
#define HAVE_FCNTL_H 1
#define HAVE_STDLIB_H 1
#define HAVE_STRING_H 1
#define HAVE_ALLOCA_H 1
#define HAVE_ALLOCA 1
CONF
# sed ships its own "no make, no sed" build script; run it, but ignore its final link
# (it also compiles copies of memchr, memcmp, memmove, strerror and alloca, which Mes
# already has, so the link complains and we do the link ourselves, without them)
CC='tcc -static' sh bootstrap.sh > ../sed-build.log 2>&1 || true
cd sed
tcc -static -o sed compile.o execute.o fmt.o regexp.o sed.o ../lib/getline.o \
    ../lib/getopt.o ../lib/getopt1.o ../lib/mkstemp.o ../lib/obstack.o \
    ../lib/regex.o ../lib/strverscmp.o ../lib/utils.o
cp sed $U/bin/sed
cd $W

# ---------------------------------------------------------------- gzip
tar xzf gzip-1.2.4.tar.gz
cd gzip-1.2.4
mkdir ../gzip-obj
for f in gzip zip deflate trees bits unzip inflate util crypt lzw unlzw unlzh unpack getopt; do
  tcc -c -Dstrlwr=gz_strlwr -DSTDC_HEADERS=1 -DHAVE_UNISTD_H=1 -DDIRENT=1 \
      -DNO_ASM -DNO_UTIME_H=1 -I. -o ../gzip-obj/$f.o $f.c 2>&1 | grep -v warning || true
done
tcc -static -o gzip ../gzip-obj/*.o
cp gzip $U/bin/gzip
cd $W

# ---------------------------------------------------------------- tar
tar xzf tar-1.12.tar.gz
cd tar-1.12
cat > config.h <<'CONF'
#define PACKAGE "tar"
#define VERSION "1.12"
#define STDC_HEADERS 1
#define HAVE_ALLOCA 1
#define HAVE_ALLOCA_H 1
#define HAVE_FNMATCH 1
#define HAVE_DIRENT_H 1
#define HAVE_FCNTL_H 1
#define HAVE_LIMITS_H 1
#define HAVE_STRING_H 1
#define HAVE_UNISTD_H 1
#define HAVE_SYS_PARAM_H 1
#define HAVE_SYS_TIME_H 1
#define HAVE_SYS_WAIT_H 1
#define HAVE_GETCWD 1
#define HAVE_MEMSET 1
#define HAVE_MKDIR 1
#define HAVE_RENAME 1
#define HAVE_RMDIR 1
#define HAVE_STRCHR 1
#define HAVE_STRERROR 1
#define HAVE_STRSTR 1
#define HAVE_MKFIFO 1
#define HAVE_MKNOD 1
#define HAVE_GETGRGID 1
#define HAVE_GETPWUID 1
#define HAVE_VPRINTF 1
#define HAVE_ST_BLOCKS 1
#define HAVE_ST_BLKSIZE 1
#define PROTOTYPES 1
#define RETSIGTYPE void
#define SIZEOF_UNSIGNED_LONG 4
#define SIZEOF_LONG_LONG 8
#define DEFAULT_ARCHIVE "-"
#define DEFAULT_BLOCKING 20
#define REMOTE_SHELL "/usr/bin/rsh"
CONF
# Three things Mes's C library lacks, written the simple way. get_date (tar's parser for
# date strings, used by --newer) is a stub that says "cannot parse"; the rest are real.
cat > stubs.c <<'CODE'
#include <sys/types.h>
#include <sys/stat.h>
int mkfifo (const char *path, int mode) { return mknod (path, (mode & 07777) | 010000, 0); }
int ftruncate (int fd, long length) { return -1; }
long get_date (const char *p, const void *now) { return -1; }
CODE
mkdir ../tar-obj
for f in arith buffer compare create delete extract incremen list mangle misc names open3 tar update rtapelib; do
  tcc -c -DHAVE_CONFIG_H '-DS_ISLNK(m)=(((m)&0170000)==0120000)' -I. -Ilib -Isrc \
      -o ../tar-obj/$f.o src/$f.c 2>&1 | grep -v warning || true
done
for f in argmatch backupfile basename dirname error fnmatch getopt getopt1 getversion modechange xgetcwd xmalloc xstrdup; do
  tcc -c -DHAVE_CONFIG_H -I. -Ilib -Isrc -o ../tar-obj/lib-$f.o lib/$f.c 2>&1 | grep -v warning || true
done
tcc -c -o ../tar-obj/stubs.o stubs.c 2>&1 | grep -v warning || true
tcc -static -o tar ../tar-obj/*.o
cp tar $U/bin/tar
cd $W

# ---------------------------------------------------------------- Checkpoints
# The shell remembers where it found "sed" and "tar" earlier (Debian's), so forget that
# and prove that the ones we run now are ours.
hash -r
for tool in sed gzip tar; do command -v $tool; done
echo "--- sed"
sed --version | head -1
echo 'hello world' | sed 's/world/LEMFS/'
printf 'a1\nb2\nc3\n' | sed -n '$p'          # the line that used to go wrong
echo "--- gzip"
gzip --version 2>&1 | head -1
echo 'squeeze me squeeze me squeeze me' > squeeze.txt
gzip -c squeeze.txt > squeeze.gz
gzip -dc squeeze.gz
mkdir -p trial/dir && echo hi > trial/dir/a.txt && ln -sf dir/a.txt trial/link
echo "--- tar"
tar --version | head -1
tar cf trial.tar trial
tar tvf trial.tar
mkdir out && tar xf trial.tar -C out
readlink out/trial/link && cat out/trial/dir/a.txt
tar cf - trial | gzip | gzip -dc | tar tf - | head -2
echo "--- host check: do the real gzip and tar accept what ours made?"
/usr/bin/gzip -dc squeeze.gz
/usr/bin/tar tf trial.tar | head -2
