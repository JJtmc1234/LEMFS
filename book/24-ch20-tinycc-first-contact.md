---
title: "Chapter 20: TinyCC, First Contact (and Where the Rung Is Missing)"
slug: 24-ch20-tinycc-first-contact
kind: chapter
order: 24
part: 3
---

# Chapter 20: TinyCC, First Contact (and Where the Rung Is Missing)

TinyCC (`tcc`) is a C compiler small enough to be built by MesCC and good enough to build real software, including, eventually, itself. In the 32-bit x86 world this is a well-trodden path. On x86-64, it is not. live-bootstrap publishes reference checksums for this step only on 32-bit x86 and RISC-V (another CPU family), and now we know why. This chapter does the experiment anyway, because a book that only shows the parts that worked is a brochure.

### 20.1 Build tcc-mes (5 min)

Same idea as Chapter 19: fetch a pinned tarball, check its hash, apply one small patch, let MesCC compile all of TinyCC into assembly (readable machine instructions), then link it. MesCC grumbles a lot while doing this (it prints type warnings), so the grumbling goes into a log file.

```bash
cd ~/lemfs
set +H
cat > ch20-1.sh <<'EOF'
# ch20-1.sh: TinyCC 0.9.26, compiled by MesCC (about 4 minutes)
cd ~/lemfs/mes
set -e
. ./env.sh
M=$B/mes-0.28su -


# 1. Fetch the exact tarball live-bootstrap uses, and check it
wget -q -nc https://lilypond.org/janneke/tcc/tcc-0.9.26-1147-gee75a10c.tar.gz
echo '6b8cbd0a5fed0636d4f0f763a603247bc1935e206e1cc5bda6a2818bab6e819f  tcc-0.9.26-1147-gee75a10c.tar.gz' | sha256sum -c -
rm -rf tcc-0.9.26-1147-gee75a10c
tar xzf tcc-0.9.26-1147-gee75a10c.tar.gz
cd tcc-0.9.26-1147-gee75a10c

# 2. One small patch: tcc's "ar" opens its output file too early for MesCC.
#    Move the fopen block down to just before "// write header".
python3 - <<'PY'
t = open('tcctools.c').read()
block = '''    if ((fh = fopen(argv[i_lib], "wb")) == NULL)
    {
        fprintf(stderr, "tcc: ar: can't open file %s \\n", argv[i_lib]);
        goto the_end;
    }
'''
assert block + '\n' in t
t = t.replace(block + '\n', '', 1)
t = t.replace('    // write header', block + '\n    // write header', 1)
open('tcctools.c', 'w').write(t)
PY
: > config.h

# 3. MesCC compiles all of tcc (one big file) to assembly, then links it
L=$M/lib/x86_64-mes
$MES --no-auto-compile -e main $M/bin/mescc.scm -- -S -o tcc.s \
  -I $M/include -I . -D BOOTSTRAP=1 -D HAVE_LONG_LONG=1 \
  -D TCC_TARGET_X86_64=1 -D inline= \
  -D CONFIG_TCCDIR=\"$L/tcc\" -D CONFIG_SYSROOT=\"/\" \
  -D CONFIG_TCC_CRTPREFIX=\"$L\" -D CONFIG_TCC_ELFINTERP=\"/mes/loader\" \
  -D CONFIG_TCC_SYSINCLUDEPATHS=\"$M/include/mes\" \
  -D TCC_LIBGCC=\"$L/libc.a\" -D CONFIG_TCC_LIBTCC1_MES=0 \
  -D CONFIG_TCCBOOT=1 -D CONFIG_TCC_STATIC=1 -D CONFIG_USE_LIBGCC=1 \
  -D TCC_VERSION=\"0.9.26\" -D ONE_SOURCE=1 tcc.c > ../tcc-mescc.log 2>&1
$MES --no-auto-compile -e main $M/bin/mescc.scm -- \
  --base-address 0x08048000 -o tcc-mes -L $L tcc.s -l c+tcc

# 4. Checkpoint: the compiler announces itself
./tcc-mes -version
EOF
sh ch20-1.sh
```

**Checkpoint:** the last line is `tcc version 0.9.26 (x86_64 Linux)`. Four minutes in, we have a C compiler that identifies itself. That is a real milestone: `tcc-mes` is a 660 KB x86-64 program produced by MesCC from TinyCC's source.

### 20.2 Does It Actually Compile Things? (2 min)

Four tiny probes, each asking `tcc-mes` to compile a one-line program into an object file.

```sh
cd ~/lemfs
set +H
cat > ch20-2.sh <<'EOF'
# ch20-2.sh: what can tcc-mes do? Four tiny probes.
cd ~/lemfs/mes/tcc-0.9.26-1147-gee75a10c
T=./tcc-mes

probe() {   # probe "label" "C source"
  printf '%s\n' "$2" > ../probe.c
  if $T -c ../probe.c -o ../probe.o 2>/dev/null; then
    echo "ok     $1"
  else
    echo "CRASH  $1 (exit code $?)"
  fi
}

probe "return a constant"          'int main(){return 42;}'
probe "take arguments"             'int main(int argc,char**argv){return argc;}'
probe "global string"              'char *s="a b"; int main(){return 0;}'
probe "call a function"            'int puts(char*); int main(){puts("x");return 0;}'
EOF
sh ch20-2.sh
```

**Checkpoint, as observed in** **the author's sandbox:** three `ok` lines and then `CRASH  call a function (exit code 139)`. Exit code 139 is a segmentation fault: the program touched memory it had no right to, and Linux killed it.

So: `tcc-mes` can read C, parse it, and write an ELF object file (the compiled-but-not-yet-linked form Linux uses) (the first probe really does produce one), but it dies the moment it has to emit a call to a function. That is a miscompilation (the compiler producing wrong machine code) somewhere in the 64-bit MesCC output for TinyCC. It is not one of ours: the Mes library, the tables and `mes-m2` all match the published checksums. We have not found the exact cause, and this book will not pretend otherwise.

### 20.3 The Fork in the Road

There are two honest ways forward. We take route B, because it is the one with published checksums to check ourselves against:

| Route | What it means | Cost |
| --- | --- | --- |
| **A. Debug the 64-bit path** | Find what MesCC gets wrong in TinyCC's call code on x86-64 and work around it (a patch, or a different TinyCC revision). | Unknown. Possibly an afternoon, possibly a week. |
| **B. Take the 32-bit detour** | Build Mes and TinyCC as 32-bit x86 programs, the route live-bootstrap tests and publishes checksums for, then use that `tcc` to build 64-bit software. Debian runs 32-bit programs happily. | Everything in Chapters 16 to 19 repeats with `x86` in place of `x86_64`, and later chapters get a cross-compiling twist. |

**Next:** Chapter 21, the 32-bit detour. Before that, you own a bit-for-bit reproduction of GNU Mes 0.28, a working C compiler written in Scheme, and a C library compiled by it, all grown from `0` bytes of compiler. Not bad for a weekend.
