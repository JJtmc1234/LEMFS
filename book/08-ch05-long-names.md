---
title: "Chapter 5: Long Names"
slug: 08-ch05-long-names
kind: chapter
order: 8
part: 1
---

# Chapter 5: Long Names

One-character labels run out fast. There are only so many letters, and by the time you have forty jumps, `:q` and `:Q` and `:k` stop meaning anything to a human being. This chapter writes `hex2`: labels with real names, absolute addresses so a program can point at its own data, and an actual error message when you make a mistake. It's the first tool in the book that tells you off, which is a sign of maturity.

**Host dependency removed in this chapter:** a quiet one. After this, the programs we write can contain addresses, and the tool that builds them checks your work.

### §5.1 What hex2 Adds

`hex2` understands everything `hex1` does, plus a longer name rule and one new mark:

| Mark | Meaning | Emits |
| --- | --- | --- |
| `:name` | Define a label. The name is everything up to the next whitespace. | nothing |
| `!name` | Short distance. Checked: it must fit in one signed byte. | 1 byte |
| `%name` | Near distance, for jumps and calls | 4 bytes |
| `&name` | Absolute address: 0x400000 plus the label's offset in the file | 4 bytes |

Names are compared in full, so `loop` and `loopy` are different labels, and `a` still works as a one-letter name. That means every `hex1` source is also a valid `hex2` source. We'll use that for free regression tests: `hex2` has to rebuild `hex1` from `hex1.hex1`, byte for byte.

`hex2` still does two passes, but with a flag this time (a variable at `0x401004`, 0 for pass one and 1 for pass two). Pass one adds each `:name` to a table. Each entry is 8 bytes: a pointer to the name, and the offset where it was defined. The name isn't copied. The pointer goes straight into the input buffer, which stays in memory the whole time. Pass two skips the definitions and resolves the references. Looking a name up is a plain linear search that compares character by character, treating anything below `!` (space, tab, newline, end of input) as the end of a name.

Two things end the run early. A reference to a name that was never defined, or a `!name` that doesn't fit in a byte, prints `hex2: error` on stderr (the error-message stream), exits with status 1 and writes no output.

| Address | What lives there |
| --- | --- |
| `0x401000` | Number of table entries |
| `0x401004` | Pass flag  |
| `0x402000` | Name table: 4096 entries of 8 bytes |
| `0x40a000` | Input, up to 64 KiB |
| `0x41a000` | Output, up to 64 KiB |

Honest limits again: no bounds checks on the table or the buffers, and a name defined twice isn't an error, the first one wins. The real `stage0` `hex2` has more marks (16-bit forms, padding, alignment). We add them if a later chapter needs them, not before.

**Checkpoint:** you can say why `:ab`, `:abc` and `:abcd` can live in one file, and why the name pointer can point into the input buffer instead of a copy.

**Next, §5.2:** write `hex2` in `hex1` syntax, so `hex1` can build it and nobody counts anything.

### §5.2 Writing hex2

This is the first program in the book that `hex1` builds. It's written with single-character labels, because that is all `hex1` understands. Read the comments. The lookup routine at the bottom is the only clever part.

```text
cd ~/lemfs
set +H
cat > hex2.hex1 <<'EOF'
# hex2: hex1 plus long label names and absolute addresses.
#   :name   define a label (name = any run of characters after the prefix)
#   !name   1 byte, relative to the byte after it       (checked: must fit in -128..127)
#   %name   4 bytes, relative to the byte after them
#   &name   4 bytes, absolute address (file is loaded at 0x400000)
# Everything hex1 understands (hex digits, # comments, single-character labels) still works.
#
# Memory map:  0x401000 count, 0x401004 pass (0 or 1)
#              0x402000 name table (4096 entries x 8 bytes: pointer to name, offset)
#              0x40a000 input (64 KiB)     0x41a000 output (64 KiB)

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
71 02 00 00 00 00 00 00                           # filesz = 625
00 b0 02 00 00 00 00 00                           # memsz = 0x2b000
00 10 00 00 00 00 00 00                           # align

# ---- main: read all of stdin, scan twice (pass 0 finds labels, pass 1 emits), write, exit
bd 00 a0 40 00             # mov ebp, 0x40a000        ebp = end of input so far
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
e8 %s                      # call scan                pass 0: find the labels
c7 04 25 04 10 40 00 01 00 00 00    # mov dword [0x401004], 1    now it is pass 1
e8 %s                      # call scan                pass 1: emit for real
89 fa                      # mov edx, edi
81 ea 00 a0 41 00          # sub edx, 0x41a000        edx = output length
b8 01 00 00 00             # mov eax, 1               write
bf 01 00 00 00             # mov edi, 1               fd 1
be 00 a0 41 00             # mov esi, 0x41a000
0f 05                      # syscall
31 ff                      # xor edi, edi
b8 3c 00 00 00             # mov eax, 60              exit(0)
0f 05                      # syscall

# ---- scan: walk the input, write bytes to the output buffer
:s
be 00 a0 40 00             # mov esi, 0x40a000        esi = input pointer
bf 00 a0 41 00             # mov edi, 0x41a000        edi = output pointer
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
3c 26  0f 84 %A            # cmp al, '&' ; je A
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

# ':name': in pass 0, add (pointer to name, current output offset) to the table
:d
83 3c 25 04 10 40 00 00    # cmp dword [0x401004], 0
75 !K                      # jne K                    pass 1: already known, just skip the name
8b 04 25 00 10 40 00       # mov eax, [0x401000]      eax = number of entries so far
8d 14 c5 00 20 40 00       # lea edx, [rax*8+0x402000]   edx = address of the new entry
89 32                      # mov [rdx], esi           pointer to the name (it stays in the input buffer)
89 f9                      # mov ecx, edi
81 e9 00 a0 41 00          # sub ecx, 0x41a000        ecx = current output offset
89 4a 04                   # mov [rdx+4], ecx
ff c0                      # inc eax
89 04 25 00 10 40 00       # mov [0x401000], eax
:K
e8 %k                      # call k                   skip over the name
e9 %l                      # jmp l

# '!name': one byte, label minus the address after this byte
:r
e8 %q                      # call q                   eax = offset of the label
89 fa                      # mov edx, edi
81 ea 00 a0 41 00          # sub edx, 0x41a000        edx = offset of this byte
29 d0                      # sub eax, edx
ff c8                      # dec eax
83 3c 25 04 10 40 00 00    # cmp dword [0x401004], 0
74 !S                      # je S                     pass 0: unknown labels read as 0, no check
0f be d0                   # movsx edx, al
39 c2                      # cmp edx, eax
0f 85 %x                   # jne x                    does not fit in one signed byte: error
:S
aa                         # stosb
e9 %l                      # jmp l

# '%name': four bytes, label minus the address after those bytes
:R
e8 %q                      # call q
89 fa                      # mov edx, edi
81 ea 00 a0 41 00          # sub edx, 0x41a000
29 d0                      # sub eax, edx
83 e8 04                   # sub eax, 4
ab                         # stosd
e9 %l                      # jmp l

# '&name': four bytes, absolute address = 0x400000 + offset
:A
e8 %q                      # call q
05 00 00 40 00             # add eax, 0x400000
ab                         # stosd
e9 %l                      # jmp l

:e
c3                         # ret

# ---- q: look up the name at rsi, skip past it. eax = its offset. Unknown in pass 1 is an error.
:q
e8 %p                      # call p                   ZF set = found
74 !Q                      # jz Q
83 3c 25 04 10 40 00 00    # cmp dword [0x401004], 0
0f 85 %x                   # jne x                    pass 1 and still unknown: error
:Q
50                         # push rax
e8 %k                      # call k
58                         # pop rax
c3                         # ret

# ---- k: skip a name (anything above ' ' counts as part of it)
:k
ac                         # lodsb
3c 21                      # cmp al, 0x21
73 !k                      # jae k
c3                         # ret

# ---- p: find the name at rsi in the table. Found: eax = offset, ZF set. Not found: eax = 0, ZF clear.
:p
57                         # push rdi
8b 0c 25 00 10 40 00       # mov ecx, [0x401000]      ecx = entries left to try
ba 00 20 40 00             # mov edx, 0x402000        edx = entry to try
:a
85 c9                      # test ecx, ecx
74 !n                      # jz n
8b 3a                      # mov edi, [rdx]           edi = that entry's name
56                         # push rsi                 remember where our name starts
:b
ac                         # lodsb                    al = our next character
3c 21  73 02  30 c0        # if al < 0x21: al = 0     (space, newline and end of input all end a name)
8a 27                      # mov ah, [rdi]            ah = entry's next character
48 ff c7                   # inc rdi
80 fc 21  73 02  30 e4     # if ah < 0x21: ah = 0
38 e0                      # cmp al, ah
75 !o                      # jne o                    different: next entry
84 c0                      # test al, al
75 !b                      # jnz b                    same so far and not at the end: keep going
5e                         # pop rsi                  both names ended together: match
8b 42 04                   # mov eax, [rdx+4]
5f                         # pop rdi
31 c9                      # xor ecx, ecx             ZF set
c3                         # ret
:o
5e                         # pop rsi
83 c2 08                   # add edx, 8
ff c9                      # dec ecx
eb !a                      # jmp a
:n
5f                         # pop rdi
31 c0                      # xor eax, eax
83 c9 01                   # or ecx, 1                ZF clear
c3                         # ret

# ---- x: print the text hex2: error on stderr and exit 1
:x
b8 01 00 00 00             # mov eax, 1               write
bf 02 00 00 00             # mov edi, 2               fd 2
48 8d 35 %z                # lea rsi, [rip+z]
ba 0c 00 00 00             # mov edx, 12
0f 05                      # syscall
bf 01 00 00 00             # mov edi, 1
b8 3c 00 00 00             # mov eax, 60              exit(1)
0f 05                      # syscall
:z
68 65 78 32 3a 20 65 72 72 6f 72 0a                   # the 12 bytes: hex2: error and a newline
EOF

```

Save it and let `hex1` build it:

```bash
cd ~/lemfs
./hex1 < hex2.hex1 > hex2
chmod +x hex2
wc -c hex2
sha256sum hex2 | tee -a hashes.txt
```

`wc` should say 625, and the hash should be `54bd22d2c3d7d31a6a1d14a85756536331991d728a3a1e3beae1c3fec4f4c143`. If `wc` says anything else, `hex1` is not at fault: look for a line you mistyped. A good way to find it is to compare the output of `hex1` on your file against what you expect, a chunk at a time.

**Checkpoint:** `~/lemfs/hex2` is 625 bytes, built by `hex1`, which was built by `hex0`, which was typed. Three tools, no compiler.

**Next, §5.3:** `hex2` rebuilds itself, rebuilds `hex1`, rejects bad input, and says hello.

### §5.3 hex2 Reads Itself, Then Says Hello

Two fixed points this time, plus some tests that are supposed to fail.

```bash
cd ~/lemfs
./hex2 < hex2.hex1 > hex2.gen && cmp hex2.gen hex2 && echo "hex2 rebuilt itself"
./hex2 < hex1.hex1 > hex1.gen2 && cmp hex1.gen2 hex1 && echo "hex2 rebuilt hex1"
printf ':loop 11 :loopy 22 !loop !loopy' | ./hex2 | od -An -tx1
printf '&here 90 :here' | ./hex2 | od -An -tx1
printf '41 !nowhere' | ./hex2; echo "status=$?"
```

Both success messages should print. Then:

- `  11 22 fd fd `. `loop` is at 0 and `loopy` is at 1, and the two names stayed distinct. The first `!` byte is at offset 2, so 0 − 3 = −3 is `fd`. The second is at offset 3, so 1 − 4 = −3 is `fd`.
- `  05 00 40 00 90 `. `here` is at offset 5 in the file, so its absolute address is `0x400005`, in little-endian bytes.
- `hex2: error` on your terminal, and `status=1`. An undefined name is no longer a silent zero.

The second success message is the strong one. `hex2` was written in `hex1` syntax, but it is a different program from `hex1`. Getting `hex1`'s exact bytes out of it means the new tool is a faithful superset of the old one.

#### A program with names

Now something that couldn't be written before: a program that uses a name for its data and takes its address. It prints a line three times. There is a `:again` label to loop on, `&message` for the string's address, and `&_start` in the ELF header for the entry point, so for once the header isn't lying about where the code is.

```text
cd ~/lemfs
set +H
cat > hello.hex2 <<'EOF'
# hello.hex2: print a line three times, using names for everything.
# ELF header (64 bytes)
7f 45 4c 46 02 01 01 00 00 00 00 00 00 00 00 00
02 00  3e 00  01 00 00 00
&_start 00 00 00 00                               # entry point: absolute address of _start
40 00 00 00 00 00 00 00                           # phoff 64
00 00 00 00 00 00 00 00                           # shoff
00 00 00 00                                       # flags
40 00  38 00  01 00  40 00 00 00 00 00
# Program header (56 bytes)
01 00 00 00  05 00 00 00                          # PT_LOAD, read+execute
00 00 00 00 00 00 00 00                           # offset
00 00 40 00 00 00 00 00                           # vaddr
00 00 40 00 00 00 00 00                           # paddr
ae 00 00 00 00 00 00 00                           # filesz = 174 (counted by hand, readelf will check us)
ae 00 00 00 00 00 00 00                           # memsz
00 10 00 00 00 00 00 00                           # align

:_start
bb 03 00 00 00             # mov ebx, 3               three lines, please
:again
b8 01 00 00 00             # mov eax, 1               write
bf 01 00 00 00             # mov edi, 1               stdout
be &message                # mov esi, message         absolute address, filled in by hex2
ba 0e 00 00 00             # mov edx, 14
0f 05                      # syscall
ff cb                      # dec ebx
75 !again                  # jnz again
31 ff                      # xor edi, edi
b8 3c 00 00 00             # mov eax, 60              exit(0)
0f 05                      # syscall
:message
48 65 6c 6c 6f 2c 20 4c 45 4d 46 53 21 0a             # the 14 bytes: Hello, LEMFS! and a newline
EOF

```

```bash
cd ~/lemfs
./hex2 < hello.hex2 > hello
chmod +x hello
wc -c hello
./hello
readelf -h hello | grep -E 'Entry|Type'
sha256sum hello | tee -a hashes.txt
```

You should get 174 bytes, then `Hello, LEMFS!` three times, then an entry point of `0x400078` and type `EXEC`. The hash is `7522df0f7e27fd64130c2d32ed1ee5235b7afb850c5056ed729da840440bbe42`. Why 174? Counting the file size by hand for `filesz` is the one bit of arithmetic we still do ourselves. It's 120 bytes of headers, 40 of code and 14 of text, and if you get it wrong the kernel refuses to run the file. A later chapter gives `hex2` a way to compute it.

Last, move both tools into LEMFS and run the new program inside it, with no distro beneath it but the kernel:

```bash
cd ~/lemfs
. ./env.sh
cp hex2 hello $LEMFS/bin/
chroot $LEMFS /bin/hello
chroot $LEMFS /bin/hex2 < hello.hex2 | cmp - hello && echo "hex2 works inside LEMFS"
```

`hello` should print its line three times, and then `hex2` rebuilds `hello` from inside the chroot. The only thing from your host in that last command is `cmp`, and `chroot` itself, which is just a visitor.

**Checkpoint:** `hex2` rebuilds itself and `hex1`, rejects an unknown label with status 1, and `hello` runs inside `$LEMFS`. The target disk has `exit42`, `hex0`, `hex1`, `hex2` and `hello` in its `bin`.

**Host dependency removed:** a tool that doesn't check its input. From here on, a typo in a label is an error message and not a mystery.

**Next, Chapter 6:** an assembler, so we can stop writing machine-code bytes by hand. See the roadmap below.
