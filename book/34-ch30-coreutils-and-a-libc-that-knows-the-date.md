---
title: "Chapter 30: coreutils, and a Libc That Knows the Date"
slug: 34-ch30-coreutils-and-a-libc-that-knows-the-date
kind: chapter
order: 34
part: 3
---

# Chapter 30: coreutils, and a Libc That Knows the Date

### 30.1 What We Are Building (3 min)

We now have a compiler, `make`, `sed`, `gawk` and a real shell. What we do not have is the boring daily furniture: `ls`, `cp`, `mv`, `rm`, `sort`, `date`, `install`, `touch`, `wc` and about ninety friends. Until now the book borrowed those from Debian whenever a script needed one. This chapter builds **GNU coreutils 5.0** (2003 vintage) with our TinyCC, our `make` and our bash, and installs the lot next to our other tools.

A program that prints dates exposed an embarrassing fact: Mes’s C library does not know what day it is. `localtime` returns zeros, so every date comes out as `1900-01-00`. `mktime` returns 0, `ctime` always says “now”, and `umask`, `utime`, `rand`, `putenv` and `system` are empty stubs. So the chapter has two halves:

- **Libc, round two.** Real `gmtime`, `localtime`, `mktime`, `ctime`, `asctime` and `strftime` (UTC only, English only), plus `uname`, `sync`, `umask`, `utime`, `rand`, `putenv` and `system`. The time code was checked against the host’s glibc on 4,860 timestamps (0 differences), and `strftime` on 1,624 formatted strings (0 differences).
- **coreutils.** A few header shims, a stub or two, and some small patches.

The patches are worth knowing about, because each one is a lesson about Mes:

- **`FILE*` is a file descriptor number in Mes.** So `stdin` is `0`, which is `NULL`. Programs that say “if the stream is NULL, opening failed” therefore fail on `-` (standard input). `uniq`, `fold`, `comm` and `join` get a one-line patch each.
- **Our `tar` leaves odd file dates**, so `make` decides everything is out of date and tries to run autoconf, bison and help2man. One `find . -type f -exec touch {} +` after unpacking fixes it.
- **You cannot overwrite a program that is running.** Installing a new `cp` with the old `cp` fails with `ETXTBSY`. We copy to a temporary name and rename it into place.
- **`configure` cannot find the mounted-filesystem list.** We tell it a `getmntent` exists and give it a header and a stub that report no filesystems.

### 30.2 Build It (6 min)

```bash
cd ~/lemfs
set +H
cat > ch30-1.sh <<'EOF'
# ch30-1.sh: a C library that knows what time it is, then coreutils 5.0
cd ~/lemfs/mes
set -e
. ./env.sh
X=$B/x86
U=$X/usr
LIBDIR=$U/lib/mes
export PATH=$U/bin:$PATH
export MES_PREFIX=$X/mes-0.28
W=$X/tools30
rm -rf $W && mkdir -p $W/inc/sys && cd $W

# ------------------------------------------------------------------ Part A
# Seven small files from the book's repo, hash-checked: two C library files
# (time and system calls) and the header shims coreutils needs.
R=https://raw.githubusercontent.com/JJtmc1234/LEMFS/main/src
wget -q $R/lemfs_time.c $R/lemfs_sys.c $R/lemfs_compat.h $R/termios.h \
       $R/mntent.h $R/mtio.h $R/lemfs_cu_stub.c
cat > files.sums <<'SUMS_EOF'
dfa739f17a457212238ecbfa3fc62101d22f54b85ffb132709d6d5bf409d258a  lemfs_time.c
ab3e346fd49d48966a7f6d9756a0cd23206ac412ce5615dfbd7f582e7dd982bd  lemfs_sys.c
f5ad9e50912456cb7a071f6dc102d5a01ead05c044c3d7ff1be67c0481106af7  lemfs_compat.h
ac9851796041bf966911c94c875514375dd56b456ec680d4aa1f839b77cbe182  termios.h
3cb58e9651b901e48da315abcbe60c9f994ac63599f6a2c65a663151be32eb89  mntent.h
c31614b4ec7c319ed51eb1a2d40d66ff5a4b58727ae77ac36573b1f06a34677a  mtio.h
d506d3a2dfd333fcf0778c62e10263cb297be8110c5e9f768885b33154da79e2  lemfs_cu_stub.c
SUMS_EOF
sha256sum -c files.sums
mv lemfs_compat.h termios.h mntent.h inc/ && mv mtio.h inc/sys/

# ------------------------------------------------------------------ Part B
# C library, round two: real gmtime/localtime/mktime/ctime/strftime (UTC only),
# uname, sync, umask, utime, rand, putenv and system, in place of Mes's stubs.
M=$X/build/mes-0.28
cp -n $LIBDIR/libc.a $LIBDIR/libc.a.ch28 2>/dev/null || true
cp $W/lemfs_time.c $M/lib/lemfs/time.c
cp $W/lemfs_sys.c  $M/lib/lemfs/sys.c
DROP="stub/gmtime.c stub/localtime.c stub/mktime.c stub/ctime.c stub/umask.c
stub/utime.c stub/rand.c stub/putenv.c stub/system.c stub/strftime.c"
echo $DROP | tr ' ' '\n' > $W/list.drop
for f in $DROP; do grep -qx "$f" $X/tools28/list.new || { echo "not in list: $f"; exit 1; }; done
grep -v -x -F -f $W/list.drop $X/tools28/list.new > $W/list.new
printf '%s\n' lemfs/time.c lemfs/sys.c >> $W/list.new
(cd $M/lib && catm ../unified-libc.c $(cat $W/list.new))
cd $M
tcc -c -D HAVE_CONFIG_H=1 -I include -I include/linux/x86 -o unified-libc.o unified-libc.c
rm -f $LIBDIR/libc.a
tcc -ar cr $LIBDIR/libc.a unified-libc.o

# Checkpoint: 2000-02-29 (a leap day) must come out right.
cat > $W/t1.c <<'CKPT_EOF'
#include <stdio.h>
#include <time.h>
#include <sys/utsname.h>
int main (void)
{
  time_t t = 951782400;
  struct tm *g = gmtime (&t);
  struct utsname u;
  printf ("%04d-%02d-%02d %02d:%02d:%02d wd=%d\n", g->tm_year + 1900, g->tm_mon + 1,
          g->tm_mday, g->tm_hour, g->tm_min, g->tm_sec, g->tm_wday);
  printf ("%s", ctime (&t));
  uname (&u);
  printf ("%s\n", u.sysname);
  return 0;
}
CKPT_EOF
tcc -static -o $W/t1 $W/t1.c
$W/t1 | tee $W/t1.out
printf '2000-02-29 00:00:00 wd=2\nTue Feb 29 00:00:00 2000\nLinux\n' | cmp - $W/t1.out && echo "libc time and uname: OK"

# ------------------------------------------------------------------ Part C
# coreutils 5.0
cd $W
wget -q -O coreutils-5.0.tar.gz https://ftp.gnu.org/gnu/coreutils/coreutils-5.0.tar.gz
echo 'c27ce75e3f62455f4facf4f3fd55bc9e3877d0ab1d5c0426c94da168cc349883  coreutils-5.0.tar.gz' | sha256sum -c -
gzip -dc coreutils-5.0.tar.gz | tar xf -
cd coreutils-5.0

# Our tar leaves the files with odd dates, and make would then try to
# regenerate things with autoconf, automake, bison and help2man. Give every
# file the same date: equal dates count as "up to date".
find . -type f -exec touch {} +

# configure, run by our own bash this time. It cannot find a list of mounted
# filesystems (Mes has no mntent), so we tell it a one-argument getmntent exists
# and give it a header and a stub that report "none".
tcc -c -I$W/inc -o $W/lemfs_cu_stub.o $W/lemfs_cu_stub.c
CC="tcc -static -I$W/inc" CONFIG_SHELL=$U/bin/bash \
  ac_cv_func_getmntent=yes fu_cv_sys_mounted_getmntent1=yes \
  bash ./configure --disable-nls > ../configure.log 2>&1
tail -1 ../configure.log

# Patches: three places that assume more than Mes provides.
sed -i 's|uint64_t|unsigned long long|g' lib/tempname.c                 # 32-bit Mes: spell the type out
sed -i 's#decimal_point = \*lconvp->decimal_point;#decimal_point = C_DECIMAL_POINT;#; s#if (! decimal_point || lconvp->decimal_point\[1\])#if (! decimal_point)#; s#th_sep = \*lconvp->thousands_sep;#th_sep = 0;#; s#if (! th_sep || lconvp->thousands_sep\[1\])#if (! th_sep)#; s#struct lconv \*lconvp = localeconv ();##' src/sort.c   # sort: C locale only
# Mes quirk: FILE* is the file descriptor number, so stdin is 0, which is NULL,
# and "if the stream is NULL, it failed" checks wrongly fail on "-".
sed -i 's#  if (istream == NULL)$#  if (istream == NULL \&\& ! STREQ (infile, "-"))#; s#  if (ostream == NULL)$#  if (ostream == NULL \&\& ! STREQ (outfile, "-"))#' src/uniq.c
sed -i 's#  if (istream == NULL)$#  if (istream == NULL \&\& ! STREQ (filename, "-"))#' src/fold.c
sed -i 's#      if (!streams\[i\])$#      if (!streams[i] \&\& ! STREQ (infiles[i], "-"))#' src/comm.c
sed -i 's#  if (!fp1)$#  if (!fp1 \&\& ! STREQ (names[0], "-"))#; s#  if (!fp2)$#  if (!fp2 \&\& ! STREQ (names[1], "-"))#' src/join.c
sed -i 's| stat\$(EXEEXT)||g; s| stty\$(EXEEXT)||g' src/Makefile       # stat and stty need statfs and termios: skipped

# Build.
make -k SHELL=$U/bin/bash CFLAGS="-include $W/inc/lemfs_compat.h" LIBS=$W/lemfs_cu_stub.o \
  > ../make.log 2>&1 || true
for p in cat cp ls mv rm sort tr wc date uname touch ginstall; do
  test -x src/$p || { echo "missing: $p"; exit 1; }
done

# Install into our tree: every program that was built, with ginstall as install.
for f in src/*; do
  [ -f $f ] && [ -x $f ] || continue
  case $f in *.o|*.c|*.h|*.sh|*.in|*.def|*.am) continue;; esac
  n=$(basename $f)
  [ $n = ginstall ] && n=install
  cp $f $U/bin/.new.$n && mv -f $U/bin/.new.$n $U/bin/$n   # rename, so a running cp or mv can replace itself
done
hash -r

# Checkpoint: things that were wrong or missing before.
cd $W
printf 'b 2\na 10\nc 3\na 10\n' > f
sort f | uniq -c | tr -s ' ' > c1.out
printf ' 2\ta 10\n 1\tb 2\n 1\tc 3\n' | cmp - c1.out && echo "sort, uniq, tr: OK"
touch -d '2000-02-29 12:34:56' f
ls -l --time-style=long-iso f | grep -q ' 2000-02-29 12:34 f$' && echo "touch and ls dates: OK"
test "$(date -u -d '2000-02-29 13:14:15' '+%a %b %e %T %Y')" = "Tue Feb 29 13:14:15 2000" && echo "date names: OK"
test "$(date -u -d '2000-02-29 00:00:00' +%s)" = 951782400 && echo "date: OK"
test "$(uname -s)" = Linux && echo "uname: OK"
install -d inst && install -m 755 f inst/f && ls -l inst/f | cut -c1-10 | grep -q '^-rwxr-xr-x$' && echo "install: OK"
printf 'a b\nc d\n' > h
printf 'a b\n' | comm - h | grep -q . && printf 'x\n' | fold -w1 | grep -q x && printf 'a 1\n' | join - h > /dev/null && echo "stdin tools: OK"
echo "coreutils 5.0 is installed: $(ls $U/bin | wc -l) programs in $U/bin"
EOF
sh ch30-1.sh
```

About 70 seconds. The script stops at the first failed check. The `wget` lines need the network; the first seven files come from this book’s own repository and are hash-checked like everything else.

### 30.3 Checkpoint (2 min)

These lines must appear, in this order (other output in between is `configure` and `make` chatter):

```
libc time and uname: OK
coreutils-5.0.tar.gz: OK
sort, uniq, tr: OK
touch and ls dates: OK
date names: OK
date: OK
uname: OK
install: OK
stdin tools: OK
coreutils 5.0 is installed:     100 programs in ...
```

The program count can differ by a few. Try a few by hand: `date -u`, `ls -l ~/lemfs`, `uname -a`, `echo hello | tr a-z A-Z`.

### 30.4 What Is Different From the Real One (3 min)

- **UTC only.** `localtime` is `gmtime`; there is no time-zone database. `date` prints `UTC`.
- **English only, C locale.** `strftime` knows the usual conversions (`%a %A %b %B %d %e %H %I %j %m %M %p %S %y %Y %F %T %D %R %r %c %s %z %Z` and a few more). Anything else is copied through unchanged, so a typo shows up in the output instead of vanishing.
- **No `stat` and no `stty`.** They need `statfs` and terminal control, which Mes does not have.
- **`df` lists no filesystems.** The mount-list stub reports none. `su` uses a fake `crypt`, so do not trust it with anything.
- **`od`, `expand` and `unexpand` cannot read standard input.** They hit the same `stdin == NULL` trap as the four programs we patched, but need bigger patches. Give them a file for now. The real cure is a proper buffered stdio for our libc, which also makes everything faster (Mes’s stdio does one system call per character). That is a good candidate for a later chapter.
- **`uniq`, `fold`, `comm` and `join` are patched** to treat `-` as standard input.
- **`date -d @1234`** (seconds since 1970) is not supported by coreutils 5.0 itself; use `date -u -d '2000-02-29 13:14:15'`.
- **`libc.a` no longer matches** the hash checked in Chapter 23. The old copies are kept as `libc.a.mes` and `libc.a.ch28`.
- Tested in the author’s sandbox, not yet on lemfs-host.

**Next:** Chapter 31. Not written yet. Plan: the other small tools (`find`, `xargs` and friends, from findutils), and a decision about the buffered stdio, then on to the compiler ladder of Part 4.

Chapters 16 to 30 are written; Chapter 31 is next. Chapter 30 builds coreutils 5.0 and teaches the C library what day it is. Chapter 29 builds bash 2.05b. Chapter 28 builds gawk 3.1.8 and, on the way, replaces Mes's broken printf, strtod and math library and teaches TinyCC to read decimal numbers. Chapters 23 to 30 have been run in the author's sandbox but not yet on lemfs-host. The book is written the way the first two parts were: one stage at a time, each one run before the next is allowed to use it.
