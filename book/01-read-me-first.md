---
title: "Read Me First"
slug: 01-read-me-first
kind: front
order: 1
---

# Read Me First

Linux From Scratch teaches you to build a whole system with the compiler your host already had. That's a lovely project, and it is a bit like baking bread from scratch in a store-bought oven. LEMFS asks the rude follow-up: where did the oven come from?

In this book the answer is *bytes we typed ourselves*. We start with a blank disk and a kernel that Debian lent us, and we climb from there: a hand-built executable, a decoder, an assembler, a compiler, a kernel, a boot loader. Next to this, LFS feels like Linux Mint.

This is a workshop, not a manifesto. Every section is about five minutes of hands-on work (compiles can take longer, so go and get tea). Every section ends with a checkpoint you can see with your own eyes, and a one-line hint about what's next. Everything is built for real. If a section says "this prints 132", it does, and if it doesn't, the book is wrong and would like to hear about it.

### How to read this book

- **Interactive programs** (like `fdisk`) get tables: the prompt you'll see, what to type, and what should happen. One prompt at a time, like a very patient driving instructor.
- **Shell commands** get code blocks you can paste.
- **Everything runs as root on the build machine.** No `sudo`, no "now exit root". If a command is for some other machine (say, the computer hosting your virtual machine), it says **On the VM host**. There are very few.
- **Checkpoints are real.** Every later section assumes the earlier ones worked. If a checkpoint doesn't match, stop and fix it. Building on a wobbly foundation is how disks get hurt.
- **Your machine is not the author's machine.** The book was written on Debian 13 in a virtual machine, and says so where it matters. Wherever it says Debian, read "your build host". Wherever it names a disk like `/dev/vdb`, read "your target disk"; the commands use a variable, so you only name it once.

### Start here (read once, five minutes)

**Who this is for.** You can open a terminal and paste commands. If you cannot yet, that is fine: Part 0 below takes you from "I use Windows" to a working Debian in a virtual machine, one click at a time. You do not need to know how compilers work (that is the point of the book), and you do not need to have built Linux From Scratch before. If you are following along with a friend who is also building it, great: the numbers you check (hashes, byte counts, exit codes) will be the same on both machines.

**Not supported.** macOS (any Mac) and aarch64 / ARM64 computers (Apple Silicon, Windows-on-ARM laptops, Raspberry Pi). The book builds x86-64 software, and a virtual machine on an ARM computer is an ARM computer. Part 0 is written for Windows 10 and 11 on an ordinary Intel or AMD PC. If you already run x86-64 Linux, skip Part 0.

**What you need.** A 64-bit Linux machine you have root on, about 8 GiB of free space in your home directory for the build files, a second disk or disk image for the target (Chapter 1 explains the options), and an internet connection from Part 2 on. Parts 1 to 3 are a long weekend of work in small pieces. Individual builds range from a second to about ten minutes; the long ones say so.

**Names used in the book.**

| Name | Means |
| --- | --- |
| The build host | The Linux machine you type on. Anywhere the book says Debian, read "your distribution". |
| `lemfs-host` | The author's own build host, a Debian virtual machine. Where the roadmap says "run on lemfs-host", it means the author ran it there. You do not need a machine with that name. |
| `~/lemfs` | The work folder on the build host. Every listing starts by changing into it. |
| The target disk | The blank disk that becomes LEMFS. You choose it once in Chapter 1; after that the book uses a variable. |

**Preflight (30 seconds).** The check script lives at the end of §0.9, right after you have a root shell. If you are already on a Linux machine where you are root, jump there and run it before Chapter 1.

**Prefer buttons?** There is an interactive companion page for this book: [LEMFS Companion](https://claude.ai/artifact/VbURqaoTQmQULbWoj9YVoi). It tracks which sections you have finished, checks your pasted output against the checkpoints, generates the setup commands for your distro, and builds a help request you can paste into the LEMFS Discord.

**What the status words mean.** "Run on lemfs-host" means the author ran it on a real build host. "Run in the author's sandbox" means it was run in a throwaway environment against the same downloads but not yet on `lemfs-host`. "Plan" means not written yet. Nothing is marked as working unless its bytes have run.

### The chain

LEMFS is built in rounds, and each round is built from the one before it. Every round exists to get rid of one more thing we borrowed.

| Stage | Built on | Host dependency it removes |
| --- | --- | --- |
| LEMFS | Any x86-64 Linux build host (the author's is Debian 13) | The host's prebuilt compiler, assembler and linker. The host stays on as the kernel and housekeeping machine. |
| LEMEMFS | A booted LEMFS | The Linux build host |
| LEMEMEMFS | A booted LEMEMFS | Decided once LEMEMFS boots. No promises yet. |

### The ground rules

- **The build host is the construction site.** Its kernel and basic tools may run, inspect, hash and copy things. They don't supply LEMFS binaries.
- **The seed is exact bytes that we choose.** Bash may emit them. Bash does not pick opcodes or compute the ELF layout. That's our job.
- **Once a tool works, it builds the next tool.** The hex decoder generates the next stage. We never quietly swap in the host's compiler, assembler or linker for a stage we haven't built yet.
- **Honest status.** The roadmap at the end of the book says what's written, what's tested and what's still a plan. A stage doesn't count until its bytes have run.
