---
title: "Chapter 29: bash, a Real Shell"
slug: 33-ch29-bash-a-real-shell
kind: chapter
order: 33
part: 3
---

# Chapter 29: bash, a Real Shell

### 29.1 What We Are Building (3 min)

So far, every script in this book has been run by the host’s `sh`. That was the honest cheat of the whole project: a shell is the one tool we have been borrowing from Debian since page one. This chapter builds `bash` 2.05b (2002 vintage, the one live-bootstrap uses) with our TinyCC, our `make`, our `sed` and our `gawk`.

The test is not “does it print hello”. The test is: run gawk’s 330-line `configure` script under our bash and under the host’s `sh`, and demand identical answers. A shell that survives a GNU `configure` script is a shell.

The build needs six small patches, each one a place where Mes’s thin headers and libc surprise a real program:

- Mes only defines `_POSIX_VERSION` when asked, and has no `WIFEXITED` family of macros.
- bash’s fallback `gethostname()` has an old K&R prototype that says the buffer is an `int`.
- bash’s own `snprintf.c` wants fields of `struct lconv` that Mes does not have.
- bash’s own `getcwd` clashes with the one inside our one-object `libc.a`.
- `long double` does not survive our `printf`, so bash’s `printf` builtin uses plain `double`.
- Mes has no `endpwent`, and the build’s helper programs need `getopt`.

### 29.2 Build It (5 min)

```bash
cd ~/lemfs
set +H
cat > ch29-1.sh <<'EOF'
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
EOF
sh ch29-1.sh
```

About 40 seconds, most of it the two `configure` runs. The script stops at the first failed check.

### 29.3 Checkpoint (2 min)

The last three lines must be:

```
bash behaves: OK
configure under bash and sh agree: OK
bash is installed: GNU bash, version 2.05b.0(1)-release (x86_64-unknown-linux-gnu)
```

The `(1)` after `2.05b.0` is bash’s build counter and may differ. The `x86_64` is bash’s guess about the host it was built on; it is a label, not a promise.

### 29.4 What Is Different From the Real One (2 min)

- **No readline, no history, no `/dev/tcp`.** `bash` here has no line editing or history recall, which makes it a poor interactive shell for now. It is a very good script shell.
- **`printf` and `$RANDOM`** work; floating-point `printf` uses plain `double` instead of `long double`.
- **No NLS, no locale fields.** C locale only.
- **Not yet `/bin/sh`.** We install it as `bash` only. Making it the system’s `sh` is a decision for when the rest of the userland is in place.
- **Only the host’s `sh` ran `configure` for bash itself.** That was the last time. From here on, `configure` scripts run under our own bash.
- Tested in the author’s sandbox, not yet on lemfs-host.

**Next:** Chapter 30. Not written yet. Plan: the small utilities (`find`, `xargs`, `cat`-class tools, `install`, `ln`, `chmod`) and then `coreutils`, so that `make install` has something to install with.

Chapters 16 to 29 are written; Chapter 30 (small utilities and coreutils) is next. Chapter 29 builds bash 2.05b. Chapter 28 builds gawk 3.1.8 and, on the way, replaces Mes's broken printf, strtod and math library and teaches TinyCC to read decimal numbers. Chapters 23 to 29 have been run in the author's sandbox but not yet on lemfs-host. The book is written the way the first two parts were: one stage at a time, each one run before the next is allowed to use it.
