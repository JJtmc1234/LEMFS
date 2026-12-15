---
title: "Chapter 8: Loops and Functions"
slug: 10-ch08-loops-and-functions
kind: chapter
order: 10
part: 1
---

# Chapter 8: Loops and Functions

`cc0` is a calculator in a trench coat. This chapter takes the coat off. `cc1` reads programs with functions, variables, `if` and `while`, which is enough to write FizzBuzz, a prime sieve and a recursive Fibonacci, and have them run as real executables that nobody but us has touched.

**Host dependency removed in this chapter:** programs that can only be an expression. From here on, a program can decide things and repeat itself.

### §8.1 What cc1 Understands

| Piece | Example | Notes |
| --- | --- | --- |
| Function | `int gcd(int a, int b) { ... }` | Only `int` parameters. Must be defined before it is called, but may call itself. |
| Local variable | `int x = 3;` | Anywhere in a function. Blocks do **not** open a new scope (see the end of §8.3). |
| Assignment | `a = b = 7;` | An expression, so it chains. |
| `if` / `else` | `if (n < 2) return n; else ...` |  |
| `while` | `while (i < 10) { ... }` |  |
| `return` | `return n * fact(n - 1);` | Falling off the end returns 0. |
| Call | `f(1, g(2))` | Recursion works. |
| Comparison | `== != < > <= >=` | Gives 0 or 1. |
| Characters | `'A'`  `'\n'` | A number in a costume. |
| Comments | `// like this` |  |
| `putchar(c)` | `putchar('\n');` | Built in. The only way to talk to the outside world. |

Every `int` is 64 bits wide. There are no arrays, pointers or strings yet, and no `for`. Chapter 9 adds some of that.

The interesting part is how a call works. The caller pushes the arguments left to right, calls the function, and then removes them again. Inside the function, `rbp` (a register the compiler uses as a bookmark) points at a fixed place on the stack, and every variable is a fixed distance from it:

```text
int f(int a, int b) { int x; int y; ... }

   high addresses
   | a                 |  rbp + 24   pushed first, so it sits deepest
   | b                 |  rbp + 16
   | return address    |  rbp +  8   put there by call
   | saved rbp         |  rbp        rbp points here
   | x                 |  rbp -  8
   | y                 |  rbp - 16
   low addresses
```

The function's first instructions, which `cc1` writes for every function, are `push rbp`, `mov rbp,rsp` and `sub rsp, <room for the locals>`. The size of that room isn't known until the closing brace, so `cc1` leaves a four-byte hole and fills it in at the end. `if` and `while` work the same way: a jump forward is written with a hole, and when we reach the place it should land, we go back and write the distance in. That trick is called backpatching, and it's the only reason compilers can be written in one pass.

Names live in two tables. Each entry is 16 bytes: where the name is in the source, how long it is, a value (a stack offset for variables, an address for functions), and a spare. Looking a name up walks the table from the newest entry to the oldest, so a later `int c` hides an earlier one.

**Checkpoint:** you can say where `b` lives in the picture above (`rbp + 16`), and why `a` is further away (it was pushed first).

**Next, §8.2:** write `cc1`.

### §8.2 Writing cc1

It's about 1,000 lines, and most of it is names. The first 130 lines are the instruction vocabulary. The code is arranged the way the grammar is: `function`, then `stmt`, then `expr` and the chain of functions below it, loosest operator first, ending at `factor`. The helpers (`skip_ws`, `try_str`, `read_ident`, the tables) come last.

This listing is compressed (xz, then base64): xz shrinks it, base64 turns the shrunk bytes into plain pasteable text so it fits in one short paste instead of a thousand lines. It unpacks to the plain-text `cc1.m0` described above, and the `sha256sum` line tells you if a character got lost on the way. Read the unpacked file with `less cc1.m0`. It's the same text, comments and all, and it's what the build uses.

```plain
cd ~/lemfssu -

set +H
base64 -d <<'EOF' | xz -d > cc1.m0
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
EOF
echo '73137f36415bde470b3f05c296e3b435d4f8987c735c33dc5183832c0e13b096  cc1.m0' | sha256sum -c
```

Build it with the pipeline you now own:

```bash
cd ~/lemfs
./m0 < cc1.m0 | ./hex2 > cc1
chmod +x cc1
wc -c cc1
sha256sum cc1 | tee -a hashes.txt
```

`wc` should say 2872, and the hash should be `1b8aae2662850bf4aa833a950b466c240f05570cd5c894a7c0c9038b7f11bbcb`. If `wc` disagrees with the `filesz` line, patch the line as before and build again.

If `m0` answers `M0: error` and nothing more, you've used a name you never defined with `DEFINE`. It doesn't say which one. That's a rough edge of our own tool, and a fair first job for a later chapter. While writing this file I hit it exactly once, for `mov_edx_eax`.

**Checkpoint:** `~/lemfs/cc1` is 2872 bytes with the hash above.

**Next, §8.3:** give it something to compile.

### §8.3 FizzBuzz, Without Strings

We have no strings yet, only characters, so we'll cheat in the most honest way available: `F` means Fizz, `B` means Buzz, and `FB` means FizzBuzz. Numbers are printed by a recursive function that prints the leading digits first, which is a small proof that recursion works.

```text
cd ~/lemfs
set +H
cat > fizz.c <<'EOF'
// FizzBuzz, printed with putchar only
int print(int n) { if (n > 9) print(n / 10); putchar(48 + n % 10); return 0; }
int main() {
  int i = 1;
  while (i <= 30) {
    if (i % 15 == 0) { putchar('F'); putchar('B'); }
    else if (i % 3 == 0) putchar('F');
    else if (i % 5 == 0) putchar('B');
    else print(i);
    putchar('\n');
    i = i + 1;
  }
  return 0;
}
EOF
```

```bash
cd ~/lemfs
./cc1 < fizz.c > fizz
chmod +x fizz
./fizz | head -15 | tr '\n' ' '; echo
```

You should see this, and then your screen should feel mildly smug:

```text
1 2 F 4 B F 7 8 F B 11 F 13 14 FB
```

Now a program that decides something harder, and returns the answer as its exit status. It prints every prime below 100, and then returns how many there were:

```bash
cd ~/lemfs
set +H
cat > primes.c <<'EOF'
int is_prime(int n) {
  int d = 2;
  if (n < 2) return 0;
  while (d * d <= n) { if (n % d == 0) return 0; d = d + 1; }
  return 1;
}
int print(int n) { if (n > 9) print(n / 10); putchar(48 + n % 10); return 0; }
int main() {
  int n = 2; int count = 0;
  while (n < 100) {
    if (is_prime(n)) { print(n); putchar(' '); count = count + 1; }
    n = n + 1;
  }
  putchar('\n');
  return count;
}
EOF
```

```bash
cd ~/lemfs
./cc1 < primes.c > primes
chmod +x primes
./primes; echo "status=$?"
printf 'int f(int n) { if (n < 2) return n; return f(n-1) + f(n-2); } int main() { return f(10); }\n' | ./cc1 > fib
chmod +x fib
./fib; echo "fib(10) status=$?"
```

The primes should be `2 3 5 7 11 13 17 19 23 29 31 37 41 43 47 53 59 61 67 71 73 79 83 89 97` with `status=25`, and `fib(10)` should come back as 55.

Bad programs are refused the same way they were in Chapter 7, and the rules that matter most are checked:

```bash
cd ~/lemfs
printf 'int main() { return x; }\n' | ./cc1 > /dev/null; echo "status=$?"
printf 'int main() { return f(1); }\n' | ./cc1 > /dev/null; echo "status=$?"
printf 'int main() { int iff = 3; if (iff) return iff; return 0; }\n' | ./cc1 > p; chmod +x p; ./p; echo "status=$?"
```

The first two print `cc1: error` and `status=1`: one variable we never declared, one function we haven't met yet. The third should print `status=3`, because `iff` is a variable and not the keyword `if` with an extra letter on its end.

And, as ever, the real test: inside the tree that has nothing else in it.

```bash
cd ~/lemfs
. ./env.sh
cp cc1 $LEMFS/bin/
chroot $LEMFS /bin/cc1 < fizz.c > $LEMFS/bin/fizz
chmod +x $LEMFS/bin/fizz
chroot $LEMFS /bin/fizz | tail -3
```

The last three lines should be `28`, `29` and `FB`.

#### What I tested, and what it doesn't do

I compiled FizzBuzz, the primes, a Collatz search and a grab-bag of arithmetic and calls with `cc1`, and also with gcc on my own Debian test machine (after changing `int` to `long`, because our `int` is 64 bits), and compared the output and exit status. All four matched. gcc was the referee there, not part of the chain. You do not need gcc, or any compiler, to follow this book. I also checked a recursion 10,000 calls deep, and the chroot run above.

The limits you should know about:

- Blocks don't scope. `int c = 5; { int c = 9; } return c;` returns 9. Real C returns 5. A later declaration just hides the earlier one for the rest of the function.
- A function has to be defined before it is called.
- Everything is a 64-bit `int`. No other types.
- A function that takes more arguments than it was given just reads whatever was on the stack. Nothing checks the count.
- Division by zero crashes the compiled program, as in Chapter 7.
- Input and output are 64 KiB each.

**Checkpoint:** `cc1` compiles FizzBuzz and the primes, recursion works, bad programs exit 1, and `cc1` itself works inside `$LEMFS`.

**Host dependency removed:** programs that can only be an expression. We can now write something that loops, decides and calls itself.

**Next, Chapter 9:** give the compiler strings, raw memory and system calls, and then use it to rewrite one of our own tools in C.
