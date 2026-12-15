---
title: "Chapter 7: A First Compiler"
slug: 10-ch07-a-first-compiler
kind: chapter
order: 10
part: 1
---

# Chapter 7: A First Compiler

Until now, every program in this book has been something we spelled out instruction by instruction, even if the instructions had names. This chapter crosses a line. `cc0` reads a program written in a sliver of C, and writes out the machine code for it. You type `6 * 7` and you get a program that computes it.

Be honest about the size of the sliver. `cc0` accepts exactly one shape of program:

```text
int main() { return EXPR; }
```

where `EXPR` is whole numbers, `+ - * / %`, unary minus and parentheses, with the usual precedence. That is not C. It is the first thing that deserves to be called a compiler, and it's the smallest one that still has the three ideas every bigger one is made of: reading tokens, recognising structure, and generating code. Chapter 8 grows it.

**Host dependency removed in this chapter:** working out a program's arithmetic by hand and writing it down as machine code.

### §7.1 How cc0 Thinks

`cc0` is a recursive-descent parser. That's a fancy name for three small functions that call each other, one per level of precedence:

| Function | Recognises | Why it is separate |
| --- | --- | --- |
| `expr` | `term`, then any number of `+ term` or `- term` | `+` and `-` bind loosest |
| `term` | `factor`, then any number of `* factor`, `/ factor` or `% factor` | `*`, `/` and `%` bind tighter |
| `factor` | a number, or `( expr )`, or `- factor` | the tightest: a single value |

The trick that makes `1 + 2 * 3` come out as 7 is just that `expr` calls `term` for each operand, so a `*` is consumed before `expr` ever sees the `+` it sits beside. Parentheses are `factor` calling `expr` again, which is the recursion in "recursive descent".

The code it writes is for a stack machine. Every piece of the expression leaves exactly one value on the machine stack. A number pushes itself. A binary operator pops two values, combines them and pushes the result:

| Piece | Bytes emitted | In words |
| --- | --- | --- |
| number `n` | `68` + 4 bytes of `n` | `push n` |
| `+` | `59 58 01 c8 50` | pop rcx, pop rax, add eax,ecx, push rax |
| `-` | `59 58 29 c8 50` | same with sub |
| `*` | `59 58 0f af c1 50` | same with imul |
| `/` | `59 58 99 f7 f9 50` | pop, pop, cdq, idiv ecx, push rax |
| `%` | `59 58 99 f7 f9 89 d0 50` | same, then take the remainder from edx |
| unary `-` | `58 f7 d8 50` | pop rax, neg eax, push rax |
| end of program | `5f b8 3c 00 00 00 0f 05` | pop rdi, `exit(rdi)` |

That's slow, ugly code, and it is the easiest code there is to get right. Faster compilers keep values in registers. We have no interest in speed yet.

Every compiled program starts with the same 120-byte ELF header as our earlier programs, with the file size patched in once the code is written, which is the arithmetic that Chapter 6's `hello` made you count by hand.

**Checkpoint:** without running anything, you can write down the stack-machine steps for `1 + 2 * 3`. They're `push 1`, `push 2`, `push 3`, `mul`, `add`, then exit. The multiplication happens first because `term` finishes it before `expr` gets back control.

**Next, §7.2:** write `cc0`, in `M0`.

### §7.2 Writing cc0

This is the biggest program in the book so far, and the first one where the `M0` vocabulary earns its keep. The first 77 lines are `DEFINE`s: names for the bytes we use. After that, the program reads almost like assembly, and the labels are words. Read the `main` section first, then `expr`, `term` and `factor`, in that order, because that is the order they were thought of.

```text
cd ~/lemfs
set +H
cat > cc0.m0 <<'EOF'
# cc0: our first compiler.  Reads a tiny C program on stdin, writes an ELF executable on stdout.
#
#   int main() { return EXPR; }
#
# where EXPR is whole numbers, + - * / %, unary minus and parentheses, with the usual precedence.
# The compiled program computes EXPR and exits with it (the shell sees the low 8 bits).
# Method: recursive descent.  Every piece of the expression leaves its value on the machine stack.
#
# Memory map:  0x40a000 input (64 KiB)    0x41a000 output (64 KiB)

# ---- our instruction vocabulary: names for bytes
DEFINE call            e8
DEFINE jmp             e9
DEFINE jmp_s           eb
DEFINE je              0f84
DEFINE jb              0f82
DEFINE ja              0f87
DEFINE jne             0f85
DEFINE je_s            74
DEFINE jae_s           73
DEFINE ja_s            77
DEFINE jle_s           7e
DEFINE ret             c3
DEFINE syscall         0f05
DEFINE stosb           aa
DEFINE stosd           ab
DEFINE rep_movsb       f3a4
DEFINE push_rsi        56
DEFINE pop_rsi         5e
DEFINE inc_rsi         48ffc6
DEFINE inc_rbx         48ffc3
DEFINE inc_rdx         48ffc2
DEFINE xor_eax_eax     31c0
DEFINE xor_ecx_ecx     31c9
DEFINE xor_edi_edi     31ff
DEFINE mov_esi_ebp     89ee
DEFINE mov_esi_edx     89d6
DEFINE mov_ebx_eax     89c3
DEFINE mov_eax_ebx     89d8
DEFINE mov_eax_edi     89f8
DEFINE mov_edx_eax     89c2
DEFINE mov_al_at_rsi   8a06
DEFINE mov_al_at_rbx   8a03
DEFINE mov_cl_at_rsi   8a0e
DEFINE movzx_ecx_at_rdx 0fb60a
DEFINE cmp_al_at_rsi   3a06
DEFINE cmp_rsi_rbp     4839ee
DEFINE cmp_al          3c
DEFINE test_al_al      84c0
DEFINE test_rax_rax    4885c0
DEFINE add_ebp_eax     01c5
DEFINE add_eax_ecx     01c8
DEFINE imul_eax_eax_10 6bc00a
DEFINE sub_cl_0x30     80e930
DEFINE cmp_cl_9        80f909
DEFINE sub_eax         2d
DEFINE mov_al          b0
DEFINE mov_eax_imm     b8
DEFINE mov_ebx_imm     bb
DEFINE mov_ecx_imm     b9
DEFINE mov_edx_imm     ba
DEFINE mov_esi_imm     be
DEFINE mov_edi_imm     bf
DEFINE mov_ebp_imm     bd
DEFINE store_eax_at    890425
# ---- four-byte numbers (little-endian)
DEFINE IN              00a04000
DEFINE OUT             00a04100
DEFINE OUT_FILESZ      60a04100
DEFINE OUT_MEMSZ       68a04100
DEFINE SYS_write       01000000
DEFINE SYS_exit        3c000000
DEFINE STDOUT          01000000
DEFINE STDERR          02000000
DEFINE HEADER_LEN      78000000
DEFINE ERROR_LEN       0b000000

# ---- the ELF header of cc0 itself (64 + 56 bytes)
7f454c46 02010100 00000000 00000000
0200 3e00 01000000
&_start 00000000                   # entry point
4000000000000000                   # phoff 64
0000000000000000                   # shoff
00000000                           # flags
4000 3800 0100 4000 0000 0000      # ehsize phentsize phnum shentsize shnum shstrndx
01000000 07000000                  # PT_LOAD, read+write+execute
0000000000000000                   # offset
0000400000000000                   # vaddr
0000400000000000                   # paddr
8603000000000000                   # filesz = 902 (build once, wc -c, patch, build again)
00b0020000000000                   # memsz 0x2b000
0010000000000000                   # align

# ---- main: read the source, write the header, compile, patch the sizes, write the program
:_start
mov_ebp_imm IN                     # ebp = end of input so far
:read_loop
xor_eax_eax                        # read
xor_edi_edi                        # fd 0
mov_esi_ebp
mov_edx_imm 00100000               # 4 KiB at a time
syscall
test_rax_rax
jle_s !read_done
add_ebp_eax
jmp_s !read_loop
:read_done
mov_edi_imm OUT                    # edi = where the program is being written
mov_esi_imm &header_template
mov_ecx_imm HEADER_LEN
rep_movsb                          # copy the 120-byte header; edi is now just past it
mov_esi_imm IN                     # esi = where we read the source
mov_ebx_imm &s_int    call %match
mov_ebx_imm &s_main   call %match
mov_ebx_imm &s_lparen call %match
mov_ebx_imm &s_rparen call %match
mov_ebx_imm &s_lbrace call %match
mov_ebx_imm &s_return call %match
call %expr
mov_ebx_imm &s_semi   call %match
mov_ebx_imm &s_rbrace call %match
mov_edx_imm &seq_exit call %emit_seq    # the program ends with exit(result)
mov_eax_edi
sub_eax OUT                        # eax = total length of the program
store_eax_at OUT_FILESZ            # patch p_filesz
store_eax_at OUT_MEMSZ             # patch p_memsz
mov_edx_eax
mov_eax_imm SYS_write
mov_edi_imm STDOUT
mov_esi_imm OUT
syscall
xor_edi_edi
mov_eax_imm SYS_exit
syscall

# ---- expr: term { (+|-) term }
:expr
call %term
:expr_loop
call %skip_ws
mov_al_at_rsi
cmp_al 2b   je %expr_add
cmp_al 2d   je %expr_sub
ret
:expr_add
inc_rsi
call %term
mov_edx_imm &seq_add   call %emit_seq
jmp %expr_loop
:expr_sub
inc_rsi
call %term
mov_edx_imm &seq_sub   call %emit_seq
jmp %expr_loop

# ---- term: factor { (*|/|%) factor }
:term
call %factor
:term_loop
call %skip_ws
mov_al_at_rsi
cmp_al 2a   je %term_mul
cmp_al 2f   je %term_div
cmp_al 25   je %term_mod
ret
:term_mul
inc_rsi
call %factor
mov_edx_imm &seq_mul   call %emit_seq
jmp %term_loop
:term_div
inc_rsi
call %factor
mov_edx_imm &seq_div   call %emit_seq
jmp %term_loop
:term_mod
inc_rsi
call %factor
mov_edx_imm &seq_mod   call %emit_seq
jmp %term_loop

# ---- factor: number | ( expr ) | - factor
:factor
call %skip_ws
mov_al_at_rsi
cmp_al 28   je %factor_paren
cmp_al 2d   je %factor_neg
cmp_al 30   jb %error              # below '0'
cmp_al 39   ja %error              # above '9'
xor_eax_eax                        # eax = the number so far
:number_loop
xor_ecx_ecx
mov_cl_at_rsi
sub_cl_0x30
cmp_cl_9
ja_s !number_done                  # not a digit: the number is complete
imul_eax_eax_10
add_eax_ecx
inc_rsi
jmp_s !number_loop
:number_done
mov_ebx_eax
mov_al 68   stosb                  # push imm32
mov_eax_ebx stosd                  #   ...and its four bytes
ret
:factor_paren
inc_rsi
call %expr
mov_ebx_imm &s_rparen call %match
ret
:factor_neg
inc_rsi
call %factor
mov_edx_imm &seq_neg   call %emit_seq
ret

# ---- emit_seq: copy the length-prefixed byte string at edx to the output
:emit_seq
movzx_ecx_at_rdx                   # ecx = its length
inc_rdx
push_rsi                           # esi belongs to the parser: borrow it
mov_esi_edx
rep_movsb
pop_rsi
ret

# ---- skip_ws: move esi over spaces and newlines
:skip_ws
cmp_rsi_rbp
jae_s !skip_ws_end
mov_al_at_rsi
cmp_al 21
jae_s !skip_ws_end
inc_rsi
jmp_s !skip_ws
:skip_ws_end
ret

# ---- match: skip whitespace, then the input must continue with the zero-ended text at ebx
:match
call %skip_ws
:match_loop
mov_al_at_rbx
test_al_al
je_s !match_done
cmp_al_at_rsi
jne %error
inc_rbx
inc_rsi
jmp_s !match_loop
:match_done
ret

# ---- error: print the text cc0: error on stderr and exit 1
:error
mov_eax_imm SYS_write
mov_edi_imm STDERR
mov_esi_imm &error_text
mov_edx_imm ERROR_LEN
syscall
mov_edi_imm 01000000
mov_eax_imm SYS_exit
syscall

# ---- data: code for each operation, each preceded by its length
:seq_add   05 59 58 01c8 50                  # pop rcx ; pop rax ; add eax,ecx ; push rax
:seq_sub   05 59 58 29c8 50                  # pop rcx ; pop rax ; sub eax,ecx ; push rax
:seq_mul   06 59 58 0fafc1 50                # pop rcx ; pop rax ; imul eax,ecx ; push rax
:seq_div   06 59 58 99 f7f9 50               # pop rcx ; pop rax ; cdq ; idiv ecx ; push rax
:seq_mod   08 59 58 99 f7f9 89d0 50          # ...same, then mov eax,edx (the remainder)
:seq_neg   04 58 f7d8 50                     # pop rax ; neg eax ; push rax
:seq_exit  08 5f b8 3c000000 0f05            # pop rdi ; mov eax,60 ; syscall

# ---- data: the words we expect, each ended by a zero
:s_int     "int" 00
:s_main    "main" 00
:s_lparen  "(" 00
:s_rparen  ")" 00
:s_lbrace  "{" 00
:s_return  "return" 00
:s_semi    ";" 00
:s_rbrace  "}" 00
:error_text "cc0: error" 0a

# ---- data: the 120-byte header that every compiled program starts with
:header_template
7f454c46 02010100 00000000 00000000
0200 3e00 01000000
7800400000000000                   # entry 0x400078
4000000000000000                   # phoff 64
0000000000000000                   # shoff
00000000                           # flags
4000 3800 0100 4000 0000 0000      # ehsize phentsize phnum shentsize shnum shstrndx
01000000 05000000                  # PT_LOAD, read+execute
0000000000000000                   # offset
0000400000000000                   # vaddr
0000400000000000                   # paddr
0000000000000000                   # filesz (patched in)
0000000000000000                   # memsz (patched in)
0010000000000000                   # align
EOF
```

Then build it with the pipeline you now own:

```bash
cd ~/lemfs
./m0 < cc0.m0 | ./hex2 > cc0
chmod +x cc0
wc -c cc0
sha256sum cc0 | tee -a hashes.txt
```

`wc` should say 902 and the hash should be `fddaa9e3b18cbbb8741447523588224c7a8db536f0403609b4c536aefe1a1f9a`. If `wc` disagrees with the `filesz` line, patch the line (as in Chapter 6) and build again.

Some of it is worth pointing at. `emit_seq` borrows `esi`, the input pointer, and puts it back, because `rep movsb` copies from `esi` to `edi`. The `match` helper is what makes `int main() {` a rule and not a suggestion: it skips whitespace and then insists on the exact text. And `factor` turns the digits `4`, `2` into the number 42 the way you did it in primary school: multiply what you have by ten, add the new digit. All compilers do that, and all of them get it right on the first day.

**Checkpoint:** `~/lemfs/cc0` is 902 bytes with the hash above.

**Next, §7.3:** make it compile something, and read what it wrote.

### §7.3 Compile Something

```bash
cd ~/lemfs
printf 'int main() { return 6 * 7; }\n' | ./cc0 > prog
chmod +x prog
./prog; echo "status=$?"
wc -c prog
objdump -D -b binary -m i386:x86-64 -M intel --start-address=0x78 prog | tail -n +8
```

The status should be 42. `prog` is 144 bytes: 120 of header and 24 of code. The disassembly is the whole program, and it is exactly the table from §7.1:

```text
  78:  68 06 00 00 00   push 0x6
  7d:  68 07 00 00 00   push 0x7
  82:  59               pop rcx
  83:  58               pop rax
  84:  0f af c1         imul eax,ecx
  87:  50               push rax
  88:  5f               pop rdi
  89:  b8 3c 00 00 00   mov eax,0x3c
  8e:  0f 05            syscall
```

Try a few that exercise precedence, parentheses, unary minus and bad input:

```bash
cd ~/lemfs
printf 'int main() { return (1 + 2) * 3 - 4; }\n' | ./cc0 > prog && ./prog; echo "status=$?"
printf 'int main() { return -3 + 10 / 3 %% 2; }\n' | ./cc0 > prog && ./prog; echo "status=$?"
printf 'int main() { return 6 * ; }\n' | ./cc0 > prog; echo "status=$?"
printf 'int main() { return 1 / 0; }\n' | ./cc0 > prog && ./prog; echo "status=$?"
```

You should see 5, then 254, then `cc0: error` with status 1, then a crash with status 136. The second one is the interesting one: `-3 + 10 / 3 % 2` is `-3 + ((10 / 3) % 2)`, which is `-3 + (3 % 2)`, which is `-2`. The shell shows the low 8 bits of that, 254. The last one divides by zero in the compiled program, not in the compiler: `cc0` doesn't evaluate anything, it only writes code, so the CPU is the one that complains, and 136 is 128 plus signal 8.

Finally, the point of the book: do it inside LEMFS.

```bash
cd ~/lemfs
. ./env.sh
cp cc0 $LEMFS/bin/
printf 'int main() { return (1 + 2) * 14; }\n' | chroot $LEMFS /bin/cc0 > $LEMFS/bin/answer
chmod +x $LEMFS/bin/answer
chroot $LEMFS /bin/answer; echo "status=$?"
```

The status is 42. A program was written, compiled and run inside a tree that has no compiler, no shell and no `ls`, by tools we typed ourselves.

#### What I tested, and what it doesn't do

While writing the chapter I ran 400 random expressions through `cc0` and compared each result against a separate calculator that follows the C rules (32-bit wraparound, division truncating toward zero). They all agreed. That calculator isn't part of your build chain, and it is a reason to trust the numbers, not a replacement for your own checks.

- One shape of program only. No variables, no other statements, no functions but `main`.
- Numbers are whole and below 2^31. Bigger ones wrap quietly.
- Division by zero crashes the compiled program, as you saw.
- Anything after the final `}` is ignored.
- Input and output are 64 KiB each, and nothing is bounds-checked.

**Checkpoint:** `cc0` compiles `6 * 7` into a 144-byte program that exits with 42, rejects broken programs with status 1, and works inside `$LEMFS`.

**Host dependency removed:** working out a program's arithmetic by hand. From here on, if the arithmetic is wrong, it's `cc0`'s fault, and `cc0` is ours.

**Next, Chapter 8:** a bigger C. Variables, more than one statement, functions and `if`/`while`, so that `cc0` stops being a calculator and starts being the compiler the next stage can be built with. See the roadmap below.
