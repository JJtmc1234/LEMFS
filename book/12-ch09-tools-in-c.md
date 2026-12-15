---
title: "Chapter 9: Tools in C"
slug: 12-ch09-tools-in-c
kind: chapter
order: 12
part: 1
---

# Chapter 9: Tools in C

`cc1` can compute, loop and call, but it can't hold a string, read a file, or touch a byte of memory. That's the difference between a toy and something you can write a tool in. This chapter adds just enough to cross it, and then proves it by rewriting one of our own tools, `hex0`, in C, and checking that it produces the same bytes as the one we typed in Chapter 3.

**Host dependency removed in this chapter:** tools that can only be written as machine code or `M0`. From here on a tool can be C.

### §9.1 What cc2 Adds

| New piece | What it does |
| --- | --- |
| `"text"` | A string literal. Its value is the address of the bytes, which end in a zero. `\n` works inside it. |
| `&&`  `\|\|`  `!` | Logic, with C's short-circuit rule: in `a && b`, if `a` is false, `b` never runs. |
| `peek(a)` | Read one byte at address `a`. |
| `poke(a, v)` | Write one byte at address `a`. |
| `peekq(a)`  `pokeq(a, v)` | The same, eight bytes at a time. |
| `syscall(n, a, b, c)` | Ask the kernel to do something, and get its answer back. This is how a program reads and writes files. |
| `mem()` | The address of a stretch of zeroed scratch memory, about 1.8 MiB of it. |

Be clear-eyed about what this is. Real C has types: a `char *` is a different thing from an `int`, and `p[i]` knows how wide an element is. We have one type and a pair of functions for poking at addresses. It's C the way a bicycle with a motor is a motorcycle. Part 2 gives it types properly.

The cheap trick behind `peek`, `poke`, `syscall` and `mem` is that they aren't compiler features at all. They are small functions, written in machine code, that `cc2` places after the ELF header of every program it writes, right next to `putchar`. The compiler's function table starts out with seven entries instead of one, and a call to `peek` is then a perfectly ordinary call. A string literal is nearly as easy: the compiler writes a jump over the bytes, and pushes their address. The kernel loads our programs at `0x400000`, so a byte's address is its offset in the file plus that.

The short-circuit rule is the only part that costs real code. `a && b` is compiled to: run `a`; if it was zero, jump to a `push 0`; run `b`; if it was zero, jump to the same place; otherwise `push 1` and jump over it. There are three holes to patch, and `cc2` keeps them on its own stack.

**Checkpoint:** you can say what `peek("A")` is without running anything. It is 65, the first byte of the string.

**Next, §9.2:** make `cc2`.

### §9.2 Patching cc1 into cc2

`cc2` is `cc1` with about a hundred and forty lines added and a few changed. Instead of printing the whole file a second time, the book gives you the difference, and you apply it with your build host's `patch`. `patch` is a text tool: it edits a source file according to a list of changes. It doesn't compile or link anything, so it stays inside our rules, and it's what LFS itself uses all the time. If you'd rather type all of `cc2.m0`, the patch is a precise description of it.

Same trick here: xz plus base64, with a checksum line at the end. Unpacked, it's the plain-text diff, which you can read with `less cc2.patch` before you apply it.

```text
cd ~/lemfs
set +H
base64 -d <<'EOF' | xz -d > cc2.patch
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
EOF
echo '73f9ad9291b8e19a0cfa3a4c61c6a3ff1d813b642fa24f31aff13700366e4506  cc2.patch' | sha256sum -c
```

Apply it and build:

```bash
cd ~/lemfs
cp cc1.m0 cc2.m0
patch cc2.m0 < cc2.patch
./m0 < cc2.m0 | ./hex2 > cc2
chmod +x cc2
wc -c cc2
sha256sum cc2 | tee -a hashes.txt
```

`wc` should say 3474, and the hash should be `d3860a472db13916485480464422d5044b0874ca1e8bda01981080039148f387`. `patch` should print `patching file cc2.m0` and nothing alarming. If it complains about a hunk, a line of `cc1.m0` was mistyped: `cmp` it against the listing in Chapter 8.

The table at the bottom of the patch is the seven functions that every compiled program starts out knowing. Each entry is a name, its length, its address, and a spare. The addresses are the 120-byte header plus the position of each routine in the runtime block, and you can check them by adding up the bytes.

Now try the new pieces:

```text
cd ~/lemfs
set +H
cat > hello.c <<'EOF'
int puts(int s) { while (peek(s)) { putchar(peek(s)); s = s + 1; } return 0; }
int main() {
  puts("Hello, \"cc2\"!\n");
  puts("second");
  putchar('\n');
  return 5;
}
EOF
```

```bash
cd ~/lemfs
./cc2 < hello.c > hello2
chmod +x hello2
./hello2; echo "status=$?"
printf 'int boom() { putchar(33); return 1; } int main() { int a = 0 && boom(); int b = 1 || boom(); putchar(10); return a + b * 10; }\n' | ./cc2 > p
chmod +x p
./p; echo "status=$?"
printf 'int main() { poke(mem(), 65); poke(mem() + 1, 10); syscall(1, 1, mem(), 2); return 0; }\n' | ./cc2 > p
chmod +x p
./p
./cc2 < fizz.c > fizz2
chmod +x fizz2
./fizz > a.txt; ./fizz2 > b.txt; cmp a.txt b.txt && echo "fizz: cc1 and cc2 agree"
```

You should see:

```text
Hello, "cc2"!
second
status=5

status=10
A
fizz: cc1 and cc2 agree
```

The blank line is the proof. If `boom()` had run, there would be a `!` on it. `a` is `0 && boom()`, so `boom` never ran, and `b` is `1 || boom()`, so it didn't either. `a` is 0 and `b` is 1, hence `status=10`. The `A` came from `syscall(1, ...)`, which is the kernel's `write`, called by hand.

**Checkpoint:** `cc2` is 3474 bytes with the hash above, and it still compiles everything `cc1` compiled.

**Next, §9.3:** use it for something real.

### §9.3 hex0, Again

The `hex0` we typed in Chapter 3 is 258 bytes of hand-counted machine code. Here it is again, in C. It does what the original did: read hex digits, ignore everything else, and treat `#` as the start of a comment that runs to the end of the line.

```text
cd ~/lemfs
set +H
cat > hex0.c <<'EOF'
// hex0, again, but written in C.  Reads hex digits on stdin and writes the bytes they spell.
// A # starts a comment that runs to the end of the line.  Every other character is ignored.

int nibble(int c) {                      // the value of a hex digit, or -1 if it isn't one
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return 0 - 1;
}

int main() {
  int buf = mem();                       // one byte of scratch space, for reading and writing
  int high = 0 - 1;                      // the first digit of a pair, or -1 while we wait for one
  int comment = 0;                       // 1 while we are inside a # comment
  while (syscall(0, 0, buf, 1) > 0) {    // read(0, buf, 1)
    int c = peek(buf);
    if (comment) {
      if (c == '\n') comment = 0;
    } else if (c == '#') {
      comment = 1;
    } else {
      int v = nibble(c);
      if (v >= 0) {
        if (high < 0) {
          high = v;
        } else {
          poke(buf, high * 16 + v);
          syscall(1, 1, buf, 1);         // write(1, buf, 1)
          high = 0 - 1;
        }
      }
    }
  }
  return 0;
}
EOF
```

There is no `-1` because we have no negative literals worth the name yet, so `0 - 1` it is. The program reads one byte at a time with the `read` system call, which is slow and entirely adequate.

Compile it, and then ask it to rebuild the tools we built by hand:

```bash
cd ~/lemfs
./cc2 < hex0.c > hex0c
chmod +x hex0c
wc -c hex0c
sha256sum hex0c | tee -a hashes.txt
./hex0c < hex0.hex0 | cmp - hex0 && echo "hex0c rebuilds hex0, byte for byte"
./hex0c < hex1.hex0 | cmp - hex1 && echo "hex0c rebuilds hex1, byte for byte"
```

`hex0c` is 1216 bytes with the hash `6611ef168e2f6468988e4af65cc997297ade916613e69d34b04ede9c7bf1a4fa`, and both `cmp`s should be silent, followed by the two messages.

So a tool written in C, compiled by a compiler written in `M0`, assembled by `hex2`, itself built by `hex1` from `hex0` from a few hundred hand-typed bytes, produces the same machine code as the tool at the bottom of that stack. And it's five times the size, because `cc2` makes no attempt to be clever: every expression goes through the stack. Smaller code is a problem for a different decade.

The usual test, in the tree that has nothing else in it:

```bash
cd ~/lemfs
. ./env.sh
cp cc2 hex0c $LEMFS/bin/
chroot $LEMFS /bin/cc2 < hello.c > $LEMFS/bin/hello2
chmod +x $LEMFS/bin/hello2
chroot $LEMFS /bin/hello2
printf '48 69 0a' | chroot $LEMFS /bin/hex0c
```

You should see the two lines from `hello.c`, and then `Hi`.

#### What I tested, and what it doesn't do

Besides the checks above, I fed 300 random strings of hex digits, `#`, newlines, spaces, `;`, and stray letters to both the hand-built `hex0` and `hex0c`, and compared the output. No differences. (That's where I learned `;` isn't a comment in our `hex0`, only `#` is, and the C version agrees.) The comparison program is Python on my test machine, a referee and not part of the chain. You do not need Python for this; it was only a cross-check.

- No way to open a file by name. Programs read standard input and write standard output; the shell does the plumbing. A tool that takes file names needs `argv` (the list of words typed after the program's name).
- No real types, no arrays, no structs, no globals. State lives in locals or in `mem()`.
- Still no `for`, `break`, `++`, or bitwise operators.
- `peek` and `poke` will happily read and write anywhere. So will your bugs.

**Checkpoint:** `hex0c` rebuilds `hex0` and `hex1` byte for byte, and everything runs in `$LEMFS`.

**Host dependency removed:** tools that can only be written as machine code or `M0`.

**Next, §9.4:** take stock.

### §9.4 What Part 1 Built

| Tool | Size | Written in | Built by |
| --- | --- | --- | --- |
| `hex0` | 258 B | Hex, with comments | The Bash crutch, then itself |
| `hex1` | 427 B | `hex0` text | `hex0` |
| `hex2` | 625 B | `hex1` text | `hex1` |
| `m0` | 677 B | `hex2` text | `hex2` |
| `cc0` | 902 B | `M0` | `m0` and `hex2` |
| `cc1` | 2872 B | `M0` | `m0` and `hex2` |
| `cc2` | 3474 B | `M0` (`cc1` plus a patch) | `m0` and `hex2` |
| `hex0c` | 1216 B | C | `cc2` |

Every one of these was typed, or generated by something we typed. None of them was compiled by your build host's compiler.

What this tree is not, yet:

- It can't build anyone else's C. Real programs use types, structs, arrays, pointers, a preprocessor and a standard library, and `cc2` has none of them.
- It can't run its own build. The commands that turn `cc2.m0` into `cc2` are run by your build host's Bash. A shell that lives inside LEMFS is a job for Part 2.
- Nothing in it can open a file by name.

That's the honest edge of Part 1. It ends here.
