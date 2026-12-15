---
title: "Read Me First"
slug: 00-read-me-first
kind: front
order: 0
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

**Preflight (30 seconds).** Run this once before Chapter 1. It only looks; it changes nothing except creating `~/lemfs`. A `FAIL` line means fix that first. A `WARN` line means something later may not work.

```bash
mkdir -p ~/lemfs && cd ~/lemfs
set +H
cat > ch0-preflight.sh <<'EOF'
# ch0-preflight.sh: can this machine build LEMFS? Prints ok / WARN / FAIL per check.
fail=0
say() { printf '%-6s %s\n' "$1" "$2"; if [ "$1" = FAIL ]; then fail=1; fi; return 0; }

# 1. Are you root, on 64-bit x86 Linux?
[ "$(id -u)" = 0 ]          && say ok "running as root"            || say FAIL "not root (open a root shell: su - or sudo -i)"
[ "$(uname -s)" = Linux ]   && say ok "Linux"                      || say FAIL "this is not Linux"
[ "$(uname -m)" = x86_64 ]  && say ok "x86-64 CPU"                 || say FAIL "CPU is $(uname -m); LEMFS needs x86_64"

# 2. Are the everyday tools here? (Chapter 1 installs the partitioning ones.)
for t in wget git python3 sha256sum tar sed awk file; do
  command -v $t >/dev/null && say ok "tool: $t" || say FAIL "missing tool: $t (section 1.1 installs these)"
done

# 3. Room to work: the book keeps its files in ~/lemfs
mkdir -p ~/lemfs
free_mb=$(df -Pm ~/lemfs | awk 'NR==2 {print $4}')
[ "$free_mb" -ge 8000 ] && say ok "disk space: ${free_mb} MB free in ~/lemfs" \
                        || say WARN "only ${free_mb} MB free in ~/lemfs; aim for 8000 or more"

# 4. Can we reach the places the book downloads from?
for u in https://github.com https://ftp.gnu.org https://lilypond.org; do
  wget -q --spider -T 15 "$u" && say ok "network: $u" || say WARN "cannot reach $u (needed from Part 2 on)"
done

[ $fail = 0 ] && echo "Good to go." || echo "Fix the FAIL lines first."
EOF
sh ch0-preflight.sh
```

**How the listings work.**

- Paste each listing as one block. Every one starts with `cd ~/lemfs`, so it does not matter where your shell was.
- A listing writes a file such as `ch16-1.sh` and then runs it. The scripts start from a clean slate where they can, so if one fails you can fix the cause and simply run the same script again.
- Never edit a listing by hand to "make it work". If a listing needs changing, the book publishes a new numbered one (`ch16-2.sh`) and says why.
- The big builds write logs next to their output (for example `mes-m2.log`). When something fails, the last twenty lines of the log are the first place to look.

**If a checkpoint does not match.**

| What you see | What it usually means | What to do |
| --- | --- | --- |
| `sha256sum: FAILED` on a download | A broken or changed download | Delete that file and run the listing again. Do not continue past a failed hash. |
| `command not found` for `kaem`, `M1`, `catm` or `M2-Planet` | A fresh shell that forgot the environment | `cd ~/lemfs/mes && . ./env.sh`, then retry. |
| `Segmentation fault` while building Mes | The wrong M2-Planet version | Re-run the Chapter 16 listing, then Chapter 17. |
| `Permission denied` | You are not root | Open a root shell (`su -` or `sudo -i`) and stay in it. |
| `No space left on device` | Out of room in `~/lemfs` | Check `df -h ~/lemfs`, free some space, re-run the listing. |
| `wget` fails or returns 403/404 | The network or a firewall in the way | Run the preflight again; try the URL in a browser. |
| `cannot execute binary file` in Chapters 21 and 22 | Your kernel will not run 32-bit programs | Use a standard distribution kernel (they do), or skip the 32-bit chapters for now. |

Still stuck? Send your friend (or the author) the section number and the last twenty lines of output. That is enough to find almost any problem here.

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
