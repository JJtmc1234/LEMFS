---
title: "Chapter 12: C With Types"
slug: 16-ch12-c-with-types
kind: chapter
order: 16
part: 2
---

# Chapter 12: C With Types

Chapter 11 gave us an assembler that takes numbers and names. Now we write the program that feeds it: **cc3**, the first compiler in this book written in C instead of machine code. It is a real step up from cc2. cc2 has one type and no pointers, which is why every listing so far moves bytes around with `peek` and `poke`. cc3 knows `char`, `int`, `unsigned`, `void`, and pointers to all of them, and it writes assembly in the same style M2-Planet does. That last part is the point: M2libc's runtime was written for M2-Planet's calling convention (the agreed rules for passing arguments to a function and getting its answer back), and cc3 copies the convention so the runtime works with it unchanged.

This is the longest chapter so far, about 960 lines of C in four pieces. Each piece is one paste, and each ends with something you can run.

### §12.1 What cc3 Is, and What It Is Not

From Chapter 10's census, here is what cc3 takes on this chapter and what it leaves for the next one.

- **cc3 knows:** `int`, `char`, `unsigned`, `void`; pointers to those; global variables with a number to start from; functions and prototypes; every operator in C except `?:`, `++`, `--` and the `op=` family (the census found none of them in M2-Planet); `*`, `&`, `[ ]`, casts and `sizeof(type)`; `if`/`else`, `while`, `do`, `for`, `break`, `continue`, `return`; strings, character constants, and both kinds of comment.
- **Chapter 13 adds:** `struct` with `->`, `enum`, `#include`, `#define` and `#ifndef`, `goto` and labels, and `asm()`.
- **Never:** declared arrays. M2-Planet's own source has none, and cc3 does not need them: ask `malloc` for memory and index the pointer.

cc3 is written in the C that cc2 understands, so two limits from Chapter 9 shape the code. First, cc2 has no globals, so all of cc3's state sits in scratch memory from `mem()`, in numbered slots. Second, and this one is new: **cc2 cannot call a function that is defined further down the file.** A compiler wants mutual recursion (an expression contains a call, whose arguments are expressions). The way out is a single function, `expr`, that parses every level of expression by calling itself with a precedence number. It reads strangely at first and then it is just a loop with a level.

A type is one number: the base (1 char, 2 int, 3 unsigned, 4 void), plus 64 for each `*`, plus 4096 if the value is still an *address*. That last bit matters. When cc3 compiles `a[i]` it leaves the address of the element in `rax` and only loads the value when something needs it. Assignment wants the address, `+` wants the value, and one bit tells them apart.

| Type number | Means |
| --- | --- |
| 2 | int |
| 1 | char |
| 2 + 64 = 66 | int\* |
| 1 + 64 = 65 | char\* (also the type of a string) |
| 4098 | an int variable whose address is in rax |

The state slots, each 8 bytes at `m + 8*k`, and the buffers after them:

| Where | What |
| --- | --- |
| slots 0, 1 | input position, input end |
| slots 2, 3 | current token kind and value |
| slot 4 | line number, for error messages |
| slot 5 | label counter |
| slots 6, 7 | end of the code buffer, end of the data buffer |
| slots 8, 9 | end of the name pool, number of globals |
| slots 10, 14 | number of local names, number of frame slots in use |
| slot 11 | biggest frame this function has needed |
| slot 12 | string counter |
| slot 13 | where output goes: 0 code, 1 data |
| m+4096 | text of the current token |
| m+8192 | name pool, 64 KiB |
| m+73728 | global table, 32-byte records |
| m+139264 | local table, 32-byte records |
| m+155648 | code of the function being compiled, 256 KiB |
| m+417792 | globals and strings, 256 KiB |
| m+679936 | the input, 512 KiB |

Code goes into a buffer one function at a time instead of straight out. The reason is the frame: a function's first instruction reserves stack for its locals, and we only learn how many locals there are at the closing brace. So cc3 writes a placeholder, finishes the function, patches the number in, and then writes the whole function out.

**Checkpoint:** nothing to run yet, but you know where everything lives. **Next, §12.2:** the lexer.

### §12.2 Slots, Output and the Lexer

The first piece holds the slot accessors, error reporting, the output buffers, and the lexer, the part that turns text into tokens. Create the file:

```bash
cd ~/lemfs
set +H
cat > cc3a.c <<'EOF'
// cc3.c: a C compiler with types, written in the C that cc2 understands.
// Reads C on stdin, writes M1 assembly on stdout, in the style M2-Planet writes it
// (same calling convention, same instruction names), so M2libc's runtime works with it.
//
// What cc3 knows:   int char unsigned void, pointers to them, globals, functions and
//                   prototypes, * & [] casts sizeof, every C operator except ?: , ++ -- and
//                   op=, if/else while do for break continue return, "strings", 'c', comments.
// What it leaves for Chapter 13:  struct, enum, #include and #define, goto, asm().
//
// cc2 has no globals and cannot call a function that is defined further down the file.
// So all state lives in the scratch memory from mem(), at m, and the one recursive
// piece (expressions) is a single function that calls only itself.
//
//   m+8*k         the numbered slots:
//     0 input position     1 input end         2 token kind        3 token value
//     4 line number        5 label counter     6 code end          7 data end
//     8 name pool end      9 global count     10 local count      11 biggest frame (slots)
//    12 string counter    13 output target    14 slot count       15 frame start of this block
//   m+4096    the text of the current token (identifier or string bytes)
//   m+8192    name pool, 64 KiB          m+73728   global table, 32-byte records
//   m+139264  local table, 32-byte records   m+155648  code of the current function, 256 KiB
//   m+417792  data (globals and strings), 256 KiB     m+679936  the input, 512 KiB
//
// A table record is four numbers: name, type, kind, index.
// A type is one number:  base + 64 * pointer depth + 4096 * "this is an lvalue".
// Bases: 1 char, 2 int, 3 unsigned, 4 void.

// ---------------------------------------------------------------- slots, errors

int get(int m, int k) { return peekq(m + k * 8); }
int set(int m, int k, int v) { pokeq(m + k * 8, v); return 0; }

int errn(int m, int v) {                       // print a number on stderr
  if (v >= 10) errn(m, v / 10);
  poke(m + 4000, '0' + v % 10);
  syscall(1, 2, m + 4000, 1);
  return 0;
}

int len(int s) {
  int n = 0;
  while (peek(s + n)) n = n + 1;
  return n;
}

int die(int m, int msg) {                      // "cc3: line 12: what went wrong", then stop
  syscall(1, 2, "cc3: line ", 10);
  errn(m, get(m, 4));
  syscall(1, 2, ": ", 2);
  syscall(1, 2, msg, len(msg));
  syscall(1, 2, "\n", 1);
  syscall(60, 1, 0, 0);
  return 0;
}

int same(int a, int b) {                       // do two zero-ended strings match?
  int i = 0;
  while (peek(a + i) == peek(b + i)) {
    if (peek(a + i) == 0) return 1;
    i = i + 1;
  }
  return 0;
}

// ---------------------------------------------------------------- output

int out(int m, int c) {                        // one byte to the code or the data buffer
  int k = 6 + get(m, 13);                      // slot 6 is the code end, slot 7 the data end
  int e = get(m, k);
  if (get(m, 13) == 0 && e >= m + 417792) die(m, "function too big");
  if (e >= m + 679936) die(m, "out of data space");
  poke(e, c);
  set(m, k, e + 1);
  return 0;
}

int emit(int m, int s) {                       // a zero-ended string
  while (peek(s)) {
    out(m, peek(s));
    s = s + 1;
  }
  return 0;
}

int emitn(int m, int v) {                      // a number in decimal
  if (v < 0) {
    out(m, '-');
    v = 0 - v;
  }
  if (v >= 10) emitn(m, v / 10);
  out(m, '0' + v % 10);
  return 0;
}

int emitl(int m, int prefix, int n) {          // a label: prefix, number
  emit(m, prefix);
  emitn(m, n);
  return 0;
}

int hexdigit(int n) {
  if (n < 10) return '0' + n;
  return 'a' + n - 10;
}

int emithex(int m, int c) {                    // one byte as "xx " (for string data)
  out(m, hexdigit(c / 16));
  out(m, hexdigit(c % 16));
  out(m, ' ');
  return 0;
}

// ---------------------------------------------------------------- lexer
// Token kinds in slot 2: 0 end of input, 1 identifier, 2 number, 3 string, 4 punctuation.
// Slot 3 holds the value: the number, the string length, or the punctuation as c1 + 256 * c2.

int cur(int m) {                               // the next input byte, or 0 at the end
  if (get(m, 0) >= get(m, 1)) return 0;
  return peek(get(m, 0));
}

int ahead(int m, int n) {                      // the byte n places on
  if (get(m, 0) + n >= get(m, 1)) return 0;
  return peek(get(m, 0) + n);
}

int adv(int m) {
  if (cur(m) == 10) set(m, 4, get(m, 4) + 1);
  set(m, 0, get(m, 0) + 1);
  return 0;
}

int isalpha(int c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_'; }
int isdigit(int c) { return c >= '0' && c <= '9'; }

int skipblank(int m) {                         // spaces, newlines and comments
  int go = 1;
  while (go) {
    go = 0;
    while (cur(m) == ' ' || cur(m) == 10 || cur(m) == 9 || cur(m) == 13) adv(m);
    if (cur(m) == '/' && ahead(m, 1) == '/') {
      while (cur(m) != 10 && cur(m) != 0) adv(m);
      go = 1;
    }
    if (cur(m) == '/' && ahead(m, 1) == '*') {
      adv(m);
      adv(m);
      while (!(cur(m) == '*' && ahead(m, 1) == '/')) {
        if (cur(m) == 0) die(m, "comment never ends");
        adv(m);
      }
      adv(m);
      adv(m);
      go = 1;
    }
  }
  return 0;
}

int escape(int m) {                            // after a backslash: the byte it stands for
  int c = cur(m);
  adv(m);
  if (c == 'n') return 10;
  if (c == 't') return 9;
  if (c == 'r') return 13;
  if (c == '0') return 0;
  if (c == 'e') return 27;
  return c;                                    // \\ \' \" mean themselves
}

int hexval(int c) {                            // 0..15, or -1
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return 0 - 1;
}

int next(int m) {                              // read the next token into the slots
  int c;
  int n;
  int d;
  skipblank(m);
  c = cur(m);
  set(m, 3, 0);
  if (c == 0) {
    set(m, 2, 0);
    return 0;
  }
  if (isalpha(c)) {
    n = 0;
    while (isalpha(cur(m)) || isdigit(cur(m))) {
      if (n > 200) die(m, "name too long");
      poke(m + 4096 + n, cur(m));
      n = n + 1;
      adv(m);
    }
    poke(m + 4096 + n, 0);
    set(m, 2, 1);
    return 0;
  }
  if (isdigit(c)) {
    n = 0;
    if (c == '0' && ahead(m, 1) == 'x') {
      adv(m);
      adv(m);
      while (hexval(cur(m)) >= 0) {
        n = n * 16 + hexval(cur(m));
        adv(m);
      }
    } else {
      while (isdigit(cur(m))) {
        n = n * 10 + cur(m) - '0';
        adv(m);
      }
    }
    set(m, 2, 2);
    set(m, 3, n);
    return 0;
  }
  if (c == 39) {                               // 'x' or '\n': a number
    adv(m);
    d = cur(m);
    adv(m);
    if (d == 92) d = escape(m);
    if (cur(m) != 39) die(m, "bad character constant");
    adv(m);
    set(m, 2, 2);
    set(m, 3, d);
    return 0;
  }
  if (c == 34) {                               // "text": the bytes go to the token buffer
    adv(m);
    n = 0;
    while (cur(m) != 34) {
      if (cur(m) == 0) die(m, "string never ends");
      if (n > 3000) die(m, "string too long");
      d = cur(m);
      adv(m);
      if (d == 92) d = escape(m);
      poke(m + 4096 + n, d);
      n = n + 1;
    }
    adv(m);
    set(m, 2, 3);
    set(m, 3, n);
    return 0;
  }
  adv(m);                                      // punctuation, one or two characters
  d = cur(m);
  n = 0;
  if (c == '=' && d == '=') n = 1;
  if (c == '!' && d == '=') n = 1;
  if (c == '<' && (d == '=' || d == '<')) n = 1;
  if (c == '>' && (d == '=' || d == '>')) n = 1;
  if (c == '&' && d == '&') n = 1;
  if (c == '|' && d == '|') n = 1;
  if (c == '-' && d == '>') n = 1;
  set(m, 2, 4);
  if (n) {
    adv(m);
    set(m, 3, c + 256 * d);
  } else set(m, 3, c);
  return 0;
}

int isp(int m, int v) { return get(m, 2) == 4 && get(m, 3) == v; }   // is the token this punctuation?
int isid(int m, int s) { return get(m, 2) == 1 && same(m + 4096, s); } // is it this keyword?

int expect(int m, int v) {
  if (!isp(m, v)) {
    syscall(1, 2, "cc3: line ", 10);
    errn(m, get(m, 4));
    syscall(1, 2, ": expected ", 11);
    poke(m + 4000, v % 256);
    syscall(1, 2, m + 4000, 1);
    syscall(1, 2, "\n", 1);
    syscall(60, 1, 0, 0);
  }
  next(m);
  return 0;
}

EOF
```

The interesting parts. `out` writes one byte to whichever buffer slot 13 points at, so the same `emit` and `emitn` serve both code and data. `next` reads one token: names and numbers are what you expect, a character constant like `'z'` becomes the number 122 (kind 2), and punctuation is one or two characters packed as `c1 + 256 * c2`, so `<=` is the number `'<' + 256 * '='`. One quirk to remember from Chapter 9: in cc2 source, a backslash in a character constant does not work, so the code says `39` for the single quote and `92` for the backslash.

To see tokens, a throwaway main that prints each one:

```bash
cd ~/lemfs
set +H
cat > lextest.c <<'EOF'
// lextest.c: a throwaway main that prints every token cc3's lexer finds.
// Builds on cc3a.c:  cat cc3a.c lextest.c | ./cc2 > lextest
int main() {
  int m = mem();
  int n = 1;
  int e = m + 679936;
  while (n > 0) {
    n = syscall(0, 0, e, m + 1204224 - e);
    e = e + n;
  }
  set(m, 0, m + 679936);
  set(m, 1, e);
  set(m, 4, 1);
  next(m);
  while (get(m, 2) != 0) {
    errn(m, get(m, 2));
    syscall(1, 2, "  ", 2);
    if (get(m, 2) == 1) syscall(1, 2, m + 4096, len(m + 4096));
    if (get(m, 2) == 2) errn(m, get(m, 3));
    if (get(m, 2) == 3) syscall(1, 2, m + 4096, get(m, 3));
    if (get(m, 2) == 4) {
      poke(m + 4000, get(m, 3) % 256);
      poke(m + 4001, get(m, 3) / 256);
      syscall(1, 2, m + 4000, 1 + (get(m, 3) > 255));
    }
    syscall(1, 2, "\n", 1);
    next(m);
  }
  return 0;
}
EOF
cat > tok.c <<'EOF'
int x = 0x1F; /* hi */
char* s = "hi"; // end
if (a <= b && c->d) { return 'z'; }
EOF
cat cc3a.c lextest.c | ./cc2 > lextest
chmod +x lextest
./lextest < tok.c
```

It prints the token kind, two spaces, then the token:

```text
1  int
1  x
4  =
2  31
4  ;
1  char
4  *
1  s
4  =
3  hi
4  ;
1  if
4  (
1  a
4  <=
1  b
4  &&
1  c
4  ->
1  d
4  )
4  {
1  return
2  122
4  ;
4  }
```

**Checkpoint:** that list, with `0x1F` read as 31, both comments gone, `"hi"` a kind 3, `<=` and `&&` and `->` each one token, and `'z'` the number 122. If cc2 prints `cc2: error` instead, a line was damaged in the paste. cc2 does not say where; try pasting `cc3a.c` again. **Next, §12.3:** types, names, and what an operator turns into.

### §12.3 Types, Names and Operators

The second piece is the part of a compiler that knows what things are. It has the type helpers, the tables of names, and `apply`, which turns one binary operator into instructions. It also contains the pointer arithmetic, the most C-specific thing in the chapter: in `p + 1`, the 1 is scaled by the size of what `p` points to, so an `int*` steps 8 bytes and a `char*` steps 1.

The code generation follows M2-Planet's style: the left operand is pushed, the right one is computed into `rax`, the left comes back in `rbx`, and the operator combines them. Create the file:

```bash
cd ~/lemfs
set +H
cat > cc3b.c <<'EOF'
// ---------------------------------------------------------------- types

int tb(int t) { return t % 64; }               // the base: 1 char, 2 int, 3 unsigned, 4 void
int td(int t) { return t / 64 % 64; }          // how many * it has
int tlv(int t) { return t / 4096; }            // 1 when rax holds the address, not the value
int plain(int t) { return t % 4096; }

int tsize(int t) {                             // bytes in a value of this type
  if (td(t) == 0 && tb(t) == 1) return 1;
  return 8;
}

int psize(int t) {                             // bytes in the thing a pointer of this type points to
  t = plain(t) - 64;
  if (t == 4) return 1;                        // void* steps in bytes
  return tsize(t);
}

int istype(int m) { return isid(m, "int") || isid(m, "char") || isid(m, "unsigned") || isid(m, "void"); }

int parsebase(int m) {                         // int, char, unsigned or void
  int b = 0;
  if (isid(m, "char")) b = 1;
  if (isid(m, "int")) b = 2;
  if (isid(m, "unsigned")) b = 3;
  if (isid(m, "void")) b = 4;
  if (b == 0) die(m, "expected a type (int, char, unsigned, void)");
  next(m);
  if (b == 3 && isid(m, "int")) next(m);       // "unsigned int" is "unsigned"
  return b;
}

int parsestars(int m, int t) {
  while (isp(m, '*')) {
    t = t + 64;
    next(m);
  }
  return t;
}

// ---------------------------------------------------------------- symbols
// Globals are records at m+73728, locals and parameters at m+139264.
// A record: +0 name, +8 type, +16 kind (variables: 0 local, 1 parameter; globals: 0 variable, 1 function),
// +24 index (which frame slot or argument number).

int savename(int m, int s) {                   // copy a name into the pool, return where it went
  int p = get(m, 8);
  int n = len(s) + 1;
  int i = 0;
  if (p + n >= m + 73728) die(m, "out of room for names");
  while (i < n) {
    poke(p + i, peek(s + i));
    i = i + 1;
  }
  set(m, 8, p + n);
  return p;
}

int find(int m, int table, int count, int name) {   // newest first; 0 if there is none
  int i = count;
  while (i > 0) {
    i = i - 1;
    if (same(peekq(table + 32 * i), name)) return table + 32 * i;
  }
  return 0;
}

int addrec(int m, int table, int countslot, int limit, int name, int type, int kind, int index) {
  int n = get(m, countslot);
  int r = table + 32 * n;
  if (n >= limit) die(m, "too many names");
  pokeq(r, name);
  pokeq(r + 8, type);
  pokeq(r + 16, kind);
  pokeq(r + 24, index);
  set(m, countslot, n + 1);
  return r;
}

int newlabel(int m) {
  set(m, 5, get(m, 5) + 1);
  return get(m, 5);
}

int peeknb(int m) {                            // the next byte that is not a blank
  int i = 0;
  while (ahead(m, i) == ' ' || ahead(m, i) == 10 || ahead(m, i) == 9 || ahead(m, i) == 13) i = i + 1;
  return ahead(m, i);
}

// ---------------------------------------------------------------- expressions

int rv(int m, int t) {                         // make sure the value, not its address, is in rax
  if (tlv(t) == 0) return t;
  t = plain(t);
  if (td(t) == 0 && tb(t) == 1) emit(m, "movsx_rax,BYTE_PTR_[rax]\n");
  else emit(m, "mov_rax,[rax]\n");
  return t;
}

int scale(int m, int sz) {                     // rax = rax * sz, for pointer arithmetic
  if (sz > 1) {
    emit(m, "mov_r14, %");
    emitn(m, sz);
    emit(m, "\nmul_r14\n");
  }
  return 0;
}

int level(int m) {                             // binary operator precedence of the token, 0 if none
  int v = get(m, 3);
  if (get(m, 2) != 4) return 0;
  if (v == '|' + 256 * '|') return 1;
  if (v == '&' + 256 * '&') return 2;
  if (v == '|') return 3;
  if (v == '^') return 4;
  if (v == '&') return 5;
  if (v == '=' + 256 * '=' || v == '!' + 256 * '=') return 6;
  if (v == '<' || v == '>' || v == '<' + 256 * '=' || v == '>' + 256 * '=') return 7;
  if (v == '<' + 256 * '<' || v == '>' + 256 * '>') return 8;
  if (v == '+' || v == '-') return 9;
  if (v == '*' || v == '/' || v == '%') return 10;
  return 0;
}

int compare(int m, int v, int unsigned_compare) {   // rbx OP rax, as 0 or 1 in rax
  emit(m, "cmp_rbx,rax\n");
  if (v == '=' + 256 * '=') emit(m, "sete_al\n");
  if (v == '!' + 256 * '=') emit(m, "setne_al\n");
  if (v == '<') {
    if (unsigned_compare) emit(m, "setb_al\n");
    else emit(m, "setl_al\n");
  }
  if (v == '>') {
    if (unsigned_compare) emit(m, "seta_al\n");
    else emit(m, "setg_al\n");
  }
  if (v == '<' + 256 * '=') {
    if (unsigned_compare) emit(m, "setbe_al\n");
    else emit(m, "setle_al\n");
  }
  if (v == '>' + 256 * '=') {
    if (unsigned_compare) emit(m, "setae_al\n");
    else emit(m, "setge_al\n");
  }
  emit(m, "movzx_rax,al\n");
  return 0;
}

int apply(int m, int v, int lt, int rt) {      // left is in rbx, right in rax; returns the result type
  int un = 0;
  int cu = 0;
  int sz;
  if ((tb(lt) == 3 && td(lt) == 0) || (tb(rt) == 3 && td(rt) == 0)) un = 1;
  if (un || td(lt) > 0 || td(rt) > 0) cu = 1;
  if (v == '+') {
    if (td(lt) == 0 && td(rt) > 0) {           // 1 + p: swap so the pointer is on the left
      emit(m, "xchg_rbx,rax\n");
      sz = lt;
      lt = rt;
      rt = sz;
    }
    if (td(lt) > 0) scale(m, psize(lt));
    emit(m, "add_rax,rbx\n");
    if (td(lt) > 0) return lt;
    return 2 + un;
  }
  if (v == '-') {
    if (td(lt) > 0 && td(rt) == 0) scale(m, psize(lt));
    emit(m, "sub_rbx,rax\nmov_rax,rbx\n");
    if (td(lt) > 0 && td(rt) > 0) {            // pointer minus pointer: a count of things
      sz = psize(lt);
      if (sz > 1) {
        emit(m, "cqo\nmov_rbx, %");
        emitn(m, sz);
        emit(m, "\nidiv_rbx\n");
      }
      return 2;
    }
    if (td(lt) > 0) return lt;
    return 2 + un;
  }
  if (v == '*') {
    if (un) emit(m, "mul_rbx\n");
    else emit(m, "imul_rbx\n");
    return 2 + un;
  }
  if (v == '/' || v == '%') {
    emit(m, "xchg_rbx,rax\n");                 // now rax = left, rbx = right
    if (un) emit(m, "xor_edx,edx\ndiv_rbx\n");
    else emit(m, "cqo\nidiv_rbx\n");
    if (v == '%') emit(m, "mov_rax,rdx\n");
    return 2 + un;
  }
  if (v == '&') emit(m, "and_rax,rbx\n");
  if (v == '|') emit(m, "or_rax,rbx\n");
  if (v == '^') emit(m, "xor_rax,rbx\n");
  if (v == '<' + 256 * '<') emit(m, "mov_rcx,rax\nmov_rax,rbx\nsal_rax,cl\n");
  if (v == '>' + 256 * '>') {
    if (tb(lt) == 3) emit(m, "mov_rcx,rax\nmov_rax,rbx\nshr_rax,cl\n");
    else emit(m, "mov_rcx,rax\nmov_rax,rbx\nsar_rax,cl\n");
  }
  if (v == '&' || v == '|' || v == '^' || v == '<' + 256 * '<' || v == '>' + 256 * '>') return 2 + un;
  compare(m, v, cu);
  return 2;
}

int stringlit(int m) {                         // the token is a string: bytes to data, address to rax
  int n = get(m, 12) + 1;
  int i = 0;
  set(m, 12, n);
  set(m, 13, 1);
  emitl(m, ":STRING_", n);
  emit(m, "\n'");
  while (i < get(m, 3)) {
    emithex(m, peek(m + 4096 + i));
    i = i + 1;
  }
  emithex(m, 0);
  emit(m, "'\n");
  set(m, 13, 0);
  emitl(m, "lea_rax,[rip+DWORD] %STRING_", n);
  emit(m, "\n");
  next(m);
  return 64 + 1;                               // char*
}

int variable(int m) {                          // the token is a name used as a value: address to rax
  int r = find(m, m + 139264, get(m, 10), m + 4096);
  if (r) {
    if (peekq(r + 16) == 1) emit(m, "lea_rax,[rbp+DWORD] %-");
    else emit(m, "lea_rax,[r13+DWORD] %-");
    emitn(m, 8 * peekq(r + 24));
    emit(m, "\n");
    next(m);
    return peekq(r + 8) + 4096;
  }
  r = find(m, m + 73728, get(m, 9), m + 4096);
  if (r == 0 || peekq(r + 16) == 1) die(m, "unknown variable");
  emit(m, "lea_rax,[rip+DWORD] %GLOBAL_");
  emit(m, m + 4096);
  emit(m, "\n");
  next(m);
  return peekq(r + 8) + 4096;
}

EOF
cat cc3a.c cc3b.c lextest.c | ./cc2 > /dev/null; echo "cc2 says $?"
```

What to notice:

- **Names.** Every variable is a four-number record in a table. Locals and parameters are searched first and newest first, so an inner name hides an outer one, then globals. A parameter lives at `[rbp - 8*i]` and a local at `[r13 - 8*i]`; `variable` emits the matching `lea`.
- **Pointer scaling.** `scale` multiplies `rax` by the pointee size before an add or subtract. `1 + p` is swapped into `p + 1` first. `p - q` divides by the size at the end. `void*` steps by bytes.
- **Signed or unsigned.** `/`, `%`, `>>`, `*` and the comparisons switch instructions when either side is `unsigned` (or, for comparisons, a pointer): `div` instead of `idiv`, `shr` instead of `sar`, `seta` instead of `setg`.
- **Strings** go to the data buffer as hex bytes ending in `00`, under a label like `:STRING_3`, and the code just loads that address.

**Checkpoint:** `cc2 says 0`. There is still no main for cc3, so that is the whole test: cc2 accepted over 500 lines of C, and every function in them is defined before its first use. **Next, §12.4:** expressions and statements.

### §12.4 Expressions and Statements

The third piece is the heart: `expr`, the one function that parses every expression, and `stmt`, which handles everything that ends in a semicolon or a brace. Three things in it are worth knowing before you read it.

**The calling convention.** This is M2-Planet's, copied exactly. To call `f(a, b)` the caller pushes `rdi`, `rbp` and `r13` to save them, sets `rdi` to the stack pointer, pushes each argument left to right, copies `rdi` into `rbp`, and calls. The callee has no prologue of its own beyond `mov_r13,rsp` and reserving its locals: its first argument is at `[rbp-8]`, its second at `[rbp-16]`, its locals at `[r13-8]` and below, and it returns the value in `rax` with `mov_rsp,r13` and `ret`. Back in the caller, `mov_rsp,rbp` throws the arguments away and the three saved registers come back. It is not the way you would design a calling convention today, but M2libc's hand-written `read` and `write` expect exactly this layout, and that is why cc3 can use them.

**Short-circuit.** `a && b` does not run `b` when `a` is false. The code tests `rax`, jumps over the right side, and the flags from whichever test ran last decide the final 0 or 1.

**The for loop.** In `for (init; test; step) body` the step is written before the body but must run after it, and cc3 reads the source once, front to back. So it emits a jump over the step to the body, and the body ends by jumping back up to the step:

```text
    init
:TOP_n    test; jump to END_n if false; jump to BODY_n
:CONT_n   step; jump to TOP_n
:BODY_n   body; jump to CONT_n
:END_n
```

`continue` jumps to `CONT_n` and `break` to `END_n`, for every kind of loop. Create the file:

```bash
cd ~/lemfs
set +H
cat > cc3c.c <<'EOF'
// One function parses every expression, because cc2 only lets a function call itself.
// prec 0 is assignment, 1..10 are the binary levels from || up to * / %, and 11 is a
// unary expression (the thing an operator's operands are made of).
// It returns the type; the type has the lvalue bit set when rax holds an address.

int expr(int m, int prec) {
  int t;
  int r;
  int n;
  int v;
  int rt;
  if (prec == 0) {
    t = expr(m, 1);
    if (isp(m, '=')) {
      if (tlv(t) == 0) die(m, "can only assign to a variable");
      next(m);
      emit(m, "push_rax\n");
      rv(m, expr(m, 0));
      emit(m, "pop_rbx\n");
      if (td(t) == 0 && tb(t) == 1) emit(m, "mov_[rbx],al\n");
      else emit(m, "mov_[rbx],rax\n");
      return plain(t);
    }
    return t;
  }
  if (prec < 11) {
    t = expr(m, prec + 1);
    while (level(m) == prec) {
      v = get(m, 3);
      t = rv(m, t);
      next(m);
      if (prec == 1 || prec == 2) {            // && and ||: the right side may be skipped
        n = newlabel(m);
        emit(m, "test_rax,rax\n");
        if (prec == 1) emit(m, "jne %SHORT_");
        else emit(m, "je %SHORT_");
        emitn(m, n);
        emit(m, "\n");
        rv(m, expr(m, prec + 1));
        emit(m, "test_rax,rax\n");
        emitl(m, ":SHORT_", n);
        emit(m, "\nsetne_al\nmovzx_rax,al\n");
        t = 2;
      } else {
        emit(m, "push_rax\n");
        rt = rv(m, expr(m, prec + 1));
        emit(m, "pop_rbx\n");
        t = apply(m, v, t, rt);
      }
    }
    return t;
  }
  // ---- prec 11: unary operators, then a primary expression, then [ ] after it
  if (get(m, 2) == 2) {                        // a number
    if (get(m, 3) == 0) emit(m, "xor_eax,eax\n");
    else {
      emit(m, "mov_rax, %");
      emitn(m, get(m, 3));
      emit(m, "\n");
    }
    next(m);
    t = 2;
  } else if (get(m, 2) == 3) {
    t = stringlit(m);
  } else if (isp(m, '(')) {
    next(m);
    if (istype(m)) {                           // a cast
      n = parsebase(m);
      t = parsestars(m, n);
      expect(m, ')');
      rv(m, expr(m, 11));
    } else {
      t = expr(m, 0);
      expect(m, ')');
    }
  } else if (isp(m, '-')) {
    next(m);
    rv(m, expr(m, 11));
    emit(m, "neg_rax\n");
    t = 2;
  } else if (isp(m, '~')) {
    next(m);
    rv(m, expr(m, 11));
    emit(m, "not_rax\n");
    t = 2;
  } else if (isp(m, '!')) {
    next(m);
    rv(m, expr(m, 11));
    emit(m, "test_rax,rax\nsete_al\nmovzx_rax,al\n");
    t = 2;
  } else if (isp(m, '*')) {
    next(m);
    t = rv(m, expr(m, 11));
    if (td(t) == 0) die(m, "* needs a pointer");
    t = t - 64 + 4096;
  } else if (isp(m, '&')) {
    next(m);
    t = expr(m, 11);
    if (tlv(t) == 0) die(m, "& needs a variable");
    t = plain(t) + 64;
  } else if (isid(m, "sizeof")) {
    next(m);
    expect(m, '(');
    n = parsebase(m);
    t = parsestars(m, n);
    expect(m, ')');
    n = 8;
    if (t == 1) n = 1;
    emit(m, "mov_rax, %");
    emitn(m, n);
    emit(m, " # sizeof\n");
    t = 2;
  } else if (get(m, 2) == 1) {
    if (peeknb(m) == '(') {                    // a call: M2-Planet's calling convention
      r = find(m, m + 73728, get(m, 9), m + 4096);
      if (r == 0) r = addrec(m, m + 73728, 9, 2048, savename(m, m + 4096), 2, 1, 0);   // unknown: assume int
      if (peekq(r + 16) != 1) die(m, "that is not a function");
      t = peekq(r + 8);
      next(m);
      next(m);                                 // the name, then the (
      emit(m, "push_rdi\npush_rbp\npush_r13\nmov_rdi,rsp\n");
      while (!isp(m, ')')) {
        rv(m, expr(m, 0));
        emit(m, "push_rax\n");
        if (isp(m, ',')) next(m);
      }
      next(m);
      emit(m, "mov_rbp,rdi\ncall %FUNCTION_");
      emit(m, peekq(r));
      emit(m, "\nmov_rsp,rbp\npop_r13\npop_rbp\npop_rdi\n");
    } else t = variable(m);
  } else die(m, "expected an expression");
  while (isp(m, '[')) {                        // p[i] is *(p + i)
    t = rv(m, t);
    if (td(t) == 0) die(m, "[ ] needs a pointer");
    next(m);
    emit(m, "push_rax\n");
    rv(m, expr(m, 0));
    expect(m, ']');
    emit(m, "pop_rbx\n");
    scale(m, psize(t));
    emit(m, "add_rax,rbx\n");
    t = t - 64 + 4096;
  }
  return t;
}

// ---------------------------------------------------------------- statements
// lp is the label number of the loop we are inside (0 outside any), for break and continue.

int stmt(int m, int lp) {
  int n;
  int t;
  int base;
  int slot;
  int go;
  int nl;
  int ns;
  if (isp(m, '{')) {
    next(m);
    nl = get(m, 10);                           // names and slots declared inside go away at the }
    ns = get(m, 14);
    while (!isp(m, '}')) {
      if (get(m, 2) == 0) die(m, "missing }");
      stmt(m, lp);
    }
    next(m);
    set(m, 10, nl);
    set(m, 14, ns);
    return 0;
  }
  if (isp(m, ';')) {
    next(m);
    return 0;
  }
  if (isid(m, "if")) {
    next(m);
    expect(m, '(');
    rv(m, expr(m, 0));
    expect(m, ')');
    n = newlabel(m);
    emit(m, "test_rax,rax\nje %ELSE_");
    emitn(m, n);
    emit(m, "\n");
    stmt(m, lp);
    emitl(m, "jmp %END_IF_", n);
    emitl(m, "\n:ELSE_", n);
    emit(m, "\n");
    if (isid(m, "else")) {
      next(m);
      stmt(m, lp);
    }
    emitl(m, ":END_IF_", n);
    emit(m, "\n");
    return 0;
  }
  if (isid(m, "while")) {
    next(m);
    n = newlabel(m);
    emitl(m, ":CONT_", n);
    emit(m, "\n");
    expect(m, '(');
    rv(m, expr(m, 0));
    expect(m, ')');
    emitl(m, "test_rax,rax\nje %END_", n);
    emit(m, "\n");
    stmt(m, n);
    emitl(m, "jmp %CONT_", n);
    emitl(m, "\n:END_", n);
    emit(m, "\n");
    return 0;
  }
  if (isid(m, "do")) {
    next(m);
    n = newlabel(m);
    emitl(m, ":DO_", n);
    emit(m, "\n");
    stmt(m, n);
    if (!isid(m, "while")) die(m, "expected while after do");
    next(m);
    emitl(m, ":CONT_", n);
    emit(m, "\n");
    expect(m, '(');
    rv(m, expr(m, 0));
    expect(m, ')');
    expect(m, ';');
    emitl(m, "test_rax,rax\njne %DO_", n);
    emitl(m, "\n:END_", n);
    emit(m, "\n");
    return 0;
  }
  if (isid(m, "for")) {                        // for (init; test; step) body
    next(m);
    n = newlabel(m);
    expect(m, '(');
    if (!isp(m, ';')) rv(m, expr(m, 0));
    expect(m, ';');
    emitl(m, ":TOP_", n);
    emit(m, "\n");
    if (!isp(m, ';')) {
      rv(m, expr(m, 0));
      emitl(m, "test_rax,rax\nje %END_", n);
      emit(m, "\n");
    }
    expect(m, ';');
    emitl(m, "jmp %BODY_", n);               // the step is written before the body but runs after it
    emitl(m, "\n:CONT_", n);
    emit(m, "\n");
    if (!isp(m, ')')) rv(m, expr(m, 0));
    expect(m, ')');
    emitl(m, "jmp %TOP_", n);
    emitl(m, "\n:BODY_", n);
    emit(m, "\n");
    stmt(m, n);
    emitl(m, "jmp %CONT_", n);
    emitl(m, "\n:END_", n);
    emit(m, "\n");
    return 0;
  }
  if (isid(m, "return")) {
    next(m);
    if (!isp(m, ';')) rv(m, expr(m, 0));
    expect(m, ';');
    emit(m, "mov_rsp,r13\nret\n");
    return 0;
  }
  if (isid(m, "break")) {
    if (lp == 0) die(m, "break outside a loop");
    next(m);
    expect(m, ';');
    emitl(m, "jmp %END_", lp);
    emit(m, "\n");
    return 0;
  }
  if (isid(m, "continue")) {
    if (lp == 0) die(m, "continue outside a loop");
    next(m);
    expect(m, ';');
    emitl(m, "jmp %CONT_", lp);
    emit(m, "\n");
    return 0;
  }
  if (istype(m)) {                             // int a, *b = 5, c;
    base = parsebase(m);
    go = 1;
    while (go) {
      t = parsestars(m, base);
      if (get(m, 2) != 1) die(m, "expected a name");
      slot = get(m, 14) + 1;
      set(m, 14, slot);
      if (slot > get(m, 11)) set(m, 11, slot);
      addrec(m, m + 139264, 10, 512, savename(m, m + 4096), t, 0, slot);
      next(m);
      if (isp(m, '=')) {
        next(m);
        rv(m, expr(m, 0));
        emit(m, "lea_rbx,[r13+DWORD] %-");
        emitn(m, 8 * slot);
        emit(m, "\n");
        if (td(t) == 0 && tb(t) == 1) emit(m, "mov_[rbx],al\n");
        else emit(m, "mov_[rbx],rax\n");
      }
      go = 0;
      if (isp(m, ',')) {
        next(m);
        go = 1;
      }
    }
    expect(m, ';');
    return 0;
  }
  rv(m, expr(m, 0));                           // an expression used as a statement
  expect(m, ';');
  return 0;
}
EOF
cat cc3a.c cc3b.c cc3c.c lextest.c | ./cc2 > /dev/null; echo "cc2 says $?"
```

A block `{ ... }` remembers how many names and frame slots were in use when it opened and forgets the new ones at the closing brace. That is all block scope is. A local declared in a loop body reuses the same slot every pass.

**Checkpoint:** `cc2 says 0` again. The compiler is complete except for functions and the entry point. **Next, §12.5:** the last piece, and then we run it.

### §12.5 Functions, Globals and main

The last piece reads a whole top-level declaration. After `type name`, a `(` means a function: read the parameters, and if a `;` follows it was only a prototype, otherwise compile the body. Anything else is a global variable, which becomes a labelled 8-byte slot in the data buffer. The function path is where the frame-size placeholder gets patched: `sub_rsp, %00000000` is written first, eight digits wide so the patch can overwrite it in place, and when the closing brace is reached the real number goes over the zeros.

`main` reads all of standard input (a pipe can hand it over in pieces, so it loops), compiles one declaration at a time, and writes the data buffer at the very end, after all the code.

```bash
cd ~/lemfs
set +H
cat > cc3d.c <<'EOF'
// ---------------------------------------------------------------- functions and globals

int function(int m, int name, int type) {      // we have read  type name  and the token is (
  int np = 0;
  int pb;
  int pt;
  int patch;
  int v;
  int i;
  set(m, 10, 0);                               // a fresh set of local names
  set(m, 14, 0);
  set(m, 11, 0);
  next(m);
  if (isid(m, "void") && peeknb(m) == ')') next(m);
  while (!isp(m, ')')) {
    pb = parsebase(m);
    pt = parsestars(m, pb);
    np = np + 1;
    if (get(m, 2) == 1) {
      addrec(m, m + 139264, 10, 512, savename(m, m + 4096), pt, 1, np);
      next(m);
    }
    if (isp(m, ',')) next(m);
  }
  next(m);
  if (find(m, m + 73728, get(m, 9), name) == 0) addrec(m, m + 73728, 9, 2048, name, type, 1, 0);
  if (isp(m, ';')) {                           // just a prototype
    next(m);
    return 0;
  }
  if (!isp(m, '{')) die(m, "expected { or ;");
  set(m, 6, m + 155648);
  emit(m, ":FUNCTION_");
  emit(m, name);
  emit(m, "\nmov_r13,rsp\nsub_rsp, %");
  patch = get(m, 6);
  emit(m, "00000000\n");                       // the frame size is only known at the end
  stmt(m, 0);
  emit(m, "mov_rsp,r13\nret\n\n");
  v = 8 * get(m, 11);
  i = 7;
  while (i >= 0) {
    poke(patch + i, '0' + v % 10);
    v = v / 10;
    i = i - 1;
  }
  syscall(1, 1, m + 155648, get(m, 6) - (m + 155648));
  return 0;
}

int toplevel(int m) {                          // one declaration: global variables or a function
  int base;
  int t;
  int name;
  int go = 1;
  int neg;
  if (!istype(m)) die(m, "expected a declaration (struct, enum and # lines come in Chapter 13)");
  base = parsebase(m);
  while (go) {
    t = parsestars(m, base);
    if (get(m, 2) != 1) die(m, "expected a name");
    name = savename(m, m + 4096);
    next(m);
    if (isp(m, '(')) {
      function(m, name, t);
      return 0;
    }
    addrec(m, m + 73728, 9, 2048, name, t, 0, 0);
    set(m, 13, 1);
    emit(m, ":GLOBAL_");
    emit(m, name);
    emit(m, "\n");
    if (isp(m, '=')) {
      next(m);
      neg = 0;
      if (isp(m, '-')) {
        neg = 1;
        next(m);
      }
      if (get(m, 2) != 2) die(m, "a global can only start as a number");
      if (neg) emit(m, "%-");
      else emit(m, "%");
      emitn(m, get(m, 3));
      if (neg) emit(m, " %-1\n");
      else emit(m, " %0\n");
      next(m);
    } else emit(m, "NULL\n");
    set(m, 13, 0);
    go = 0;
    if (isp(m, ',')) {
      next(m);
      go = 1;
    }
  }
  expect(m, ';');
  return 0;
}

int main() {
  int m = mem();
  int n = 1;
  int e = m + 679936;
  while (n > 0) {                              // read all of stdin, however many pieces it comes in
    n = syscall(0, 0, e, m + 1204224 - e);
    if (n < 0) die(m, "cannot read the input");
    e = e + n;
  }
  set(m, 0, m + 679936);
  set(m, 1, e);
  set(m, 4, 1);
  set(m, 6, m + 155648);
  set(m, 7, m + 417792);
  set(m, 8, m + 8192);
  next(m);
  while (get(m, 2) != 0) toplevel(m);
  syscall(1, 1, m + 417792, get(m, 7) - (m + 417792));   // the globals and strings go last
  return 0;
}
EOF
cat cc3a.c cc3b.c cc3c.c cc3d.c > cc3.c
./cc2 < cc3.c > cc3
chmod +x cc3
wc -c cc3
sha256sum cc3 | tee -a hashes.txt
printf 'int main() {\n  return x;\n}\n' | ./cc3 ; echo "status=$?"
```

```text
34290 cc3
1f4a795391c33e04a9b01f6dccdf646c7f5803bc098e46b836fc3fbe8886b610  cc3
cc3: line 2: unknown variable
status=1
```

**Checkpoint:** a 34290-byte `cc3` with the hash above, and a compiler that says what is wrong and on which line. It says `line 2` because `x` is on line 2. cc3 is built, but it only writes assembly, and assembly needs a header, a runtime and an assembler before it is a program. **Next, §12.6:** the rest of the toolchain around cc3.

### §12.6 A Header, a Runtime and a First Program

A C program is more than its functions. Something has to start it (`_start`), something has to make system calls for it (`read`, `write`), and the file needs an ELF header. We have all three, in pieces:

- The **header** is Chapter 6's, written as numbers now. It cheats in one place, explained in the file: the size fields hold the program's last address instead of its real length, because our `hex2` cannot subtract two labels yet. Chapter 14 fixes that, and the cheat works because Linux only complains if the program touches the missing part.
- `_start` and `exit` come straight from M2libc's `libc-core.M1`, which you already have from Chapter 10.
- `read`, `write` and `brk` are the three system-call stubs M2libc writes with `asm()`. cc3 cannot read `asm()` until Chapter 13, so for now they are plain assembly in a file of our own, plus a tiny `malloc` that moves the break up and never gives anything back.

```bash
cd ~/lemfs
set +H
cat > elf.M1 <<'EOF'
# elf.M1: the 120 bytes that start every program (the header from Chapter 6, as numbers).
# The two size fields hold &ELF_end, the address of the last byte of the program, which is
# 0x400000 more than the real file size.  Linux does not mind a file shorter than it says,
# as long as the program never touches the missing part.  Chapter 14 does this properly.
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
&ELF_end %0                        # filesz, the shortcut
&ELF_end %0                        # memsz
%4096 %0                           # align
EOF
cat > end.M1 <<'EOF'
# end.M1: the last thing in the file.
:ELF_end
EOF
cat > rt12.M1 <<'EOF'
# rt12.M1: what M2libc writes as asm() in bootstrap.c, as plain assembly, until Chapter 13 teaches cc3 to read asm().
# Arguments sit above the return address; the last argument is the closest.
:FUNCTION_read
mov_rax, %0
lea_rsi,[rsp+DWORD] %16
mov_rsi,[rsi]
lea_rdx,[rsp+DWORD] %8
mov_rdx,[rdx]
lea_rdi,[rsp+DWORD] %24
mov_rdi,[rdi]
syscall
ret

:FUNCTION_write
mov_rax, %1
lea_rsi,[rsp+DWORD] %16
mov_rsi,[rsi]
lea_rdx,[rsp+DWORD] %8
mov_rdx,[rdx]
lea_rdi,[rsp+DWORD] %24
mov_rdi,[rdi]
syscall
ret

:FUNCTION_brk
mov_rax,[rsp+DWORD] %8
push_rax
mov_rax, %12
pop_rbx
mov_rdi,rbx
syscall
ret

# malloc: move the break up by the size and hand back the old break.  Nothing is ever freed.
:FUNCTION_malloc
mov_rax,[rsp+DWORD] %8
push_rax
mov_rax, %12
xor_edi,edi
syscall
mov_rbx,rax
pop_rax
push_rbx
add_rax,rbx
mov_rdi,rax
mov_rax, %12
syscall
pop_rax
ret
EOF
cat > mk3.sh <<'EOF'
# mk3.sh: compile a C file with cc3 and link it with the runtime.   usage: ./mk3.sh prog   (prog.c becomes prog)
d=src/M2libc/amd64
./cc3 < $1.c > $1.M1 || exit 1
cat elf.M1 $d/amd64_defs.M1 $d/libc-core.M1 rt12.M1 $1.M1 end.M1 | ./m1 | ./hex2 > $1
chmod +x $1
EOF
cat > add.c <<'EOF'
int add(int a, int b) { return a + b; }
int main() { return add(3, 4); }
EOF
sh mk3.sh add
./add; echo "status=$?"
cat add.M1
```

```text
status=7
:FUNCTION_add
mov_r13,rsp
sub_rsp, %00000000
lea_rax,[rbp+DWORD] %-8
mov_rax,[rax]
push_rax
lea_rax,[rbp+DWORD] %-16
mov_rax,[rax]
pop_rbx
add_rax,rbx
mov_rsp,r13
ret
mov_rsp,r13
ret

:FUNCTION_main
mov_r13,rsp
sub_rsp, %00000000
push_rdi
push_rbp
push_r13
mov_rdi,rsp
mov_rax, %3
push_rax
mov_rax, %4
push_rax
mov_rbp,rdi
call %FUNCTION_add
mov_rsp,rbp
pop_r13
pop_rbp
pop_rdi
mov_rsp,r13
ret
mov_rsp,r13
ret

```

Read `add` from the top. `lea_rax,[rbp+DWORD] %-8` is the address of the first argument, `mov_rax,[rax]` loads it, `push_rax` parks it. The second argument loads the same way and `pop_rbx` brings the first back, so `add_rax,rbx` adds them. Then `return` writes `mov_rsp,r13` and `ret`, and the function's closing brace writes the same two lines again, which is harmless: the second pair is never reached. In `main` you can see the call sequence from §12.4 around `call %FUNCTION_add`, with `3` and `4` pushed in between. It is not tidy code. It is code a hundred-line compiler can write correctly, which is a better trade right now.

**Checkpoint:** `status=7`, and an assembly listing you can read line by line. **Next, §12.7:** a much harder test.

### §12.7 The Referee

A compiler that compiles `a + b` correctly has not shown much. Operator precedence, negative division, short-circuit order, unsigned arithmetic, pointer scaling and block scope are all places where a compiler can be wrong in a way that only shows on the one line that uses it. So here is a test that prints 58 numbers, one for each of those cases, and a file with the answers.

The answers did not come from cc3. The author compiled the same test with gcc, with `int` widened to 64 bits to match cc3, and ran it. **That is the one use of gcc in this book:** a referee that says what the right answer is. It builds nothing that ends up in LEMFS. The answers are in `expect.txt` below, so you do not need gcc at all.

```bash
cd ~/lemfs
set +H
cat > t4.c <<'EOF'
int pdig(int d) { write(1, "0123456789" + d, 1); return 0; }
int pnum(int v) {
  if (v < 0) {
    write(1, "-", 1);
    v = 0 - v;
  }
  if (v >= 10) pnum(v / 10);
  pdig(v % 10);
  return 0;
}
int show(char* name, int v) {
  int n = 0;
  while (name[n]) n = n + 1;
  write(1, name, n);
  write(1, " = ", 3);
  pnum(v);
  write(1, "\n", 1);
  return 0;
}
int fib(int n) { if (n < 2) return n; return fib(n - 1) + fib(n - 2); }
int g1 = 40;
int g2 = -7;
int g3;
char gc;
unsigned ug = 3000000000;
int sidefx(int x) { g3 = g3 + x; return x; }
int sum3(int a, int b, int c) { return a * 100 + b * 10 + c; }
int ptrs() {
  int* a = malloc(80);
  int i;
  char* s = malloc(16);
  int* q;
  for (i = 0; i < 10; i = i + 1) a[i] = i * i;
  q = a + 3;
  show("a[7]", a[7]);
  show("*q", *q);
  show("q[2]", q[2]);
  show("q-a", q - a);
  q = &a[5];
  *q = 1000;
  show("a[5]", a[5]);
  s[0] = 'A'; s[1] = 300; s[2] = 0 - 1; s[3] = 0;
  show("s0", s[0]);
  show("s1", s[1]);
  show("s2", s[2]);
  show("s2+1", s[2] + 1);
  show("ptrdiff", (s + 3) - s);
  return 0;
}
int main() {
  int a = 17;
  int b = 5;
  int i;
  int k;
  show("add", a + b);
  show("sub", a - b);
  show("mul", a * b);
  show("div", a / b);
  show("mod", a % b);
  show("negdiv", (0 - 17) / 5);
  show("negmod", (0 - 17) % 5);
  show("neg", -a);
  show("not", ~a);
  show("lnot0", !0);
  show("lnot5", !5);
  show("and", a & 6);
  show("or", a | 6);
  show("xor", a ^ 6);
  show("shl", a << 3);
  show("shr", 1000 >> 3);
  show("sar", (0 - 1000) >> 3);
  show("lt", a < b);
  show("le", a <= 17);
  show("gt", a > b);
  show("ge", b >= 6);
  show("eq", a == 17);
  show("ne", a != 17);
  show("negcmp", (0 - 3) < 2);
  show("prec1", 2 + 3 * 4);
  show("prec2", (2 + 3) * 4);
  show("prec3", 1 + 2 << 3);
  show("prec4", 7 & 3 == 3);
  show("land", 5 && 0);
  show("land2", 5 && 9);
  show("lor", 0 || 0);
  show("lor2", 0 || 7);
  g3 = 0;
  k = 0 && sidefx(1);
  k = 1 || sidefx(10);
  k = 1 && sidefx(100);
  k = 0 || sidefx(1000);
  show("shortcircuit", g3);
  show("fib20", fib(20));
  show("g1", g1);
  show("g2", g2);
  gc = 200;
  show("gc", gc);
  show("ug", ug);
  show("ug/7", ug / 7);
  show("ugt", ug > 5);
  show("args", sum3(1, 2, 3));
  show("nested", sum3(sum3(1, 1, 1), 2, sum3(0, 0, 4)));
  k = 0;
  for (i = 0; i < 100; i = i + 1) {
    if (i == 50) break;
    if (i % 2) continue;
    k = k + i;
  }
  show("loop", k);
  i = 0;
  k = 0;
  do {
    k = k + 3;
    i = i + 1;
  } while (i < 7);
  show("dowhile", k);
  k = 1;
  {
    int k2 = 5;
    k = k + k2;
    {
      int k3 = 100;
      k = k + k3;
    }
    {
      int k4 = 1000;
      k = k + k4;
    }
  }
  show("blocks", k);
  show("assign chain", a = b = 9);
  show("sizeof", sizeof(int) * 100 + sizeof(char) * 10 + sizeof(char*));
  show("cast", (char)65 + (int)1);
  ptrs();
  return 0;
}
EOF
sh mk3.sh t4
./t4 > t4.out
wc -l t4.out
sed -n '1,5p;33,38p;53,58p' t4.out
```

```text
58 t4.out
add = 22
sub = 12
mul = 85
div = 3
mod = 2
shortcircuit = 1100
fib20 = 6765
g1 = 40
g2 = -7
gc = -56
ug = 3000000000
a[5] = 1000
s0 = 65
s1 = 44
s2 = -1
s2+1 = 0
ptrdiff = 3
```

Some of those lines are on purpose. `shortcircuit = 1100` means only the second and fourth `sidefx` calls ran. `gc = -56` is a `char` set to 200: it wrapped, as a signed byte does. `ug = 3000000000` is `unsigned`, which does not go negative. `negmod = -2` and `negdiv = -3` round toward zero as C says they must.

The full set of answers, to compare against:

```bash
cd ~/lemfs
set +H
cat > expect.txt <<'EOF'
add = 22
sub = 12
mul = 85
div = 3
mod = 2
negdiv = -3
negmod = -2
neg = -17
not = -18
lnot0 = 1
lnot5 = 0
and = 0
or = 23
xor = 23
shl = 136
shr = 125
sar = -125
lt = 0
le = 1
gt = 1
ge = 0
eq = 1
ne = 0
negcmp = 1
prec1 = 14
prec2 = 20
prec3 = 24
prec4 = 1
land = 0
land2 = 1
lor = 0
lor2 = 1
shortcircuit = 1100
fib20 = 6765
g1 = 40
g2 = -7
gc = -56
ug = 3000000000
ug/7 = 428571428
ugt = 1
args = 123
nested = 11124
loop = 600
dowhile = 21
blocks = 1106
assign chain = 9
sizeof = 818
cast = 66
a[7] = 49
*q = 9
q[2] = 25
q-a = 3
a[5] = 1000
s0 = 65
s1 = 44
s2 = -1
s2+1 = 0
ptrdiff = 3
EOF
diff t4.out expect.txt && echo SAME
```

**Checkpoint:** `SAME`. If a line differs, the name on it tells you which feature to look at: `shr` and `sar` are the shift code in `apply`, `q-a` is pointer subtraction, `blocks` is scope. **Next, §12.8:** what we have and what comes next.

### §12.8 What We Have, and Where It Stops

You now own a C compiler that you can read start to finish, and it passes a test that was checked against gcc. Its limits, so none of them surprise you later:

- Input up to 512 KiB, one function up to 256 KiB of assembly, strings up to about 3000 bytes, 2048 global names, 512 live local names. Past any of these it stops with a message instead of producing something wrong.
- No arrays, no structs, no function pointers, no `?:`, `++`, `--` or `+=`. A global can start only as a number.
- Plain `unsigned` is 8 bytes like `int`. There is no `unsigned char` and no `short`.
- It trusts you about types: it will not warn when you add a pointer to a pointer. M2-Planet's source is the program we need it to compile, and that source is well-behaved.

The next job is to close the gap between this and M2-Planet's source. Chapter 13 teaches cc3 the features the census found, `struct` with `->`, `enum`, the three kinds of `#` line, `goto`, and `asm()`, and then points it at the real thing: all 9242 lines of the pile from Chapter 10.

**Checkpoint for the chapter:** `cc3` is 34290 bytes with the hash in §12.5, `t4` prints 58 lines identical to `expect.txt`, and `hashes.txt` has one more line than it did. **Next, Chapter 13:** a compiler that can compile its own relatives.
