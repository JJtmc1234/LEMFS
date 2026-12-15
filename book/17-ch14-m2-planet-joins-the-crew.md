---
title: "Chapter 14: M2-Planet Joins the Crew"
slug: 17-ch14-m2-planet-joins-the-crew
kind: chapter
order: 17
part: 2
---

# Chapter 14: M2-Planet Joins the Crew

Chapter 13 ended with a compiler that can read the pile and a linker that chokes on the result. This chapter fixes the linker, builds M2-Planet with our own tools, and runs it on its own source. If this works, the C compiler in the book is no longer ours: it is the real one, built by us, from source, without any prebuilt help from your distribution.

### §14.1 Two Tools That Are Too Small

The numbers, from running `ls -l` on what Chapter 13 produced: `m2.M1` is about 1 MB, which M1 turns into roughly 680 KB of hex2 text. `m1` from Chapter 11 reads 512 KiB; `hex2` from Chapter 5 reads 64 KiB. Neither of them survives.

We could patch the old ones, but they are hex-built or cc2-built, and cc2 has no heap (no memory it can ask for while running): `mem()` hands out exactly 1.5 MiB. So we do the thing the whole book has been heading toward and write the replacements in the C that cc3 speaks, with a real heap (`malloc`, from `rt12.M1`) and real globals.

### §14.2 m1b: The Old Assembler, With Room to Breathe

We do not rewrite `m1.c`; we keep it and change the numbers. `m1.c` uses six built-ins that cc2 supplied for free: `peek`, `poke`, `peekq`, `pokeq`, `mem` and `syscall`. cc3 has none of them built in, so `lib14.c` writes them as ordinary functions. `mem()` now returns a 32 MiB block from `malloc` instead of 1.5 MiB. `syscall` has to be assembly: it is a function whose whole body is `asm(...)`, with the arguments fetched from the stack the way M2-Planet's convention leaves them.

Then four `sed` substitutions grow the layout: input may be 4 MiB (it was 512 KiB), the output moves to `m+8 MiB`, and the scratch limit becomes 32 MiB.

```sh
cd ~/lemfs
set +H
cat > lib14.c <<'EOF'
// lib14.c: the built-ins that cc2 programs had for free (peek, poke, peekq, pokeq, mem, syscall),
// written as ordinary functions so cc3 programs can have them too.  mem() is now 32 MiB, not 1.5.
char* arena;

int mem() {
  if (arena == 0) arena = malloc(33554432);
  return arena;
}

int peek(int a) {                              // one byte, 0 to 255
  char* p = a;
  return p[0] & 255;
}

int poke(int a, int c) {
  char* p = a;
  p[0] = c;
  return 0;
}

int peekq(int a) {                             // eight bytes
  int* p = a;
  return p[0];
}

int pokeq(int a, int v) {
  int* p = a;
  p[0] = v;
  return 0;
}

// syscall(number, a, b, c): the arguments are on the stack, last one nearest the top
int syscall(int n, int a, int b, int c) {
  asm("mov_rax,[rsp+DWORD] %32"
      "lea_rdi,[rsp+DWORD] %24"
      "mov_rdi,[rdi]"
      "lea_rsi,[rsp+DWORD] %16"
      "mov_rsi,[rsi]"
      "lea_rdx,[rsp+DWORD] %8"
      "mov_rdx,[rdx]"
      "syscall");
}
EOF
sed -e 's/m + 1572864/m + 33554432/' \
    -e 's/peekq(m + 8) > m + 589824/peekq(m + 8) > m + 4194304/' \
    -e 's/pokeq(m + 24, m + 589824)/pokeq(m + 24, m + 8388608)/' \
    -e 's/syscall(1, 1, m + 589824, peekq(m + 24) - m - 589824)/syscall(1, 1, m + 8388608, peekq(m + 24) - m - 8388608)/' \
    m1.c > m1body.c
cat lib14.c m1body.c > m1b.c
d=src/M2libc/amd64
./cpp3 < m1b.c | ./cc3 > m1b.M1 && cat elf.M1 $d/amd64_defs.M1 $d/libc-core.M1 rt12.M1 m1b.M1 end.M1 | ./m1 | ./hex2 > m1b
chmod +x m1b
wc -c m1b | tee -a hashes.txt
sha256sum m1b | tee -a hashes.txt
```

**Checkpoint:** `11120 m1b` and `f657b444ef5f317256b1c1147b0276da7b1499b39ef433a84a23ba5d839ff139`. If a `sed` pattern did not match, the file is quietly unchanged; `grep -c 8388608 m1body.c` should say 2 (the two lines that moved). **Next, §14.3:** the linker.

### §14.3 hex2b: A Linker With Labels and a Heap

The old `hex2` knew the labels from our programs and nothing else, in a 64 KiB box. `hex2b` is written in C, reads everything into a 16 MiB buffer, and makes two passes: the first learns where every label is, the second writes the bytes. It understands everything M1 and M2-Planet send it: hex pairs, comments, `:label`, `%label` and `&label` (four bytes), `!label` and `@label` (one and two), `$label`, and the one new form `%a>b`, meaning "the distance from label b to label a". That last one lets the ELF header say how big the file really is, instead of the shortcut from Chapter 12.

One behaviour is copied from the real hex2 on purpose: when a label is defined twice, the later definition wins. M2libc's startup code and M2-Planet's own source both define `exit`; if we picked the first one, the program would still run, but it would not be the program the real tools build. (We learned this the hard way: with first-wins, the stage-two compiler in §14.6 behaved differently for a reason that looked like a linker bug and was not.)

```bash
cd ~/lemfs
set +H
cat > hex2b.c <<'EOF'
// hex2b.c: a hex2 linker for programs of any size, written in the C that cc3 speaks.
// Reads hex2 text on stdin and writes the program on stdout.  What it understands:
//   7f 45 4c46     hex digits, in pairs, spaces between them optional
//   # ...  ; ...   comments to the end of the line
//   :name          a label: here, at this address
//   %name  &name   4 bytes: the distance from the end of the field to name, or name's address
//   !name  @name   1 or 2 bytes of distance
//   $name          the low 2 bytes of name's address
//   %a>b           (or any of the above with a >) the distance from label b to label a
// A label defined twice means the later one: M2libc's startup code and M2-Planet's own source both
// define exit, and the real hex2 lets the later one win, so we do too.
// Everything is placed at 0x400000, where the ELF header from elf14.M1 says we are loaded.
// Two passes over the text: the first learns where every label is, the second writes bytes.

char* inp;                                     // the whole input
int inlen;su -

char* outp;                                    // the whole output
int outlen;
int ip;                                        // the address of the next byte, as the program will see it
int pass;
char** lptr;                                   // label table: where its name is in the input,
int* llen;                                     // how long the name is,
int* laddr;                                    // and its address
int nlab;

int fail(char* msg) {
  write(2, "hex2b: ", 7);
  write(2, msg, strlen(msg));
  write(2, "\n", 1);
  exit(1);
}

int strlen(char* s) {
  int n = 0;
  while (s[n]) n = n + 1;
  return n;
}

int isspace(int c) { return c == ' ' || c == 10 || c == 9 || c == 13; }

int hexval(int c) {                            // 0 to 15, or -1 when c is not a hex digit
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return 0 - 1;
}

int wordend(int i) {                           // the index just past the word that starts at i
  while (i < inlen && !isspace(inp[i])) i = i + 1;
  return i;
}

int lookup(int start, int n) {                 // the address of the label spelled inp[start .. start+n)
  int i = nlab;                                // newest first, so a later definition wins
  int k;
  int ok;
  while (i > 0) {
    i = i - 1;
    if (llen[i] == n) {
      ok = 1;
      k = 0;
      while (k < n) {
        if (lptr[i][k] != inp[start + k]) ok = 0;
        k = k + 1;
      }
      if (ok) return laddr[i];
    }
  }
  if (pass == 2) fail("unknown label");
  return 0;                                    // the first pass does not know yet, and does not need to
}

int put(int v, int count) {                    // count bytes of v, lowest first; they only land on pass two
  int k = 0;
  while (k < count) {
    if (pass == 2) outp[outlen] = (v >> (8 * k)) & 255;
    outlen = outlen + 1;
    k = k + 1;
  }
  ip = ip + count;
  return 0;
}

int run() {
  int i = 0;
  int j;
  int c;
  int d;
  int e;
  int gt;
  int a;
  int v;
  int size;
  ip = 4194304;
  outlen = 0;
  while (i < inlen) {
    c = inp[i];
    if (isspace(c)) i = i + 1;
    else if (c == '#' || c == ';') {
      while (i < inlen && inp[i] != 10) i = i + 1;
    } else if (c == ':') {
      j = wordend(i + 1);
      if (pass == 1) {
        if (nlab >= 65536) fail("too many labels");
        lptr[nlab] = inp + i + 1;
        llen[nlab] = j - i - 1;
        laddr[nlab] = ip;
        nlab = nlab + 1;
      }
      i = j;
    } else if (c == '%' || c == '&' || c == '!' || c == '@' || c == '$') {
      j = wordend(i + 1);
      gt = i + 1;                              // is there a > in the word?
      while (gt < j && inp[gt] != '>') gt = gt + 1;
      if (gt < j) {
        v = lookup(i + 1, gt - i - 1) - lookup(gt + 1, j - gt - 1);
        if (c == '%') size = 4;
        else if (c == '@') size = 2;
        else size = 1;
      } else {
        a = lookup(i + 1, j - i - 1);
        if (c == '%') { size = 4; v = a - (ip + 4); }
        else if (c == '&') { size = 4; v = a; }
        else if (c == '!') { size = 1; v = a - (ip + 1); }
        else if (c == '@') { size = 2; v = a - (ip + 2); }
        else { size = 2; v = a; }
      }
      put(v, size);
      i = j;
    } else {
      d = hexval(c);
      e = hexval(inp[i + 1]);
      if (d < 0 || e < 0 || i + 1 >= inlen) fail("not a hex pair");
      put(d * 16 + e, 1);
      i = i + 2;
    }
  }
  return 0;
}

int main() {
  int n = 1;
  inp = malloc(16777216);                      // 16 MiB of input, 8 MiB of program: plenty for the pile
  outp = malloc(8388608);
  lptr = malloc(524288);
  llen = malloc(524288);
  laddr = malloc(524288);
  while (n > 0) {
    n = read(0, inp + inlen, 65536);
    if (n < 0) fail("cannot read");
    inlen = inlen + n;
    if (inlen > 16711680) fail("input too big");
  }
  pass = 1;
  run();
  pass = 2;
  run();
  n = 0;
  while (n < outlen) n = n + write(1, outp + n, outlen - n);
  return 0;
}
EOF
d=src/M2libc/amd64
./cpp3 < hex2b.c | ./cc3 > hex2b.M1 && cat elf.M1 $d/amd64_defs.M1 $d/libc-core.M1 rt12.M1 hex2b.M1 end.M1 | ./m1 | ./hex2 > hex2b
chmod +x hex2b
wc -c hex2b | tee -a hashes.txt
sha256sum hex2b | tee -a hashes.txt
```

**Checkpoint:** `6139 hex2b` and `af1b492f77a064bfe0f0a91b82502d50ceaf7814fda5a3e86cc3b59b32ea5576`. Note what just happened: the tool that links big programs was itself linked by the tiny one. That is the last time the tiny `hex2` is in the build. On the author's machine, `hex2b` and the real hex2 (built from mescc-tools by gcc, used as a referee) produced byte-identical programs for every test in this chapter. (That check needs gcc, so it is optional for you.) **Next, §14.4:** a proper ELF header and the rest of the plumbing.

### §14.4 A Proper ELF Header, and the New Build Script

In Chapter 12 the header said the program was `&ELF_end` bytes long, which is 0x400000 too many, and we relied on Linux not noticing. `hex2b` can subtract labels, so the header now says `%ELF_end>ELF_base`: the real size. The new `mk14.sh` is `mk13.sh` with the better assembler, linker and header, and the three tests run through it unchanged.

```sh
cd ~/lemfs
set +H
cat > elf14.M1 <<'EOF'
# elf14.M1: the 120 bytes that start every program, now with the sizes done properly.
# %ELF_end>ELF_base is hex2b's "distance from ELF_base to ELF_end": the real size of the file.
:ELF_base
7f454c46 02010100 00000000 00000000
0200 3e00 %1
&_start %0
%64 %0                             # program headers start at 64
%0 %0                              # no section headers
%0                                 # flags
@64 @56 @1 @64 @0 @0               # sizes and counts
%1 %7                              # PT_LOAD, read, write and execute (globals live in the file)
%0 %0                              # offset
%4194304 %0                        # vaddr 0x400000
%4194304 %0                        # paddr
%ELF_end>ELF_base %0               # filesz: the whole file
%ELF_end>ELF_base %0               # memsz: the same
%4096 %0                           # align
EOF
cat > mk14.sh <<'EOF'
# mk14.sh: like mk13.sh, but with the big assembler (m1b) and linker (hex2b) and the proper ELF header.
#   usage: sh mk14.sh prog      (prog.c becomes prog)
d=src/M2libc/amd64
./cpp3 < $1.c | ./cc3 > $1.M1 || exit 1
cat elf14.M1 $d/amd64_defs.M1 $d/libc-core.M1 rt12.M1 $1.M1 end.M1 | ./m1b | ./hex2b > $1
chmod +x $1
EOF
for t in t4 t5 t6; do sh mk14.sh $t; done
./t4 | diff - expect.txt && echo T4SAME
./t5 | diff - t5.expect && echo T5SAME
./t6 | diff - t6.expect && echo T6SAME
ls -l t4 | cut -d' ' -f5
```

**Checkpoint:** three `SAME`s, and `6504` for the size of `t4` (the file is now exactly as long as its header says). **Next, §14.5:** the pile, linked.

### §14.5 Building M2-Planet

No tricks now. We compile the pile, add M2libc's startup code (`_start` calls `main` with `argc` and `argv`, then falls into `exit`), and link.

```sh
cd ~/lemfs
d=src/M2libc/amd64
./cpp3 < src/m2.c | ./cc3 > m2.M1
cat elf14.M1 $d/amd64_defs.M1 $d/libc-core.M1 m2.M1 end.M1 | ./m1b | ./hex2b > m2
chmod +x m2
wc -c m2 | tee -a hashes.txt
sha256sum m2 | tee -a hashes.txt
./m2 --help | head -3
```

**Checkpoint:** `231094 m2`, `70defbafadfd05eb309643555635fad2e0f088b820c5980acb2397c60aeaf26b`, and

```
Usage: M2-Planet [options] file...
Options:
 --file,-f                      input file
```

That is M2-Planet, a real C compiler, as a file we built from its own source, starting from nothing but the hex we typed in Chapters 2 and 3. (Notice that this file has no `rt12.M1`: the pile brings its own `read`, `write`, `brk`, `open`, `close` and `exit` as `asm()`, which is why we taught cc3 about `asm()`.)

### §14.6 M2-Planet Compiles Itself

Now the test that matters. M2-Planet, built by us, reads its own source and writes M1 assembly. The flag `--bootstrap-mode` is how the M2-Planet authors ask it to behave like the tiny compilers it was bootstrapped with. On the author's machine, the real M2-Planet built by gcc gave a reference output for this exact command, and the question is whether ours matches it to the byte. (You do not need gcc; the hash below is the reference.)

```sh
cd ~/lemfs
./m2 --architecture amd64 --bootstrap-mode -f src/m2.c -o m2self.M1; echo "rc=$?"
wc -c m2self.M1
grep -c '^:FUNCTION_' m2self.M1
sha256sum m2self.M1 | tee -a hashes.txt
```

**Checkpoint:** `rc=0`, `2295136 m2self.M1`, `245` functions, and `fe8f5a171af2ae641f590a1329d6b78da67d6f77a5ef4be124f2245d18959f62`. That hash is the one the gcc-built M2-Planet produces. Same compiler logic, same output, bit for bit, even though the two binaries were built by completely different compilers: ours came from the hex0 seed, theirs from gcc. That is what a successful bootstrap looks like.

If you typo the `-f` path, M2-Planet does not complain. It hangs, politely, forever. `Ctrl-C` and check the path.

**The fixed point that isn't.** The classic next test is: assemble `m2self.M1` into a second M2-Planet, run *that* on the pile, and compare. It should give the same output a third time. It does not, and the difference, found after an hour of suspecting our tools, is educational. Our `hex2b` links `m2self.M1` into exactly the same bytes as the real hex2 does, so the tools are off the hook. The cause is a long-standing quirk of M2-Planet itself: its `&&` compiles to a bitwise `and`, not a logical one. With the program below, gcc says the answer is 27. M2-Planet's own code makes it 63.

```sh
cd ~/lemfs
set +H
cat > t8.c <<'EOF'
enum { ARCH_FAMILY_X86 = 12, AMD64 = 8 };
enum { REGISTER_ZERO = 0, REGISTER_STACK = 5 };
int Architecture;
int g(int reg, int value)
{
	if((Architecture & ARCH_FAMILY_X86) && (reg == REGISTER_STACK || reg == REGISTER_ZERO))
	{
		if(127 >= value && value >= -128) return 1;
		return 2;
	}
	return 3;
}
int main()
{
	Architecture = AMD64;
	return g(REGISTER_STACK, 8) * 16 + g(REGISTER_ZERO, 500) * 4 + g(3, 1);
}
EOF
d=src/M2libc/amd64
./m2 --architecture amd64 --bootstrap-mode -f t8.c -o t8.M1
cat elf14.M1 $d/amd64_defs.M1 $d/libc-core.M1 t8.M1 end.M1 | ./m1b | ./hex2b > t8x
chmod +x t8x; ./t8x; echo "t8 exit status: $?"
```

**Checkpoint:** `t8 exit status: 63`. In real C, the condition `(8 & 12) && (reg == 5 || ...)` is true (8 is non-zero, and so is 1), so the answer is 27. M2-Planet computes `8 & 12 & 1`, which is 0. So a compiler built by cc3 or gcc from the pile behaves one way, and a compiler built by M2-Planet from the pile behaves another. We are in the first camp, which is where the world's reference outputs come from. (This is also why cc3 has a real short-circuit `&&`: we built it right, and it turned out the thing it was built to compile cuts a corner.)

### §14.7 What We Have, and Where It Stops

We now own a C compiler that produces the same assembly as the one distributed with the bootstrappable-builds project, and a linker and assembler that could handle it. We did not need Debian's gcc for any of it.

What we do not have: `m1b` and `hex2b` are ours, not the real M1 and hex2, and there is no `blood-elf`, no `kaem`, no `catm`. Those are the other mescc-tools. They are plain C, small enough to compile with the M2-Planet we just built.

**Next, Chapter 15:** build the real mescc-tools (M1, hex2r, blood-elf, catm, kaem) with M2-Planet, retire `m1b` and `hex2b`, and check that the real tools give the same bytes.
