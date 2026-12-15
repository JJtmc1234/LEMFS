---
title: "Chapter 6: Names for Bytes"
slug: 08-ch06-names-for-bytes
kind: chapter
order: 8
part: 1
---

# Chapter 6: Names for Bytes

Look at `hello.hex2` from Chapter 5. It works, and it is unreadable: `bb 03 00 00 00` could be anything. This chapter writes `M0`, a macro layer (a macro is a nickname that gets swapped for longer text) that sits in front of `hex2`. It lets you give names to byte strings (`mov_ebx` instead of `bb`), write text as text (`"Hello"` instead of `48 65 6c 6c 6f`), and still use all the labels from Chapter 5. The output of `M0` is `hex2` source, so the pipeline is `m0 < prog.m0 | hex2 > prog`.

Be clear about what this is. `M0` is not an assembler that knows x86. It knows nothing about instructions. It only knows how to substitute one string for another. The vocabulary (`mov_ebx`, `syscall`, `jnz`) is something we write ourselves with `DEFINE`, one line at a time. That's the honest version of an assembler, and it is also exactly how the real bootstrap does it.

**Host dependency removed in this chapter:** raw hex as the only way to spell a program.

### §6.1 What M0 Does

| You write | `M0` writes |
| --- | --- |
| `# comment` | nothing. The rest of the line is skipped. |
| `DEFINE name value` | nothing. From now on `name` stands for `value`. The value is one token of hex digits. |
| `name` (a defined macro) | its value |
| `"text"` | each byte of the text as two hex digits. No terminating zero is added. |
| `:x`, `!x`, `%x`, `&x` | the same thing, unchanged. `hex2` deals with these. |
| `4a 0f05` (hex digits) | the same thing, checked |
| anything else | `M0: error` on stderr, status 1 |

For example, these three lines:

```text
DEFINE nop 90
nop nop 41
"Hi" 0a
```

become `90 90 41 4869 0a`, which `hex2` turns into five bytes. `M0` is a single pass. It reads a token, decides what it is and writes the answer. It never looks ahead, and that has consequences you should know:

- A macro must be defined before it's used.
- A macro's value is one token. It can't contain spaces and it can't contain another macro. Values are checked when they are used, not when they are defined.
- Plain hex words have to be an even number of digits. A word that is neither a macro nor hex is an error, which catches a misspelled `mov_eax` before it turns into silent garbage.
- A string can't contain a double quote and has no escapes. Use hex for a newline (`0a`).
- Names are compared in full, as in `hex2`. If a name is defined twice, the first definition wins.
- Memory limits are the same as `hex2`: 64 KiB in, 64 KiB out, 4096 macros, no bounds checks.

**Checkpoint:** you can say what `abc ab abc` becomes after `DEFINE ab 11` and `DEFINE abc 22`. It's `22 11 22`, because the names are compared in full and not by prefix.

**Next, §6.2:** write `M0`, in `hex2`, with real label names for the first time.

### §6.2 Writing M0

This is the first program in the book written in `hex2`. You'll notice the labels have words in them. That's the entire point of Chapter 5, finally visible. Two conventions: `%name` is a near jump or call, `!name` a short jump, and `&name` an absolute address.

```text
cd ~/lemfs
set +H
cat > m0.hex2 <<'EOF'
# m0: a macro layer in front of hex2.  Reads M0 text on stdin, writes hex2 text on stdout.
#   # comment            skipped to the end of the line
#   DEFINE name value    from now on, name stands for value (value is ONE token of hex digits)
#   "text"               the bytes of text, as hex digits (no NUL added; quotes can't be inside)
#   :x  !x  %x  &x       labels and references pass through to hex2 untouched
#   name                 a defined macro: its value is written out
#   4a 0f05 ...          anything else must be hex digits, an even number of them, or it is an error
# Memory map:  0x401000 count   0x402000 macro table (4096 x 8 bytes: pointer to name, pointer to value)
#              0x40a000 input   0x41a000 output (both 64 KiB)

# ELF header (64 bytes)
7f 45 4c 46 02 01 01 00 00 00 00 00 00 00 00 00
02 00  3e 00  01 00 00 00
&_start 00 00 00 00                               # entry point
40 00 00 00 00 00 00 00                           # phoff 64
00 00 00 00 00 00 00 00                           # shoff
00 00 00 00                                       # flags
40 00  38 00  01 00  40 00 00 00 00 00            # ehsize phentsize phnum shentsize shnum shstrndx
# Program header (56 bytes)
01 00 00 00  07 00 00 00                          # PT_LOAD, read+write+execute
00 00 00 00 00 00 00 00                           # offset
00 00 40 00 00 00 00 00                           # vaddr
00 00 40 00 00 00 00 00                           # paddr
a5 02 00 00 00 00 00 00                           # filesz = 677
00 b0 02 00 00 00 00 00                           # memsz = 0x2b000
00 10 00 00 00 00 00 00                           # align

# ---- main: read all of stdin, translate, write the result
:_start
bd 00 a0 40 00            # mov ebp, 0x40a000        ebp = end of input so far
:read_loop
31 c0                     # xor eax, eax             read
31 ff                     # xor edi, edi             fd 0
89 ee                     # mov esi, ebp
ba 00 10 00 00            # mov edx, 0x1000
0f 05                     # syscall
48 85 c0                  # test rax, rax
7e !read_done             # jle read_done
01 c5                     # add ebp, eax
eb !read_loop             # jmp read_loop
:read_done
e8 %process               # call process
89 fa                     # mov edx, edi
81 ea 00 a0 41 00         # sub edx, 0x41a000        edx = output length
b8 01 00 00 00            # mov eax, 1               write
bf 01 00 00 00            # mov edi, 1               fd 1
be 00 a0 41 00            # mov esi, 0x41a000
0f 05                     # syscall
31 ff                     # xor edi, edi
b8 3c 00 00 00            # mov eax, 60              exit(0)
0f 05                     # syscall

# ---- process: one token at a time.  esi = input, edi = output, ebp = end of input.
:process
be 00 a0 40 00            # mov esi, 0x40a000
bf 00 a0 41 00            # mov edi, 0x41a000
:next_token
48 39 ee                  # cmp rsi, rbp
0f 83 %finish             # jae finish
31 c0                     # xor eax, eax
ac                        # lodsb
3c 21                     # cmp al, 0x21
72 !next_token            # jb next_token            whitespace: skip it
3c 23  0f 84 %skip_comment    # '#'
3c 22  0f 84 %string          # '"'
3c 3a  74 !pass               # ':'
3c 21  74 !pass               # '!'
3c 25  74 !pass               # '%'
3c 26  74 !pass               # '&'
48 ff ce                  # dec rsi                  a word: back up to its first character
e9 %word                  # jmp word
:pass
48 ff ce                  # dec rsi                  label or reference: copy it unchanged
e8 %copy_token            # call copy_token
e9 %next_token            # jmp next_token

:skip_comment
48 39 ee                  # cmp rsi, rbp
0f 83 %finish             # jae finish
ac                        # lodsb
3c 0a                     # cmp al, 10
75 !skip_comment          # jne skip_comment
e9 %next_token            # jmp next_token

# "text": write each byte as two hex digits, then a space
:string
48 39 ee                  # cmp rsi, rbp
0f 83 %error              # jae error                no closing quote
31 c0                     # xor eax, eax
ac                        # lodsb
3c 22                     # cmp al, 0x22 (the double quote)
74 !string_end            # je string_end
e8 %hex_byte              # call hex_byte
eb !string                # jmp string
:string_end
b0 20                     # mov al, ' '
aa                        # stosb
e9 %next_token            # jmp next_token

# a word: DEFINE, a macro, or plain hex digits
:word
81 3e 44 45 46 49         # cmp dword [rsi], 'DEFI'
75 !not_define            # jne not_define
66 81 7e 04 4e 45         # cmp word [rsi+4], 'NE'
75 !not_define            # jne not_define
80 7e 06 21               # cmp byte [rsi+6], 0x21
73 !not_define            # jae not_define           longer than DEFINE, so it is some other word
48 83 c6 06               # add rsi, 6
8b 04 25 00 10 40 00      # mov eax, [0x401000]      eax = macros so far
8d 14 c5 00 20 40 00      # lea edx, [rax*8+0x402000]   edx = the new table entry
ff c0                     # inc eax
89 04 25 00 10 40 00      # mov [0x401000], eax
e8 %skip_space            # call skip_space
89 32                     # mov [rdx], esi           pointer to the name
e8 %skip_token            # call skip_token
e8 %skip_space            # call skip_space
89 72 04                  # mov [rdx+4], esi         pointer to the value
e8 %skip_token            # call skip_token
e9 %next_token            # jmp next_token
:not_define
e8 %find_macro            # call find_macro          ZF set = found, eax = pointer to its value
75 !raw_word              # jnz raw_word
50                        # push rax                 keep the value pointer safe
e8 %skip_token            # call skip_token          step over the name in the input
58                        # pop rax
56                        # push rsi                 remember where we are
89 c6                     # mov esi, eax             now read the value instead
e8 %copy_hex_token        # call copy_hex_token
5e                        # pop rsi
e9 %next_token            # jmp next_token
:raw_word
e8 %copy_hex_token        # call copy_hex_token
e9 %next_token            # jmp next_token
:finish
c3                        # ret

# ---- skip_space / skip_token: move rsi over whitespace / over a token
:skip_space
48 39 ee                  # cmp rsi, rbp
73 !skip_space_end        # jae skip_space_end
8a 06                     # mov al, [rsi]
3c 21                     # cmp al, 0x21
73 !skip_space_end        # jae skip_space_end
48 ff c6                  # inc rsi
eb !skip_space            # jmp skip_space
:skip_space_end
c3                        # ret
:skip_token
8a 06                     # mov al, [rsi]
3c 21                     # cmp al, 0x21
72 !skip_token_end        # jb skip_token_end
48 ff c6                  # inc rsi
eb !skip_token            # jmp skip_token
:skip_token_end
c3                        # ret

# ---- copy_token: copy a token as it is, then a space
:copy_token
8a 06                     # mov al, [rsi]
3c 21                     # cmp al, 0x21
72 !copy_token_end        # jb copy_token_end
48 ff c6                  # inc rsi
aa                        # stosb
eb !copy_token            # jmp copy_token
:copy_token_end
b0 20                     # mov al, ' '
aa                        # stosb
c3                        # ret

# ---- copy_hex_token: like copy_token, but every character must be a hex digit and there must be an even number
:copy_hex_token
31 c9                     # xor ecx, ecx             ecx counts the digits
:hex_loop
31 c0                     # xor eax, eax
8a 06                     # mov al, [rsi]
3c 21                     # cmp al, 0x21
72 !hex_end               # jb hex_end
48 ff c6                  # inc rsi
ff c1                     # inc ecx
88 c3                     # mov bl, al               keep the character
2c 30  3c 09  76 !hex_ok  # sub al, '0'    ; cmp al, 9 ; jbe hex_ok
2c 11  3c 05  76 !hex_ok  # sub al, 'A'-'0'; cmp al, 5 ; jbe hex_ok
2c 20  3c 05              # sub al, 'a'-'A'; cmp al, 5
0f 87 %error              # ja error                 not a hex digit
:hex_ok
88 d8                     # mov al, bl
aa                        # stosb
eb !hex_loop              # jmp hex_loop
:hex_end
f6 c1 01                  # test cl, 1
0f 85 %error              # jnz error                odd number of digits
b0 20                     # mov al, ' '
aa                        # stosb
c3                        # ret

# ---- hex_byte: write al as two hex digits.  emit_nibble: write al (0..15) as one.
:hex_byte
50                        # push rax
c0 e8 04                  # shr al, 4
e8 %emit_nibble           # call emit_nibble
58                        # pop rax
24 0f                     # and al, 0x0f
e8 %emit_nibble           # call emit_nibble
c3                        # ret
:emit_nibble
3c 0a                     # cmp al, 10
72 02                     # jb +2
04 27                     # add al, 0x27             'a' - '0' - 10
04 30                     # add al, '0'
aa                        # stosb
c3                        # ret

# ---- find_macro: is the name at rsi in the table?  Found: eax = pointer to value, ZF set.
:find_macro
57                        # push rdi
8b 0c 25 00 10 40 00      # mov ecx, [0x401000]      ecx = entries left to try
ba 00 20 40 00            # mov edx, 0x402000        edx = entry to try
:find_next
85 c9                     # test ecx, ecx
74 !find_none             # jz find_none
8b 3a                     # mov edi, [rdx]           edi = that entry's name
56                        # push rsi
:find_cmp
ac                        # lodsb
3c 21  73 02  30 c0       # if al < 0x21: al = 0
8a 27                     # mov ah, [rdi]
48 ff c7                  # inc rdi
80 fc 21  73 02  30 e4    # if ah < 0x21: ah = 0
38 e0                     # cmp al, ah
75 !find_differ           # jne find_differ
84 c0                     # test al, al
75 !find_cmp              # jnz find_cmp
5e                        # pop rsi
8b 42 04                  # mov eax, [rdx+4]         the value pointer
5f                        # pop rdi
31 c9                     # xor ecx, ecx             ZF set
c3                        # ret
:find_differ
5e                        # pop rsi
83 c2 08                  # add edx, 8
ff c9                     # dec ecx
eb !find_next             # jmp find_next
:find_none
5f                        # pop rdi
31 c0                     # xor eax, eax
83 c9 01                  # or ecx, 1                ZF clear
c3                        # ret

# ---- error: print the text M0: error on stderr and exit 1
:error
b8 01 00 00 00            # mov eax, 1               write
bf 02 00 00 00            # mov edi, 2               fd 2
be &error_text            # mov esi, error_text
ba 0a 00 00 00            # mov edx, 10
0f 05                     # syscall
bf 01 00 00 00            # mov edi, 1
b8 3c 00 00 00            # mov eax, 60              exit(1)
0f 05                     # syscall
:error_text
4d 30 3a 20 65 72 72 6f 72 0a                         # the 10 bytes: M0: error and a newline
EOF

```

Save it and let `hex2` build it:

```bash
cd ~/lemfs
./hex2 < m0.hex2 > m0
chmod +x m0
wc -c m0
sha256sum m0 | tee -a hashes.txt
```

`wc` should say 677 and the hash should be `f2bf84d5cfc447ea05d7cdefdef248e99b5444baef809e8fba4f44cdafb5d51e`. The `filesz` in the header is the one number we still count ourselves: build once, run `wc -c`, put the answer in the header, build again. If it disagrees with `wc`, the kernel will refuse to run the file or will quietly load too little of it.

The first draft of `M0` had a bug worth telling. A macro expanded to nothing at all. The cause: `find_macro` returns the value pointer in `eax` (a register, which is a named slot inside the CPU), and the next thing the code did was call `skip_token`, which uses `al` as scratch and quietly overwrote it. The fix is the `push rax` and `pop rax` around that call. The same lesson as Chapter 4, in a different register: when a value has to survive a call, you have to put it somewhere the call won't touch.

**Checkpoint:** `~/lemfs/m0` is 677 bytes with the hash above. It was built by `hex2`, which was built by `hex1`, which was built by `hex0`. No compiler anywhere.

**Next, §6.3:** `M0` has to leave the tools we already trust unchanged, and then we use it for something real.

### §6.3 M0 Reads Itself, and Hello Gets Names

A macro layer that breaks working source is worse than no macro layer. Every `hex2` program is also an `M0` program that uses no macros, so `M0` should pass it through with the final binary unchanged. That's three free regression tests (checks that old, working things still work), and one of them is `M0`'s own source.

```bash
cd ~/lemfs
./m0 < m0.hex2   | ./hex2 | cmp - m0   && echo "m0 survives its own pass-through"
./m0 < hex2.hex1 | ./hex2 | cmp - hex2 && echo "hex2 survives it too"
./m0 < hex1.hex1 | ./hex2 | cmp - hex1 && echo "and so does hex1"
printf 'DEFINE nop 90\nnop nop 41' | ./m0; echo
printf '"Hi" 0a' | ./m0; echo
printf 'DEFINE ab 11\nDEFINE abc 22\nabc ab abc' | ./m0; echo
printf 'mov_eax 41' | ./m0; echo "status=$?"
```

The three success messages should print. Then you should see `90 90 41`, `4869 0a`, `22 11 22` (each with a trailing space, which `hex2` ignores), and `M0: error` followed by `status=1`. A word that's not a macro and not hex is stopped at the door.

#### The same program, readable

Here is `hello` from Chapter 5 again, rewritten for `M0`. The program is the same: loop three times, write a line, exit. Only the spelling changed. Compare it with `hello.hex2` and count how many lines you could now explain to a stranger.

```text
cd ~/lemfs
set +H
cat > hello.m0 <<'EOF'
# hello.m0: the same program as hello.hex2, but now instructions have names and the text is text.
# Our instruction vocabulary so far (each is just bytes with a name):
DEFINE mov_eax   b8
DEFINE mov_ebx   bb
DEFINE mov_edi   bf
DEFINE mov_esi   be
DEFINE mov_edx   ba
DEFINE xor_edi_edi 31ff
DEFINE dec_ebx   ffcb
DEFINE jnz       75
DEFINE syscall   0f05
# Four-byte numbers we use as arguments:
DEFINE SYS_write 01000000
DEFINE SYS_exit  3c000000
DEFINE stdout    01000000
DEFINE three     03000000
DEFINE length    0f000000
DEFINE newline   0a

# ELF header (64 bytes)
7f454c46 02010100 00000000 00000000
0200 3e00 01000000
&_start 00000000                   # entry point
4000000000000000                   # phoff 64
0000000000000000                   # shoff
00000000                           # flags
4000 3800 0100 4000 0000 0000      # ehsize phentsize phnum shentsize shnum shstrndx
# Program header (56 bytes)
01000000 05000000                  # PT_LOAD, read+execute
0000000000000000                   # offset
0000400000000000                   # vaddr
0000400000000000                   # paddr
af00000000000000                   # filesz = 175
af00000000000000                   # memsz
0010000000000000                   # align

:_start
mov_ebx three
:again
mov_eax SYS_write
mov_edi stdout
mov_esi &message
mov_edx length
syscall
dec_ebx
jnz !again
xor_edi_edi
mov_eax SYS_exit
syscall
:message
"Hello from M0!" newline
EOF

```

```bash
cd ~/lemfs
./m0 < hello.m0 | ./hex2 > hello_m0
chmod +x hello_m0
wc -c hello_m0
./hello_m0
sha256sum hello_m0 | tee -a hashes.txt
```

You should see 175 bytes, then `Hello from M0!` three times. The hash is `4c900bde60fd54a5d231ee33aa3e487818e044d039a0d36e0e3fc8b0f9c2b281`. Want to see what `M0` actually did? Run `./m0 < hello.m0` on its own: it prints one long line of hex2 text, with `:_start`, `&message` and `!again` still in it, and the string turned into `48656c6c6f2066726f6d204d3021`.

Last, install both tools and run the whole pipeline inside LEMFS:

```bash
cd ~/lemfs
. ./env.sh
cp m0 hello_m0 $LEMFS/bin/
chroot $LEMFS /bin/hello_m0
chroot $LEMFS /bin/m0 < hello.m0 | chroot $LEMFS /bin/hex2 | cmp - hello_m0 && echo "the whole pipeline runs inside LEMFS"
```

The target disk's `bin` now holds `exit42`, `hex0`, `hex1`, `hex2`, `m0`, `hello` and `hello_m0`. The only build-host pieces left in that last command are the kernel, `chroot` as a visitor (the command that makes a folder pretend to be the whole machine), and `cmp` (a byte-by-byte file comparer).

**Checkpoint:** `M0` passes `hex2`, `hex1` and itself through unchanged, rejects a bad word with status 1, and `hello_m0` runs inside `$LEMFS`.

**Host dependency removed:** raw hex as the only way to spell a program. We still write opcode bytes, but now they have names, and the names live in a file.

**Next, Chapter 7:** a very small C compiler, written in `M0`. That's the first time a program will be allowed to mean something bigger than one instruction. See the roadmap below.
