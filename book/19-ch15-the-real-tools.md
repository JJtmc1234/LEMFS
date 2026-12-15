---
title: "Chapter 15: The Real Tools"
slug: 19-ch15-the-real-tools
kind: chapter
order: 19
part: 2
---

# Chapter 15: The Real Tools

`m1b` and `hex2b` got us this far, but they are ours, and every later chapter (Mes, TinyCC, GCC) expects the real `M1`, `hex2r`, `blood-elf`, `catm` and `kaem` from the mescc-tools project. They are ordinary C. We have a C compiler. This chapter builds them, checks they agree with what we have, and then throws `m1b` and `hex2b` away.

### §15.1 Fetching mescc-tools

The same trick as the M2-Planet sources: clone, then pin a commit so everybody gets the same bytes.

```sh
cd ~/lemfs/src
git clone -q https://github.com/oriansj/mescc-tools
git -C mescc-tools checkout -q e87ce28d80f07c6e4991542a33ff5768202abac6
git -C mescc-tools rev-parse HEAD
cd ~/lemfs
```

**Checkpoint:** `e87ce28d80f07c6e4991542a33ff5768202abac6`.

### §15.2 A Header the Real M1 Accepts

One snag, found by trying. The real M1 refuses the raw hex digits in `elf14.M1` (`Received invalid other`): in the real toolchain the ELF header is a separate hex2 file that gets glued on after M1 has finished. So `elf15.hex2` is the same 120 bytes as `elf14.M1`, written as hex2. It also needs `--base-address 0x400000` whenever the real hex2 uses it.

```sh
cd ~/lemfs
set +H
cat > elf15.hex2 <<'EOF'
# elf15.hex2: the ELF header from elf14.M1, written for hex2 (the real M1 does not take raw hex).
# 120 bytes: the file header, then one program header that loads the whole file at 0x400000.
:ELF_base
7f454c46 02010100 00000000 00000000
0200 3e00 01000000
&_start 00000000                   # entry point
40000000 00000000                  # program headers start at 64
00000000 00000000                  # no section headers
00000000                           # flags
4000 3800 0100 4000 0000 0000      # sizes and counts
01000000 07000000                  # PT_LOAD, read, write and execute
00000000 00000000                  # offset
00004000 00000000                  # vaddr 0x400000
00004000 00000000                  # paddr
%ELF_end>ELF_base 00000000         # filesz: the whole file
%ELF_end>ELF_base 00000000         # memsz: the same
00100000 00000000                  # align
EOF
wc -c elf15.hex2
```

**Checkpoint:** `888 elf15.hex2`.

### §15.3 M1, the First Time

M2-Planet has a `--bootstrap-mode` for building tools with only the tiny bootstrap library (`bootstrap.c`, `bootstrappable.c`). M1 is simple enough to build that way. We assemble and link it with `m1b` and `hex2b`, since that is all we have yet.

```sh
cd ~/lemfs
d=src/M2libc
t=src/mescc-tools
./m2 --architecture amd64 --bootstrap-mode -f $d/amd64/linux/bootstrap.c -f $d/bootstrap.c -f $d/bootstrappable.c -f $t/stringify.c -f $t/M1-macro.c -o M1-0.M1
cat elf14.M1 $d/amd64/amd64_defs.M1 $d/amd64/libc-core.M1 M1-0.M1 end.M1 | ./m1b | ./hex2b > M1-0
chmod +x M1-0
wc -c M1-0 | tee -a hashes.txt
sha256sum M1-0 | tee -a hashes.txt
./M1-0 --version
```

**Checkpoint:** `32114 M1-0`, `215cf21fe702d5ef811ddb6f1a4209dea0669e2690f1a6617d64ec7392c7f127`, and `M1 1.7.0`. The first real M1 is alive. (If your frame sizes come out as zero somewhere later, you have a `cc3` from before this chapter: Chapter 13's `cc3d.c` now writes them in hex. The real M1 reads a leading zero as octal, so `%00000008` meant `0`. Our own `m1` never noticed.)

### §15.4 hex2, the Real One

This one is bigger: it uses the C input/output library, `stdio`, so we build it in normal mode against M2libc's full C library (`libc-full.M1` supplies the system calls). M1-0 assembles it, `hex2b` links it.

```sh
cd ~/lemfs
d=src/M2libc
t=src/mescc-tools
./m2 --architecture amd64 -f $d/sys/types.h -f $d/stddef.h -f $d/sys/utsname.h -f $d/amd64/linux/unistd.c -f $d/amd64/linux/fcntl.c -f $d/fcntl.c -f $d/amd64/linux/sys/stat.c -f $d/ctype.c -f $d/stdlib.c -f $d/stdarg.h -f $d/stdio.h -f $d/stdio.c -f $d/bootstrappable.c -f $t/hex2.h -f $t/hex2_linker.c -f $t/hex2_word.c -f $t/hex2.c -o hex2r.M1
./M1-0 --architecture amd64 --little-endian -f $d/amd64/amd64_defs.M1 -f $d/amd64/libc-full.M1 -f hex2r.M1 -f end.M1 -o hex2r.hex2
cat elf15.hex2 hex2r.hex2 | ./hex2b > hex2r
chmod +x hex2r
wc -c hex2r | tee -a hashes.txt
sha256sum hex2r | tee -a hashes.txt
./hex2r --version
```

**Checkpoint:** `57659 hex2r`, `2913fa3ca891e35ae92d546dc66d4b7ac5aee6d87ee374aeb76e50e488500753`, `hex2 1.7.0`. (It is called `hex2r`, r for real, so it does not trample our old `hex2`.)

### §15.5 M1, the Full One

Now the proper M1, built against the full library, assembled by `M1-0` and linked by the real `hex2r`. From here on, `m1b` and `hex2b` are not used by anything we build.

```sh
cd ~/lemfs
d=src/M2libc
t=src/mescc-tools
./m2 --architecture amd64 -f $d/sys/types.h -f $d/stddef.h -f $d/sys/utsname.h -f $d/amd64/linux/unistd.c -f $d/amd64/linux/fcntl.c -f $d/fcntl.c -f $d/string.c -f $d/stdarg.h -f $d/ctype.c -f $d/stdlib.c -f $d/stdio.h -f $d/stdio.c -f $d/bootstrappable.c -f $t/stringify.c -f $t/M1-macro.c -o M1.M1
./M1-0 --architecture amd64 --little-endian -f $d/amd64/amd64_defs.M1 -f $d/amd64/libc-full.M1 -f M1.M1 -f end.M1 -o M1.hex2
./hex2r --architecture amd64 --little-endian --base-address 0x400000 -f elf15.hex2 -f M1.hex2 -o M1
chmod +x M1
wc -c M1 | tee -a hashes.txt
sha256sum M1 | tee -a hashes.txt
./M1 --version
```

**Checkpoint:** `58830 M1`, `d7c536935ae37e1f60a24b10a17395a97d9158a3cc84b802dbf561805b131c72`, `M1 1.7.0`.

### §15.6 catm, kaem and blood-elf

Three more mescc-tools, all the same recipe. `catm` joins files (what `cat` did for us), `kaem` is a tiny shell that runs a script, and `blood-elf` writes the debug-symbol footer (a table of names tacked onto the end of a program) that Mes will want in Part 3.

```sh
cd ~/lemfs
d=src/M2libc
t=src/mescc-tools
./m2 --architecture amd64 -f $d/sys/types.h -f $d/stddef.h -f $d/amd64/linux/unistd.c -f $d/amd64/linux/fcntl.c -f $d/fcntl.c -f $d/string.c -f $d/ctype.c -f $d/stdlib.c -f $d/stdarg.h -f $d/stdio.h -f $d/stdio.c -f $d/bootstrappable.c -f $t/catm.c -o catm.M1
./m2 --architecture amd64 -f $d/sys/types.h -f $d/stddef.h -f $d/sys/utsname.h -f $d/amd64/linux/unistd.c -f $d/amd64/linux/fcntl.c -f $d/fcntl.c -f $d/ctype.c -f $d/stdlib.c -f $d/string.c -f $d/stdarg.h -f $d/stdio.h -f $d/stdio.c -f $d/bootstrappable.c -f $t/Kaem/kaem.h -f $t/Kaem/variable.c -f $t/Kaem/kaem_globals.c -f $t/Kaem/kaem.c -o kaem.M1
./m2 --architecture amd64 -f $d/sys/types.h -f $d/stddef.h -f $d/sys/utsname.h -f $d/amd64/linux/unistd.c -f $d/amd64/linux/fcntl.c -f $d/fcntl.c -f $d/ctype.c -f $d/stdlib.c -f $d/string.c -f $d/stdarg.h -f $d/stdio.h -f $d/stdio.c -f $d/bootstrappable.c -f $t/stringify.c -f $t/blood-elf.c -o blood-elf.M1
for p in catm kaem blood-elf; do
  ./M1 --architecture amd64 --little-endian -f $d/amd64/amd64_defs.M1 -f $d/amd64/libc-full.M1 -f $p.M1 -f end.M1 -o $p.hex2
  ./hex2r --architecture amd64 --little-endian --base-address 0x400000 -f elf15.hex2 -f $p.hex2 -o $p
  chmod +x $p
  wc -c $p | tee -a hashes.txt
  sha256sum $p | tee -a hashes.txt
done
cat > try.kaem <<'EOK'
echo kaem is running this
./catm joined.hex2 elf15.hex2 elf15.hex2
EOK
./kaem --verbose --file try.kaem
wc -c joined.hex2
```

**Checkpoint:** `35510 catm` (`c0299f9c…`), `66727 kaem` (`d589a846…`), `51381 blood-elf` (`2073711a…`), then kaem says `kaem is running this` and `joined.hex2` is `1776` bytes, twice the header. Those four lines are the first script run by a shell we built.

### §15.7 Do the Real Tools Agree With Ours?

A new build script, `mk15.sh`, uses the real `M1` and `hex2r`. If the tests still pass, and the compiler rebuilt through the real tools is the same file as before, the tools agree.

```sh
cd ~/lemfs
set +H
cat > mk15.sh <<'EOF'
# mk15.sh: compile a C file with cc3 and build it with the real M1 and hex2.
#   usage: sh mk15.sh prog      (prog.c becomes prog)
d=src/M2libc/amd64
./cpp3 < $1.c | ./cc3 > $1.M1 || exit 1
./M1 --architecture amd64 --little-endian -f $d/amd64_defs.M1 -f $d/libc-core.M1 -f rt12.M1 -f $1.M1 -f end.M1 -o $1.hex2 || exit 1
./hex2r --architecture amd64 --little-endian --base-address 0x400000 -f elf15.hex2 -f $1.hex2 -o $1
chmod +x $1
EOF
d=src/M2libc
for t in t4 t5 t6; do sh mk15.sh $t; done
./t4 | diff - expect.txt && echo T4SAME
./t5 | diff - t5.expect && echo T5SAME
./t6 | diff - t6.expect && echo T6SAME
# the compiler, rebuilt with the real tools, is the same file
./cpp3 < src/m2.c | ./cc3 > m2.M1
./M1 --architecture amd64 --little-endian -f $d/amd64/amd64_defs.M1 -f $d/amd64/libc-core.M1 -f m2.M1 -f end.M1 -o m2.hex2
./hex2r --architecture amd64 --little-endian --base-address 0x400000 -f elf15.hex2 -f m2.hex2 -o m2.real
cmp m2 m2.real && echo M2SAME
# and the real hex2, rebuilt by the real hex2, is the same file
./M1 --architecture amd64 --little-endian -f $d/amd64/amd64_defs.M1 -f $d/amd64/libc-full.M1 -f hex2r.M1 -f end.M1 -o hex2r.again.hex2
./hex2r --architecture amd64 --little-endian --base-address 0x400000 -f elf15.hex2 -f hex2r.again.hex2 -o hex2r.again
cmp hex2r hex2r.again && echo HEX2SAME
```

**Checkpoint:** `T4SAME`, `T5SAME`, `T6SAME`, `M2SAME`, `HEX2SAME`. That is the end of the seed: the rest of the book assumes `~/lemfs` holds `m2`, `M1`, `hex2r`, `catm`, `kaem` and `blood-elf`, all built from source by tools we built from source.

### §15.8 What We Have, and Where It Stops

Part 2 is done. We started with 0 bytes of compiler and have a C compiler (M2-Planet) plus the whole mescc-tools suite, none of it from your distribution. M2-Planet is deliberately small C: no `float`, no `typedef`, and, as far as we know, no function-like macros (macros that take arguments), so it cannot build anything big. For that we need something that reads real C. The next step on the bootstrappable road is **Mes**, a Scheme interpreter and C compiler written in a restricted C that M2-Planet can build, and then **TinyCC**, built by Mes. That is Part 3.

**Next, Part 3:** `mes-m2`, from source, with the tools we have just built.
