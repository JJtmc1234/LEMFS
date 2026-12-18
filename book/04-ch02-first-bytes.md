---
title: "Chapter 2: First Bytes"
slug: 04-ch02-first-bytes
kind: chapter
order: 4
part: 1
---

# Chapter 2: First Bytes

Chapter 1 left you with a perfectly good tree and nothing living in it. This chapter fixes that. By the end you'll have a program that exits with status 42, with no compiler, assembler or linker anywhere in its family tree. You don't type the bytes one at a time. They live in a hex file with comments next to them, and a small Bash function turns that file into the executable.

**Coming back after a break?** From here on, every chapter assumes three things: you are root, you are in `~/lemfs`, and the target disk is mounted on `/mnt/lemfs`. A reboot undoes the mount, and a new terminal undoes the rest. If you are not sure, become root with `su -`, then paste this. It is safe to run any time, and it only mounts what is not mounted yet:

```bash
cd ~/lemfs && . ./env.sh
# Mount the target disk if it is not mounted yet. Safe to run twice.
mountpoint -q $LEMFS || { mkdir -p $LEMFS; mount /dev/disk/by-label/lemfsroot $LEMFS; }
if [ "$LEMFS_MODE" = uefi ]; then
  mkdir -p $LEMFS/boot/efi
  mountpoint -q $LEMFS/boot/efi || mount /dev/disk/by-label/LEMFSESP $LEMFS/boot/efi
fi
findmnt -R $LEMFS
```

It ends by listing what is mounted. You should see `/mnt/lemfs` (and `/mnt/lemfs/boot/efi` on UEFI). If your target is a loop file rather than a real disk, re-attach it first with the `losetup` line from §1.2.

### §2.1 Twelve Bytes and a Header

The program does one thing: it exits with status 42 (a number a program hands back to whoever ran it; 0 means success). (Yes, that's the answer. We checked.) Linux wants a little metadata before it will load a file like this (the format is called ELF), so the file has three parts:

| Part | Size | What it is for |
| --- | --- | --- |
| ELF header | 64 bytes | Tells the kernel this is a 64-bit x86-64 executable and where execution starts |
| Program header | 56 bytes | Tells the kernel what to load into memory, where, and with what permissions |
| Code | 12 bytes | The actual instructions |

That adds up to 132 bytes. Keep one number in your head: `0x78`. The headers take 120 bytes, so the code starts at file offset 0x78. We load the whole file at address `0x400000`, so the first instruction sits at `0x400078`, and that address goes into the ELF header as the entry point.

#### The code

On x86-64 Linux, a system call (a request to the kernel) takes its number in `eax` and its first argument in `edi`. Registers are the CPU's tiny named scratch slots, and eax and edi are two of them. The `exit` call is number 60, and its argument is the status. Three instructions do the job:

| Bytes | Instruction | Why |
| --- | --- | --- |
| `bf 2a 00 00 00` | `mov edi, 42` | First argument: the exit status (`0x2a` is 42) |
| `b8 3c 00 00 00` | `mov eax, 60` | System call number for `exit` (`0x3c` is 60) |
| `0f 05` | `syscall` | Ask the kernel |

Multibyte numbers are stored little-endian, with the low byte first. That is why 42 as a 32-bit value is `2a 00 00 00`. It's also why people who read hex dumps for a living have a certain look.

#### The crutch

We need something to turn text like `7f 45 4c 46` into four bytes. For one afternoon, that something is a Bash function. It reads text on stdin and writes bytes on stdout. Comments start with `#`. Every other word has to be exactly two hex digits. It decides nothing. It only turns tokens we typed into the bytes those tokens spell, and by the end of Chapter 3 it will be retired.

```bash
cd ~/lemfs
cat > seed.sh <<'EOF'
# hex2bin: read text on stdin, write bytes on stdout.
# '#' starts a comment. Every other word must be exactly two hex digits.
hex2bin() {
  local line tok
  while IFS= read -r line; do
    line=${line%%#*}
    for tok in $line; do printf "\\x$tok"; done
  done
}
EOF
. ./seed.sh
```

Run that in a bash shell. Debian's `sh` is dash, and dash's `printf` doesn't understand `\x` escapes. (Closed the terminal since you pasted it? Paste the “Coming back” box at the top of this chapter, then run \`. ./seed.sh\` again to bring the function back.)

#### Write the program

Now write `exit42` as a source file (the block below uses a heredoc: the shell saves everything up to the closing EOF line into a file, so one paste does it). It is the 132 bytes from the tables above, with the comments sitting next to them. This file is the whole program:

```bash
cat > exit42.hex0 <<'EOF'
# ELF header (64 bytes)
7f 45 4c 46 02 01 01 00 00 00 00 00 00 00 00 00   # magic, 64-bit, little-endian, v1, SysV, padding
02 00                                             # e_type    = executable
3e 00                                             # e_machine = x86-64
01 00 00 00                                       # e_version
78 00 40 00 00 00 00 00                           # e_entry   = 0x400078
40 00 00 00 00 00 00 00                           # e_phoff   = 64
00 00 00 00 00 00 00 00                           # e_shoff   = none
00 00 00 00                                       # e_flags
40 00                                             # e_ehsize  = 64
38 00                                             # e_phentsize = 56
01 00                                             # e_phnum   = 1
40 00 00 00 00 00                                 # e_shentsize, e_shnum, e_shstrndx
# Program header (56 bytes)
01 00 00 00                                       # p_type   = PT_LOAD
05 00 00 00                                       # p_flags  = read + execute
00 00 00 00 00 00 00 00                           # p_offset = 0 (load the whole file)
00 00 40 00 00 00 00 00                           # p_vaddr  = 0x400000
00 00 40 00 00 00 00 00                           # p_paddr
84 00 00 00 00 00 00 00                           # p_filesz = 132
84 00 00 00 00 00 00 00                           # p_memsz  = 132
00 10 00 00 00 00 00 00                           # p_align  = 0x1000
# Code (12 bytes) at file offset 0x78
bf 2a 00 00 00                                    # mov edi, 42
b8 3c 00 00 00                                    # mov eax, 60   (exit)
0f 05                                             # syscall
EOF

hex2bin < exit42.hex0 > exit42 && chmod +x exit42
wc -c exit42 && ./exit42 ; echo "status=$?"
```

`wc` should print `132 exit42`, and the program should print `status=42`. The crutch only turns the tokens you typed into bytes. It picks no opcodes and works out no layout, so every byte still came from a line you can read.

If it prints `Exec format error` or `Segmentation fault`, one of the header fields is wrong. Compare your file with the comments above.

**Checkpoint:** `~/lemfs/exit42` is exactly 132 bytes, and it exits with status 42.

**Next, §2.2:** inspect it with tools that only look, then move it into the tiny tree on the target disk and run it there.

### §2.2 The First Resident

You have a file that works. Before it moves in, let's check that it agrees with what you meant to write. Then we hand it a house with nothing else in it.

#### Inspect, don't build

Your build host ships tools (binutils) that read ELF files. We use them as a second pair of eyes, and only to look. None of them produces any bytes that end up in LEMFS:

```bash
cd ~/lemfs
readelf -h exit42 | grep -E 'Class|Machine|Entry'
readelf -lW exit42
objdump -D -b binary -m i386:x86-64 -M intel --start-address=0x78 exit42 | tail -3
sha256sum exit42 | tee -a ~/lemfs/hashes.txt
```

The expected results:

- `readelf -h`: class `ELF64`, machine `Advanced Micro Devices X86-64`, entry point `0x400078`.
- `readelf -lW`: one `LOAD` segment at `0x400000`, file size and memory size both `0x84`, flags `R E`.
- `objdump`: a disassembler (it turns bytes back into readable instructions) showing the three instructions you meant to write, which are `mov edi,0x2a`, `mov eax,0x3c` and `syscall`.
- `sha256sum`: a hash (a short checksum of the file's exact bytes) that should be `f1e2caa55326f2beb6c5bde0d04941436548efefd1f1699a5ec30182de054ecf`. If yours matches, your bytes are identical to the ones this chapter was tested with. The hash is appended to `hashes.txt`, a ledger we'll keep adding to.

#### Move in

The tree on the target disk has no `bin` yet. Now something needs to live in it, so we add it:

```bash
. ~/lemfs/env.sh
mkdir -p $LEMFS/bin
cp ~/lemfs/exit42 $LEMFS/bin/exit42
chroot $LEMFS /bin/exit42 ; echo "status=$?"
```

`chroot` is a tool from your build host (it runs a program with a folder as its whole world), and here it is only a visitor. It makes `/mnt/lemfs` the root of the process, and then runs our program. You should see `status=42` again.

Now look at what the program is living without:

```bash
chroot $LEMFS /bin/ls ; echo "status=$?"
```

`chroot` complains that it cannot find `/bin/ls` and exits with status 127. That is correct. The whole system on `/dev/vdb2` is one 132-byte file. It has no shell, no libc (the standard C library) and no `ls`. Next to this, a minimal Linux install is quite lavish.

**Checkpoint:** `readelf` and `objdump` agree with your intentions, the hash is in `hashes.txt`, and `/mnt/lemfs/bin/exit42` returns 42 from inside the chroot.

**What this proves:** the target disk, the mounts and the tiny tree all work, and an executable we wrote byte by byte runs on the kernel.

**Next, Chapter 3:** the crutch is a Bash function, so Bash is still doing the real work. We'll replace it with a program we wrote ourselves.
