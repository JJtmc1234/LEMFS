---
title: "Chapter 24: GNU make 3.82"
slug: 29-ch24-gnu-make-3-82
kind: chapter
order: 29
part: 3
---

# Chapter 24: GNU make 3.82

Everything so far has been built by one long script. Real software comes with a `Makefile`, and a Makefile needs a program that reads it. That program is GNU make. This chapter builds version 3.82 with our new TinyCC, and then uses it to rebuild something, to prove that it can.

### 24.1 The Problem With ./configure (3 min)

Most GNU programs ship with a `configure` script that probes your system and writes a file called `config.h`: "does this machine have `fork`? does it have `strdup`? is `alloca` in a header?" We cannot sensibly run `configure` yet. It wants a whole toolbox of programs we have not built, and it would be answering questions about the *Debian host*, not about our little Mes C library, which is what the code will actually run against.

So we do what the early bootstrappers do: write `config.h` by hand. It is about fifty lines of "yes, this exists". We got the list by compiling, reading the first error, adding one line, and compiling again. Three lines in it are worth a comment:

- `#define vfork fork`: Mes has no `vfork`. `fork` does the same job, only a little slower.
- `#define HAVE_MKTEMP 1`: make wants a temporary file name, and Mes has `mktemp` but no `mkstemp` or `tmpnam`.
- `#define FILE_TIMESTAMP_HI_RES 0`: make will compare file times in whole seconds, not nanoseconds. We will meet the consequence below.

We changed no line of make's own source.

### 24.2 Build It (5 min)

```sh
cd ~/lemfs
set +H
cat > ch24-1.sh <<'EOF'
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
EOF
sh ch24-1.sh
```

**Checkpoint:** `make-3.82.tar.bz2: OK`, a hash for `make`, and `GNU Make 3.82`. Then the little project at the bottom: first `tcc -c -o hello.o hello.c` and `tcc -static -o hello hello.o` (make building the program), then `built by make 3.82 + tcc`, then ``make: `hello' is up to date.`` (make deciding there was nothing to do), then the same two `tcc` lines again after the `touch` (make noticing that the source is newer and rebuilding). The script takes about two seconds. Some `warning:` lines about `vfork`, `tmpnam` or `getloadavg` may scroll past while it compiles; they are not errors.

### 24.3 Why the `sleep 1` (2 min)

Delete the `sleep 1` from the last block and try it by hand. You will usually see ``make: `hello' is up to date.`` right after you touched the source, which looks like a bug and is not. We told make to compare times in whole seconds. If `hello.o` was written in the same second as the `touch`, then source and object have the *same* time, and "same" is not "newer". Real systems avoid this with nanoseconds; we avoided it with `FILE_TIMESTAMP_HI_RES 0` and a one-second pause. The `-j2` at the end asks for two jobs at once, which works because `fork` and `pipe` work.

**Honest note.** This chapter was run in the author's sandbox, not yet on `lemfs-host`. The build is also reproducible there: running it twice gives a `make` binary with the identical hash.

**Next:** Chapter 25. The small tools every `configure` expects: `sed`, `gzip` and `tar`, built by our own TinyCC.
