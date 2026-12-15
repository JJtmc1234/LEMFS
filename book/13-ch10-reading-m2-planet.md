---
title: "Chapter 10: Reading M2-Planet"
slug: 13-ch10-reading-m2-planet
kind: chapter
order: 13
part: 2
---

# Chapter 10: Reading M2-Planet

Before we write a line of the next compiler, we read the thing it has to compile. M2-Planet is the C compiler that the bootstrappable-builds community uses as its first "real" one. Everything above it (Mes, TinyCC, GCC) is built through it, so it is the wall our compiler has to climb. This chapter doesn't build anything. It fetches the source, counts what is in it, and ends with a list of exactly what `cc3` must understand. Rule of the chapter: no guessing what C features it uses, we count them.

**Host dependency removed in this chapter:** none. We use your build host's `git` to fetch source. Source is allowed.

### §10.1 Fetching the Source

We pin both projects to exact commits, so the text you read is the text I read. A commit hash covers every byte of the tree, so `git` itself is the checksum.

```bash
cd ~/lemfs
mkdir -p src && cd src
git clone -q https://github.com/oriansj/M2-Planet
git clone -q https://github.com/oriansj/M2libc
git -C M2-Planet checkout -q 23344df2c783f85ef63fcd07154e492d52c13a00
git -C M2libc    checkout -q ca023d8dc855171fd0618951add5817e0e568fca
git -C M2-Planet rev-parse HEAD
git -C M2libc    rev-parse HEAD
```

The last two lines must print exactly the two hashes from the `checkout` lines. If `git` isn't installed, `apt install git` fixes that. It's a host tool that fetches text, and it never touches the LEMFS disk. M2libc is the small C library that M2-Planet is written against. The M2-Planet repository records that same M2libc commit as its submodule, which is why we pin that one.

**Checkpoint:** two hashes printed, matching what you typed.

**Next, §10.2:** make one big file out of it.

### §10.2 The Pile

A small compiler can't follow `#include` lines around a file system, so the standard bootstrap doesn't ask it to. The `stage0-posix` project builds M2-Planet's first copy by gluing its source files together in one fixed order and feeding that single file to its seed compiler (the tiny hand-made compiler the whole chain starts from). Here is the same list, in the same order, from their `mescc-tools-mini-kaem.kaem` script:

```bash
cd ~/lemfs/src
cat M2libc/amd64/linux/bootstrap.c M2libc/bootstrap.c \
    M2-Planet/cc.h M2libc/bootstrappable.c \
    M2-Planet/cc_globals.c M2-Planet/cc_reader.c M2-Planet/cc_strings.c \
    M2-Planet/cc_types.c M2-Planet/cc_emit.c M2-Planet/cc_core.c \
    M2-Planet/cc_macro.c M2-Planet/cc.c > m2.c
wc -lc m2.c
sha256sum m2.c | tee -a ../hashes.txt
```

They use their own `catm` to glue and we use `cat`, because we haven't built `catm` yet. That's a text tool and nothing more. `wc` should say `9242` lines and `234224` bytes, and the hash should start `e0d58ad9` and end `a24374`. The full hash is `e0d58ad949825b2a4962119d7378f4f2abbd68eddd4c8baa51f4f319c8a24374`.

That's 9,242 lines, much of it comments. The `#include` lines are still in there. The compiler that eats this file has to skip them gracefully, which is a hint about its preprocessor (the stage that deals with lines starting with #) needs.

**Checkpoint:** `m2.c` is 234224 bytes with the hash above.

**Next, §10.3:** count what's in it.

### §10.3 The Census

We'll write a small shell script that strips the comments and string contents, and then counts how many lines use each C feature. It's grep, not a parser, so it's approximate (a line with two features counts once per feature), but it's good enough to tell "used 859 times" from "never".

```text
cd ~/lemfs/src
set +H
cat > census.sh <<'EOF'
#!/bin/sh
# census.sh FILE... : count the C features used by the given sources.
# Step 1: strip comments (even multi-line ones) and string/char contents with awk.
# Step 2: count lines matching each feature with grep.
cat "$@" | awk '
  BEGIN { incomment = 0 }
  {
    line = $0; out = ""
    while (length(line) > 0) {
      if (incomment) {
        i = index(line, "*/")
        if (i == 0) { line = ""; break }
        line = substr(line, i + 2); incomment = 0
      } else {
        a = index(line, "/*"); b = index(line, "//")
        if (b > 0 && (a == 0 || b < a)) { out = out substr(line, 1, b - 1); line = ""; break }
        if (a == 0) { out = out line; line = ""; break }
        out = out substr(line, 1, a - 1); line = substr(line, a + 2); incomment = 1
      }
    }
    print out
  }' | sed -e 's/"\([^"\\]\|\\.\)*"/""/g' -e "s/'\(\\\\.\|[^'\\\\]\)'/'c'/g" > census.txt
c() { printf '%-26s %s\n' "$1" "$(grep -E -c -- "$2" census.txt)"; }
echo "lines of code              $(grep -c '[^[:space:]]' census.txt)"
c "struct"                '\<struct\>'
c "union"                 '\<union\>'
c "enum"                  '\<enum\>'
c "typedef"               '\<typedef\>'
c "switch or case"        '\<(switch|case)\>'
c "goto"                  '\<goto\>'
c "for"                   '\<for *\('
c "while"                 '\<while *\('
c "do"                    '\<do\>'
c "break or continue"     '\<(break|continue)\>'
c "sizeof"                '\<sizeof\>'
c "arrow ->"              '->'
c "dot member"            '[A-Za-z_)\]][.][A-Za-z_]'
c "casts (type) value"    '[=(,] *\((struct [a-z_]+|char|int|void|FILE|unsigned) *[*]*\) *[A-Za-z_(&*]'
c "pointer to pointer"    '[*][*]'
c "function pointer"      '\( *[*] *[A-Za-z_]+ *\) *\('
c "ternary ? :"           ' [?] '
c "++ or --"              '(\+\+|--)'
c "compound assignment"   '(\+=|-=|\*=|/=|%=|&=|\|=|\^=|<<=|>>=)'
c "shifts"                '(<<|>>)'
c "bitwise & | ^ ~"       '([^&]&[^&]|[^|]\|[^|]|\^|~)'
c "logical && or ||"      '(&&|\|\|)'
c "not !"                 '![^=]'
c "asm(...)"              '\<asm *\('
c "global variables"      '^(struct [a-z_]+ *[*]*|char *[*]*|int|FILE *[*]*|unsigned|void *[*]*) *[A-Za-z_]+( *=[^=].*)?;'
c "arrays declared char x[N]" '^[[:space:]]*(char|int|unsigned|struct [a-z_]+ *[*]*|void *[*]*) *[*]*[A-Za-z_]+\[[^]]*\] *(=|;)'
c "subscripts p[i]"       '[A-Za-z_]\[[^]]+\]'
c "function prototypes"   '^[a-z].*\);$'
c "#include lines"        '^[[:space:]]*#[[:space:]]*include'
c "#define lines"         '^[[:space:]]*#[[:space:]]*define'
c "#ifdef/#ifndef/#endif" '^[[:space:]]*#[[:space:]]*(ifdef|ifndef|endif|if|else)'
EOF
sh census.sh m2.c
```

What comes out (and what yours should match):

| Feature | Lines | What it means for our compiler |
| --- | --- | --- |
| `struct` | 272 | Needed. Structs are everywhere. |
| `->` | 859 | Needed. Every struct is reached through a pointer. |
| `.` member access | 0 | Not needed. M2-Planet never uses a struct by value. |
| `subscripts p[i]` | 236 | Needed, on pointers. |
| `arrays declared char x[N]` | 0 | Not needed. Memory comes from `calloc`. |
| global variables | 62 | Needed. |
| function prototypes | 79 | Needed: a function can be named before it's defined. |
| `enum` | 14 | Needed, but only as named constants: `enum { A = 1, B = 2 };`. |
| `while`, `do`, `for` | 99, 9, 5 | Needed. |
| `goto` | 13 | Needed (labels and jumps). |
| `break`, `continue` | 16 | Needed. |
| `sizeof` | 50 | Needed. |
| logical operators `&&`, `\|\|`, `!` | 193 (`&&` and `\|\|`), 42 (`!`) | Needed. We have those from Chapter 9. |
| bitwise and shifts | 80, 11 | Needed. We have none of them yet. |
| `asm(...)` | 6 | Needed. See below. |
| `#include`, `#define`, `#ifndef` | 20, 3, 2 | A tiny preprocessor. |
| `union`, `switch`, `typedef`, ternary, `++`, `--`, compound assignment (`+=`), function pointers, casts | 0 each | Not needed. |

One more count that matters isn't in the script. The type names in the file are `int`, `char`, `unsigned`, `void`, `FILE`, `struct` pointers, and one `char**`. So "types" here means a small, fixed set: a byte, a machine word, and pointers to them and to structs, with array indexing and `sizeof` that know the size.

**Checkpoint:** your numbers match the table. If a number is off by one or two, the pile is wrong (check the `wc` line), not the script.

**Next, §10.4:** read the strange part.

### §10.4 The Inline Assembly, and a Choice

Six lines in the pile say `asm(...)`. Here is the first one:

```bash
cd ~/lemfs/src
sed -n 18,29p m2.c
```

That prints the C library's `read` function, where the body is a string of assembler text instead of C:

```text
unsigned read(FILE* f, char* buffer, unsigned count) {
	asm(
			"mov_rax, %0"
			"lea_rsi,[rsp+DWORD] %16"
			...
			"syscall");
}
```

None of that is C, and none of it is machine code either. It's M1 assembly: a mnemonic like `lea_rsi,[rsp+DWORD]` that a table of `DEFINE`s (in `amd64_defs.M1` in M2libc) turns into bytes, and a number written `%16` that the assembler turns into a little-endian (lowest byte first) 32-bit value. M2-Planet itself writes M1 assembly, not bytes, and its output is assembled by `M1` and linked by `hex2`. In the standard bootstrap, a hand-made 5,500-line compiler (`cc_amd64`) does this job first, then M2-Planet takes over.

Our `M0` can do `DEFINE` and strings, but it has no idea what `%16` means. So there are two real ways to go for Chapter 12, and this is a design choice we have to make before we write it:

- **Option A: our `cc3` writes M1 assembly, like the standard bootstrap does.** The `asm` strings work as they are. We build an assembler that understands `%`, `!` and `@` numbers and a long `DEFINE` table (Chapter 11). Two stages, and everything later (M2-Planet's own output, M1 in C) is the same shape.
- **Option B: our `cc3` writes machine code directly, like `cc0` to `cc2` do.** One stage, and no new assembler. But `cc3` then needs its own table of instruction names to cope with the `asm` strings, and the M2-Planet it builds would still write M1, so we'd need the assembler anyway one chapter later.

My pick is A, and Chapter 11 is that pick. The one thing that could make it wrong is size: two growing programs instead of one is more typing before anything runs.

**Checkpoint:** you can say why a C compiler that only understands C can't compile this file (the `asm` strings aren't C).

**Host dependency removed:** none, and that's the point of the chapter. We now know the size of the wall.

**Next, Chapter 11:** an assembler that reads numbers, written in the C that `cc2` compiles.
