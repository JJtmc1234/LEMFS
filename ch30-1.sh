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
