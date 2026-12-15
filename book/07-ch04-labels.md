---
title: "Chapter 4: Labels"
slug: 07-ch04-labels
kind: chapter
order: 7
part: 1
---

# Chapter 4: Labels

`hex0` got us out of Bash. It did not get us out of arithmetic. Every jump in `hex0.hex0` was counted by hand, and the moment you add one instruction, every jump that crosses it is quietly wrong. This chapter ends that. `hex1` adds three marks and a small memory, and the machine does the counting, which is the only reason machines exist.

**Host dependency removed in this chapter:** none that your host ever provided. This one lived on your fingers.

### §4.1 Three Marks and a Memory

`hex1` is `hex0` plus three marks. Everything `hex0` understood still works: hex digit pairs, `#` comments, junk ignored.

| Mark | Meaning | Emits |
| --- | --- | --- |
| `:X` | Label X is here. X is the one character right after the colon, any character. | nothing |
| `!X` | Distance to label X, for a short jump | 1 byte |
| `%X` | Distance to label X, for a near jump or a call | 4 bytes |

"Distance" means what the CPU means by it: from the end of the bytes just emitted to the label. Negative distances wrap around as two's complement, so a jump back over 2 bytes is `fe`.

The catch is the label that comes later in the file. When `hex1` reaches `!g` it may not have seen `:g` yet. So it reads everything and walks the source twice. Pass 1 writes bytes into a scratch buffer and only notes where each label lands. Pass 2 walks again from the top, and now every label is known. Try it on paper with `41 :a 42 !a`. Pass 1 finds that `a` is at offset 1. In pass 2 the `!a` byte sits at offset 2, the next instruction would start at 3, and 1 − 3 = −2, which is `fe`. The output is `41 42 fe`.

The memory is three fixed areas, and the program header asks the kernel for all of it, zero-filled:

| Address | What lives there |
| --- | --- |
| `0x401000` | Label table: 256 slots of 4 bytes, one per possible character |
| `0x402000` | The whole input, up to 64 KiB |
| `0x412000` | The output, up to 64 KiB |

Two honest limits. Input and output are capped at 64 KiB each, and `hex1` doesn't check. And a `!X` that doesn't fit in one signed byte silently wraps. Chapter 5's `hex2` fixes the second one.

**Checkpoint:** without running anything, you can say that `:a 41 !a` produces `41 fe`. The label is at 0, the `!a` byte is at offset 1, the next byte would be 2, and 0 − 2 = −2.

**Next, §4.2:** type `hex1` one last time, with its jump distances already counted for you.

### §4.2 hex1, Counted One Last Time

`hex0` has never heard of labels, so this one source has the distances filled in as plain bytes. The comment lines that say `label m is here` record where each label landed, so you can check any jump by hand. Every listing block from here on is a complete paste: its first lines change into \~/lemfs and turn off Bash history expansion (set +H, because Bash would otherwise choke on every ! mark in the listing), and its last line closes the heredoc, so one paste saves the file. (Authoring note: I let a throwaway script do this arithmetic while writing the book. It is not part of your build chain. You type the file exactly as printed, and §4.3 proves the arithmetic right.)

```text
cd ~/lemfs
set +H
cat > hex1.hex0 <<'EOF'
# hex1: hex0 plus labels.   :X defines label X   !X = 1-byte relative   %X = 4-byte relative
# ELF header (64 bytes)
7f  45  4c  46  02  01  01  00  00  00  00  00  00  00  00  00
02  00  3e  00  01  00  00  00                  
78  00  40  00  00  00  00  00                  # entry 0x400078
40  00  00  00  00  00  00  00                  # phoff 64
00  00  00  00  00  00  00  00                  # shoff
00  00  00  00                                  # flags
40  00  38  00  01  00  40  00  00  00  00  00  # ehsize phentsize phnum shentsize shnum shstrndx
# Program header (56 bytes)
01  00  00  00  07  00  00  00                  # PT_LOAD, read+write+execute
00  00  00  00  00  00  00  00                  # offset
00  00  40  00  00  00  00  00                  # vaddr
00  00  40  00  00  00  00  00                  # paddr
ab  01  00  00  00  00  00  00                  # filesz = 427
00  20  02  00  00  00  00  00                  # memsz = 0x22000 (room for tables and buffers)
00  10  00  00  00  00  00  00                  # align
# Memory map: label table 0x401000 (256 x 4 bytes), input 0x402000, output 0x412000

# ---- main: read all of stdin, scan twice, write the output
bd  00  20  40  00                              # mov ebp, 0x402000        ebp = end of input so far
# ---- label m is here (offset 0x7d)
31  c0                                          # xor eax, eax             read
31  ff                                          # xor edi, edi             fd 0
89  ee                                          # mov esi, ebp
ba  00  10  00  00                              # mov edx, 0x1000          4 KiB per read
0f  05                                          # syscall
48  85  c0                                      # test rax, rax
7e  04                                          # jle g                    end of input
01  c5                                          # add ebp, eax
eb  ea                                          # jmp m
# ---- label g is here (offset 0x93)
e8  27 00 00 00                                 # call scan                pass 1: find the labels
e8  22 00 00 00                                 # call scan                pass 2: emit for real
89  fa                                          # mov edx, edi
81  ea  00  20  41  00                          # sub edx, 0x412000        edx = output length
b8  01  00  00  00                              # mov eax, 1               write
bf  01  00  00  00                              # mov edi, 1               fd 1
be  00  20  41  00                              # mov esi, 0x412000
0f  05                                          # syscall
31  ff                                          # xor edi, edi
b8  3c  00  00  00                              # mov eax, 60              exit(0)
0f  05                                          # syscall

# ---- scan: walk the input, write bytes to the output buffer
# ---- label s is here (offset 0xbf)
be  00  20  40  00                              # mov esi, 0x402000        esi = input pointer
bf  00  20  41  00                              # mov edi, 0x412000        edi = output pointer
bb  ff  ff  ff  ff                              # mov ebx, -1              ebx = pending high nibble, -1 = none
# ---- label l is here (offset 0xce)
48  39  ee                                      # cmp rsi, rbp
0f  83  d3 00 00 00                             # jae e                    out of input
31  c0                                          # xor eax, eax             lodsb only sets al, so clear the rest
ac                                              # lodsb
3c  23  0f  84  43 00 00 00                     # cmp al, '#' ; je c
3c  3a  0f  84  4e 00 00 00                     # cmp al, ':' ; je d
3c  21  0f  84  67 00 00 00                     # cmp al, '!' ; je r
3c  25  0f  84  87 00 00 00                     # cmp al, '%' ; je R
2c  30  3c  09  76  0e                          # sub al, '0'    ; cmp al, 9 ; jbe h
2c  11  3c  05  76  06                          # sub al, 'A'-'0'; cmp al, 5 ; jbe t
2c  20  3c  05  77  c2                          # sub al, 'a'-'A'; cmp al, 5 ; ja l (not a digit: ignore)
# ---- label t is here (offset 0x10c)
04  0a                                          # add al, 10
# ---- label h is here (offset 0x10e)
85  db                                          # test ebx, ebx
78  0f                                          # js f                     first digit of a pair
c1  e3  04                                      # shl ebx, 4
09  c3                                          # or ebx, eax
89  d8                                          # mov eax, ebx
aa                                              # stosb
bb  ff  ff  ff  ff                              # mov ebx, -1
eb  ad                                          # jmp l
# ---- label f is here (offset 0x121)
89  c3                                          # mov ebx, eax
eb  a9                                          # jmp l

# '#': skip to end of line
# ---- label c is here (offset 0x125)
48  39  ee  0f  83  7c 00 00 00                 # cmp rsi, rbp ; jae e
ac  3c  0a  75  f2                              # lodsb ; cmp al, 10 ; jne c
e9  96 ff ff ff                                 # jmp l

# ':X': remember that label X is at the current output offset
# ---- label d is here (offset 0x138)
48  39  ee  0f  83  69 00 00 00                 # cmp rsi, rbp ; jae e
ac  0f  b6  c0                                  # lodsb ; movzx eax, al
89  f9                                          # mov ecx, edi
81  e9  00  20  41  00                          # sub ecx, 0x412000        ecx = current output offset
89  0c  85  00  10  40  00                      # mov [rax*4+0x401000], ecx
e9  75 ff ff ff                                 # jmp l

# '!X': one byte, label X minus the address after this byte
# ---- label r is here (offset 0x159)
48  39  ee  0f  83  48 00 00 00                 # cmp rsi, rbp ; jae e
ac  0f  b6  c0                                  # lodsb ; movzx eax, al
8b  0c  85  00  10  40  00                      # mov ecx, [rax*4+0x401000]   ecx = where X is
89  fa                                          # mov edx, edi
81  ea  00  20  41  00                          # sub edx, 0x412000           edx = offset of this byte
29  d1                                          # sub ecx, edx
ff  c9                                          # dec ecx
89  c8                                          # mov eax, ecx
aa                                              # stosb
e9  4d ff ff ff                                 # jmp l

# '%X': four bytes, label X minus the address after those bytes
# ---- label R is here (offset 0x181)
48  39  ee  0f  83  20 00 00 00                 # cmp rsi, rbp ; jae e
ac  0f  b6  c0                                  # lodsb ; movzx eax, al
8b  0c  85  00  10  40  00                      # mov ecx, [rax*4+0x401000]
89  fa                                          # mov edx, edi
81  ea  00  20  41  00                          # sub edx, 0x412000
29  d1                                          # sub ecx, edx
83  e9  04                                      # sub ecx, 4
89  c8                                          # mov eax, ecx
ab                                              # stosd
e9  24 ff ff ff                                 # jmp l

# ---- label e is here (offset 0x1aa)
c3                                              # ret
EOF

```

Save it and let `hex0` build it:

```bash
cd ~/lemfs
./hex0 < hex1.hex0 > hex1
chmod +x hex1
wc -c hex1
sha256sum hex1 | tee -a hashes.txt
objdump -D -b binary -m i386:x86-64 -M intel --start-address=0x78 hex1 | tail -n +8 | head -6
```

`wc` should say 427. The hash should be `1470b629045c1ab1289bf5464bff3a6dca5f318c6a068c9f6eeb5af5d6d1a515`. The disassembly should begin `mov ebp,0x402000`, `xor eax,eax`, `xor edi,edi`, `mov esi,ebp`, `mov edx,0x1000`, `syscall`. The `jle` further down, at offset 0x8d, should land on `0x93`, which is label `g`.

**Checkpoint:** `~/lemfs/hex1` is 427 bytes with the hash above. It was built by `hex0`, with no Bash in the middle.

**Next, §4.3:** `hex1` reads its own source, the one with labels instead of counted bytes.

### §4.3 hex1 Reads Itself

Now the payoff. This is the same program as §4.2, but the distances are gone and the labels are back. This is the version you'd edit. If you insert an instruction anywhere, `hex1` fixes every jump for you.

```text
cd ~/lemfs
set +H
cat > hex1.hex1 <<'EOF'
# hex1: hex0 plus labels.   :X defines label X   !X = 1-byte relative   %X = 4-byte relative
# ELF header (64 bytes)
7f 45 4c 46 02 01 01 00 00 00 00 00 00 00 00 00
02 00  3e 00  01 00 00 00
78 00 40 00 00 00 00 00                           # entry 0x400078
40 00 00 00 00 00 00 00                           # phoff 64
00 00 00 00 00 00 00 00                           # shoff
00 00 00 00                                       # flags
40 00  38 00  01 00  40 00 00 00 00 00            # ehsize phentsize phnum shentsize shnum shstrndx
# Program header (56 bytes)
01 00 00 00  07 00 00 00                          # PT_LOAD, read+write+execute
00 00 00 00 00 00 00 00                           # offset
00 00 40 00 00 00 00 00                           # vaddr
00 00 40 00 00 00 00 00                           # paddr
ab 01 00 00 00 00 00 00                           # filesz = 427
00 20 02 00 00 00 00 00                           # memsz = 0x22000 (room for tables and buffers)
00 10 00 00 00 00 00 00                           # align
# Memory map: label table 0x401000 (256 x 4 bytes), input 0x402000, output 0x412000

# ---- main: read all of stdin, scan twice, write the output
bd 00 20 40 00             # mov ebp, 0x402000        ebp = end of input so far
:m
31 c0                      # xor eax, eax             read
31 ff                      # xor edi, edi             fd 0
89 ee                      # mov esi, ebp
ba 00 10 00 00             # mov edx, 0x1000          4 KiB per read
0f 05                      # syscall
48 85 c0                   # test rax, rax
7e !g                      # jle g                    end of input
01 c5                      # add ebp, eax
eb !m                      # jmp m
:g
e8 %s                      # call scan                pass 1: find the labels
e8 %s                      # call scan                pass 2: emit for real
89 fa                      # mov edx, edi
81 ea 00 20 41 00          # sub edx, 0x412000        edx = output length
b8 01 00 00 00             # mov eax, 1               write
bf 01 00 00 00             # mov edi, 1               fd 1
be 00 20 41 00             # mov esi, 0x412000
0f 05                      # syscall
31 ff                      # xor edi, edi
b8 3c 00 00 00             # mov eax, 60              exit(0)
0f 05                      # syscall

# ---- scan: walk the input, write bytes to the output buffer
:s
be 00 20 40 00             # mov esi, 0x402000        esi = input pointer
bf 00 20 41 00             # mov edi, 0x412000        edi = output pointer
bb ff ff ff ff             # mov ebx, -1              ebx = pending high nibble, -1 = none
:l
48 39 ee                   # cmp rsi, rbp
0f 83 %e                   # jae e                    out of input
31 c0                      # xor eax, eax             lodsb only sets al, so clear the rest
ac                         # lodsb
3c 23  0f 84 %c            # cmp al, '#' ; je c
3c 3a  0f 84 %d            # cmp al, ':' ; je d
3c 21  0f 84 %r            # cmp al, '!' ; je r
3c 25  0f 84 %R            # cmp al, '%' ; je R
2c 30  3c 09  76 !h        # sub al, '0'    ; cmp al, 9 ; jbe h
2c 11  3c 05  76 !t        # sub al, 'A'-'0'; cmp al, 5 ; jbe t
2c 20  3c 05  77 !l        # sub al, 'a'-'A'; cmp al, 5 ; ja l (not a digit: ignore)
:t
04 0a                      # add al, 10
:h
85 db                      # test ebx, ebx
78 !f                      # js f                     first digit of a pair
c1 e3 04                   # shl ebx, 4
09 c3                      # or ebx, eax
89 d8                      # mov eax, ebx
aa                         # stosb
bb ff ff ff ff             # mov ebx, -1
eb !l                      # jmp l
:f
89 c3                      # mov ebx, eax
eb !l                      # jmp l

# '#': skip to end of line
:c
48 39 ee  0f 83 %e         # cmp rsi, rbp ; jae e
ac  3c 0a  75 !c           # lodsb ; cmp al, 10 ; jne c
e9 %l                      # jmp l

# ':X': remember that label X is at the current output offset
:d
48 39 ee  0f 83 %e         # cmp rsi, rbp ; jae e
ac  0f b6 c0               # lodsb ; movzx eax, al
89 f9                      # mov ecx, edi
81 e9 00 20 41 00          # sub ecx, 0x412000        ecx = current output offset
89 0c 85 00 10 40 00       # mov [rax*4+0x401000], ecx
e9 %l                      # jmp l

# '!X': one byte, label X minus the address after this byte
:r
48 39 ee  0f 83 %e         # cmp rsi, rbp ; jae e
ac  0f b6 c0               # lodsb ; movzx eax, al
8b 0c 85 00 10 40 00       # mov ecx, [rax*4+0x401000]   ecx = where X is
89 fa                      # mov edx, edi
81 ea 00 20 41 00          # sub edx, 0x412000           edx = offset of this byte
29 d1                      # sub ecx, edx
ff c9                      # dec ecx
89 c8                      # mov eax, ecx
aa                         # stosb
e9 %l                      # jmp l

# '%X': four bytes, label X minus the address after those bytes
:R
48 39 ee  0f 83 %e         # cmp rsi, rbp ; jae e
ac  0f b6 c0               # lodsb ; movzx eax, al
8b 0c 85 00 10 40 00       # mov ecx, [rax*4+0x401000]
89 fa                      # mov edx, edi
81 ea 00 20 41 00          # sub edx, 0x412000
29 d1                      # sub ecx, edx
83 e9 04                   # sub ecx, 4
89 c8                      # mov eax, ecx
ab                         # stosd
e9 %l                      # jmp l

:e
c3                         # ret
EOF

```

Save it, then run the two tests that matter. First, `hex1` compiles its own labeled source and must produce itself. Second, it rebuilds `exit42` from the Chapter 2 source, which has no labels and must be unaffected:

```bash
cd ~/lemfs
./hex1 < hex1.hex1 > hex1.gen && cmp hex1.gen hex1 && echo "hex1 rebuilt itself from labeled source"
./hex1 < exit42.hex0 > exit42.h1 && cmp exit42.h1 exit42 && echo "exit42 via hex1 matches"
printf '41 :a 42 !a' | ./hex1 | od -An -tx1
printf ':a 41 %%a' | ./hex1 | od -An -tx1
```

You should see both success messages, then `  41 42 fe ` (the example from §4.1), then `  41 fb ff ff ff `. That last one is a backward near jump: the label is at 0, the four distance bytes sit at offset 1, the next byte would be 5, and 0 − 5 = −5, which is `fb ff ff ff`.

The first line is a fixed point again, but a stronger one than in Chapter 3. The §4.2 file and this file are two different texts that were written independently: one with counted distances and one with labels. `hex1` turning the second into the first one's exact bytes means the counting was right.

#### The bug that got away (once)

The first draft of `hex1` passed simple tests and then mangled its own source. The cause was one missing instruction. `lodsb` loads a byte into `al` and touches nothing else, so the upper bits of `eax` kept whatever the previous character left behind. On the second pass those stale bits made the first hex digit of a pair look like "a digit is already pending" (the pending flag is a negative number), and the first byte of every pair went missing. The fix is the `xor eax, eax` you see before `lodsb`. Moral: when a decoder is written in machine code, the test that finds the bug is making it decode itself.

#### Move in, and know the edges

```bash
cd ~/lemfs
. ./env.sh
cp hex1 $LEMFS/bin/hex1
sha256sum $LEMFS/bin/hex1
```

- Labels are one character, and there are 256 of them. Uppercase and lowercase are different labels. Digits work as labels too, which is a good way to confuse yourself.
- `!X` doesn't check range. A jump of more than 127 bytes forward or 128 back wraps and lands somewhere interesting.
- An undefined label reads as 0, so a typo gives you a wrong jump, not an error. `hex2` will complain properly.
- Input over 64 KiB overruns into the output buffer. Don't.
- `catm`, the tool that joins files, isn't built yet. While your build host is lending a hand, its `cat` is allowed. We'll write `catm` when LEMFS needs to join files by itself.

**Checkpoint:** `hex1` rebuilds itself from the labeled source, rebuilds `exit42` byte for byte, and `$LEMFS/bin` has a second tool in it.

**Host dependency removed:** hand-counting jump distances. From here on, nobody counts.

**Next, Chapter 5:** `hex2`, which allows labels with real names, absolute addresses, and complaints when you get something wrong.
