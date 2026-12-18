---
title: "Chapter 3: Teach the Machine to Read Hex"
slug: 05-ch03-teach-the-machine-to-read-hex
kind: chapter
order: 5
part: 1
---

# Chapter 3: Teach the Machine to Read Hex

In Chapter 2, a Bash function turned hex text into bytes. That function is the last piece of the story we didn't write ourselves, and it makes us a little itchy. In this chapter we replace it with a machine-code program that does the same job, and then make that program prove itself.

**Host dependency removed in this chapter:** Bash as the thing that turns hex into bytes.

### §3.1 The Decoder, in Machine Code

The decoder is called `hex0`. It reads bytes from stdin one at a time and follows four rules:

1. `#` starts a comment, so skip everything up to the next newline.
2. A hex digit (`0-9`, `a-f`, `A-F`) becomes a 4-bit value. Anything else is ignored, which makes spaces and newlines free.
3. The first digit of a pair is remembered. `ebx` holds it, and the value `-1` means "nothing remembered".
4. The second digit completes a byte: shift the first digit left by 4, OR in the second, write one byte to stdout, and forget.

The digit test deserves a note. After subtracting `'0'`, a digit lands in the range 0 to 9 and we're done. Otherwise we subtract `'A'-'0'`. Capital letters then land in 0 to 5, and we add 10. Otherwise we subtract another `'a'-'A'`, and lowercase letters land in 0 to 5. Everything else wraps around to a large number and falls through to "ignore". No lookup table is needed, and no apologies either.

The register plan is simple. `rsp` points at a 16-byte scratch area that we reserve by subtracting from the stack pointer. The input byte lives at `[rsp]` and the output byte at `[rsp+8]`.

#### The source

The jump distances are counted by hand from the byte offsets in the comments. A short jump encodes the distance from the end of the jump instruction to its target. For example, at offset 26 the `jle done` ends at offset 28, and `done` is at offset 129, so the distance is 101, which is `0x65`. Backward jumps are negative, and `0xd3` means -45. Yes, this is the tedious part. It's also why Chapter 4 exists.

```bash
cd ~/lemfs
cat > hex0.hex0 <<'EOF'
# ELF header (64 bytes)
7f 45 4c 46 02 01 01 00 00 00 00 00 00 00 00 00
02 00  3e 00  01 00 00 00
78 00 40 00 00 00 00 00                           # entry 0x400078
40 00 00 00 00 00 00 00                           # phoff 64
00 00 00 00 00 00 00 00                           # shoff
00 00 00 00                                       # flags
40 00  38 00  01 00  40 00 00 00 00 00            # ehsize phentsize phnum shentsize shnum shstrndx
# Program header (56 bytes)
01 00 00 00  05 00 00 00                          # PT_LOAD, read+execute
00 00 00 00 00 00 00 00                           # offset
00 00 40 00 00 00 00 00                           # vaddr
00 00 40 00 00 00 00 00                           # paddr
02 01 00 00 00 00 00 00                           # filesz = 258
02 01 00 00 00 00 00 00                           # memsz  = 258
00 10 00 00 00 00 00 00                           # align
# ---- code, 138 bytes. rbx = pending high nibble (-1 = none), [rsp] = input byte, [rsp+8] = output byte
48 83 ec 10                # 000  sub rsp, 16
bb ff ff ff ff             # 004  mov ebx, -1
# read:
31 c0                      # 009  xor eax, eax        (syscall 0 = read)
31 ff                      # 011  xor edi, edi        (fd 0)
48 89 e6                   # 013  mov rsi, rsp
ba 01 00 00 00             # 016  mov edx, 1
0f 05                      # 021  syscall
48 85 c0                   # 023  test rax, rax
7e 65                      # 026  jle done
0f b6 04 24                # 028  movzx eax, byte [rsp]
3c 23                      # 032  cmp al, '#'
74 42                      # 034  je comment
2c 30                      # 036  sub al, '0'
3c 09                      # 038  cmp al, 9
76 0e                      # 040  jbe have
2c 11                      # 042  sub al, 'A'-'0'
3c 05                      # 044  cmp al, 5
76 06                      # 046  jbe ten
2c 20                      # 048  sub al, 'a'-'A'
3c 05                      # 050  cmp al, 5
77 d3                      # 052  ja read
# ten:
04 0a                      # 054  add al, 10
# have:
85 db                      # 056  test ebx, ebx
78 26                      # 058  js first
c1 e3 04                   # 060  shl ebx, 4
09 c3                      # 063  or ebx, eax
88 5c 24 08                # 065  mov [rsp+8], bl
b8 01 00 00 00             # 069  mov eax, 1          (syscall 1 = write)
bf 01 00 00 00             # 074  mov edi, 1          (fd 1)
48 8d 74 24 08             # 079  lea rsi, [rsp+8]
ba 01 00 00 00             # 084  mov edx, 1
0f 05                      # 089  syscall
bb ff ff ff ff             # 091  mov ebx, -1
eb a7                      # 096  jmp read
# first:
89 c3                      # 098  mov ebx, eax
eb a3                      # 100  jmp read
# comment:
31 c0                      # 102  xor eax, eax
31 ff                      # 104  xor edi, edi
48 89 e6                   # 106  mov rsi, rsp
ba 01 00 00 00             # 109  mov edx, 1
0f 05                      # 114  syscall
48 85 c0                   # 116  test rax, rax
7e 08                      # 119  jle done
80 3c 24 0a                # 121  cmp byte [rsp], 10
75 e7                      # 125  jne comment
eb 88                      # 127  jmp read
# done:
31 ff                      # 129  xor edi, edi
b8 3c 00 00 00             # 131  mov eax, 60         (exit)
0f 05                      # 136  syscall
EOF
```

#### Build it and check it

This is the last time the crutch makes anything. After this, `hex0` makes itself.

```bash
. ./seed.sh
hex2bin < hex0.hex0 > hex0
chmod +x hex0
wc -c hex0
objdump -D -b binary -m i386:x86-64 -M intel --start-address=0x78 hex0 | tail -n +8 | head -12
```

`wc` should say 258. The first disassembled lines should read `sub rsp,0x10`, `mov ebx,0xffffffff`, `xor eax,eax`, `xor edi,edi`, `mov rsi,rsp` and so on. That is the disassembler checking that the bytes mean what the comments claim. If a jump target looks wrong, the disassembly shows the absolute address it lands on, and you can compare it with the offsets in the comments. For reference, `jle` at offset 26 should land on `0xf9`, which is `done`.

**Checkpoint:** `~/lemfs/hex0` exists, is 258 bytes, and the disassembly matches the comments.

**Next, §3.2:** run it, make it prove itself, and retire the crutch.

### §3.2 The Decoder Reads Itself

A tool you can trust is one that can rebuild itself. We test that in two steps. First `hex0` decodes the `exit42` source, and the result must match the `exit42` you built in §2.1. Then `hex0` decodes its own source, and the result must match the `hex0` binary the crutch made.

```bash
cd ~/lemfs
./hex0 < exit42.hex0 > exit42.h0 && cmp exit42.h0 exit42 && echo "decoded exit42 matches"
./hex0 < hex0.hex0   > hex0.gen && cmp hex0.gen hex0     && echo "hex0 rebuilt itself"
```

Both lines should print their success message and nothing else. The second one is a fixed point. The program that Bash built decodes the source of that program into the same bytes, which is the machine equivalent of reading your own diary aloud and finding it unchanged. From now on the decoder doesn't need the crutch.

#### Retire the crutch

```bash
unset -f hex2bin
mv seed.sh seed.sh.retired
sha256sum hex0 | tee -a hashes.txt
```

The `hex0` hash should be `a8b5018289793f3a1897155af43015b0a696b3252c58d0f2dd564aeab0e1c019`. If yours differs, one of the 258 bytes differs, so compare `hex0.gen` with `hex0` using `cmp -l`.

#### Move the decoder in

```bash
. ~/lemfs/env.sh
cp ~/lemfs/hex0 $LEMFS/bin/hex0
printf '48 69 0a' | chroot $LEMFS /bin/hex0
```

You should see `Hi` on a line of its own. The target disk's `bin` now has two programs, and one of them is a tool for making more programs.

#### How it behaves

The decoder is small and sharp, so know its edges:

- Digits can be upper or lower case, and spacing doesn't matter. `4A 4b` and `4a4B` are the same.
- It pairs digits and ignores everything between them. `1g 4` decodes as the single byte `0x14`, so always write two digits per byte.
- An odd digit left over at the end of the input is dropped silently.
- A comment at the end of a file with no final newline is fine. So is an empty file, which produces no output.

**Checkpoint:** `hex0` reproduces `exit42` and itself bit for bit, the crutch is retired, and `/mnt/lemfs/bin/hex0` works inside the chroot.

**Host dependency removed:** Bash no longer converts hex into bytes. From here on, binaries are made by a program we wrote, whose bytes we chose.

**Next, Chapter 4:** `hex1`, which adds labels and relative jumps, so you never count a jump distance on your fingers again. See the roadmap below for the whole climb.
