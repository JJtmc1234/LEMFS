---
title: "Chapter 13: Teaching cc3 the Pile's Dialect"
slug: 16-ch13-teaching-cc3-the-pile-s-dialect
kind: chapter
order: 16
part: 2
---

# Chapter 13: Teaching cc3 the Pile's Dialect

cc3 from Chapter 12 is a real compiler, but it only speaks the C we wrote it in. The program we eventually want it to build, M2-Planet, is 9242 lines of a slightly bigger dialect. This chapter closes the gap, and the checkpoint is a good one: cc3 swallows the whole pile and produces the same list of functions and globals as the real M2-Planet.

### §13.1 What the Pile Needs

We found out by feeding `m2.c` to cc3 and fixing every error message, in order. Here is the list, so you do not have to rediscover it:

| Feature | Where the pile uses it | What cc3 does |
| --- | --- | --- |
| `#define NAME 123`, `#include`, `#ifndef` | everywhere | a separate little program, `cpp3`, runs first |
| `struct name { ... };`, `p->field`, `sizeof(struct name)` | the token and type lists | a table of structs and a table of fields |
| `enum { A, B = 5 };` | token kinds | constants stored as global records of kind 2 |
| `goto` and `name:` | error paths | labels named `GOTO_function_name` |
| `asm("..." "...");` | M2libc's read, write, brk and exit | each string becomes one line of assembly |
| `FILE`, `long` | M2libc | both are just `int` |
| `FUNCTION f` parameters, `f();` | M2-Planet's recursive-descent helpers | a bare function name is its address; calling a variable uses `call_rax` |

Still not supported, because the pile never asks: `typedef`, `static`, `const`, floats, `switch`, initialised arrays. If you hit one, cc3 tells you the line.

**The honest limit of the preprocessor:** `cpp3` only understands `#define NAME number`. Every other directive is dropped, including `#ifndef` and `#endif`, so a header included twice would be a problem. The pile is a single file with the includes already pasted in, so it is not.

### §13.2 cpp3: A Preprocessor in 150 Lines

We could have put `#define` inside cc3, but a stage that reads C and writes C is easy to test on its own. `cpp3` copies strings, character constants and comments untouched, drops every `#` line (remembering `#define NAME number` first), swaps remembered names for their numbers, and keeps every line as a line, so cc3's error messages still point at the right place.

```sh
cd ~/lemfs
set +H
cat > cpp3.c <<'EOF'
// cpp3.c: the preprocessor cc3 needs, as a separate little program.  C on stdin, C on stdout.
//   #define NAME 123     remembers a number; later uses of NAME become 123
//   any other # line     (#include, #ifndef, #endif, #define NAME with no value) is dropped
// Strings, character constants and comments are copied untouched, and every line stays a line,
// so cc3's error messages still point at the right place.
//
// Scratch memory at m:  m+0 input position  m+8 input end  m+16 output end  m+24 macro count
//   m+32 at the start of a line?  m+40 inside a /* comment?
//   m+4096 macro table, 64 records of 64 bytes (name at +0, value at +32)
//   m+65536 input (512 KiB)    m+589824 output (up to 900 KiB)

int cur(int m) {
  if (peekq(m) >= peekq(m + 8)) return 0;
  return peek(peekq(m));
}

int ahead(int m, int n) {
  if (peekq(m) + n >= peekq(m + 8)) return 0;
  return peek(peekq(m) + n);
}

int adv(int m) {
  pokeq(m, peekq(m) + 1);
  return 0;
}

int put(int m, int c) {
  poke(peekq(m + 16), c);
  pokeq(m + 16, peekq(m + 16) + 1);
  return 0;
}

int copy(int m) {                              // copy one input byte through
  put(m, cur(m));
  adv(m);
  return 0;
}

int same(int a, int b) {
  int i = 0;
  while (peek(a + i) == peek(b + i)) {
    if (peek(a + i) == 0) return 1;
    i = i + 1;
  }
  return 0;
}

int isalpha(int c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_'; }
int isdigit(int c) { return c >= '0' && c <= '9'; }

int blanks(int m) {                            // skip spaces and tabs, not newlines
  while (cur(m) == ' ' || cur(m) == 9) adv(m);
  return 0;
}

int word(int m, int dest) {                    // read letters, digits and _ into dest, zero-ended
  int n = 0;
  while (isalpha(cur(m)) || isdigit(cur(m))) {
    poke(dest + n, cur(m));
    n = n + 1;
    adv(m);
  }
  poke(dest + n, 0);
  return n;
}

int directive(int m) {                         // we are at a # that starts a line
  int k = peekq(m + 24);
  int rec = m + 4096 + 64 * k;
  adv(m);
  blanks(m);
  word(m, m + 3000);
  if (same(m + 3000, "define")) {
    blanks(m);
    word(m, rec);
    blanks(m);
    if (isdigit(cur(m)) && k < 63) {           // only #define NAME number is kept
      word(m, rec + 32);
      pokeq(m + 24, k + 1);
    }
  }
  while (cur(m) != 10 && cur(m) != 0) adv(m);  // the rest of the line is dropped
  return 0;
}

int lookup(int m, int name) {                  // the macro's value, or 0
  int i = 0;
  while (i < peekq(m + 24)) {
    if (same(m + 4096 + 64 * i, name)) return m + 4096 + 64 * i + 32;
    i = i + 1;
  }
  return 0;
}

int main() {
  int m = mem();
  int n = 1;
  int e = m + 65536;
  int c;
  int v;
  int i;
  while (n > 0) {
    n = syscall(0, 0, e, m + 589824 - e);
    e = e + n;
  }
  pokeq(m, m + 65536);
  pokeq(m + 8, e);
  pokeq(m + 16, m + 589824);
  pokeq(m + 24, 0);
  pokeq(m + 32, 1);
  while (cur(m)) {
    c = cur(m);
    if (peekq(m + 40)) {                       // inside /* ... */
      if (c == '*' && ahead(m, 1) == '/') {
        copy(m);
        pokeq(m + 40, 0);
      }
      if (c == 10) pokeq(m + 32, 1);
      copy(m);
    } else if (c == '#' && peekq(m + 32)) {
      directive(m);
    } else if (c == '/' && ahead(m, 1) == '*') {
      copy(m);
      copy(m);
      pokeq(m + 40, 1);
      pokeq(m + 32, 0);
    } else if (c == '/' && ahead(m, 1) == '/') {
      while (cur(m) != 10 && cur(m) != 0) copy(m);
    } else if (c == 34 || c == 39) {           // a string or character constant: copy to the closing quote
      copy(m);
      while (cur(m) != c && cur(m) != 0) {
        if (cur(m) == 92) copy(m);
        copy(m);
      }
      copy(m);
      pokeq(m + 32, 0);
    } else if (isalpha(c)) {
      word(m, m + 3100);
      v = lookup(m, m + 3100);
      i = 0;
      if (v == 0) v = m + 3100;
      while (peek(v + i)) {
        put(m, peek(v + i));
        i = i + 1;
      }
      pokeq(m + 32, 0);
    } else {
      if (c == 10) pokeq(m + 32, 1);
      else if (c != ' ' && c != 9) pokeq(m + 32, 0);
      copy(m);
    }
  }
  syscall(1, 1, m + 589824, peekq(m + 16) - (m + 589824));
  return 0;
}
EOF
./cc2 < cpp3.c > cpp3 && chmod +x cpp3
wc -c cpp3 | tee -a hashes.txt
sha256sum cpp3 | tee -a hashes.txt
```

**Checkpoint:** `5438 cpp3`, and the hash `c0683d4c1f38300f126bef8fd4799a14dcb9ea1a3837eabecbb98e97f56697dc`. Quick sanity check: `printf '#define N 7\nint x = N; // N stays here\nchar* s = "N";\n' | ./cpp3` prints the `7` for the real use, and leaves the `N` in the comment and the string alone. **Next, §13.3:** the type code learns about structs.

### §13.3 cc3b.c Again: Structs, Function Names, FUNCTION

`cc3a.c` (the lexer) does not change. `cc3b.c` does, in five places:

- **`tsize`** asks the struct table for a size when the base type is 8 or more (a struct's base is `8 + its number`).
- **`savename` moved up** above `istype`, because the new `structref` calls it. cc2 cannot call a function that is defined later in the file, and it reports that as a bare `cc2: error` with no line number. Finding this one took bisecting the file by deleting lines, and I would like those minutes back.
- **`structref`** finds a struct's record by name, or starts a new one with size -1 ("declared, body not seen yet"). That is what lets `struct node* next;` appear inside `struct node`.
- **`istype` and `parsebase`** accept `struct name`, `FILE`, `long` and `FUNCTION`. The last three are just `int` as far as cc3 is concerned.
- **`variable`** has two new cases: a function's name used as a value becomes its address (`lea_rax,[rip+DWORD] %FUNCTION_name`), and an enum constant becomes `mov_rax, %value`.

The tables, all inside the scratch memory: struct records at `m+512` (32 bytes each: name, size, member count, first member), member records at `m+1204224` (32 bytes each: name, type, offset, struct number). Every member takes 8 bytes, which is wasteful for a `char`, but it keeps `->` trivial and the pile does not care.

```sh
cd ~/lemfs
set +H
cat > cc3b.c <<'EOF'
// ---------------------------------------------------------------- types

int tb(int t) { return t % 64; }               // the base: 1 char, 2 int, 3 unsigned, 4 void
int td(int t) { return t / 64 % 64; }          // how many * it has
int tlv(int t) { return t / 4096; }            // 1 when rax holds the address, not the value
int plain(int t) { return t % 4096; }

int tsize(int t) {                             // bytes in a value of this type
  if (td(t) == 0 && tb(t) >= 8) return peekq(mem() + 512 + 32 * (tb(t) - 8) + 8);   // a struct: from its record
  if (td(t) == 0 && tb(t) == 1) return 1;
  return 8;
}

int psize(int t) {                             // bytes in the thing a pointer of this type points to
  t = plain(t) - 64;
  if (t == 4) return 1;                        // void* steps in bytes
  return tsize(t);
}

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

int istype(int m) {
  return isid(m, "int") || isid(m, "char") || isid(m, "unsigned") || isid(m, "void") || isid(m, "struct") || isid(m, "FILE") || isid(m, "long") || isid(m, "FUNCTION");
}

int structref(int m) {                         // the token is a struct's name: find or start its record
  int i = 0;
  int r;
  if (get(m, 2) != 1) die(m, "expected a struct name");
  while (i < get(m, 15)) {
    if (same(peekq(m + 512 + 32 * i), m + 4096)) {
      next(m);
      return 8 + i;
    }
    i = i + 1;
  }
  if (i >= 55) die(m, "too many structs");
  r = m + 512 + 32 * i;
  pokeq(r, savename(m, m + 4096));
  pokeq(r + 8, 0 - 1);                         // size -1 until the { } body has been read
  pokeq(r + 16, 0);
  pokeq(r + 24, 0);
  set(m, 15, i + 1);
  next(m);
  return 8 + i;
}

int parsebase(int m) {                         // int, char, unsigned, void, FILE or struct name
  int b = 0;
  if (isid(m, "char")) b = 1;
  if (isid(m, "int")) b = 2;
  if (isid(m, "FILE")) b = 2;                  // M2libc's FILE* is only a number
  if (isid(m, "long")) b = 2;                  // and long is as long as int already is
  if (isid(m, "FUNCTION")) b = 2;              // a function pointer is a number too
  if (isid(m, "unsigned")) b = 3;
  if (isid(m, "void")) b = 4;
  if (isid(m, "struct")) {
    next(m);
    return structref(m);
  }
  if (b == 0) die(m, "expected a type (int, char, unsigned, void, struct)");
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
// A record: +0 name, +8 type, +16 kind (variables: 0 local, 1 parameter; globals: 0 variable, 1 function,
// 2 enum constant), +24 index (which frame slot or argument number; for an enum constant, its value).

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

int findfield(int m, int sidx, int name) {      // a member of struct number sidx; 0 if it has none
  int r = m + 512 + 32 * sidx;
  int i = peekq(r + 24);
  int end = i + peekq(r + 16);
  while (i < end) {
    if (same(peekq(m + 1204224 + 32 * i), name)) return m + 1204224 + 32 * i;
    i = i + 1;
  }
  return 0;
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
  if (r && peekq(r + 16) == 1) {               // a function's name used as a value is its address
    emit(m, "lea_rax,[rip+DWORD] %FUNCTION_");
    emit(m, peekq(r));
    emit(m, "\n");
    next(m);
    return 2;
  }
  if (r == 0) die(m, "unknown variable");
  if (peekq(r + 16) == 2) {                    // an enum constant: just a number
    emit(m, "mov_rax, %");
    emitn(m, peekq(r + 24));
    emit(m, "\n");
    next(m);
    return 2;
  }
  emit(m, "lea_rax,[rip+DWORD] %GLOBAL_");
  emit(m, m + 4096);
  emit(m, "\n");
  next(m);
  return peekq(r + 8) + 4096;
}
EOF
wc -c cc3b.c | tee -a hashes.txt
```

**Checkpoint:** `wc` should say a little over 9.5 thousand bytes (the exact count depends on the comments you keep, and the final check is the hash in §13.5). **Next, §13.4:** `cc3c.c`, where `->`, `asm`, `goto` and calls through a variable go in.

### §13.4 cc3c.c Again: Arrows, asm, goto, Calls Through Variables

The expression and statement code gains five things:

- **`sizeof(struct name)`** uses `tsize`, and refuses a struct whose body has not been read.
- **`p[i]` and `p->member`** in the postfix loop. `->` adds the member's offset to the pointer and marks the result as an lvalue of the member's type.
- **`asm("line" "line");`** writes each string as one line of M1 assembly, straight into the output. This is how M2libc defines `read`, `write`, `brk` and `exit` in C files.
- **`goto name;` and `name:`** become `jmp %GOTO_function_name` and `:GOTO_function_name`. The function name is kept in slot 17.
- **Calling a variable.** If the name before `(` is a local, a parameter or a global *variable*, the call loads its value first and pushes it under the usual frame, and `call_rax` makes the call. Because the pushed pointer sits just above the three saved registers, after `mov_rbp,rdi` it is at `rbp+24`, and the cleanup pops it into `rbx` where it does no harm. If this part makes you squint, same: it is the ugliest twelve lines in the compiler, and the t6 test in §13.6 is what keeps it honest.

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
    n = tsize(t);
    if (n < 0) die(m, "sizeof a struct that is not defined yet");
    emit(m, "mov_rax, %");
    emitn(m, n);
    emit(m, " # sizeof\n");
    t = 2;
  } else if (get(m, 2) == 1) {
    if (peeknb(m) == '(') {                    // a call: M2-Planet's calling convention
      r = find(m, m + 139264, get(m, 10), m + 4096);
      v = 0;
      if (r) v = 1;                            // a local or parameter being called: a function pointer
      if (r == 0) r = find(m, m + 73728, get(m, 9), m + 4096);
      if (r && peekq(r + 16) == 0) v = 1;      // so is a global variable
      if (r == 0) r = addrec(m, m + 73728, 9, 2048, savename(m, m + 4096), 2, 1, 0);   // unknown: assume int
      t = peekq(r + 8);
      if (v) {                                 // load the pointer first and keep it under the frame
        rv(m, variable(m));
        emit(m, "push_rax\n");
        t = 2;
      } else next(m);
      next(m);                                 // the name, then the (
      emit(m, "push_rdi\npush_rbp\npush_r13\nmov_rdi,rsp\n");
      while (!isp(m, ')')) {
        rv(m, expr(m, 0));
        emit(m, "push_rax\n");
        if (isp(m, ',')) next(m);
      }
      next(m);
      if (v) {                                 // the pointer we pushed first is 24 bytes above rbp: past r13, rbp, rdi
        emit(m, "mov_rbp,rdi\nlea_rax,[rbp+DWORD] %24\nmov_rax,[rax]\ncall_rax\n");
        emit(m, "mov_rsp,rbp\npop_r13\npop_rbp\npop_rdi\npop_rbx\n");
      } else {
        emit(m, "mov_rbp,rdi\ncall %FUNCTION_");
        emit(m, peekq(r));
        emit(m, "\nmov_rsp,rbp\npop_r13\npop_rbp\npop_rdi\n");
      }
    } else t = variable(m);
  } else die(m, "expected an expression");
  while (isp(m, '[') || isp(m, '-' + 256 * '>')) {
    t = rv(m, t);
    if (td(t) == 0) die(m, "[ ] and -> need a pointer");
    if (isp(m, '[')) {                         // p[i] is *(p + i)
      next(m);
      emit(m, "push_rax\n");
      rv(m, expr(m, 0));
      expect(m, ']');
      emit(m, "pop_rbx\n");
      scale(m, psize(t));
      emit(m, "add_rax,rbx\n");
      t = t - 64 + 4096;
    } else {                                   // p->name: add the member's offset to the pointer
      if (td(t) != 1 || tb(t) < 8) die(m, "-> needs a pointer to a struct");
      next(m);
      if (get(m, 2) != 1) die(m, "expected a member name");
      r = findfield(m, tb(t) - 8, m + 4096);
      if (r == 0) die(m, "that struct has no such member");
      n = peekq(r + 16);
      if (n) {
        emit(m, "add_rax, %");
        emitn(m, n);
        emit(m, "\n");
      }
      t = peekq(r + 8) + 4096;
      next(m);
    }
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
  if (isid(m, "asm")) {                        // asm("line" "line" ...);  each string is a line of assembly
    next(m);
    expect(m, '(');
    while (get(m, 2) == 3) {
      n = 0;
      while (n < get(m, 3)) {
        out(m, peek(m + 4096 + n));
        n = n + 1;
      }
      out(m, 10);
      next(m);
    }
    expect(m, ')');
    expect(m, ';');
    return 0;
  }
  if (isid(m, "goto")) {                       // goto name;  the label is GOTO_function_name
    next(m);
    if (get(m, 2) != 1) die(m, "expected a label name");
    emit(m, "jmp %GOTO_");
    emit(m, get(m, 17));
    emit(m, "_");
    emit(m, m + 4096);
    emit(m, "\n");
    next(m);
    expect(m, ';');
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
  if (get(m, 2) == 1 && peeknb(m) == ':') {    // name:  a label for goto
    emit(m, ":GOTO_");
    emit(m, get(m, 17));
    emit(m, "_");
    emit(m, m + 4096);
    emit(m, "\n");
    next(m);
    next(m);
    return 0;
  }
  rv(m, expr(m, 0));                           // an expression used as a statement
  expect(m, ';');
  return 0;
}
EOF
wc -c cc3c.c | tee -a hashes.txt
```

**Checkpoint:** `10522 cc3c.c`. **Next, §13.5:** `cc3d.c` declares structs and enums, and then we can build.

### §13.5 cc3d.c Again, and the New cc3

The top level learns three new declarations: `struct name { ... };`, `struct name;` and `enum [name] { A, B = 5 };`. Functions learn one new trick: a function whose body is only `asm(...)` gets no frame at all, just `:FUNCTION_name`, the lines, and `ret`. That is exactly what M2libc's `read`, `write`, `brk` and `exit` look like.

```sh
cd ~/lemfs
set +H
cat > cc3d.c <<'EOF'
// ---------------------------------------------------------------- functions and globals

int startsasm(int m) {                         // does the next word begin with asm?
  int i = 0;
  while (ahead(m, i) == ' ' || ahead(m, i) == 10 || ahead(m, i) == 9 || ahead(m, i) == 13) i = i + 1;
  if (ahead(m, i) != 'a' || ahead(m, i + 1) != 's' || ahead(m, i + 2) != 'm') return 0;
  return !(isalpha(ahead(m, i + 3)) || isdigit(ahead(m, i + 3)));
}

int function(int m, int name, int type) {      // we have read  type name  and the token is (
  int np = 0;
  int pb;
  int pt;
  int patch;
  int v;
  int i;
  int n;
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
  set(m, 17, name);                            // goto labels are named after the function
  emit(m, ":FUNCTION_");
  emit(m, name);
  if (startsasm(m)) {                          // a function that is only asm(): no frame, just the lines and a ret
    emit(m, "\n");
    next(m);
    stmt(m, 0);
    expect(m, '}');
    emit(m, "ret\n\n");
    syscall(1, 1, m + 155648, get(m, 6) - (m + 155648));
    return 0;
  }
  emit(m, "\nmov_r13,rsp\nsub_rsp, %0x");
  patch = get(m, 6);
  emit(m, "00000000\n");                       // the frame size is only known at the end
  stmt(m, 0);
  emit(m, "mov_rsp,r13\nret\n\n");
  v = 8 * get(m, 11);
  i = 7;
  while (i >= 0) {                             // as hex digits: a leading 0 would make the real M1 read octal
    n = v % 16;
    if (n < 10) poke(patch + i, '0' + n);
    else poke(patch + i, 'a' + n - 10);
    v = v / 16;
    i = i - 1;
  }
  syscall(1, 1, m + 155648, get(m, 6) - (m + 155648));
  return 0;
}

int structbody(int m, int sidx) {              // struct name { type member; ... };  every member takes 8 bytes
  int r = m + 512 + 32 * sidx;
  int first = get(m, 16);
  int n = 0;
  int base;
  int t;
  int f;
  int go;
  if (peekq(r + 8) >= 0) die(m, "that struct is already defined");
  next(m);
  while (!isp(m, '}')) {
    base = parsebase(m);
    go = 1;
    while (go) {
      t = parsestars(m, base);
      if (get(m, 2) != 1) die(m, "expected a member name");
      if (first + n >= 1024) die(m, "too many struct members");
      f = m + 1204224 + 32 * (first + n);
      pokeq(f, savename(m, m + 4096));
      pokeq(f + 8, t);
      pokeq(f + 16, 8 * n);
      pokeq(f + 24, sidx);
      n = n + 1;
      next(m);
      go = 0;
      if (isp(m, ',')) {
        next(m);
        go = 1;
      }
    }
    expect(m, ';');
  }
  next(m);
  pokeq(r + 8, 8 * n);
  pokeq(r + 16, n);
  pokeq(r + 24, first);
  set(m, 16, first + n);
  return 0;
}

int enumdecl(int m) {                          // enum [name] { A, B = 5, C };  each name becomes a constant
  int v = 0;
  int neg;
  int name;
  next(m);
  if (get(m, 2) == 1) next(m);
  expect(m, '{');
  while (!isp(m, '}')) {
    if (get(m, 2) != 1) die(m, "expected a name in the enum");
    name = savename(m, m + 4096);
    next(m);
    if (isp(m, '=')) {
      next(m);
      neg = 0;
      if (isp(m, '-')) {
        neg = 1;
        next(m);
      }
      if (get(m, 2) != 2) die(m, "an enum value has to be a number");
      v = get(m, 3);
      if (neg) v = 0 - v;
      next(m);
    }
    addrec(m, m + 73728, 9, 2048, name, 2, 2, v);
    v = v + 1;
    if (isp(m, ',')) next(m);
  }
  next(m);
  expect(m, ';');
  return 0;
}

int toplevel(int m) {                          // one declaration: global variables, a function, a struct or an enum
  int base;
  int t;
  int name;
  int go = 1;
  int neg;
  if (isid(m, "enum")) {
    enumdecl(m);
    return 0;
  }
  if (!istype(m)) die(m, "expected a declaration");
  base = parsebase(m);
  if (tb(base) >= 8 && isp(m, '{')) {          // struct name { ... };
    structbody(m, tb(base) - 8);
    expect(m, ';');
    return 0;
  }
  if (isp(m, ';')) {                           // struct name;
    next(m);
    return 0;
  }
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
wc -c cc3d.c | tee -a hashes.txt
```

Now the build. We keep the Chapter 12 compiler as `cc3.12`, so if something is wrong we can fall back to a compiler that works. Note that the heredocs (the pasted blocks that write files) above overwrote your Chapter 12 `cc3b.c`, `cc3c.c` and `cc3d.c`; the old binary is the only copy of that work you need.

```sh
cd ~/lemfs
mv cc3 cc3.12
cat cc3a.c cc3b.c cc3c.c cc3d.c > cc3.c
./cc2 < cc3.c > cc3 && chmod +x cc3
wc -c cc3 | tee -a hashes.txt
sha256sum cc3 | tee -a hashes.txt
```

**Checkpoint:** `43056 cc3` and `5fa7651478c7d1603deb71631ffc706cf3c18dcb24e9437af408d56841b18659`. Different? Compare `wc -c` on each of the four `.c` files with the numbers above (`cc3a.c` is still 8331, `cc3b.c` is 9531, `cc3c.c` 10522, `cc3d.c` 5934), and look in the one that is off. **Next, §13.6:** tests.

### §13.6 Three Tests: Old, New, and Pointy

First a new build script, because programs now go through `cpp3` before `cc3`. It is `mk13.sh`, a new name so your Chapter 12 `mk3.sh` still works with `cc3.12`. Then the old Chapter 12 test (`t4`, 58 lines of everything cc3 already did), then `t5` (structs, enums, `goto`, `#define`) and `t6` (function pointers).

```sh
cd ~/lemfs
set +H
cat > mk13.sh <<'EOF'
# mk13.sh: preprocess and compile a C file with cc3, and link it with the runtime.
#   usage: sh mk13.sh prog      (prog.c becomes prog)
d=src/M2libc/amd64
./cpp3 < $1.c | ./cc3 > $1.M1 || exit 1
cat elf.M1 $d/amd64_defs.M1 $d/libc-core.M1 rt12.M1 $1.M1 end.M1 | ./m1 | ./hex2 > $1
chmod +x $1
EOF
cat > t5.c <<'EOF'
#define TRUE 1
#define FALSE 0
struct node {
  struct node* next;
  int value;
  char* name;
  char tag;
};
struct pair { int a; int b; };
enum { RED, GREEN = 5, BLUE, NEG = -3 };
enum color { CYAN = 10, MAGENTA };
struct node* head;
int pdig(int d) { write(1, "0123456789" + d, 1); return 0; }
int pnum(int v) {
  if (v < 0) { write(1, "-", 1); v = 0 - v; }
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
struct node* push(struct node* list, int v, char* name) {
  struct node* n = malloc(sizeof(struct node));
  n->next = list;
  n->value = v;
  n->name = name;
  n->tag = 'x';
  return n;
}
int sum(struct node* n) {
  int s = 0;
  while (n != 0) {
    s = s + n->value;
    n = n->next;
  }
  return s;
}
int count(struct node* n) {
  int c = 0;
reset:
  if (n == 0) goto done;
  c = c + 1;
  n = n->next;
  goto reset;
done:
  return c;
}
int main() {
  struct pair* p = malloc(sizeof(struct pair));
  head = 0;
  head = push(head, 10, "ten");
  head = push(head, 20, "twenty");
  head = push(head, 30, "thirty");
  show("sum", sum(head));
  show("count", count(head));
  show("first", head->value);
  show("second", head->next->value);
  show("tag", head->next->next->tag);
  show("namelen", head->next->name[2]);
  p->a = 7;
  p->b = p->a * 6;
  show("pair", p->a * 100 + p->b);
  show("sizeof node", sizeof(struct node));
  show("sizeof pair", sizeof(struct pair));
  show("enums", RED * 1000 + GREEN * 100 + BLUE * 10);
  show("neg", NEG);
  show("cyan", CYAN + MAGENTA);
  show("true", TRUE + FALSE);
  show("ptrtype", head->next == head->next->next->next);
  return 0;
}
EOF
cat > t5.expect <<'EOF'
sum = 60
count = 3
first = 30
second = 20
tag = 120
namelen = 101
pair = 742
sizeof node = 32
sizeof pair = 16
enums = 560
neg = -3
cyan = 21
true = 1
ptrtype = 0
EOF
cat > t6.c <<'EOF'
// t6.c - function pointers, the way M2-Planet uses them
int pdig(int d) { write(1, "0123456789" + d, 1); return 0; }
int pnum(int v) { if (v > 9) pnum(v / 10); pdig(v - (v / 10) * 10); return 0; }
int twice(int x) { return x + x; }
int square(int x) { return x * x; }
int apply(FUNCTION f, int v) { return f(v); }
int global_f;
int main() {
  FUNCTION g;
  g = square;
  global_f = twice;
  pnum(apply(twice, 21)); write(1, "\n", 1);
  pnum(apply(g, 9)); write(1, "\n", 1);
  pnum(global_f(5)); write(1, "\n", 1);
  return 0;
}
EOF
printf '42\n81\n10\n' > t6.expect
sh mk13.sh t4 && ./t4 | diff - expect.txt && echo T4SAME
sh mk13.sh t5 && ./t5 | diff - t5.expect && echo T5SAME
sh mk13.sh t6 && ./t6 | diff - t6.expect && echo T6SAME
```

**Checkpoint:** `T4SAME`, `T5SAME`, `T6SAME`. T4 says nothing we had got broken, T5 says the new declarations work, and T6 says a function can be passed around like a number and called later, which is the whole trick behind the pile's recursive-descent parser (a parser built from one function per grammar rule). On the author's machine the same T5 program, compiled by gcc as a referee, printed the same fourteen lines; gcc was the judge, never the builder. You do not need gcc to follow along. If a test fails, the first line that differs tells you which feature: `sizeof` lines are the struct table, `enums`/`neg` are enums, `count` is `goto`.

**Next, §13.7:** the real test.

### §13.7 Feeding It the Pile

`m2.c` is the M2-Planet source with every `#include` already pasted in: 9242 lines, sha256 `e0d58ad949825b2a4962119d7378f4f2abbd68eddd4c8baa51f4f319c8a24374`. We run it through `cpp3` and `cc3` and keep the assembly.

```sh
cd ~/lemfs
sha256sum src/m2.c
./cpp3 < src/m2.c | ./cc3 > m2.M1; echo "cc3 exit status: $?"
wc -c m2.M1
grep -c '^:FUNCTION_' m2.M1
grep -c '^:GLOBAL_' m2.M1
sha256sum m2.M1 | tee -a hashes.txt
```

**Checkpoint:** status `0`, `1044680 m2.M1`, `245` functions, `64` globals, and the hash `362e419d0739848dcb745c8e910f5438a7f959a9851677220a1f7c5565b20933`. If you want to be thorough: the real M2-Planet, built by gcc on the author's machine as a reference (you cannot repeat this without gcc, and you do not need to), lists exactly the same 245 `:FUNCTION_` names and 64 `:GLOBAL_` names. The byte sizes differ (the real one is about 2.3 MB because it writes a comment above every function), and our code is not instruction-for-instruction identical, which is fine: the test of a compiler is what the compiled program does, and that test is next chapter.

If cc3 stops with `cc3: line N: ...`, you have a typo somewhere in the listings; `sed -n Np src/m2.c` shows the pile's line, but the error is usually in how you typed cc3b.c, cc3c.c or cc3d.c, and the `wc -c` numbers from §13.5 point at which one.

### §13.8 What We Have, and Where It Stops

We have a compiler that turns the entire M2-Planet source into assembly that M1 can digest. What we do not have is a way to *assemble* that much assembly: `m1` from Chapter 11 reads at most 512 KiB and `hex2` at most 64 KiB, and the output for the pile is over a megabyte. So the pile compiles, but the result cannot be linked yet.

Our cc3 also takes some shortcuts that the pile allows and a general C program would not: every struct member is 8 bytes, `long` is just `int`, there are no initialised arrays, and `static`, `const` and `typedef` are missing. We keep a list; when a later chapter needs one, it gets added then.

**Next, Chapter 14:** big `m1` and `hex2`, written in the C that cc3 now speaks, assembled by cc3 itself. Then we link M2-Planet, run it on its own source, and compare what it prints with what we just made. That is the moment the C compiler stops being ours and becomes theirs.
