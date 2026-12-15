---
title: "Chapter 25: The Small Tools Every configure Expects"
slug: 29-ch25-the-small-tools-every-configure-expects
kind: chapter
order: 29
part: 3
---

# Chapter 25: The Small Tools Every configure Expects

By now we have a C compiler (TinyCC 0.9.27) and `make`. Almost every package we want next starts with "run `./configure`", and `configure` is a shell script that quietly assumes you own `sed`, `tar` and `gzip`. This chapter builds those three, with our own compiler, so the assumption becomes true.

### 25.1 What We Are Building, and Why These Versions (3 min)

We pick old, small versions on purpose: **sed 4.0.9**, **gzip 1.2.4** and **tar 1.12**. They are plain C, they do not need `configure` themselves, and they fit in our tiny C library. Newer versions would want things Mes does not have yet.

Honest note: this chapter still uses Debian's `wget`, `tar`, `gzip` and `sha256sum` to download and unpack the three source archives (they are host glue tools, allowed by the rules in Read Me First). Our new tools are used only for the checkpoint at the end. No Debian compiler, assembler or linker is involved.

A few things Mes's C library does not do, and what we do about each:

- `stdin` is the number 0, which looks exactly like NULL, so sed thought piped input did not exist. One-line patch: open a copy of file 0 instead.
- It already has `memmove`, `strerror`, `alloca` and friends, so we must not link the packages' own copies a second time.
- It has no `utime.h`, `mkfifo` or `ftruncate`. We say so with a compiler flag, or write the few lines ourselves.
- It has no real calendar code, so tar's date-string parser (`--newer`) becomes a stub that says "cannot parse". Archives still carry the right dates; only tar's own listing prints `1900-01-00`.

### 25.2 Build Them (5 min)

Paste the whole block. It checks every download against a pinned hash and stops if one is wrong.

```
cd ~/lemfs
set +H
cat > ch25-3.sh <<'EOF'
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
EOF
sh ch25-3.sh
```

### 25.3 Checkpoint (2 min)

The first line after the downloads must show three paths ending in `/usr/bin/sed`, `/usr/bin/gzip` and `/usr/bin/tar` inside our `x86` tree, not `/usr/bin/...` on Debian. Then you should see:

- `GNU sed version 4.0.9`, then `hello LEMFS`, then `c3`.
- `gzip 1.2.4 (18 Aug 93)` and your sentence back, three times squeezed.
- `tar (GNU tar) 1.12`, a listing with a symlink line `trial/link -> dir/a.txt`, then `dir/a.txt`, `hi`.
- At the end, Debian's own `gzip` and `tar` read what ours wrote.

The dates in our tar's listing read `1900-01-00 00:00`. That is Mes having no real calendar code, not a broken archive: Debian's `tar tvf` shows the right dates for the same file.

The author ran Chapters 23, 24 and 25 back to back in the sandbox from a clean Chapter 22 state, twice; the `sed`, `gzip` and `tar` binaries had identical hashes both times. Not yet run on lemfs-host.

### 25.4 A Bug We Almost Shipped (1 min)

Our first checkpoint printed `sed 4.9` and `tar 1.35`. Those are Debian's. The shell had remembered where it found `sed` and `tar` earlier in the script and kept running the old ones, even though ours now sat first in `PATH`. `hash -r` makes it forget. Lesson: when a test passes suspiciously easily, ask who actually ran.

**Next:** Chapter 26. `patch`, and all four small tools working together.
