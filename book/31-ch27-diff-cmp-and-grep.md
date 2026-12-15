---
title: "Chapter 27: diff, cmp and grep"
slug: 31-ch27-diff-cmp-and-grep
kind: chapter
order: 31
part: 3
---

# Chapter 27: diff, cmp and grep

Three more everyday tools, and the first chapter where our own tools build our own tools: `gzip` and `tar` unpack the sources, and `patch` gets a real workout against a diff made by our own `diff`.

### 27.1 What We Are Building (3 min)

- **`diff`** shows what changed between two files. The `-u` (unified) form is the one people send to each other, and the one `patch` eats.
- **`cmp`** says whether two files are the same, and where the first difference is.
- **`grep`** finds lines that match a pattern. It is the tool you will reach for most.

We use **diffutils 2.7** and **grep 2.4**. Old and small, like the last chapter, for the same reason: they fit in our tiny C library.

Mes's C library has one more gap that matters here. Its `ctime` function, which turns a file's time into text, answers with the single word "now" and no newline. `diff -u` prints that straight into the top two lines of its output, which then look like `--- a\tnow+++ b\tnow`, and `patch` cannot read that. So the listing includes a 25-line date function of our own (it prints UTC, like `2026-12-14 16:23:05 +0000`) and one `sed` line that points `diff` at it. If you ever wondered why a real C library is a big deal, this is a small answer.

### 27.2 Build Them (5 min)

```
cd ~/lemfs
set +H
cat > ch27-3.sh <<'EOF'
# ch27-3.sh: diffutils 2.7 (diff, cmp) and grep 2.4, built by TinyCC 0.9.27
cd ~/lemfs/mes
set -e
. ./env.sh
X=$B/x86
U=$X/usr
export PATH=$U/bin:$PATH
W=$X/tools27
rm -rf $W && mkdir -p $W && cd $W

# Download and verify (wget and sha256sum are still Debian's glue tools)
fetch() {   # usage: fetch <file> <url> <sha256>
  wget -q -O $1 $2
  echo "$3  $1" | sha256sum -c -
}
fetch diffutils-2.7.tar.gz https://ftp.gnu.org/gnu/diffutils/diffutils-2.7.tar.gz d5f2489c4056a31528e3ada4adacc23d498532b0af1a980f2f76158162b139d6
fetch grep-2.4.tar.gz      https://ftp.gnu.org/gnu/grep/grep-2.4.tar.gz           a32032bab36208509466654df12f507600dfe0313feebbcd218c32a70bf72a16

# From here on, unpacking is done by OUR gzip and tar
hash -r
for t in diffutils-2.7 grep-2.4; do gzip -dc $t.tar.gz | tar xf -; done

# ---------------------------------------------------------------- diffutils
cd diffutils-2.7
cat > config.h <<'CONF'
#define STDC_HEADERS 1
#define HAVE_ALLOCA_H 1
#define HAVE_VPRINTF 1
#define HAVE_ST_BLKSIZE 1
#define HAVE_SYS_WAIT_H 1
#define HAVE_DUP2 1
#define HAVE_MEMCHR 1
#define HAVE_SIGACTION 1
#define HAVE_STRCHR 1
#define HAVE_STRERROR 1
#define HAVE_DIRENT_H 1
#define HAVE_FCNTL_H 1
#define HAVE_LIMITS_H 1
#define HAVE_STDLIB_H 1
#define HAVE_STRING_H 1
#define HAVE_SYS_FILE_H 1
#define HAVE_TIME_H 1
#define HAVE_UNISTD_H 1
#define RETSIGTYPE void
#define vfork fork
CONF

# Mes's ctime() just returns the word "now" (with no newline), which wrecks the
# "--- file  date" lines at the top of every unified diff. So here is a small date
# function of our own (it prints UTC, which patch understands), and diff is told to use it.
cat > lemfs_time.c <<'CODE'
#include <stdio.h>
char *
lemfs_ctime (long t)
{
  static char text[40];
  long days = t / 86400;
  long secs = t % 86400;
  long z, era, doe, yoe, y, doy, mp, d, m;
  /* days since 1970-01-01 to a calendar date (Howard Hinnant's algorithm) */
  z = days + 719468;
  era = z / 146097;
  doe = z - era * 146097;
  yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  y = yoe + era * 400;
  doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
  mp = (5 * doy + 2) / 153;
  d = doy - (153 * mp + 2) / 5 + 1;
  m = mp < 10 ? mp + 3 : mp - 9;
  if (m <= 2)
    y = y + 1;
  sprintf (text, "%d-%02d-%02d %02d:%02d:%02d +0000\n",
           (int) y, (int) m, (int) d,
           (int) (secs / 3600), (int) ((secs % 3600) / 60), (int) (secs % 60));
  return text;
}
CODE
sed -i 's|ctime (&inf->stat.st_mtime)|lemfs_ctime ((long) inf->stat.st_mtime)|' context.c
sed -i 's|^static void print_context_label PARAMS|extern char *lemfs_ctime (long);\n&|' context.c

# diff: its own files. (error.c, xmalloc.c and waitpid.c are left out on purpose:
# util.c already defines error and xmalloc, and Mes's libc already has waitpid.)
mkdir ../diff-obj
for f in diff analyze context dir ed ifdef io normal side util version cmpbuf fnmatch getopt getopt1 regex; do
  tcc -c -DHAVE_CONFIG_H -DPR_PROGRAM='"/usr/bin/pr"' -DDIFF_PROGRAM='"diff"' -I. \
      -o ../diff-obj/$f.o $f.c 2>&1 | grep -v warning | grep -v '^In file' || true
done
tcc -c -o ../diff-obj/lemfs_time.o lemfs_time.c
tcc -static -o diff ../diff-obj/*.o

# cmp: a different, smaller set of the same files (it uses error.c and xmalloc.c)
mkdir ../cmp-obj
for f in cmp cmpbuf error xmalloc getopt getopt1 version; do
  tcc -c -DHAVE_CONFIG_H '-DNULL_DEVICE="/dev/null"' -I. -o ../cmp-obj/$f.o $f.c 2>&1 | grep -v warning | grep -v '^In file' || true
done
tcc -static -o cmp ../cmp-obj/*.o
cp diff cmp $U/bin/
cd $W

# ---------------------------------------------------------------- grep
cd grep-2.4
cat > config.h <<'CONF'
#define PACKAGE "grep"
#define VERSION "2.4"
#define STDC_HEADERS 1
#define HAVE_ALLOCA 1
#define HAVE_ALLOCA_H 1
#define HAVE_DIRENT_H 1
#define HAVE_LIMITS_H 1
#define HAVE_STDLIB_H 1
#define HAVE_STRING_H 1
#define HAVE_UNISTD_H 1
#define HAVE_SYS_PARAM_H 1
#define HAVE_MEMCHR 1
#define HAVE_MEMMOVE 1
#define HAVE_STRCHR 1
#define HAVE_STRDUP 1
#define HAVE_STRERROR 1
#define HAVE_STRCASECMP 1
#define HAVE_GETCWD 1
#define HAVE_ISASCII 1
#define PROTOTYPES 1
CONF
# Mes's libc has no getpagesize; one boring line supplies it.
cat > src/lemfs_stub.c <<'CODE'
int getpagesize (void) { return 4096; }
CODE
mkdir ../grep-obj
for f in grep grepmat dfa kwset obstack regex search getopt getopt1 savedir stpcpy lemfs_stub; do
  tcc -c -DHAVE_CONFIG_H -I src -I . -o ../grep-obj/$f.o src/$f.c 2>&1 | grep -v warning | grep -v '^In file' || true
done
tcc -static -o grep ../grep-obj/*.o
cp grep $U/bin/grep
cd $W

# ---------------------------------------------------------------- Checkpoint
hash -r
for tool in diff cmp grep; do command -v $tool; done

mkdir demo && cd demo
printf 'one\ntwo\nthree\n' > a.txt
printf 'one\nTWO\nthree\nfour\n' > b.txt

echo "--- cmp"
cmp a.txt a.txt && echo "same file: silent, exit 0"
cmp a.txt b.txt || true

echo "--- diff, normal and unified"
diff a.txt b.txt || true
diff -u a.txt b.txt | sed 's/\t.*$/   DATE/'    # DATE hides today's date (and only on the two top lines it exists on)

echo "--- diff into patch, the whole round trip"
cp a.txt c.txt
diff -u a.txt b.txt | patch c.txt          # a diff made by us, applied by us, through a pipe
cmp b.txt c.txt && echo "c.txt is now identical to b.txt"

echo "--- grep"
grep --version | head -1
grep -n 'T' b.txt
grep -c e a.txt
mkdir -p tree/sub && echo 'needle in a haystack' > tree/sub/x.txt && echo 'nothing' > tree/y.txt
grep -r needle tree
printf 'x1\ny22\n' | grep '[0-9][0-9]'
EOF
sh ch27-3.sh
```

### 27.3 Checkpoint (2 min)

After the two `: OK` lines you should see three paths ending `/usr/bin/diff`, `/usr/bin/cmp` and `/usr/bin/grep` inside our `x86` tree. Then:

- **cmp:** `same file: silent, exit 0`, then `a.txt b.txt differ: char 5, line 2`.
- **diff:** the normal form (`2c2`, `< two`, `---`, `> TWO`, `3a4`, `> four`), then the unified form with `--- a.txt   DATE` and `+++ b.txt   DATE` at the top and `-two`, `+TWO`, `+four` below.
- **The round trip:** `patching file c.txt` and `c.txt is now identical to b.txt`. Our `diff` made the diff, our `patch` applied it through a pipe, our `cmp` proved the result.
- **grep:** `grep (GNU grep) 2.4`, then `2:TWO`, then `2`, then `tree/sub/x.txt:needle in a haystack`, then `y22`.

The author ran Chapters 23 to 27 back to back from a clean Chapter 22 state, twice, in the sandbox. The seven tools from Chapters 25 to 27 (`sed`, `gzip`, `tar`, `patch`, `diff`, `cmp`, `grep`) had identical hashes both times. Not yet run on lemfs-host.

### 27.4 What Is Different From the Real Ones (1 min)

Small honesty list, so nobody is surprised later:

- **`diff`** here prints dates in UTC (`+0000`) and does not know about time zones.
- **`tar`'s `tvf`** listing still shows `1900-01-00` dates (Chapter 25); archives are correct.
- **`grep`** is the 2.4 of 2000: basic and extended regular expressions, `-r`, `-i`, `-v`, `-c`, `-n`, `-l`, `-w`, `-F`. No `-P`, and no Unicode-aware matching.
- **`diff3`** and `sdiff` from the same package are not built. Nothing we need next uses them.

**Next:** Chapter 28. Not written yet. Plan: `gawk`-class tools and a real shell, the last big piece before `configure` scripts can run.

Chapters 16 to 27 are written; Chapter 28 is only a plan so far, with a first sandbox result. gawk 3.1.8's own `configure` and `make` run under TinyCC with our `sed`, `grep` and `make` first on the path, and the binary handles fields, arrays and string functions. What does not work yet is printing numbers: Mes's C library has no floating-point formatting, and `printf "%d"` pads wrongly inside gawk. That needs a libc fix before the chapter can be written. Chapters 23 to 27 have been run in the author's sandbox but not yet on lemfs-host. The book is written the way the first two parts were: one stage at a time, each one run before the next is allowed to use it.
