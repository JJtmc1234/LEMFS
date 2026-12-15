---
title: "Chapter 26: patch, and the Four Tools Together"
slug: 31-ch26-patch-and-the-four-tools-together
kind: chapter
order: 31
part: 3
---

# Chapter 26: patch, and the Four Tools Together

Most software you will ever build arrives as a tarball plus a few small fixes written as *diffs*. The tool that applies a diff is called `patch`. This is the last of the four small tools, and after it we check that all four cooperate.

### 26.1 Build patch (4 min)

Same recipe as Chapter 25, with three new wrinkles: we unpack the source with our own `gzip` and `tar` (that is the first real job for them), the `config.h` is written by hand, and two compiler flags quiet two fussy files. `-Dmbstate_t=int` says "no multibyte characters, thanks", and `HAVE_MKTEMP` in `config.h` makes `patch` use `mktemp` because Mes has no `tmpnam` (the same trick as `make` in Chapter 24).

```
cd ~/lemfs
set +H
cat > ch26-2.sh <<'EOF'
# ch26-2.sh: patch 2.5.9, built by TinyCC 0.9.27, then all four small tools working together
cd ~/lemfs/mes
set -e
. ./env.sh
X=$B/x86
U=$X/usr
export PATH=$U/bin:$PATH
W=$X/tools26
rm -rf $W && mkdir -p $W && cd $W

# Download and verify (Debian's wget and sha256sum are glue tools, as before)
wget -q -O patch-2.5.9.tar.gz https://ftp.gnu.org/gnu/patch/patch-2.5.9.tar.gz
echo "ecb5c6469d732bcf01d6ec1afe9e64f1668caba5bfdb103c28d7f537ba3cdb8a  patch-2.5.9.tar.gz" | sha256sum -c -

# From here on we unpack with OUR gzip and tar
hash -r
gzip -dc patch-2.5.9.tar.gz | tar xf -
cd patch-2.5.9

cat > config.h <<'CONF'
#define PACKAGE_NAME "patch"
#define PACKAGE_VERSION "2.5.9"
#define PACKAGE_STRING "patch 2.5.9"
#define PACKAGE_TARNAME "patch"
#define PACKAGE_BUGREPORT "none"
#define STDC_HEADERS 1
#define HAVE_DIRENT_H 1
#define HAVE_FCNTL_H 1
#define HAVE_LIMITS_H 1
#define HAVE_STDLIB_H 1
#define HAVE_STRING_H 1
#define HAVE_SYS_STAT_H 1
#define HAVE_SYS_TYPES_H 1
#define HAVE_UNISTD_H 1
#define HAVE_SYS_TIME_H 1
#define HAVE_MEMCHR 1
#define HAVE_MKDIR 1
#define HAVE_RMDIR 1
#define HAVE_STRERROR 1
#define HAVE_VPRINTF 1
#define HAVE_MALLOC 1
#define HAVE_REALLOC 1
#define HAVE_STRNCASECMP 1
#define HAVE_DECL_FREE 1
#define HAVE_DECL_MALLOC 1
#define HAVE_DECL_GETENV 1
#define HAVE_DECL_STRERROR 1
#define HAVE_STDBOOL_H 1
#define RETSIGTYPE void
#define PROTOTYPES 1
#define __PROTOTYPES 1
#define HAVE_SIGACTION 1
#define HAVE_SIGPROCMASK 1
#define TIME_WITH_SYS_TIME 1
#define HAVE_LONG_FILE_NAMES 1
#define HAVE_MKTEMP 1
CONF
# patch wants a stdbool.h; its template only needs one blank filled in.
sed 's/@HAVE__BOOL@/1/' stdbool.h.in > stdbool.h

# Two small patches for Mes's C library (the book explains why in Section 26.1):
#  1. Mes's mktemp makes the same name every time, so put the process number in it.
#  2. patch closes its input once it has copied a piped diff. That frees file number 0,
#     the next file opened gets number 0, and Mes reads 0 as NULL ("no file at all").
#     So: just do not close it.
sed -i 's|xmalloc (strlen (tmpdir) + 10);|xmalloc (strlen (tmpdir) + 24);|' patch.c
sed -i 's|sprintf (r, "%s/p%cXXXXXX", tmpdir, letter);|sprintf (r, "%s/p%c%dXXXXXX", tmpdir, letter, (int) getpid ());|' patch.c
sed -i 's/if (ferror (stdin) || fclose (stdin) != 0)/if (ferror (stdin))/' pch.c

# Flags for the fussy files:
#   -Ded_PROGRAM : where patch would find "ed" (we never use ed-style patches here)
#   -Dmbstate_t=int : Mes has no multibyte state type; single-byte text is all we need
mkdir ../obj
for f in addext argmatch backupfile basename dirname error getopt getopt1 inp maketime partime patch pch quote quotearg quotesys util version xmalloc; do
  tcc -c -DHAVE_CONFIG_H -DHAVE_UTIME_H=0 -Ded_PROGRAM='"/bin/ed"' -Dmbstate_t=int -I. \
      -o ../obj/$f.o $f.c 2>&1 | grep -v warning || true
done
tcc -static -o patch ../obj/*.o
cp patch $U/bin/patch
cd $W

# ---------------------------------------------------------------- Checkpoint
# One short story that uses all four small tools:
#   tar + gzip pack a tiny "package", tar + gzip unpack it again,
#   patch applies a fix to a file inside it, and sed checks the result.
hash -r
command -v patch
patch --version | head -1

mkdir -p pkg-1
printf 'int main (void)\n{\n  return 1;\n}\n' > pkg-1/main.c
tar cf - pkg-1 | gzip > pkg-1.tar.gz       # pack
mkdir unpacked
gzip -dc pkg-1.tar.gz | tar xf - -C unpacked   # unpack

# A fix written out by hand, in the diff format patch understands
cat > fix.diff <<'DIFF'
--- pkg-1/main.c
+++ pkg-1/main.c
@@ -1,4 +1,4 @@
 int main (void)
 {
-  return 1;
+  return 0;
 }
DIFF

cd unpacked
patch -p0 < ../fix.diff                     # apply the fix
sed -n 's/^ *return \(.*\);/it now returns \1/p' pkg-1/main.c
patch -R -p0 < ../fix.diff                  # take it back out again
sed -n 's/^ *return \(.*\);/it returns \1 again/p' pkg-1/main.c
cat ../fix.diff | patch -p0                  # the same fix, but through a pipe
sed -n 's/^ *return \(.*\);/through a pipe it now returns \1/p' pkg-1/main.c
EOF
sh ch26-2.sh
```

**The two patches in the middle, in plain words.** Both come from the same weakness in Mes's C library, found by running a diff through a pipe (`diff ... | patch`), which is how people really use `patch`.

- **File number 0 looks like "nothing".** In Mes a file handle is just its number, and the number of standard input is 0, which the program also uses to mean "no file". `patch` closes standard input once it has copied a piped diff into a temporary file. The next file it opens then gets number 0, and `patch` reports "Can't create file" even though the file was created. We simply skip that one `fclose`. (`sed` in Chapter 25 had the same trouble, and the same family of fix.)
- **Mes's `mktemp` is not random.** It builds the name from the address of the string, so the same run makes the same name. We put the process number in the template so two copies of `patch` cannot collide.

The `command -v` in the checkpoint is now a loop for the same sort of reason: the shell prints only the first answer when you hand it three names, and we want to see all three.

### 26.2 Checkpoint (2 min)

You should see, after "patch-2.5.9.tar.gz: OK":

- a path ending `/usr/bin/patch` inside our `x86` tree (ours, not Debian's),
- `patch 2.5.9`,
- `patching file pkg-1/main.c` then `it now returns 0`,
- `patching file pkg-1/main.c` then `it returns 1 again`.

That last pair is the whole point of a patch tool: apply, and undo.

The listing ends with one more pair of lines: `patching file pkg-1/main.c`, then `through a pipe it now returns 0`. That is the same fix applied by a diff that came in through a pipe, the case that used to fail.

The author ran Chapters 23 to 26 back to back from a clean Chapter 22 state, twice, in the sandbox; `patch` had the same hash both times. Not yet run on lemfs-host.

### 26.3 What We Now Own (1 min)

| Tool | Version | Built by | Job |
| --- | --- | --- | --- |
| `tcc` | 0.9.27 | TinyCC (itself) | C compiler |
| `make` | 3.82 | `tcc` | runs Makefiles |
| `sed` | 4.0.9 | `tcc` | edits text streams |
| `gzip` | 1.2.4 | `tcc` | squeezes files |
| `tar` | 1.12 | `tcc` | bundles files |
| `patch` | 2.5.9 | `tcc` | applies diffs |

Still borrowed from Debian: the shell (`sh`), `wget`, `sha256sum`, `diff` and friends. Replacing the shell is the next big step, and it is a big one: every `configure` script is written for it.

**Next:** Chapter 27. `diff`, `cmp` and `grep`.
