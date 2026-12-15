---
title: "Chapter 11: Assembly With Numbers"
slug: 14-ch11-assembly-with-numbers
kind: chapter
order: 14
part: 2
---

# Chapter 11: Assembly With Numbers

M2-Planet doesn't write bytes. It writes lines like `mov_rax, %1` and `lea_rsi,[rsp+DWORD] %16`: a name from a table, then a number that somebody has to turn into four little-endian bytes. `M0` can't, because `M0` has no idea what a number is. This chapter builds the thing that does, and for the first time it is written in C, because `cc2` finally lets us.

We could have grown `M0`, which is a program written in `hex2`. That is how you end up with a 600-byte binary and a very bad afternoon. A C source file you can read is the better deal. The new tool is called `m1`, after the assembler that the real bootstrap uses, and it speaks the same dialect where it matters.

**Host dependency removed in this chapter:** none yet. `m1` doesn't replace `M0` in the chain until a later chapter needs it, but from here on every assembler we write is C.

### §11.1 What m1 Understands

Everything `M0` did, plus numbers:

| Word | What `m1` writes |
| --- | --- |
| `DEFINE name 4889c7` | nothing now. Later, `name` becomes those bytes. |
| `%16` or `%0x10` | four bytes, little-endian: `10000000` |
| `!16` | one byte: `10` |
| `@16` | two bytes: `1000` |
| `%-1`, `!-1`, `@-2` | negatives wrap: `ffffffff`, `ff`, `feff` |
| `"Hi"` | the bytes of the text, then a zero byte: `486900` |
| `'a1 b2'` | the hex digits as they are: `a1b2` |
| `:name`, `&name`, `%name`, `!name` | passed to `hex2` untouched, because a `%` or `!` followed by a letter is a label, not a number |
| `7f45` | raw hex digits, passed through |

A `#` or `;` starts a comment. Anything else is an error, and the error names the word.

Two differences from `M0` to remember. First, a `"string"` here ends with a zero byte, the way a C string does and the way M1 does it. `M0` never added one, which is why `cc2.m0` spells its own `00` after names. Second, an unknown word stops the build instead of slipping through, so a typo in an instruction name can't quietly become a wrong program.

**Checkpoint:** you can say why `%12` is a number and `%main` is a label.

**Next, §11.2:** the program.

### §11.2 The Listing

It is 264 lines of C, most of them small. `cc2` has no globals, no arrays and no pointers, so every bit of state lives in the scratch memory that `mem()` returns, at fixed offsets that the header comment lists. The functions all take that base address as `m`. It is slightly ridiculous and entirely honest.

```bash
cd ~/lemfs
set +H
cat > m1.c <<'EOF'
// m1.c: a small assembler, written in C, for compilers that write assembly.
// Reads text on stdin, writes hex2 text on stdout.  It is M0 plus numbers:
//   DEFINE name hexbytes    gives a name to some bytes
//   "text"                  the bytes of the text (no escapes), plus a zero byte, as in C
//   'a1 b2'                 hex digits (spaces allowed inside), kept as they are
//   %16  !16  @16           a number as 4, 1 or 2 little-endian bytes (decimal, 0x.., or -n)
//   %label  !label  @label  anything else starting with % ! @ : & $ goes to hex2 untouched
//   7f45 0a                 raw hex digits pass through
// A # or ; starts a comment that runs to the end of the line.
//
// There are no globals in cc2, so everything lives in the scratch memory from mem(), at m:
//   m+0 input position   m+8 input end   m+16 end of the DEFINE table   m+24 output end
//   m+256 the current token   m+4096 the DEFINE table   m+65536 input   m+589824 output
// Limits: 512 KiB of input, 960 KiB of output.  Too much of either stops with "m1: error".

int fail(int m) {
  syscall(1, 2, "m1: error\n", 10);
  syscall(60, 1, 0, 0);
  return 0;
}

int cur(int m) {                            // the next input byte, or -1 at the end
  if (peekq(m) >= peekq(m + 8)) return 0 - 1;
  return peek(peekq(m));
}

int skip(int m) {                           // step over one input byte
  pokeq(m, peekq(m) + 1);
  return 0;
}

int space(int c) { return c == ' ' || c == 10 || c == 9 || c == 13; }   // cc2 only knows \n as an escape

int put(int m, int c) {                     // append one byte to the output
  if (peekq(m + 24) >= m + 1572864) fail(m);   // out of scratch memory
  poke(peekq(m + 24), c);
  pokeq(m + 24, peekq(m + 24) + 1);
  return 0;
}

int digit(int n) {                          // 0..15 as a hex digit character
  if (n < 10) return '0' + n;
  return 'a' + n - 10;
}

int puthex(int m, int v) {                  // one byte, as two hex digits
  put(m, digit(v / 16));
  put(m, digit(v % 16));
  return 0;
}

int len(int s) {
  int n = 0;
  while (peek(s + n)) n = n + 1;
  return n;
}

int same(int a, int b) {                    // do two zero-ended strings match?
  int i = 0;
  while (peek(a + i) == peek(b + i)) {
    if (peek(a + i) == 0) return 1;
    i = i + 1;
  }
  return 0;
}

int token(int m) {                          // read the next word into m+256, return its length
  int t = m + 256;
  int n = 0;
  int c = cur(m);
  while (c >= 0 && (space(c) || c == '#' || c == ';')) {
    if (c == '#' || c == ';') {
      while (c >= 0 && c != '\n') { skip(m); c = cur(m); }
    } else {
      skip(m);
      c = cur(m);
    }
  }
  if (c < 0) return 0;
  if (c == '"' || c == 39) {                // a string is a word of its own: just the quote
    skip(m);                                // (39 is the single quote, which cc2 can't spell)
    poke(t, c);
    poke(t + 1, 0);
    return 1;
  }
  while (c >= 0 && !space(c)) {
    poke(t + n, c);
    n = n + 1;
    skip(m);
    c = cur(m);
  }
  poke(t + n, 0);
  return n;
}

int isnum(int s) {                          // does the word at s look like a number?
  if (peek(s) == '-') s = s + 1;
  return peek(s) >= '0' && peek(s) <= '9';
}

int nibble(int c) {                         // value of a hex digit, or -1
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return 0 - 1;
}

int number(int m, int s) {                  // value of a decimal, 0x or -n word
  int neg = 0;
  int v = 0;
  if (peek(s) == '-') { neg = 1; s = s + 1; }
  if (peek(s) == '0' && peek(s + 1) == 'x') {
    s = s + 2;
    while (peek(s)) {
      if (nibble(peek(s)) < 0) fail(m);
      v = v * 16 + nibble(peek(s));
      s = s + 1;
    }
  } else {
    while (peek(s)) {
      if (peek(s) < '0' || peek(s) > '9') fail(m);
      v = v * 10 + peek(s) - '0';
      s = s + 1;
    }
  }
  if (neg) return 0 - v;
  return v;
}

int immediate(int m, int v, int size) {     // v as size little-endian bytes (negatives wrap)
  int mod = 1;
  int i = 0;
  while (i < size) { mod = mod * 256; i = i + 1; }
  if (v < 0) v = v + mod;
  i = 0;
  while (i < size) {
    puthex(m, v % 256);
    v = v / 256;
    i = i + 1;
  }
  return 0;
}

int lookup(int m, int name) {               // the value of a DEFINEd name, or 0
  int p = m + 4096;
  while (peek(p)) {
    int v = p + len(p) + 1;
    if (same(p, name)) return v;
    p = v + len(v) + 1;
  }
  return 0;
}

int copy(int to, int from) {                // copy a zero-ended string, return its length
  int n = len(from);
  int i = 0;
  while (i <= n) { poke(to + i, peek(from + i)); i = i + 1; }
  return n;
}

int define(int m) {
  int t = m + 256;
  int p = m + 4096;
  while (peek(p)) p = p + len(p) + 1;       // walk to the end of the table
  if (token(m) == 0) fail(m);
  p = p + copy(p, t) + 1;
  if (token(m) == 0) fail(m);
  p = p + copy(p, t) + 1;
  poke(p, 0);
  return 0;
}

int string(int m) {                         // after an opening quote: bytes up to the closing one
  int c = cur(m);
  while (c != '"') {
    if (c < 0) fail(m);
    puthex(m, c);
    skip(m);
    c = cur(m);
  }
  skip(m);
  puthex(m, 0);                             // like M1, a "string" ends with a zero byte
  return 0;
}

int quoted(int m) {                         // after an opening ': hex digits up to the closing '
  int c = cur(m);
  while (c != 39) {
    if (c < 0) fail(m);
    if (nibble(c) >= 0) put(m, c);          // spaces and line breaks inside the quotes are ignored
    else if (!space(c)) fail(m);
    skip(m);
    c = cur(m);
  }
  skip(m);
  return 0;
}

int hexword(int s) {                        // is the whole word made of hex digit pairs?
  int n = len(s);
  int i = 0;
  if (n % 2) return 0;
  while (i < n) {
    if (nibble(peek(s + i)) < 0) return 0;
    i = i + 1;
  }
  return 1;
}

int word(int m) {                           // translate the word in m+256
  int t = m + 256;
  int c = peek(t);
  int v = lookup(m, t);
  if (c == '"') { string(m); return 0; }
  if (c == 39) { quoted(m); return 0; }
  if (same(t, "DEFINE")) { define(m); return 0; }
  if (v) {                                  // a DEFINEd name: its bytes
    int i = 0;
    while (peek(v + i)) { put(m, peek(v + i)); i = i + 1; }
    return 0;
  }
  if ((c == '%' || c == '!' || c == '@') && isnum(t + 1)) {
    int size = 4;
    if (c == '!') size = 1;
    if (c == '@') size = 2;
    immediate(m, number(m, t + 1), size);
    return 0;
  }
  if (c == ':' || c == '&' || c == '%' || c == '!' || c == '@' || c == '$') {
    int i = 0;                              // a label or reference: hex2's business
    while (peek(t + i)) { put(m, peek(t + i)); i = i + 1; }
    return 0;
  }
  if (hexword(t)) {                         // raw hex
    int i = 0;
    while (peek(t + i)) { put(m, peek(t + i)); i = i + 1; }
    return 0;
  }
  syscall(1, 2, "m1: unknown word: ", 18);   // say which word, then stop
  syscall(1, 2, t, len(t));
  fail(m);
  return 0;
}

int main() {
  int m = mem();
  int n = 0;
  int got = 1;
  pokeq(m, m + 65536);                      // read all of stdin into the input area
  pokeq(m + 8, m + 65536);
  while (got > 0) {
    got = syscall(0, 0, peekq(m + 8), 65536);
    if (got > 0) pokeq(m + 8, peekq(m + 8) + got);
    if (peekq(m + 8) > m + 589824) fail(m);       // more than 512 KiB of input does not fit
  }
  pokeq(m + 24, m + 589824);
  while (token(m) > 0) {
    word(m);
    put(m, ' ');
  }
  put(m, '\n');
  syscall(1, 1, m + 589824, peekq(m + 24) - m - 589824);
  return 0;
}
EOF
wc -l m1.c
sha256sum m1.c | tee -a hashes.txt
```

The `wc` line should say `264`, and the hash should start `a017dda9` and end `b406869`. The full hash is `a017dda91d95179cd6055194b70933a9235321118827f1a49b12981f1b406869`.

A few things in there are not accidents. The character `'` is written as `39` and `'\t'` as `9`, because `cc2` only understands `\n` as an escape: I found that out the hard way, when every `t` and `r` in a name turned into a space. And `cur`, `skip` and `put` are three functions where a normal compiler would have `*p++`, because `cc2` doesn't have `++`.

**Checkpoint:** `m1.c` is 264 lines with the hash above.

**Next, §11.3:** compile it with our own compiler.

### §11.3 Building m1

```bash
cd ~/lemfs
./cc2 < m1.c > m1
chmod +x m1
wc -c m1
sha256sum m1 | tee -a hashes.txt
```

The binary should be `8923` bytes, with the hash `a9d3b63a3a80ecf50bea105834f2841c6cc7e8802d8b3ba548dfb9e76303ff57`. It is 8.9 KB because `cc2` writes plain, unclever code. We don't mind.

**Checkpoint:** `m1` is 8923 bytes with that hash.

**Next, §11.4:** feed it some numbers.

### §11.4 Numbers, and Errors

```bash
cd ~/lemfs
printf 'DEFINE nop 90\n%%16 !16 @16 %%-1 !-1 @-2 %%0x1234 %%4294967295 "Hi" nop :l &l %%l !l 7f\n' | ./m1
printf 'bogus\n' | ./m1; echo " status=$?"
printf '%%12ab\n' | ./m1; echo " status=$?"
```

The first command prints one line:

```text
 10000000 10 1000 ffffffff ff feff 34120000 ffffffff 486900 90 :l &l %l !l 7f 
```

Read it against the table in §11.1: `%16` is `10000000`, `"Hi"` is `4869` plus the zero byte, `nop` is its `DEFINE`, and the labels pass through for `hex2`. The second command prints `m1: unknown word: bogus` with `m1: error` jammed onto the end of the same line (I never gave the first message a newline), then `status=1`. The third prints `m1: error` and `status=1`, because `%12ab` isn't a number.

**Checkpoint:** the line matches character for character, and both errors stop with status 1.

**Next, §11.5:** a program in M2-Planet's own vocabulary.

### §11.5 Hello, With Numbers

This is the Chapter 6 hello program again, but written the way M2-Planet writes: instruction names from M2libc's real table (`amd64_defs.M1`, which §10.1 already fetched), and numbers where `M0` needed hex.

```bash
cd ~/lemfs
set +H
cat > hello.m1 <<'EOF'
# hello.m1: the hello program again, in the style M2-Planet writes assembly.
# The instruction names come from M2libc's amd64_defs.M1, so the build is:
#   cat amd64_defs.M1 hello.m1 | ./m1 | ./hex2 > hello_m1
# ELF header (64 bytes) and program header (56 bytes), as in Chapter 6.
7f454c46 02010100 00000000 00000000
0200 3e00 %1
&_start %0
%64 %0                             # program headers start at 64
%0 %0                              # no section headers
%0                                 # flags
@64 @56 @1 @64 @0 @0               # sizes and counts, written as numbers now
%1 %5                              # PT_LOAD, read and execute
%0 %0                              # offset
%4194304 %0                        # vaddr 0x400000
%4194304 %0                        # paddr
%190 %0                            # filesz
%190 %0                            # memsz
%4096 %0                           # align

:_start
mov_rax, %1                        # write
mov_rdi, %1                        # to stdout
mov_rsi, &message                  # this text
mov_rdx, %23                       # this many bytes
syscall
mov_rax, %60                       # exit
mov_rdi, %7                        # with status 7
syscall

:message
"Hello from M1 numbers!
"
EOF
cat src/M2libc/amd64/amd64_defs.M1 hello.m1 | ./m1 | ./hex2 > hello_m1
chmod +x hello_m1
wc -c hello_m1
./hello_m1; echo "status=$?"
```

Expected: `190` bytes, the line `Hello from M1 numbers!`, and `status=7`. Notice `mov_rax, %1`: the name is `mov_rax,` with the comma, because that is how M2libc spells it, and a word ends at whitespace. And look at the last two lines of the source: the string really contains a line break, and the zero byte comes free.

**Checkpoint:** `hello_m1` is 190 bytes, prints the line, and exits with 7.

**Next, §11.6:** what I checked against the real thing, and what is still too small.

### §11.6 Against the Real M1, and the Limits

The real assembler is `M1`, and I wanted to know that ours agrees with it on something bigger than a toy. The test, run on the author's machine with gcc as the referee (the same role it played for `cc1`, and still never in the chain): compile `blood-elf.c` with M2-Planet into 8,269 lines of M1 assembly, prepend M2libc's two definition files, and assemble it twice. Once with the real `M1`, once with `m1`. Merge neighbouring hex tokens and uppercase them, and the two outputs are the same 2,240 words. Link both with the reference `hex2` and the executables are byte-identical, 24,753 bytes each, and the result runs. That is the author's check. You never need gcc in this book, so treat it as an optional cross-check, not something to paste on your build host. It is not for `your build host`, because it needs gcc.

It also found the limits, which matter for what comes next:

- **`m1` takes 512 KiB of input.** `blood-elf` is 258 KB. M2-Planet compiling *itself* produces 2.3 MB of assembly (I measured it with the gcc-built one). Chapter 13 will need an `m1` that reads a piece at a time.
- **The `hex2` from Chapter 5 has a 64 KiB input buffer.** The `blood-elf` assembly comes out at 74 KB, and our `hex2` stops with its usual `hex2: error`. This is Chapter 14's problem, or sooner if it bites.
- **Real `hex2` has more label kinds** than ours (the ELF header that ships with M2libc uses `%a>b`, relative to a base label). Same chapter.

`m1` is also not fast: the `DEFINE` table is searched from the start for every word. It assembled the 258 KB file in 0.14 seconds. That's fine.

**Checkpoint:** you know why `m1` can't build M2-Planet yet, and it's three separate reasons.

**Host dependency removed:** none. `M0` is still the only assembler in the chain that anything depends on. `m1` earns its place in Chapter 14, as the base of m1b.

**Next, Chapter 12:** `cc3`, a C compiler that knows what a pointer is.
