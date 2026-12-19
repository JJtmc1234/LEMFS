# ch29-1.sh: bash 2.05b, built by our TinyCC, our make, sed and gawk
cd ~/lemfs/mes
set -e
. ./env.sh
X=$B/x86
U=$X/usr
export PATH=$U/bin:$PATH
export MES_PREFIX=$X/mes-0.28

# 1. Fetch, check, unpack (our gzip and tar)
cd $X
rm -rf build29 && mkdir build29 && cd build29
wget -q -O bash-2.05b.tar.gz https://ftp.gnu.org/gnu/bash/bash-2.05b.tar.gz
echo 'ba03d412998cc54bd0b0f2d6c32100967d3137098affdc2d32e6e7c11b163fe4  bash-2.05b.tar.gz' | sha256sum -c -
gzip -dc bash-2.05b.tar.gz | tar xf -
cd bash-2.05b

# 2. configure, run by the host's sh this one last time. No readline, no
#    history, no NLS: those are extras we can add later.
CC='tcc -static' sh ./configure --disable-nls --without-bash-malloc \
   --disable-readline --disable-history --disable-net-redirections > ../configure.log 2>&1
tail -1 ../configure.log

# 3. Six small fixes for Mes's thin headers and libc.
#    a. Mes only defines _POSIX_VERSION when asked, and has no WIFEXITED family.
cat >> config.h <<'CFG_EOF'

/* lemfs: Mes libc's headers are thin. These fill the gaps. */
#define _POSIX_VERSION 199009L
#include <unistd.h>
#include <sys/wait.h>
#ifndef WIFEXITED
#define WIFEXITED(s)    (((s) & 0x7f) == 0)
#define WEXITSTATUS(s)  (((s) >> 8) & 0xff)
#define WIFSIGNALED(s)  (((s) & 0x7f) != 0 && ((s) & 0x7f) != 0x7f)
#define WTERMSIG(s)     ((s) & 0x7f)
#define WIFSTOPPED(s)   (((s) & 0xff) == 0x7f)
#define WSTOPSIG(s)     (((s) >> 8) & 0xff)
#endif
CFG_EOF
#    b. bash's fallback gethostname() has a K&R prototype that says "int name".
sed -i '/^gethostname (name, namelen)/{n;s|int name, namelen;|char *name; int namelen;|}' lib/sh/oslib.c
#    c. bash's own snprintf.c wants fields of struct lconv that Mes lacks.
sed -i 's|^#if defined (HAVE_LOCALE_H)$|#if 0   /* lemfs: Mes has no struct lconv fields */|' lib/sh/snprintf.c
#    d. configure thinks getcwd is broken and adds bash's copy, which clashes
#       with the one in our (single-object) libc.a.
sed -i 's|^LIBOBJS = \(.*\) getcwd.o$|LIBOBJS = \1|' lib/sh/Makefile
#    e. long double through our printf is not supported: use plain double.
sed -i 's|^#define HAVE_LONG_DOUBLE 1|/* #undef HAVE_LONG_DOUBLE */|; s|^#define HAVE_DECL_STRTOLD 1|#define HAVE_DECL_STRTOLD 0|' config.h
#    f. bash calls endpwent(), which Mes libc lacks; and the helper programs
#       the build compiles for itself need getopt, which lives in libgetopt.
cat > lemfs_stub.c <<'STUB_EOF'
void endpwent (void) { }
STUB_EOF
tcc -c -o lemfs_stub.o lemfs_stub.c
cat > ../tccg <<TCCG_EOF
#!/bin/sh
# tcc, plus our getopt whenever the command is linking a program
for a in "\$@"; do [ "\$a" = -c ] && exec tcc -static "\$@"; done
exec tcc -static "\$@" $X/build/mes-0.28/getopt.o
TCCG_EOF
chmod +x ../tccg

# 4. Build, with our make
make CC_FOR_BUILD=$PWD/../tccg LDFLAGS=$PWD/lemfs_stub.o > ../make.log 2>&1
test -x bash
cp bash $U/bin/bash && chmod 755 $U/bin/bash
hash -r

# 5. Checkpoint: the shell does shell things.
cat > $X/b1.sh <<'B1_EOF'
x=5; echo $((x * 7))
for i in 1 2 3; do echo -n "$i "; done; echo
f() { echo "in f $1"; }; f z
case abc in a*) echo glob ok;; esac
a=(1 2 3); echo ${a[1]} ${#a[@]}
cat <<E
heredoc $x
E
(exit 3); echo sub=$?
echo `echo bq` $(echo cs)
printf '%s %d %5.2f\n' abc 42 3.14159
B1_EOF
cat > $X/b1.want <<'WANT_EOF'
35
1 2 3 
in f z
glob ok
2 3
heredoc 5
sub=3
bq cs
abc 42  3.14
WANT_EOF
bash $X/b1.sh > $X/b1.out
cmp $X/b1.out $X/b1.want && echo "bash behaves: OK"

# 6. The real test: run gawk's configure with bash, and with the host sh,
#    and demand identical answers.
cd $X/build29
for s in bash sh; do
  rm -rf g-$s && mkdir g-$s && cd g-$s
  gzip -dc $X/build28/gawk-3.1.8.tar.gz | tar xf -
  cd gawk-3.1.8
  CC='tcc -static' CONFIG_SHELL=$(command -v $s) $s ./configure --disable-nls > ../conf.log 2>&1
  cd ../..
done
diff g-bash/gawk-3.1.8/config.h g-sh/gawk-3.1.8/config.h && echo "configure under bash and sh agree: OK"
echo "bash is installed: $(bash --version | head -1)"
