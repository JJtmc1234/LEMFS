# Linux Even More From Scratch (LEMFS)

&#91;image\]Dec 12, 2026 · @JJ\_tmc Multiversal

**New to Windows, or coming from a Mac? Skip straight to §0.0** (Part 0, about halfway down the page under "Part 0: Introduction to Linux"). It is a 15-minute tour of Windows for someone who knows macOS. Everyone else can just keep reading.

## Read Me First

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

# Part 0: Introduction to Linux (Start Here If You Have Never Used It)

If you can use Windows, you can do this part. By the end of it you will have a small, disposable Linux computer running inside a window on your Windows PC, and you will know enough about its text screen to follow the rest of the book. Nothing here can hurt your real computer: the Linux machine lives in a file, and deleting the file deletes the machine. Already comfortable with Linux and a terminal? Skip to Chapter 1.

**How long this takes.** About two and a quarter hours in total, and it is fine to split it over two or three evenings. Every section says how long it takes, and every section ends with a **Checkpoint**, a sentence that tells you what you should be looking at before you move on. If your screen matches the checkpoint, you are on track. If it does not, stop there; nothing later will work, and nothing is broken.

**Five rules for a calm first time:**

- **You cannot break your computer here.** Everything happens inside a pretend computer that lives in one file. The worst case is deleting the pretend computer and making a new one, which takes ten minutes.
- **Typing is the hard part, not thinking.** When the book shows a grey box of text, you copy it, paste it, press Enter. You do not need to understand every word yet. You will, a little at a time.
- **Copy exactly, including the spaces.** The computer is extremely literal. A missing space is the most common problem, and it is never your fault.
- **A red error message is information, not a verdict.** Read the last line of it. It usually says what is wrong in plain words. §0.10 lists the usual ones.
- **Take the snapshot, and take a break whenever you like.** §0.7 shows how to save the pretend computer's state, like a bookmark. After that, mistakes are cheap.

**Have these ready before you start:**

- **A pen and paper.** You will choose a password or two. Write them down and keep the paper somewhere safe. A forgotten password is the one thing here that costs real time.
- **Your PC plugged into the wall,** not running on battery. Downloads and installs take a while.
- **About 60 GB of free space** on your main drive (§0.2 shows you how to check) and **a steady internet connection.**
- **A second screen, a tablet or a phone to read this book on** if you can. Then you never have to flip between the book and the window you are working in.
- **Your phone, for photos.** If something looks wrong, photograph the whole screen. A picture is the best way to ask someone for help.
- **A kind of patience.** Some steps are just a progress bar. That is normal. Make tea.

*Status of this Part: written from VirtualBox's and Debian's own documentation and tested in pieces (the shell practice script was run; the VirtualBox and Debian installer screens were not clicked through by the author on Windows). If a screen looks different from the description, trust the screen and tell us what it said.*

**What is supported.** This book builds for **64-bit Intel or AMD computers (x86-64)** and this part is written for **Windows 10 or 11**.

- **macOS is not supported**, on Intel or Apple Silicon Macs.
- **aarch64 (ARM64) computers are not supported.** That means Apple Silicon Macs, Windows PCs with an ARM chip (some Surface laptops, for example), Raspberry Pis and similar. The machine code we type by hand in Part 1 is x86-64 machine code. A virtual machine on an ARM computer is an ARM computer too, so it would not run it.

Not sure which you have? In Windows, open **Settings, System, About** and look at **System type**. You want to read `64-bit operating system, x64-based processor`. If it says `ARM-based processor`, this book is not for that machine, but it is for anyone else's ordinary PC.

**Used to a Mac, new to this Windows PC?** Read §0.0 first. It is a 15-minute tour of Windows for someone who knows macOS, written so you never have to guess what a button is called. Your Mac is not needed for anything in this book; you can leave it on the desk and keep this page open on it if that is comfier.

**Two tracks.** The book offers two ways to make the pretend computer. The **Home track** uses VirtualBox and works on any Windows 10 or 11. The **Pro track** uses Hyper-V Manager, which comes with Windows 11 Pro, Enterprise and Education. §0.2a helps you choose, and the two tracks join up again at §0.7.

### 0.0 Coming From a Mac: Windows in 15 Minutes (15 min)

The book runs on a Windows PC because it needs an ordinary Intel or AMD computer, and a Mac cannot be one. That is a fact about chips, not about you. Everything you already know about computers still works; Windows just names things differently. Here is the translation.

| On a Mac you say or press | On Windows it is |
| --- | --- |
| Command (⌘) key shortcuts | **Ctrl** instead: Ctrl+C copy, Ctrl+V paste, Ctrl+Z undo, Ctrl+S save, Ctrl+F find |
| Spotlight (⌘ Space) | Press the **Windows key** (the one with four squares, bottom left of the keyboard) and just start typing |
| Finder | **File Explorer** (the yellow folder on the taskbar, or Windows key + E) |
| The Dock | The **taskbar**, along the bottom of the screen |
| The menu bar at the very top | Menus live **inside each window**, at its top. There is no bar at the top of the screen |
| ⌘Q to quit an app | **Alt+F4**. The red X in the corner of a window usually closes the window, and the app with it |
| Force Quit (⌘ Option Esc) | **Ctrl+Shift+Esc** opens Task Manager; click the stuck app, then **End task** |
| ⌘ Tab to switch apps | **Alt+Tab** |
| Screenshot (⌘ Shift 4) | **Windows key + Shift + S**, then drag a box. It goes on the clipboard: paste it with Ctrl+V |
| System Settings | **Settings**: Windows key + I |
| Trash | **Recycle Bin**, on the desktop |
| Two-finger click | Right-click works the same on most touchpads. With a mouse, use the **right button** |
| The Apple menu, Restart and Shut Down | Click the **Start button** (the four squares), then the **power icon** |

Five things that surprise people from a Mac:

- **Windows Update restarts the computer sometimes**, usually when you are not using it. It is normal. Let it finish and do not hold the power button.
- **You already have an antivirus.** It is called Windows Security and it is built in. Do not install a second one because a pop-up told you to.
- **Downloads go to the Downloads folder**, in File Explorer's list on the left. Everything you download for this book will be there.
- **Hidden file endings.** Windows hides endings like `.iso` by default. In File Explorer click **View**, then **Show**, then tick **File name extensions**. It helps later, when we need to tell a `.iso` from a `.iso.txt`.
- **A new window can hide behind another.** If you cannot find something you just opened, press Alt+Tab, or click its icon in the taskbar.

Six clicks you should do once, right now, so Windows feels familiar:

1. Press the Windows key, type `settings`, press Enter.
2. Click **System**, then **About**. Write down what **Edition** says (Home or Pro). We need it in §0.2a.
3. In File Explorer: View, Show, tick **File name extensions**.
4. Press Windows key + Shift + S, drag a box around anything, and paste it into Notepad's cousin: open **Paint** and press Ctrl+V. If a picture appears, you can screenshot an error for help, which is the most useful skill in this book.
5. Press Ctrl+Shift+Esc to open Task Manager once, look at it, and close it. You will use it in §0.2.
6. Press Alt+Tab with two windows open and watch it swap.

### 0.1 Words You Will Meet (5 min)

| Word | What it means here |
| --- | --- |
| **Linux** | An operating system, like Windows is one. It is free, it is what most servers run, and this book builds one from nothing. |
| **Debian** | One popular "flavour" of Linux (a *distribution*). We use it as a construction site: a working Linux we stand on while we build our own. |
| **Virtual machine (VM)** | A pretend computer that runs in a window on your real one. It has its own screen, disks and keyboard, and it can be thrown away without a trace. |
| **VirtualBox** | The free program that makes and runs VMs. |
| **Host and guest** | The **host** is your real Windows PC. The **guest** is the Linux inside the VM. |
| **Terminal (or shell)** | A window where you type commands instead of clicking. It looks like a 1980s hacker movie. It is mostly just very precise file management. |
| **ISO file** | A single file that is a copy of an installer disc. VirtualBox treats it as a DVD that is already in the drive. |
| **Root** | The all-powerful administrator account on Linux. It can change or delete anything, which is why we only use it inside the throwaway VM. |

Analogy: the host is your kitchen. The VM is a toy kitchen you set up on the table. You can burn everything in it, throw it in the bin, and your real kitchen is fine. We are going to cook in the toy kitchen.

### 0.2 Check Your PC (5 min)

You need:

| Thing | You need | Notes |
| --- | --- | --- |
| Windows | 64-bit Windows 10 or 11 | Home or Pro both work. |
| Processor | x64 (Intel or AMD), not ARM | See the note above. |
| Memory (RAM) | 8 GiB works, 16 GiB is comfortable | The VM borrows 4 to 8 GiB while it runs. |
| Free disk space | About 60 GiB on drive C | The VM disks grow only as they fill, but leave room. |
| Internet | Yes | For downloading, and from Part 2 on for fetching source code. |
| Time | A relaxed afternoon for this whole part | Most of it is downloading and waiting. |

One more check, and it matters. VirtualBox needs your processor's virtualization feature switched on. In Windows, press **Ctrl+Shift+Esc** to open Task Manager, click the **Performance** tab, click **CPU**, and look at the bottom right for **Virtualization**. It should say **Enabled**. If it says **Disabled**, restart the PC, open its firmware settings (the key is usually shown at startup: Del, F2, F10 or Esc), find a setting called *Intel Virtualization Technology*, *VT-x*, *AMD-V* or *SVM Mode*, enable it, save, and reboot. If it says *A hypervisor has been detected* instead, that is a different thing, and the next section is about it.

**Checkpoint:** Task Manager says your processor is x64 and shows `Virtualization: Enabled` (or the hypervisor line). **Next, §0.2a:** pick your track.

### 0.2a Pick Your Track: Home or Pro (2 min)

**Windows 10 Home?** Take the **Home track** (VirtualBox). Hyper-V Manager does not exist on Home, on Windows 10 or 11, so there is nothing to choose. Everything in §0.3 to §0.10 works the same on Windows 10. The only differences are cosmetic: Settings looks a little different, and the Start menu is on the left. One real catch: Windows 10 stopped getting free security updates in October 2025. It still runs the book fine, but it should not be doing banking on the open internet forever. Part 0 will not make that better or worse.

There are two ways to make the pretend computer, and you only do one. Both end in the same place: a Debian VM called `lemfs-host` with a 40 GB disk. From §0.7 on, the book is the same for both.

|  | Home track | Pro track |
| --- | --- | --- |
| Program | VirtualBox, free from Oracle | Hyper-V Manager, built into Windows |
| Works on | Windows 10 or 11, any edition | Windows 11 Pro, Enterprise or Education only. Windows Home does not have it. |
| Speed | Full speed once Windows' own hypervisor is off. If it stays on, a green turtle appears and builds run slower. | Full speed. It uses the Windows hypervisor directly, so it works alongside WSL2 and Docker. |
| Copy and paste between Windows and the VM | Possible, with an optional extra (Guest Additions) | Not set up. You copy inside the VM, with this book open in its Firefox. |
| Boot mode (matters in Chapter 1) | BIOS | UEFI (Generation 2) |
| Sections you do | §0.3, §0.4, §0.5, §0.6, §0.7 | §0.5, §0.6p, §0.7 |

Not sure? The **Edition** you wrote down in §0.0 decides the first half: **Home** means the Home track. On **Pro**, take the Home track if you want the more detailed instructions, or the Pro track if you use WSL2 or Docker and do not want to switch them off.

**Checkpoint:** you know your track. **Next:** Home track, §0.3. Pro track, skip ahead to §0.5.

### 0.3 Home Track: Install VirtualBox (10 min)

*Home track. On the Pro track? Skip to §0.5.*

1. Open a browser and go to `virtualbox.org`, then click **Downloads**.
2. Click **Windows hosts**. At the time of writing the current version was 7.2.22 and the file was named like `VirtualBox-7.2.22-175245-Win.exe`. Yours may be newer, which is fine.
3. Ignore the **Extension Pack** and the **SDK** downloads. You do not need either.
4. Run the downloaded file. Click **Next** through the installer and leave every option at its default. It warns that your network will disconnect for a moment. That is normal. Click **Yes**, then **Install**.
5. If Windows asks whether to allow the installer to make changes, click **Yes**. If it asks whether to install device software from Oracle, click **Install**.
6. Click **Finish**. VirtualBox opens.

**Checkpoint:** a window called **Oracle VirtualBox Manager** (or just VirtualBox) is open and says "Welcome to VirtualBox!". **Next, §0.4:** one possible snag.

### 0.4 Home Track: The Hyper-V Question (5 min, and only if it applies)

Windows has its own virtualization engine, called the **Windows hypervisor**. A few Windows features switch it on: Hyper-V, Virtual Machine Platform, Windows Hypervisor Platform, Windows Sandbox, WSL2 (Windows Subsystem for Linux) and the *Memory Integrity* security feature in Windows 11. When any of those is on, Windows owns the processor's virtualization feature, and VirtualBox has to run through Windows instead. It still works, but VirtualBox shows a small **green turtle** icon in the bottom right of the VM window, and it is the VM equivalent of walking through mud.

You do not have to decide now. Do §0.5 to §0.7, start the VM, and look at the bottom right of its window.

| You see | Meaning | What to do |
| --- | --- | --- |
| A small chip icon (not a turtle) | VirtualBox has the processor to itself | Nothing. Carry on. |
| A **green turtle** | Windows hypervisor is on | Choose **A or B** below. |

**A. Without Hyper-V (recommended on Windows Home).** The builds are noticeably quicker. You give up the Windows features above while you work through the book, and you can turn them back on afterwards.

1. Press **Win+R**, type `optionalfeatures`, press Enter.
2. Untick **Hyper-V** (with all its sub-boxes), **Virtual Machine Platform**, **Windows Hypervisor Platform** and **Windows Sandbox**. Untick **Windows Subsystem for Linux** too, unless you actually use WSL2. Click **OK** and let Windows restart.
3. If the turtle is still there after the restart, two more things can be holding on. In **Windows Security, Device security, Core isolation**, switch **Memory integrity** off. Then open **Command Prompt as administrator** (search for `cmd`, right-click, Run as administrator), type `bcdedit /set hypervisorlaunchtype off`, press Enter, and restart. To undo that later, run the same line with `auto` instead of `off`.
4. Start the VM again. The turtle should be a chip.

We have seen forum reports that unticking the boxes alone does not always fully switch it off, which is why step 3 exists. Your Windows may differ. If you get stuck, route B below always works.

**B. Keep Hyper-V on and stay with VirtualBox.** Use this if you rely on WSL2, Docker or similar. VirtualBox still runs the VM, only slower. Everything in this book still works. The early chapters are quick anyway. The slowest listing in Part 3 takes about five minutes on a fast machine with the turtle off, so expect it to take noticeably longer. Give the VM more time and do not close it because it looks frozen.

**What about VMware?** VMware Workstation has the same problem as VirtualBox. With the Windows hypervisor on, it also runs through Windows' slower interface, so switching programs does not fix the turtle. Pick route A, or use the Pro track (§0.6p) instead.

**Checkpoint:** you know which of A or B you are on. **Next, §0.5:** get Debian.

### 0.5 Download Debian (DVD-1) (15 min, mostly waiting)

Debian comes on a set of installer discs. **DVD-1** is the first one: about 4 GB, and it contains everything the installer needs to get a working system without downloading much else.

1. Go to this folder in your browser: `https://mirrors.edge.kernel.org/debian-cd/current/amd64/iso-dvd/`. (It is a list of files, which is how mirror sites look. The official page, `debian.org`, has the same files under its download section.)
2. Click the file named like `debian-13.x.x-amd64-DVD-1.iso`. The `13` is the Debian version this book uses. The numbers after it change every few months, so take the newest `13`. The `amd64` means 64-bit Intel or AMD. It is the right choice for AMD and Intel alike. **Do not** pick `arm64`.
3. Wait for about 4 GB to download. Keep it somewhere easy, such as your Downloads folder.

Optional but good practice, to check the download is not corrupted: in the same folder on the mirror there is a small file named `SHA256SUMS`. Open it and find the line for your ISO. Then in Windows, open **Command Prompt**, go to your Downloads folder with `cd %USERPROFILE%\Downloads`, and run `certutil -hashfile debian-13.x.x-amd64-DVD-1.iso SHA256` (use your real file name). The long string of letters and digits it prints must match the one on that line.

**Checkpoint:** you have a file named `debian-13...-amd64-DVD-1.iso` of about 4 GB. **Next, §0.6 (Home) or §0.6p (Pro):** build the VM.

### 0.6 Home Track: Make the Virtual Machine in VirtualBox (10 min)

1. In VirtualBox, click **New**.
2. **Name:** `lemfs-host`. Leave **Folder** alone. For **ISO Image**, click the dropdown, choose **Other**, and pick your Debian ISO. VirtualBox fills in Type: Linux and Version: Debian (64-bit).
3. Tick **Skip Unattended Installation**. This makes VirtualBox mount the ISO and leave the installing to you. It is more typing, and it is how you learn what the installer is doing. Click **Next**.
4. **Base Memory:** 8192 MB if your PC has 16 GiB of RAM, otherwise 4096 MB. **Processors:** 4 (do not give the VM more than half of what your PC has). Leave **Enable EFI** unticked. Click **Next**.
5. **Virtual Hard Disk:** choose **Create a Virtual Hard Disk Now** and set the size to **40 GB**. Leave **Pre-Allocate Full Size** unticked, so the file only grows as Debian fills it. Click **Next**, then **Finish**.

One more setting makes the screen less fiddly. Select your new VM, click **Settings**, then **Display**, and set **Video Memory** to 128 MB. Click **OK**.

**On a big PC** (say 16 cores and 64 GiB of RAM or more), go bigger in step 4 and the building chapters will finish sooner: **Base Memory 32768 MB** and **Processors 12**. The 40 GB disk is still right for this Part. Do not give the VM more than about half your RAM or cores, because Windows still needs its share. If VirtualBox warns that the settings are too high, lower the Processors number until the warning goes.

**Checkpoint:** `lemfs-host` is in the list on the left, with "Powered Off" under its name. **Next, §0.7:** install Debian into it.

### 0.6p Pro Track: Make the Virtual Machine in Hyper-V Manager (15 min)

*Pro track only. Home track: skip to §0.7.* This is for Windows 11 Pro, Enterprise or Education. Hyper-V Manager is Microsoft's own VM program. It ships with those editions and runs on the Windows hypervisor directly, so there is no turtle, and it is happy next to WSL2 and Docker. Windows Home does not have it; use the Home track there. Do §0.5 first, because the wizard below asks for the Debian file. Honesty note: these steps come from Microsoft's documentation and were not clicked through on a real Windows machine for this book.

1. Press **Win+R**, type `optionalfeatures`, press Enter. Tick **Hyper-V** (with all its sub-boxes), click **OK**, and let Windows restart.
2. Press the Windows key, type `Hyper-V Manager`, and open it. Click your computer's name on the left.
3. In the right-hand **Actions** pane, click **New**, then **Virtual Machine**. The wizard asks, in this order: **Name** `lemfs-host`; **Generation 2**; **Startup memory** `8192` MB (or `4096` if your PC has 8 GB total); **Networking** Default Switch; **Virtual hard disk** create one, `40` GB; **Installation options** Image file (.iso), pointed at the Debian DVD-1 file from §0.5. Click **Finish**.
4. Do not start it yet. Right-click `lemfs-host`, choose **Settings**. Under **Security**, **untick Enable Secure Boot**. Under **Processor**, set **Number of virtual processors** to `4`. Click **OK**.
5. Double-click `lemfs-host` to open its window, click **Start**, and continue at §0.7. Two differences: the VM boots with UEFI, so the installer never asks where to put GRUB (it just does it), and Hyper-V calls snapshots **Checkpoints** (right-click the VM, **Checkpoint**).
6. Later, when §0.9 says to add the second disk, do this instead of its VirtualBox clicks. Shut the VM down, open its **Settings**, click **SCSI Controller**, **Hard Drive**, **Add**, then **New**, pick **Dynamically expanding**, name it `lemfs-target`, size `64` GB. Start the VM again. Expect `sda` at about 40G and `sdb` at about 64G, same as everywhere else.

The Hyper-V window does not share the clipboard with Debian by default, so the copy-paste route from §0.9 (Firefox inside the VM, with this book open) is not optional on route B.

**Checkpoint:** `lemfs-host` is listed in Hyper-V Manager with its state shown as **Off**, and its Settings show Secure Boot unticked. **Next, §0.7:** install Debian into it.

### 0.7 Install Debian (30 min)

Select `lemfs-host` and click **Start**. A new window opens with a boot menu. Click inside it once so it captures the mouse, and press Enter on **Graphical install** (or **Install**; both do the same thing). If the mouse is stuck inside the VM, press the **right Ctrl key** to release it.

**Pro track:** in Hyper-V Manager, double-click `lemfs-host` to open its window, then click **Start** and click inside the window. The boot menu is the same. To get the mouse back out of the window, press **Ctrl+Alt+Left Arrow**. Because the Pro VM boots with UEFI, you will not see the "Install the GRUB boot loader" question in the table below; the installer does that step by itself.

The installer asks questions in this order. Answers that are not listed here, take the default.

| Screen | What to do |
| --- | --- |
| Language, Location, Keyboard | Pick yours. |
| Hostname | `lemfs-host` (it is only a name). |
| Domain name | Leave it empty. |
| Root password | **Set one, and remember it.** The book relies on a root shell. Write it down. |
| Full name, username, password | Make an ordinary user for yourself. Use any name. |
| Time zone | Pick yours. |
| Partition disks | Choose **Guided - use entire disk**, the only disk (40 GB), **All files in one partition**, then **Finish partitioning and write changes to disk**, then **Yes**. This is safe: the only disk the installer can see is the VM's own empty one. |
| Scan extra installation media? | **No**. |
| Package manager (mirror) | Pick **Yes**, choose your country and accept `deb.debian.org`. This lets Debian download updates. |
| Popularity contest | Your choice. **No** is fine. |
| Software selection | Tick **Debian desktop environment** and **Xfce** (light, simple, fast). Also tick **SSH server** and **standard system utilities**. Untick anything else heavy. GNOME or KDE are fine too if you have 16 GiB of RAM. |
| Install the GRUB boot loader | **Yes**, and pick the only disk it offers, `/dev/sda`. |
| Installation complete | Click **Continue**. The VM restarts. |

The install takes a while. It is normal for the progress bar to sit still for minutes at a time. If you get a message at the end that the installation media could not be ejected, that is fine: VirtualBox ejects it for you.

You should arrive at a login screen. Log in with your **ordinary user** name and password, not root.

**Take a snapshot now.** A *snapshot* is a save point for the whole VM. In the VirtualBox window, shut the VM down from inside (the power button in the Linux menu), then select `lemfs-host`, click **Snapshots** (next to Details), then **Take**, and name it `fresh-debian`. If you ever wreck the VM while learning, you can go back to this exact moment in about a minute.

**Pro track:** Hyper-V calls snapshots *Checkpoints*. Shut the VM down from inside, then in Hyper-V Manager right-click `lemfs-host`, choose **Checkpoint**, then right-click the new entry in the **Checkpoints** box, choose **Rename**, and call it `fresh-debian`.

**Checkpoint:** you are looking at a Debian desktop, logged in as your ordinary user, and you have a snapshot called `fresh-debian`. **Next, §0.8:** get a terminal and learn to talk to it.

### 0.8 Your First Terminal (20 min)

On the Debian desktop, open the **Applications** menu (top left) and look for **Terminal Emulator** (or just **Terminal**). Click it. You get a window with a line of text and a blinking cursor. That line is the **prompt**, and it reads something like this:

```text
yourname@lemfs-host:~$
```

Read it from left to right: *who you are* (`yourname`), *which computer* (`lemfs-host`), *where you are* (`~`, which is short for your home folder), and `$`, which means "I am an ordinary user and I am waiting for a command". You type a command, press **Enter**, it runs, and the prompt comes back. That is the entire user interface.

Three things that save a lot of pain:

- **Pasting into a terminal is Ctrl+Shift+V**, not Ctrl+V. Copying out of a terminal is Ctrl+Shift+C. (Plain Ctrl+C in a terminal means "stop what you are doing".)
- Press the **Tab** key to finish a half-typed name. Type `cd Doc`, press Tab, and it becomes `cd Documents/`.
- Press the **Up arrow** to bring back the previous command.

Now the commands. Type each one and press Enter. Lines starting with `#` are comments: you can leave them out.

```bash
pwd                 # "print working directory": where am I?
ls                  # list the files here
mkdir practice      # make a folder named practice
cd practice         # go into it
pwd                 # now it ends in /practice
cd ..               # go up one level (two dots mean "the parent folder")
cd                  # on its own, go back home
```

A folder is also called a *directory*. They nest like boxes in boxes. The **path** `/home/yourname/practice` means "start at the very top (`/`), go into `home`, then `yourname`, then `practice`". `~` is shorthand for `/home/yourname`.

**Checkpoint:** `pwd` printed `/home/` followed by your user name, and then something ending in `/practice` after you went into the folder. If you typed something and got `command not found`, check the spelling. The shell is very literal.

Now let us make, read, copy, search and delete some files, in one go. This is a **paste block**: the first time you see it, the book will show you a large chunk of text like this and you paste it whole. It makes a small playground, does things in it, and then deletes the playground.

```bash
cd ~
set +H
cat > playground.sh <<'EOF'
# playground.sh: a safe tour of everyday commands
cd ~
set +H

# Make a practice folder, with a subfolder, and go inside
mkdir -p ~/playground/notes
cd ~/playground

# Write a small text file two ways
echo "hello from the shell" > hello.txt
cat > notes/shopping.txt <<'EOT'
milk
bread
a very small compiler
EOT

# Look around
pwd
ls
ls -l notes
cat hello.txt
cat notes/shopping.txt

# Copy, rename, count, search
cp hello.txt hello-copy.txt
mv hello-copy.txt notes/greeting.txt
wc -l notes/shopping.txt
grep compiler notes/shopping.txt

# Tidy up: delete the whole playground (careful with rm -r!)
cd ~
rm -r ~/playground
ls
EOF
sh playground.sh
```

What just happened, line by line:

| You saw | What it means |
| --- | --- |
| `cat > playground.sh <<'EOF'` ... `EOF` | A **heredoc**. It says: "everything until the word `EOF` goes into a file called `playground.sh`". The book uses this trick for every listing. |
| `set +H` | Turns off a shell feature that treats `!` specially, so pasted text with an exclamation mark does not get mangled. You will see it everywhere. |
| `sh playground.sh` | Runs the file as a list of commands. |
| `echo "..." > hello.txt` | `>` sends output into a file instead of the screen. |
| `ls -l notes` | The `-l` is an *option*. It asks for the long listing, with sizes and dates. |
| `rm -r` | Delete a folder and everything in it. There is **no recycle bin**. It is the one command to be careful with. |

**Checkpoint:** you saw `hello from the shell`, then the three shopping lines, then `3 notes/shopping.txt`, then `a very small compiler`, and the very last `ls` listed `playground.sh` and not the `playground` folder.

Two more things worth knowing:

- **Getting help.** `ls --help` shows the options for `ls`. `man ls` opens its full manual; press `q` to leave it.
- **Stopping a command.** If something is running and you want it to stop, press **Ctrl+C**.

### 0.9 Root, Copy-Paste, and the Second Disk (20 min)

**Becoming root.** The book wants a root shell. Because you set a root password in §0.7, you get one like this:

```bash
su -
```

It asks for the root password (typing shows nothing, not even dots; that is normal). The prompt changes: `root@lemfs-host:~#`. The `#` instead of `$` is the warning sign. Anything you do now can change or delete anything on the VM. That is fine, because it is a throwaway VM and you have a snapshot, but stay alert. Type `exit` to go back to being an ordinary user. We will stay root for the whole book. (You will not use `sudo` in this book. You set a root password, so su - is all you need.)

**How to get the book's commands into the VM.** Every listing in the book is long, and typing it by hand is miserable. You have two good options:

1. **Open the book inside the VM.** The Debian desktop comes with a web browser (**Firefox ESR**). Open this book in it. Select a listing, copy it with Ctrl+C in the browser, and paste into the terminal with Ctrl+Shift+V. Copy and paste *within* the VM always works. This is the one to use.
2. **Shared clipboard with Guest Additions.** This lets you copy in Windows and paste in the VM. It is optional and fiddlier. In the VM, as root, install the build tools with `apt install -y build-essential dkms linux-headers-amd64`, then in the VM window choose **Devices, Insert Guest Additions CD image**, run the installer from that disc, reboot, and set **Devices, Shared Clipboard** to **Bidirectional**. We have not run these exact steps ourselves, so treat them as a pointer, not a promise.

**Add the second disk.** Chapter 1 destroys one disk on purpose, so it needs a spare to destroy. We add it only now, so the Debian installer never had two disks to confuse.

**Pro track:** skip the VirtualBox clicks and the Guest Additions option in this section. Add the 64 GB disk with the last step of §0.6p instead, copy and paste inside the VM (option 1), and make your second save point a Hyper-V Checkpoint named `ready-for-chapter-1`.

1. Shut the VM down: in the terminal (as root) type `poweroff`. Wait until its window closes.
2. In VirtualBox, select `lemfs-host`, click **Settings**, then **Storage**.
3. Next to **Controller: SATA**, click the little **Adds hard disk** icon (a disk with a plus), then **Create**.
4. Choose **VDI**, **Next**. Leave **Dynamically allocated** as it is. Set the size to **64 GB** and the name to `lemfs-target`. Click **Finish** (or **Create**), make sure it is highlighted in the list, and click **Choose**. Click **OK**.
5. Start the VM, log in, open a terminal, become root with `su -`, and run:

```bash
lsblk -o NAME,SIZE,TYPE,MOUNTPOINTS
```

**Checkpoint:** two disks. One is about 40G, with partitions underneath it that have mountpoints such as `/` (that is Debian, usually named `sda`). The other is about 64G, with **no partitions and nothing in the MOUNTPOINTS column** (usually `sdb`). That empty one is the target disk, the one Chapter 1 is allowed to destroy. If your names differ, trust the sizes and the empty MOUNTPOINTS column, not the letters.

Shut down once more and take another snapshot named `ready-for-chapter-1`. Then start the VM again, become root (`su -`), and run the preflight script just below. When it says `Good to go.`, you are ready. On a fresh Debian it is normal for a few FAIL lines to say that tools such as \`wget\` or \`git\` are missing: section 1.1 installs them. Any other FAIL, fix first.

**Preflight (30 seconds).** Run this once before Chapter 1. It only looks; it changes nothing except creating `~/lemfs`. A `FAIL` line means fix that first. A `WARN` line means something later may not work.

```bash
mkdir -p ~/lemfs && cd ~/lemfs
set +H
cat > ch0-preflight.sh <<'EOF'
# ch0-preflight.sh: can this machine build LEMFS? Prints ok / WARN / FAIL per check.
fail=0
say() { printf '%-6s %s\n' "$1" "$2"; if [ "$1" = FAIL ]; then fail=1; fi; return 0; }

# 1. Are you root, on 64-bit x86 Linux?
[ "$(id -u)" = 0 ]          && say ok "running as root"            || say FAIL "not root (open a root shell: su -)"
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
| `Permission denied` | You are not root | Open a root shell (`su -`) and stay in it. |
| `No space left on device` | Out of room in `~/lemfs` | Check `df -h ~/lemfs`, free some space, re-run the listing. |
| `wget` fails or returns 403/404 | The network or a firewall in the way | Run the preflight again; try the URL in a browser. |
| `cannot execute binary file` in Chapters 21 and 22 | Your kernel will not run 32-bit programs | Use a standard distribution kernel (they do), or skip the 32-bit chapters for now. |

Still stuck? Send your friend (or the author) the section number and the last twenty lines of output. That is enough to find almost any problem here.

**Pause and notice what you just did.** You downloaded an operating system, built a computer out of a file, installed Linux on it, learned to talk to it in text, and attached a blank disk to it, which is the same job a real builder does. If you never read another page, that was a real accomplishment. Take a break. When you come back, the pretend computer will be exactly where you left it.

**Next:** Chapter 1. Debian is the construction site; the book is where the building starts.

### 0.10 When Something Goes Wrong (reference)

| What you see | What it usually means | What to do |
| --- | --- | --- |
| VirtualBox says VT-x or AMD-V is not available, or the VM will not start | Virtualization is off in your firmware | Section 0.2: enable it in your PC's firmware settings. |
| A **green turtle** at the bottom right of the VM window, and everything is slow | The Windows hypervisor (Hyper-V and friends) is on | Section 0.4. |
| The mouse is stuck inside the VM window | VirtualBox captured it | Press the **right Ctrl key** to release it. |
| The VM screen is tiny or cannot be resized | No Guest Additions | Use **View, Virtual Screen** to scale it, or the optional Guest Additions in 0.9. |
| No internet inside the VM | Network setting | Shut the VM down, **Settings, Network**, set **Attached to** to **NAT**, and start it again. |
| The installer asks to "Scan extra installation media" | Debian offers to read more discs | Say **No**. |
| You typed the root password wrong, or forgot it | The classic | Restore the `fresh-debian` snapshot from 0.7 and repeat 0.8 and 0.9. That is what the snapshot is for. |
| You broke something while learning | It happens | Restore the most recent snapshot. A snapshot is a save point for the whole VM. |
| The terminal does nothing when you paste with Ctrl+V | Terminals use a different shortcut | Ctrl+Shift+V. |
| Pro track: Hyper-V says the image's hash or certificate is not allowed, and the VM will not boot | Secure Boot is still on | Shut the VM down, open its Settings, click Security and untick Enable Secure Boot (§0.6p). |
| Pro track: there is no Hyper-V Manager in the Start menu | Windows Home, or the Hyper-V feature is not switched on | On Windows Home, use the Home track. Otherwise tick Hyper-V in optionalfeatures (§0.6p, step 1) and restart. |

Still stuck? Take a photo or screenshot of the whole screen, note the section number, and ask whoever gave you this book, or post it in the LEMFS Discord.

# Part 1: A Bootstrap Environment

Chapters 1 to 9. We start with an empty disk and a Debian guest, and finish with a tree whose every tool we typed ourselves: a hex decoder, an assembler with names, a macro layer, three small compilers, and a tool written in the C that the last of them understands. Part 2 uses that tree to build other people's software.

## Chapter 1: Break Ground

By the end of this chapter you'll have a disk carved into partitions, formatted, mounted, and holding the smallest directory tree we can justify. The disk can be a real one, a virtual one, or a file pretending to be one. There is no machine code yet. This chapter is about the dirt: you can't build anything until you've decided where it stands. It is also the chapter that adapts to you. You pick the target disk, the firmware (UEFI or BIOS) and the partitioning tool, and everything after it works the same whichever you picked.

### §1.1 The Lay of the Land

LEMFS needs three things: a Linux machine to build on, a root shell on it, and somewhere to build. The build machine can be anything that runs x86-64 Linux: a laptop, a spare box, a cloud server, or a virtual machine on your own computer. A virtual machine is the comfortable choice, because the worst thing this chapter can do is partition the wrong disk, and a VM's disks are disposable. Real hardware works too. It just has fewer undo buttons.

**Coming from Part 0?** Good news: you already have all three. Your build machine is the `lemfs-host` VM, you became root with `su -`, and the preflight said `Good to go.` Your target is the second, empty disk you added in §0.9 (about 64 GB, usually `/dev/sdb`; the Debian disk you booted from is `/dev/sda`, and §1.2 shows you how to tell them apart anyway). Your firmware is **BIOS** if you used VirtualBox with *Enable EFI* left unticked, and **UEFI** if you used Hyper-V Manager with a Generation 2 VM. Remember that choice for §1.3. You still need to run the install block at the end of this section; it fetches the partitioning tools and takes a few minutes.

| Thing | You need | The author used |
| --- | --- | --- |
| Build machine | Any x86-64 Linux with a root shell, a few cores and about 4 GiB of RAM | Debian 13 with KDE, in a QEMU/KVM guest (36 vCPUs and 64 GiB of RAM, which is a ridiculous amount of machine for something this small) |
| Target storage | A disk the machine is not running from: 32 GiB or more, and 64 GiB is comfortable | A blank 512 GiB virtual disk |
| Firmware | BIOS or UEFI. Your pick; this chapter covers both | UEFI (Q35 with OVMF) |
| Network | Needed to fetch source code from Part 2 on | Yes |

Think of the build machine as the foreman on a construction site. It has a truck, a crane and a coffee machine. It does not get to design the building, and none of its parts go into the building. We'll borrow its kernel to run our programs and its basic tools to inspect and copy things, and that's all.

No `sudo` here. Open a root shell (an administrator login) once (`su -`) and stay in it. The machine is a sandbox we can wreck and rebuild.

First, bring the machine up to date and make sure all seven partitioning tools are installed, because §1.4 teaches all of them. This is the one place where the host's package manager does real work. It installs tools for *us* to use, and none of it goes into LEMFS.

**Step zero: ask the machine what it is.** Every Linux distribution carries a small file, `/etc/os-release`, that says who it is. Read it first, because the install command in the next block depends on the answer.

```bash
cat /etc/os-release
```

Look at the `ID=` line (and `ID_LIKE=` if there is one). `debian` or `ubuntu` means `apt`, `fedora` means `dnf`, `arch` means `pacman`, `opensuse` means `zypper`. The script below reads the same file and picks for you. Only the Debian branch has been run by the author; the others use the standard package names and are untested.

```bash
# Pick the package manager from /etc/os-release, then install the tools.
# Run as root. Tested on Debian 13; the other branches use the usual package names.
. /etc/os-release
case " $ID $ID_LIKE " in
  *" debian "*|*" ubuntu "*)
    apt update && apt full-upgrade -y
    apt install -y util-linux fdisk gdisk parted dosfstools e2fsprogs wget git python3 ;;
  *" fedora "*|*" rhel "*)
    dnf upgrade -y
    dnf install -y util-linux gdisk parted dosfstools e2fsprogs wget git python3 ;;
  *" arch "*)
    pacman -Syu --noconfirm
    pacman -S --noconfirm --needed util-linux gptfdisk parted dosfstools e2fsprogs wget git python ;;
  *" suse "*|*" opensuse "*)
    zypper --non-interactive update
    zypper --non-interactive install util-linux gptfdisk parted dosfstools e2fsprogs wget git python3 ;;
  *)
    echo "Unknown distro: $PRETTY_NAME. Install by hand: fdisk sfdisk cfdisk gdisk cgdisk sgdisk parted mkfs.vfat mkfs.ext4 wget git python3" ;;
esac
```

If the upgrade installed a new kernel, reboot now (`systemctl reboot`) and come back as root. Then confirm where you are:

```bash
id -u ; uname -m
[ -d /sys/firmware/efi ] && echo "this machine booted via UEFI" || echo "this machine booted via BIOS"
for t in fdisk cfdisk sfdisk parted gdisk cgdisk sgdisk mkfs.vfat mkfs.ext4; do
  command -v $t > /dev/null && echo "ok       $t" || echo "MISSING  $t"
done
```

**Checkpoint:** it prints `0` (you're root), `x86_64`, one firmware line, and nine `ok` lines with no `MISSING`.

**Next, §1.2:** pick the disk we're allowed to wreck.

**Six words you will meet in this chapter.** New to partitioning? Read this table once and skim it again whenever a word trips you.

| Word | Plain meaning |
| --- | --- |
| Disk | The whole storage device, like `/dev/vdb`. One disk, one name. |
| Partition | A numbered slice of a disk, like `/dev/vdb2`. A disk is cut into slices so each can hold something different. |
| Partition table (GPT) | The map at the start of the disk that says where each slice begins and ends and what it is for. GPT is the modern kind. |
| Filesystem (ext4, FAT32) | The tidy filing system written *inside* a partition so it can hold folders and files. A partition with no filesystem is an empty plot of land. |
| Mount | Attaching a filesystem to a folder so you can use it. Mount `/dev/vdb2` on `/mnt/lemfs` and its contents appear there. |
| UEFI / BIOS | The two kinds of firmware that start a computer. They need different small partitions at the front of the disk (§1.3). |

The order of the chapter is exactly this table, top to bottom: pick the disk, slice it, put a filesystem in each slice, mount it. Four moves, and §1.5 ends with a checkpoint that proves all four.

### §1.2 Choose Your Target (One Disk Is Guilty, the Rest Are Innocent)

The target disk is the one thing in this book that we destroy on purpose. Everything on it will be erased. So we take a minute to choose it properly, and we teach the shell to refuse if we choose badly.

| Target | Good for | How |
| --- | --- | --- |
| A second virtual disk | Virtual machines (the author's way) | Add a blank disk to the VM in your VM program (VirtualBox, VMware, virt-manager and friends), boot, and look for a new `/dev/vdb`, `/dev/sdb` or `/dev/nvme1n1` |
| A spare physical disk or USB stick | Real hardware | Plug it in. If you have to ask whether it's spare, it isn't |
| A file pretending to be a disk | No spare disk at all; a laptop you'd rather not risk | Two commands, below. The file is sparse, so it only uses space as we fill it |

Picked the file? Make it and attach it as a loop device (a trick that makes a file look like a disk). The second command prints the device name, usually `/dev/loop0`. Everything else in the book treats that name like any other disk. Loop devices don't survive a reboot; after one, run the `losetup` line again.

```bash
truncate -s 64G ~/lemfs-disk.img       # sparse: almost no real space until we use it
losetup -fP --show ~/lemfs-disk.img    # prints the device name
```

Now look at every disk the machine has:

```bash
lsblk -o NAME,SIZE,TYPE,MODEL,SERIAL,MOUNTPOINTS
```

The target is the disk with **no mountpoints anywhere under it** and the size you expect. The disk your system runs from always has mountpoints (`/`, `/boot` and friends), so you can't mistake it for the target if you read the last column. Device letters like `vda` and `vdb` are *usually* stable. "Usually" is not a word we write to disks on, so identify the target by size and by what is *not* mounted, never by the letter alone.

**Example setup, for reference (yours will differ):** two virtual disks. The 128 GiB Debian disk (`lemfshost.qcow2`, serial `bababa123`) has Debian's partitions mounted and is never touched. The blank 512 GiB target showed up as `/dev/vdb`. The examples in this chapter show that disk. Yours will have a different name and size.

Now tell the shell which disk is the target, once. This block creates `env.sh`, a small file that every later chapter loads. Change the first line to your disk (the whole disk, with no partition number), and paste:

```bash
mkdir -p ~/lemfs && cd ~/lemfs
set +H
D=/dev/vdb        # <-- CHANGE THIS to your target disk, e.g. /dev/sdb or /dev/loop0

printf 'export LEMFS_DISK=%s\nexport LEMFS=/mnt/lemfs\n' "$D" > env.sh
cat >> env.sh <<'EOF'
# The Nth partition of the target, whatever your system calls it
# (vdb1, sda1, nvme0n1p1, loop0p1 ...)
lemfs_part() { lsblk -nlpo NAME "$LEMFS_DISK" | sed -n "$(($1 + 1))p"; }

# The safety check. Run it before anything that writes to the disk.
lemfs_safe() {
  [ -b "$LEMFS_DISK" ] || { echo "STOP: $LEMFS_DISK is not a block device"; return 1; }
  if lsblk -nro MOUNTPOINTS "$LEMFS_DISK" | grep -q .; then
    echo "STOP: something on $LEMFS_DISK is mounted"; return 1
  fi
  echo "ok: $LEMFS_DISK ($(lsblk -ndo SIZE "$LEMFS_DISK")) has nothing mounted"
}
EOF
. ./env.sh
lemfs_safe
```

**Checkpoint:** the last line prints `ok:` with your disk's name and the size you expected. If it prints `STOP`, you've named a disk that's in use, or a name that isn't a disk. Fix `D` and paste again. `lemfs_safe` will complain again once we mount the target in §1.5, which is exactly what it's for.

**Next, §1.3:** choose UEFI or BIOS, and choose the tool you'll partition with.

### §1.3 Boot Mode, Layout and Partitioner

Two decisions, both cheap, and both of them make the rest of the chapter shorter.

**Decision 1: how will the finished system boot?** Firmware comes in two flavors, and the disk needs a different small first partition for each.

| Mode | Pick it if | First partition | Second partition |
| --- | --- | --- | --- |
| UEFI | Any computer from roughly 2012 on, and any VM with OVMF firmware (OVMF is the UEFI firmware QEMU uses) | 512 MiB **EFI System Partition**, formatted FAT32, label `LEMFSESP` | The rest of the disk, ext4, label `lemfsroot` |
| BIOS | Old hardware, or a VM that uses SeaBIOS (the default in several hypervisors) | 1 MiB **BIOS boot partition**, left raw (our own boot code goes there in Part 5) | The rest of the disk, ext4, label `lemfsroot` |

Both layouts use a GPT label, so both work on disks of any size, and in both the root partition is partition number **2**. That's on purpose: from here on the book can say "partition 2" without caring which firmware you chose. If you're building inside the very machine the system will boot on, the firmware line from §1.1 is your answer. Record the choice, once:

```bash
cd ~/lemfs
echo 'export LEMFS_MODE=uefi' >> env.sh        # or: echo 'export LEMFS_MODE=bios' >> env.sh
. ./env.sh && echo "target boots by: $LEMFS_MODE"
```

The three type codes you'll meet, in each tool's own dialect:

| Partition type | `fdisk` alias | `gdisk` / `sgdisk` code | `sfdisk` | `parted` flag |
| --- | --- | --- | --- | --- |
| EFI System | `uefi` | `ef00` | `type=U` | `esp on` |
| BIOS boot | `biosboot` | `ef02` | `type=21686148-6449-6E6F-744E-656564454649` | `bios_grub on` |
| Linux filesystem | (the default) | `8300` | `type=L` | (the default) |

**Decision 2: which partitioner?** Linux has seven common ones. They all do the same job and they all produce the same table; they differ in how they talk to you. Pick the one that matches your mood.

| Tool | How it talks | Level | Section |
| --- | --- | --- | --- |
| `fdisk` | A prompt; one letter at a time | Beginner (the guided tour, on every Linux box ever shipped) | §1.4 |
| `cfdisk` | Full-screen menus | Beginner: the default (you see the whole disk at once) | §1.4a |
| `gdisk` | A prompt, like fdisk but GPT-native, with hex type codes | Beginner to intermediate | §1.4b |
| `cgdisk` | Full-screen menus for GPT | Beginner | §1.4c |
| `sfdisk` | You feed it a text description of the layout | Advanced (scriptable, repeatable) | §1.4d |
| `sgdisk` | One command line, flags for everything | Advanced (scriptable) | §1.4e |
| `parted` | A prompt, or one-shot commands | Advanced (note: it writes as you type) | §1.4f |

**The default is `cfdisk`.** If you have never done this, use it: you see the whole disk as a list, the menu is on screen, and nothing is written until you say so. Follow §1.4a. If you have a favorite, jump to its section instead. Every one of them ends at the same verify block in §1.4, and that block is what counts.

**Changing tools or changing your mind?** Wipe the label and start over. This is also the safe way to reset between the sections that follow:

```bash
. ~/lemfs/env.sh && lemfs_safe && wipefs -a "$LEMFS_DISK" && partprobe "$LEMFS_DISK"
```

**Checkpoint:** `echo $LEMFS_MODE` prints `uefi` or `bios`, and you know which tool you're using.

**Next, §1.4:** partition the disk.

### §1.4 fdisk, the Guided Tour (Nothing Is Real Until `w`)

> **Beginner path (the default): skip ahead to §1.4a, `cfdisk`.** It is the same job with menus instead of single-letter commands. Run it, then come back to this section only for **Verify from the shell**, which every partitioner shares. The rest of this section is the same job done with `fdisk`, one letter at a time.

By the end of this section, your target is a GPT disk with the layout you chose in §1.3, verified from the shell. We use `fdisk`, which is on every Linux box ever shipped. The prompts below show the UEFI layout; where BIOS differs, a **BIOS** note says how. Keypresses go in tables and shell commands go in code blocks. At the `Command` prompt, type the key and press Enter. Wherever a prompt shows `/dev/vdb`, your own disk's name appears instead.

Open the disk. The safety check runs first, and `fdisk` only starts if it passes:

```bash
. ~/lemfs/env.sh && lemfs_safe && fdisk "$LEMFS_DISK"
```

`fdisk` prints a banner and, on a blank disk, admits that it found no recognized partition table. Disks fresh from the factory tend to say this. It then creates a DOS (MBR, the old partition table format) label **in memory only**. That label is a rough draft in fdisk's head. Nothing has been written to the disk, and nothing will be until you type `w`. The prompt is now `Command (m for help):`. `m` prints a menu and `q` quits without saving. Those two keys are your safety net for the rest of this section.

#### Gate 0: Is this the right disk?

Before anything else, ask `fdisk` what it's looking at.

| At the prompt | Type | Look for |
| --- | --- | --- |
| `Command (m for help):` | `p` | `Disk /dev/...: <size>` with the same name and size that `lemfs_safe` printed in §1.2 |

If they match, carry on. If it says anything else, **stop**. Type `q` and press Enter. `q` quits without writing, so you walk away with nothing worse than a mild sense of caution. Then, from the shell:

```bash
lsblk -o NAME,SIZE,TYPE,MOUNTPOINTS
```

The target is the disk with nothing mounted under it. If you opened the wrong one, fix `D` in `env.sh` (§1.2) and start again.

If you'd rather not leave `fdisk`, open a second terminal tab and run the `lsblk` there. `fdisk` will wait. It has nowhere else to be.

#### Steps 1 to 4: Build the layout

**Step 1: Swap the DOS label for GPT.** MBR is from 1983 and can't count past 2 TiB. GPT is what UEFI expects.

| At the prompt | Type | You should see |
| --- | --- | --- |
| `Command (m for help):` | `g` | `Created a new GPT disklabel (GUID: ...)` |

Press `p` again. It should now say `Disklabel type: gpt`.

**Step 2: The ESP, 512 MiB.** The EFI System Partition is where UEFI firmware looks for something to boot.

| At the prompt | Type | Notes |
| --- | --- | --- |
| `Command (m for help):` | `n` |  |
| `Partition number (1-128, default 1):` | Enter |  |
| `First sector (2048-..., default 2048):` | Enter | 2048 sectors is 1 MiB, so it's aligned. |
| `Last sector, +/-sectors or +/-size{K,M,G,T,P}...:` | `+512M` |  |

Expected: `Created a new partition 1 of type 'Linux filesystem' and of size 512 MiB.` That is the wrong type for an ESP, which is exactly what Step 3 is for.

**Step 3: Set the type by name.** Firmware finds the ESP by its type, so this step matters more than it looks.

| At the prompt | Type | Notes |
| --- | --- | --- |
| `Command (m for help):` | `t` | One partition exists, so fdisk selects it. If it asks for a number, type `1`. |
| `Partition type or alias (type L to list all):` | `uefi` |  |

Expected: `Changed type of partition 'Linux filesystem' to 'EFI System'.`

If `uefi` is rejected, type `L` at that same prompt. If it opens a pager, `q` leaves the pager and not fdisk. Find the row labelled **EFI System** and type the number printed beside it. Use the number on your screen, not one from memory. Memory is how people end up with a swap partition where their bootloader should be.

**BIOS layout:** two changes, and the rest of the section is the same. In Step 2, type `+1M` instead of `+512M` (the message says 1 MiB). In Step 3, type `biosboot` instead of `uefi`. The expected message is `Changed type of partition 'Linux filesystem' to 'BIOS boot'.` In Step 4 the default first sector is `4096` instead of `1050624`; press Enter as before.

**Step 4: Root partition, the rest of the disk.**

| At the prompt | Type | Notes |
| --- | --- | --- |
| `Command (m for help):` | `n` |  |
| `Partition number (2-128, default 2):` | Enter |  |
| `First sector (1050624-..., default 1050624):` | Enter |  |
| `Last sector, ...(default 1073741790):` | Enter | The default is the end of the disk. |

Expected: `Created a new partition 2 of type 'Linux filesystem' and of size 511.5 GiB.` The default type is correct for this one, so leave it.

#### Checkpoint: Preview before you write

Everything so far has lived in `fdisk`'s head. Look at it once more before it becomes real.

| At the prompt | Type |
| --- | --- |
| `Command (m for help):` | `p` |

Your table must match one of these. The first is the UEFI layout and the second is BIOS. Sector counts are exact for a 512 GiB disk; on another size only the `End` and `Sectors` of partition 2 change.

```text
# UEFI
Disklabel type: gpt
Device       Start        End    Sectors   Size Type
/dev/vdb1     2048    1050623    1048576   512M EFI System
/dev/vdb2  1050624 1073741790 1072691167 511.5G Linux filesystem

# BIOS
Disklabel type: gpt
Device       Start        End    Sectors   Size Type
/dev/vdb1     2048       4095       2048     1M BIOS boot
/dev/vdb2     4096 1073741790 1073737695    512G Linux filesystem
```

Check three things before continuing:

- `Disklabel type: gpt`.
- Partition 1 is `EFI System` (UEFI) or `BIOS boot` (BIOS), not `Linux filesystem`.
- Exactly two partitions, and the `Disk` header still shows your target's size.

If anything is off, fix it with `d` to delete a partition, `t` to retype one, or `g` to start the label over.

**To bail without writing:** type `q` and press Enter. The disk stays exactly as it was. Ctrl-C also exits without writing. This is the last cheap exit, so use it if you have any doubt.

If the table matches, commit:

| At the prompt | Type | You should see |
| --- | --- | --- |
| `Command (m for help):` | `w` | `The partition table has been altered.` then `Syncing disks.` |

`fdisk` exits and you're back at your shell prompt. Now it's real.

#### Verify from the shell

Don't take `fdisk`'s word for it. Ask the kernel.

```bash
. ~/lemfs/env.sh

# 1. What the kernel sees: two partitions, correct type names, no filesystems yet
lsblk -o NAME,SIZE,TYPE,FSTYPE,PARTTYPENAME "$LEMFS_DISK"

# 2. The table itself, re-read from disk (not from fdisk's memory)
fdisk -l "$LEMFS_DISK"

# 3. GPT structure sanity check; expect no complaints
sfdisk --verify "$LEMFS_DISK"

# 4. The disk your machine runs from should not have noticed anything
findmnt -no SOURCE /

# 5. The fingerprint: where each partition starts and what type it is.
#    Every partitioner in this chapter must produce exactly this.
sfdisk -d "$LEMFS_DISK" | grep -o 'start= *[0-9]*\|type=[^,]*' | tr -d ' ' | paste - -
```

In the first command, `FSTYPE` for both partitions should be empty, because nothing is formatted. `PARTTYPENAME` should read `EFI System` (or `BIOS boot`) and `Linux filesystem`. The fingerprint (a short summary of your table: where each partition starts, and its type) in check 5 must read exactly like this:

```text
# UEFI
start=2048      type=C12A7328-F81F-11D2-BA4B-00A0C93EC93B
start=1050624   type=0FC63DAF-8483-4772-8E79-3D69D8477DE4

# BIOS
start=2048      type=21686148-6449-6E6F-744E-656564454649
start=4096      type=0FC63DAF-8483-4772-8E79-3D69D8477DE4
```

If the partition device files (for example `/dev/vdb1` and `/dev/vdb2`) don't exist yet, run this and repeat check 1:

```bash
partprobe "$LEMFS_DISK" && udevadm settle
```

**Checkpoint:** your target is GPT. Partition 1 is a blank 512 MiB EFI System Partition (UEFI) or a blank 1 MiB BIOS boot partition (BIOS). Partition 2 is a blank Linux partition that takes the rest of the disk. The disk your machine runs from hasn't changed. Total cost so far: one disk label and a mild sense of competence. LFS would have spent three pages on this.

**Next, §1.5:** put filesystems on those partitions, mount them, and plant the first few directories. If you'd like to see the other six partitioners first, §1.4a to §1.4f show each with a UEFI recipe and a BIOS recipe. If `fdisk` worked for you, skip straight over them.

### §1.4a cfdisk: Menus Instead of Keystrokes (The Default)

`cfdisk` is `fdisk` with menus. It draws the disk as a list of rows (partitions and free space) with a menu bar along the bottom. Up and Down select a row, Left and Right select a menu item, Enter runs it. Nothing is written until you choose **Write**.

```bash
. ~/lemfs/env.sh && lemfs_safe && cfdisk "$LEMFS_DISK"
```

*Status: every recipe in this chapter was run and checked by the author, except `cgdisk`, which is still described from its menus. `cfdisk` was run in a terminal emulator (util-linux 2.39.3): the UEFI and BIOS recipes below produced exactly the same table as `fdisk`. If a prompt reads differently on your version, believe the screen.*

**Before you open it (30 seconds).** Three things, in this order:

1. You did §1.2, so `~/lemfs/env.sh` knows which disk is the target and `lemfs_safe` will refuse anything mounted.
2. You did §1.3, so `LEMFS_MODE` says `uefi` or `bios`. Print it: `. ~/lemfs/env.sh && echo $LEMFS_MODE`.
3. You are on a real terminal (the VM console, SSH, or a terminal window). `cfdisk` draws on the whole screen; it will not run inside a pipe or a tiny window. Make the window at least 80 columns by 24 rows.

**What the screen looks like.** Roughly this, on a blank disk (the exact look varies by version, and your disk name and size will differ):

```text
                     Disk: /dev/vdb
     Size: 512 GiB, 549755813888 bytes, 1073741824 sectors
   Label: gpt, identifier: ...

    Device        Start           End       Sectors   Size Type
 >> Free space     2048    1073741790    1073739743   512G

 [ New ]  [ Delete ]  [ Resize ]  [ Quit ]  [ Type ]  [ Help ]  [ Write ]  [ Dump ]
```

`>>` marks the selected row. The menu bar at the bottom is the highlighted word, and Left and Right move it.

**Keys that matter:**

| Key | Does |
| --- | --- |
| Up / Down | Select a row |
| Left / Right | Select a menu item |
| Enter | Run the selected menu item |
| Backspace | Erase a character in a text box, such as the pre-filled size |
| Home | Jump to the top of a list (the type list starts with EFI System) |
| Esc | Back out of a prompt (not a write) |
| `Write`, then the word `yes` | The only thing that changes the disk |

**If something looks wrong:**

| Symptom | Fix |
| --- | --- |
| It asks `Select label type` | Good. This is a blank disk. Pick `gpt`. |
| It opens straight to existing partitions | The disk was not blank. Quit (`Quit` writes nothing), run the `wipefs` reset line from §1.3, then open it again. |
| The disk name in the header is not your target | `Quit` immediately. Nothing was written. Re-check `echo $LEMFS_DISK`. |
| You mis-sized a row | `Delete` it, then `New` again. Nothing is real until `Write`. |
| The `Write` item is greyed out | There are no changes yet. Make one. |

After `Write` and `Quit`, run the **Verify from the shell** block in §1.4. If the fingerprint matches, you are done and §1.5 is next.

**UEFI**

| Where you are | Do | Notes |
| --- | --- | --- |
| `Select label type` | Choose `gpt`, Enter | Only appears on a blank disk. If it doesn't, reset with the `wipefs` line from §1.3. |
| The `Free space` row | Menu `New`, Enter |  |
| `Partition size:` | `512M`, Enter |  The box starts filled in with the whole free space (say `1.5G`). Press **Backspace** until it is empty, then type. Typing straight after it gives `1.5G512M`, and cfdisk says `Failed to parse size`. |
| The new partition row | Menu `Type`: press Right once, then Enter | The new partition starts as `Linux filesystem`, which is wrong for an ESP. After a new partition the menu highlight starts on Quit, so one press of Right lands on Type. |
| The type list | Move to `EFI System`: press Home to jump to it, then Enter |  |
| The `Free space` row below it | Press Down once, then menu `New`, Enter, then Enter again | The default size is the rest of the disk, and the default type is right. |
| Menu `Write` (Right three times from Quit), Enter | Type the whole word `yes`, Enter | `y` alone is refused. |
| Menu `Quit`, Enter |  |  |

**BIOS:** the same, except the size is `1M` and, in the type list, you press Home and then Down three times to reach `BIOS boot`.

**Checkpoint:** run the verify block in §1.4 ("Verify from the shell"). The fingerprint must match.

### §1.4b gdisk: fdisk for People Who Like GPT (Beginner to Intermediate)

`gdisk` works like `fdisk`, a prompt and one letter at a time, but it speaks only GPT and it names partition types with hex codes: `ef00` for an ESP, `ef02` for a BIOS boot partition and `8300` for plain Linux.

```bash
. ~/lemfs/env.sh && lemfs_safe && gdisk "$LEMFS_DISK"
```

The prompt is `Command (? for help):`, and nothing is written until `w`. This was run and checked end to end.

**UEFI**

| At the prompt | Type | Notes |
| --- | --- | --- |
| `Command (? for help):` | `o` | A fresh, empty GPT in memory. Answer `y` to `Proceed?`. Harmless on a blank disk, useful on a used one. |
| `Command (? for help):` | `n` |  |
| `Partition number (1-128, default 1):` | Enter |  |
| `First sector (...default = 2048)...:` | Enter |  |
| `Last sector (...):` | `+512M` |  |
| `Hex code or GUID (L to show codes, Enter = 8300):` | `ef00` | EFI System. |
| `Command (? for help):` | `n` |  |
| The next four prompts | Enter, Enter, Enter, Enter | Partition 2, the default start, the default end (the rest of the disk), and the default type `8300`. |
| `Command (? for help):` | `p` | Preview. The type column should read `EF00` and `8300`. |
| `Command (? for help):` | `w` | Answer `y` to `Do you want to proceed?`. You should see `The operation has completed successfully.` |

**BIOS:** the same, except the first partition's last sector is `+1M` and its hex code is `ef02`.

**Checkpoint:** run the verify block in §1.4. The fingerprint must match.

### §1.4c cgdisk: gdisk with Menus (Beginner)

`cgdisk` is to `gdisk` what `cfdisk` is to `fdisk`: the same GPT, drawn as a list with a menu bar. Arrow keys move, Enter runs. Described from its menus, not yet run (see the note in §1.4a).

```bash
. ~/lemfs/env.sh && lemfs_safe && cgdisk "$LEMFS_DISK"
```

**UEFI**

| Where you are | Do | Notes |
| --- | --- | --- |
| The free-space row | Menu `[ New ]`, Enter |  |
| `First sector` | Enter |  |
| `Size in sectors or {KMGTP}` | `512M`, Enter |  |
| `Hex code or GUID` | `ef00`, Enter | EFI System. |
| `Enter new partition name` | `LEMFSESP`, Enter | Optional, but it makes the table readable. |
| The free-space row below | Menu `[ New ]`, Enter |  |
| The next four prompts | Enter, Enter, Enter (default type `8300`), then the name `lemfsroot`, Enter |  |
| Menu `[ Write ]`, Enter | Type `yes`, Enter |  |
| Menu `[ Quit ]`, Enter |  |  |

**BIOS:** the same, except the first size is `1M`, its hex code is `ef02` and its name is `biosboot`.

**Checkpoint:** run the verify block in §1.4. The fingerprint must match.

### §1.4d sfdisk: The Layout as Text (Advanced)

`sfdisk` reads a description of the layout on standard input and carries it out. The description is plain text, so you can read it, keep it in `~/lemfs`, diff it, and paste it. It was run and checked.

**UEFI**

```bash
. ~/lemfs/env.sh && lemfs_safe && sfdisk "$LEMFS_DISK" <<'EOF'
label: gpt
size=512MiB, type=U, name=LEMFSESP
type=L, name=lemfsroot
EOF
```

**BIOS**

```bash
. ~/lemfs/env.sh && lemfs_safe && sfdisk "$LEMFS_DISK" <<'EOF'
label: gpt
size=1MiB, type=21686148-6449-6E6F-744E-656564454649, name=biosboot
type=L, name=lemfsroot
EOF
```

The second line has no size, so it takes the rest of the disk. `type=U` and `type=L` are sfdisk's aliases for EFI System and Linux filesystem, and BIOS boot has no alias, so we spell out its GUID.

Two habits worth having. Put `--no-act` after `sfdisk` to rehearse: it checks the description and prints what it would do, and writes nothing. And once the table is right, `sfdisk -d "$LEMFS_DISK" > ~/lemfs/disk.layout` saves it as text that `sfdisk "$LEMFS_DISK" < ~/lemfs/disk.layout` will replay on any disk of the same size.

**Checkpoint:** run the verify block in §1.4. The fingerprint must match.

### §1.4e sgdisk: One Command Line (Advanced)

`sgdisk` is `gdisk` with every question turned into a flag. `-n` creates a partition (`number:start:end`, where a start of `0` means the first free spot and an end of `0` means the last free sector), `-t` sets its type code and `-c` names it. It was run and checked.

**UEFI**

```bash
. ~/lemfs/env.sh && lemfs_safe && \
sgdisk --zap-all "$LEMFS_DISK" && \
sgdisk -n1:0:+512M -t1:ef00 -c1:LEMFSESP \
       -n2:0:0     -t2:8300 -c2:lemfsroot "$LEMFS_DISK" && \
sgdisk -p "$LEMFS_DISK"
```

**BIOS**

```bash
. ~/lemfs/env.sh && lemfs_safe && \
sgdisk --zap-all "$LEMFS_DISK" && \
sgdisk -n1:0:+1M -t1:ef02 -c1:biosboot \
       -n2:0:0   -t2:8300 -c2:lemfsroot "$LEMFS_DISK" && \
sgdisk -p "$LEMFS_DISK"
```

`--zap-all` destroys any existing GPT and MBR first. It's blunt, and that's why the recipe starts with `lemfs_safe`. One quirk: `sgdisk` runs the root partition to the very last usable sector, while `fdisk`, `sfdisk` and `parted` stop at a 1 MiB boundary. Root can differ by up to a MiB from tool to tool. The fingerprint compares starts and types, not sizes, for exactly this reason.

**Checkpoint:** run the verify block in §1.4. The fingerprint must match.

### §1.4f parted: Writes as You Type (Advanced)

**Warning:** `parted` has no `w`. Every command takes effect the moment you press Enter, so there is no draft stage and no `q` that saves you. That's why the recipe below is one pasted command, which does the whole job or fails on the spot. The one-shot form was run and checked.

**UEFI**

```bash
. ~/lemfs/env.sh && lemfs_safe && parted -s "$LEMFS_DISK" \
  mklabel gpt \
  mkpart LEMFSESP fat32 1MiB 513MiB \
  set 1 esp on \
  mkpart lemfsroot ext4 513MiB 100%
```

**BIOS**

```bash
. ~/lemfs/env.sh && lemfs_safe && parted -s "$LEMFS_DISK" \
  mklabel gpt \
  mkpart biosboot 1MiB 2MiB \
  set 1 bios_grub on \
  mkpart lemfsroot ext4 2MiB 100%
```

In `mkpart`, the first word is the GPT partition name, and `fat32` or `ext4` is only a hint about the type. `parted` formats nothing. The flags do the real typing: `esp on` makes an EFI System partition, and `bios_grub on` makes a BIOS boot partition (the name is historical; the type is the same one we want).

Prefer a prompt? Run `parted "$LEMFS_DISK"` and type the same words one line at a time after `(parted)`: `mklabel gpt`, `mkpart ...`, `set 1 esp on`, `mkpart ...`, `print`, `quit`. It will ask you to confirm `mklabel` if the disk already has a label, and it writes after every line.

**Checkpoint:** run the verify block in §1.4. The fingerprint must match. Seven tools, one table.

**Next, §1.5:** put filesystems on those partitions, mount them, and plant the first few directories.

### §1.5 Filesystems, Mounts, and the World's Smallest Tree

A partition table is a map with nothing built on it. In this section you build on that map. On UEFI that means a FAT32 filesystem on the ESP and an ext4 filesystem for root. On BIOS it's only the ext4 root, because the BIOS boot partition stays raw. Then you mount what you made and plant the first few directories.

This is the first step in the book that is hard to undo. Formatting wipes whatever was on the partition. The disk is brand new, so that costs nothing today. The habit of checking the target first is the part worth keeping.

#### Why these two

UEFI firmware knows how to read FAT and nothing else, so the ESP has to be FAT32. We don't get a vote. BIOS firmware reads no filesystems at all, which is why its partition stays raw. Root can be anything the kernel supports, and ext4 is the boring, well-tested choice. Boring is a feature when the rest of the system is being typed in by hand.

#### Check before you format

The partition numbers come from §1.4 (or from the section of whichever partitioner you used): partition 1 is the ESP (UEFI) or the BIOS boot partition (BIOS), and partition 2 is root. Before wiping anything, confirm that the target really looks like that:

```bash
. ~/lemfs/env.sh
lemfs_safe
lsblk -o NAME,SIZE,TYPE,FSTYPE,PARTTYPENAME,MOUNTPOINTS "$LEMFS_DISK"
command -v mkfs.vfat mkfs.ext4
```

The first command must show partition 1 as `EFI System` at 512M (UEFI) or `BIOS boot` at 1M (BIOS), and partition 2 as `Linux filesystem`. The `FSTYPE` and `MOUNTPOINTS` columns must be empty. The second command should print two paths. If it prints only the ext4 one, install the FAT tools (§1.1 did this with `dosfstools`; use your distro's equivalent). The build machine is the construction site, so this is a legitimate use of it.

**Warning:** if any of that looks wrong, stop here. Don't format a disk you can't name.

#### Format

```bash
. ~/lemfs/env.sh
if [ "$LEMFS_MODE" = uefi ]; then
  mkfs.vfat -F 32 -n LEMFSESP "$(lemfs_part 1)"
fi
mkfs.ext4 -L lemfsroot "$(lemfs_part 2)"
```

Each filesystem gets a label (on BIOS, just the one). From here on we can refer to them by name instead of by a device letter that might shuffle on some future boot. The ext4 run takes a few seconds and ends with `Writing superblocks and filesystem accounting information: done`.

#### Mount

Root goes first. On UEFI the ESP is mounted inside it, so the directory it mounts onto has to exist on root before the ESP can go there:

```bash
. ~/lemfs/env.sh
mkdir -p $LEMFS
mount /dev/disk/by-label/lemfsroot $LEMFS
mkdir -p $LEMFS/boot
if [ "$LEMFS_MODE" = uefi ]; then
  mkdir -p $LEMFS/boot/efi
  mount /dev/disk/by-label/LEMFSESP $LEMFS/boot/efi
fi
```

Nothing goes into `/etc/fstab`. That file is the boot-time mount list, so these mounts last only until you reboot. If you do reboot, paste the mount block above again. If your target is a loop file, re-attach it first with the `losetup` line from §1.2, and update `LEMFS_DISK` in `env.sh` if the loop device got a different name.

#### Verify the mounts

```bash
. ~/lemfs/env.sh
findmnt -R $LEMFS
df -h $LEMFS
[ "$LEMFS_MODE" = uefi ] && df -h $LEMFS/boot/efi
lsblk -f "$LEMFS_DISK"
```

`findmnt` should list `/mnt/lemfs` as ext4 on partition 2 and, on UEFI, `/mnt/lemfs/boot/efi` nested under it as vfat on partition 1. `df` should report roughly 500 MiB for the ESP and roughly the rest of your disk for root, less the filesystem overhead.

#### The smallest tree that could work

The classic Linux layout has dozens of directories. We create four, and each one has a reason:

| Directory | Why it exists now |
| --- | --- |
| `boot/efi` | UEFI only: the mount point for the ESP, which you already made. On BIOS, boot is just an empty directory for now. |
| `dev` | Where the kernel's device nodes appear once we run a kernel. |
| `proc` | Mount point for the kernel's process information. |
| `sys` | Mount point for the kernel's hardware and driver tree. |

Three more commands finish the job:

```bash
mkdir -p $LEMFS/dev $LEMFS/proc $LEMFS/sys
chmod 555 $LEMFS/proc $LEMFS/sys
ls -la $LEMFS $LEMFS/boot
```

You should also see `lost+found`. ext4 creates it for `fsck` (the filesystem repair tool) and you should leave it alone. There is no `bin`, no `etc` and no `usr`. We add each one when something needs to live in it, and not before. That rule keeps the tree small, so each directory tells you why it is there.

**Checkpoint:** root is mounted at `/mnt/lemfs`. On UEFI the ESP is mounted at `/mnt/lemfs/boot/efi`. The tree is `boot` (with `efi` inside it on UEFI), `dev`, `proc` and `sys`, plus `lost+found`. The disk your machine runs from has not been touched.

**Next, Chapter 2:** the first resident for this tree: a 132-byte program, built from a hex file instead of a compiler.

## Chapter 2: First Bytes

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

## Chapter 3: Teach the Machine to Read Hex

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

## Chapter 4: Labels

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

## Chapter 5: Long Names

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

## Chapter 6: Names for Bytes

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

## Chapter 7: A First Compiler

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

## Chapter 8: Loops and Functions

`cc0` is a calculator in a trench coat. This chapter takes the coat off. `cc1` reads programs with functions, variables, `if` and `while`, which is enough to write FizzBuzz, a prime sieve and a recursive Fibonacci, and have them run as real executables that nobody but us has touched.

**Host dependency removed in this chapter:** programs that can only be an expression. From here on, a program can decide things and repeat itself.

### §8.1 What cc1 Understands

| Piece | Example | Notes |
| --- | --- | --- |
| Function | `int gcd(int a, int b) { ... }` | Only `int` parameters. Must be defined before it is called, but may call itself. |
| Local variable | `int x = 3;` | Anywhere in a function. Blocks do **not** open a new scope (see the end of §8.3). |
| Assignment | `a = b = 7;` | An expression, so it chains. |
| `if` / `else` | `if (n < 2) return n; else ...` |  |
| `while` | `while (i < 10) { ... }` |  |
| `return` | `return n * fact(n - 1);` | Falling off the end returns 0. |
| Call | `f(1, g(2))` | Recursion works. |
| Comparison | `== != < > <= >=` | Gives 0 or 1. |
| Characters | `'A'`  `'\n'` | A number in a costume. |
| Comments | `// like this` |  |
| `putchar(c)` | `putchar('\n');` | Built in. The only way to talk to the outside world. |

Every `int` is 64 bits wide. There are no arrays, pointers or strings yet, and no `for`. Chapter 9 adds some of that.

The interesting part is how a call works. The caller pushes the arguments left to right, calls the function, and then removes them again. Inside the function, `rbp` (a register the compiler uses as a bookmark) points at a fixed place on the stack, and every variable is a fixed distance from it:

```text
int f(int a, int b) { int x; int y; ... }

   high addresses
   | a                 |  rbp + 24   pushed first, so it sits deepest
   | b                 |  rbp + 16
   | return address    |  rbp +  8   put there by call
   | saved rbp         |  rbp        rbp points here
   | x                 |  rbp -  8
   | y                 |  rbp - 16
   low addresses
```

The function's first instructions, which `cc1` writes for every function, are `push rbp`, `mov rbp,rsp` and `sub rsp, <room for the locals>`. The size of that room isn't known until the closing brace, so `cc1` leaves a four-byte hole and fills it in at the end. `if` and `while` work the same way: a jump forward is written with a hole, and when we reach the place it should land, we go back and write the distance in. That trick is called backpatching, and it's the only reason compilers can be written in one pass.

Names live in two tables. Each entry is 16 bytes: where the name is in the source, how long it is, a value (a stack offset for variables, an address for functions), and a spare. Looking a name up walks the table from the newest entry to the oldest, so a later `int c` hides an earlier one.

**Checkpoint:** you can say where `b` lives in the picture above (`rbp + 16`), and why `a` is further away (it was pushed first).

**Next, §8.2:** write `cc1`.

### §8.2 Writing cc1

It's about 1,000 lines, and most of it is names. The first 130 lines are the instruction vocabulary. The code is arranged the way the grammar is: `function`, then `stmt`, then `expr` and the chain of functions below it, loosest operator first, ending at `factor`. The helpers (`skip_ws`, `try_str`, `read_ident`, the tables) come last.

This listing is compressed (xz, then base64): xz shrinks it, base64 turns the shrunk bytes into plain pasteable text so it fits in one short paste instead of a thousand lines. It unpacks to the plain-text `cc1.m0` described above, and the `sha256sum` line tells you if a character got lost on the way. Read the unpacked file with `less cc1.m0`. It's the same text, comments and all, and it's what the build uses.

```plain
cd ~/lemfssu -

set +H
base64 -d <<'EOF' | xz -d > cc1.m0
/Td6WFoAAATm1rRGAgAhARwAAAAQz1jM4GQ7GNZdABGICPkTEoMlhJ67vRgOWepWkN9EaYc5thct
6QT2RxyoYscM0tk80zlWrKBk8kEGBDyDiu1gUOFmL5TPyekEB5TX+VbTVhYPVNSGhcSgk6akFtxZ
dbRxRIsCC5rXQFa6iS/8DDm01tbQ660PuGoiYFz3dHneEPQIewLcya9XO26QLEqez9QOcmSGSXy5
i4edS/ijP9p29oQfH/UPONtTTdjgFeFt7SKMJp6GFYvOI60hEQt29ot8HYjL99c8ETrdOdw4mqHx
8x/NmTJw2qzO2pZeRa7qqycCf4sLTviKbI/yitszY3omuJuQe9i7MQC4g6NYAlxXkDP/N4dHRuZQ
XJgaJD7rlbExJtDmfB9GM10OKmzsKepjD7licXRAzCr6yBd0uknVH+hx4A+1a2fVv2zHftea+i0H
0L6cQoD1ukvmHywZ8obrOoHUOsf1kmAShTxkaoAjNlXzQJiPn1/StbWGG31tajJcezkCSleljbsG
FnN5lllNXRn2d09tqqGTj+7SpkLyId+IlkgIGNZrBhsMYbbCyQYx8glEoZxbYXsWo/ArTgPcM2st
rdRackdDnS1Vi+5v+wtmRi1RTCuG+EqiwAJhVbrwljfAlWJwjK7wNXPaH07NmEjwqKx9PUZB3HgK
QzdtHuHvPvG6XDjbjmEurtLzjIB7E8hFCTbQIhsyQBwvHepDIFncqBbz7y+2cq1lBJgjwGUKUybJ
d7JUeuJjVKCkblCKhN7BnazHtqZBwyv4RK7jSnnfPia4lYa5bG+3x31D7i2nznLKOkIvWPKR0mBo
aBYU7jl5w9peEohziBMXOaqdYQrI4QMga2lHgSmlvHwlvwAFwy6BAq62xr03gUV2BxqBLVQDirqX
tZVTw+knpf5IgxAPtTJMe5xsGhWdGcl2JZtfEVNMagtA0K666+Zd4sptUWxa3tblRU0J/1bs/+i2
YW0sJU2yvvE4EcQ6/rSsudFmb6QTWRtgrPxF0y3DAtQr8IzU/yh1vWMqsK9k0aK3qbjL4Qj8j2nq
W4+l1efvxGCDZjP+JIb9Lu3dpsn84cPhRoGclM2XSdmDzFcbpocfYxwcirmrznjqunk+tw+Xv5Dk
Q0pNckZ/8CVdxefS9fDR3QgHVFeSAgrBN+AZqINx5mEIJGko5YtC1zUgL9On4L+YU9M6P1YWZa/A
aun/KEhNY+weAAhQSEGmgFys5PkfAVOVxKCyoenWZQEK0LUsM7gWmqpth1XOuKqUcarrnSX9wany
7eRooEZbMCq3NbgKmJeR0+crFhLMolEVf8ve6C7qSxiob3Nde9e6hlAYYbxta8IHUfBbziQJi+2Q
yRFpVmOuiwrh3+ZlCwaLsZU26JfU+CfupHgL+T4+uVTQY4eeRgfM/Y/59drKGDeJFTMjGzXGNDJO
XeALB/64LO1PF+CiO8sxgJc/9vxnVUQJgC5t6Bm43wXcXReE96+K18wKTBEqWGF8MV6exz3XHM5c
av+PGHI43cd43rHjdzZeYYOZl7mjkvWXj09X8NdZhm2ehbpz2woyvS8lZ2j0NZqMkfs2TkC4a0yf
j9ZY85kwkFtPfXxdZbUa5xan0rU1trlUKZRU7pskLizqgOqH6XPbg6v0Jnm7dGFwcR/6/51y0Rlh
E8SwJDCHstJEjWDhTI6Ld62h6vYhY9PKzyJ7IdfK9dkdN5jAGwIznPofn+XI3iDWSHKglyHgL1ok
HwRfUNb96RuwiqiWpLBsszAJmwkRYD0953bQwe0iQlOm5c8uzH3HVUTJqB3CLTXeT4INUQthP0YV
MTkDLuXPT8SokvfQn63+ARURb2aPGhmHhqLfKJOuYvXhsu5cDLntpqulVe97nkPDM2nKmKZFanBV
J1KjpgsOcej7+pNiZGNwLQJW4w5iAglY5SWZZqA6OL6uUtfkvt3id5KYvikqOaZEXCzBOLA8n3gw
l8O6arsVf/uc0GNlwB1gDnkRLiTMJ38Sy5hJQ/29NRGPLAkHtv20jDZLwLMT/b/ABSH7HFb9hAuD
ZC8Dc+o0mNbzyJsJ9fCy41x2teuTx6vPYsH0onFNL75ZEEjYMpHZMJKTXu0hdRRCtncYNZNlMfYp
xGBT0eqbiq/lMGJ5qUM2jkvdw6jzfGL13dY3rW3t58jGtnbvhxxOeNMq1wHU8wqaZLYGXYmun/dF
k9n9Brg+qgbHiamyrZ6qwiAFqcJ4jQArBm+OkiFCNqV96qdlDbLO853xiLgHH/rV0SWHZjVDLfhy
yxJAPg65aB0rbYSNwe88a/58lMDei+zbYU8ds2HzmuU1VXP8h8p3zqyFGwB/eKa6jBfMth9ZVzqC
jytbACW4gh0ATJ1LXP8XFkWv4PtSGL/yn5jv9dRI2mfyQqjYyMyXTCF6u+rd5mvGYe8LLhtYOuFN
MQpcMwZUtUz3kxxfDju9D9SGCSnmpAb288raElEIHQsOQXfgAnlr5g47IJlYu/1pxrI4pzEgeUhq
sX/TBLXsw/ZVCeA8rHYtea7/0S+ytPn1pO24JfigN0kDKc01ewM4rtBt9ITjGC1v9Ooit3liqWKP
PlA+ekN091XShsbmJUcPM9JEKH89jis3Iftur7eMKnI/CcAZYP877Sub+OhbUxYk87/dv7igVJI4
WfZjZ3LupPMRbjrU8sKOWd8QOkZ107gA9BYFwWVEaA0zrYcvCnTJOPUSPFeYVeWUN+ZRjINHk/4Y
XYT+lT7SiFyD/yXYMdcGra2yZmqTOdKJpw5yGhphpuxOKsaeFE1MRizKQ22jOoMdwMDjWCR/VOcv
Dale0N9HgimizoQ5JH9dDoGInKkhbO3f192ID84bs9rdytUhW8s0Pm5ZvnAQjyV5N6X1dDwzKEHu
4qjBXcMZkVm2hmulGCe7wRPVkrWUNA79DJauxHCHppboHiRFERA9YzbC56euu7R0ZowysOnIIlIT
9SzlDd4Z8MyWVq3UJsYNo7CC/eVmeUJyjxduGa0lullJTeoGeW3HgtZ6uPJfZbqG2FrTMI6oCc3V
vKuJAST5tq17adanMjohQ7aweygWpMBAw1QlHKE2CIXCxCirDV2wuA+ky2yehTpe6nMM28ZcjtA+
P4H9gsTA2bpnrv68d5F8zZyZpV1UF4e979MwZRv84SNA6t8N3/eR+5sIWswXutHVujAbqMaxZfcv
gzhy2uJ7J2nBGm6e72LTeSmjGiPW5l6ZcLA6p0xYdmvOmi9XVrVsG60wchA39CL+fwRZVAbcHs6A
r9E8zuOtX0a3xE7dn857TqbfWxwlTbuVg3m0LNLf8UGYGTrDXb1gN6YD1cHRL0CZeS0hSNCpbms0
nqQ27VnQBWZkejIHKNPkb3ovnJEB7MOch1e5Oh2HS4R7/E4ymtoKSGzIuXV+jkTE8Mb3CYJxNdGP
VUZbr/k2nuydOlT2QjxazQ9+wY9hqZuPQ0IZwobk1E+jibWw6dp90cpPSHW8n2+4niDVQWYzfa16
6BMm14B71qJ+ljrMnmQlhu50pcqh9WdXznNH27Ehnfk69sXs2GkUZ/FTc3/Vdx2ExsRA0/tDxso6
rUvEfiGJAR5Dnn7Eo/RSKgpNpFfPgqq1+XxhEajS5L3hD+BBtlrGizfxIqG0psCyul4IGsBYwlF1
RiFnvCVne1Nw6hLlB9uNT9XZbZVnAkP/7MSQUAOThWuly4Jndpd24ihRJBVUqES2/LSb0eT4PHM3
7bpl9EEMaJ59xPPNl4IBQCUHfw9CvBhjJB7YOLxh5lL4cSOElQ2fdglERQqKrwX4Oekb5VoY8k7c
FGnMhsjtAbI0k7oK+I6KtI2unXe5gRDiwsH33b52Dfzxz6NgX/REnJia1hUtVrtM2OrOYxlQswIc
Gz8o1Kuk1c9a4/sa4VW1Mw6O7u1+qE431S06VLrvEcret2ovaSLOr3lN4MrSm6Sf98NoWRld7S90
Dr5ZSXA3fpvTDoMnLcwJBjjOH5YITYVg+A0u2Nlqr6qcsNjFVUKjAR38iLiADQQWdbXmFOlqmwmU
TcSiHPTlCHoenSZkF8+MVGF5dBsLVFvIEOmIO3dBj3+V/SQCW7na/mF21gfpF2nIb2Xl0vPwmUU6
1TR0YkQ9Anmv8w1hbHyrJh9/bxu6Cx63gGRqEJEFycD2f/SuJaYH0TFmnDIcXwe76f2MDcJButVh
FS0HXknGagvuaUPYGgGcsiW1yLopdvxhYcNSLfMeb7ckGKtyeeKohjQKVCXDPnALWJnvshWAryP0
TPImTk46cxYUDeYls/n4jkVU6bbzuDgktf6THnK2FrUuAbN4mPYLdUiNLuooOC+ofClqexrpIK/Z
ZDAwM3aLFL9gF8FO+Ma+z87Zam/efLWH4KL4gDQ1+xP1NSTunZrXM4L2/P/BCAwGdQjKAOT447Yv
iDFvxgkKRvsWi5c6nr9MyuOuB9vllFmfip1Kobotu/mgbogEMnM42klXX82qbj6Jy+85vTSGBzzA
suvmL+AkSeG/KOEPxwfOsFj3mM5C7cyxXW+5KCmLrBjosHWPu3Xvs4N3GiVFTXhyid8jejEtbEJh
NxZrx/MdBdHKZLdxy+QP2rH44jx4f96IheksG6xkHC7Mr7/QWe7r7uN5puDvaFucgXbnpkIy9xD1
FgcGR4N18+LVTDUW7KyaXVU8ImbqFs7Q5ZT/j1JMtgSDxJQZ9J6qjSXR2b095LOcLM9NcjWuqtlA
a99CmY7jD/ya8bAVL01/0ckx8LywGnM2D+5OWLViTOhrrjxNKznMkC1jbvWwoV40coD9JXDWUR9k
kkR7NjoPj/Qcku2phs/IlRgeIG2Z/33zpWNgek5+LgLDnoJofQfB0vyeXNg3UdSF9/O91smvrA+N
Vd8U1XzI0Qh9BKD2NMJ+hx5yEkRr/oIaWV9ugNFb/gNyQa71stJq5VKuYysHmjtQJeSbu1orScE6
cAPv/vBNtUIhaeQXljbwW3lAQf9GT9zNsAX9Y6KTWShbmBrmkfNZOSHJ9sshWtbHeohQv2AsTm6r
yd9GG2jHtMA+mTGMzBB+XdM667HGdTYaZDZiHfTpS/Ddw+Wz6e5C+MRQMp4Dty+9i3M40fRnHCE5
tcGpyj1lV7wwB8nH298JoyV16VRj0YtpAatRixp2K0/kzwb0p94Fp56GrPooA6KOPFqxZzFKWW/P
kHMH0LlXW0GiPKYbjS0PeKD0pwA0HwgFgGFl+hWW++FbnIh3kXoNR+qfNCI9cM16rk6T90R89b4H
aTlMG6LsG815sctjqXHvKpIXmJ43eAK0rpJ+leUW9zuuIMnEppxVdLMKLqtBGpRyG98kJYLlnck0
H3hD8GgX8nJCrmz+1rKYjwBY66j53W+mm69GhMaBOM0Qsy+sv5l/sXwH8Nut/qweO3MuYjYeCmAQ
jFn3TcgMrgmfnTW6bznM7VMASULreczC7dWZz55L0jYEsbGlD4Wr3QWkb/JY/S0Cfoklz0GKb8kV
cgrGS46jrfoepdZiJAsaqo3j6sQVaBW1g6331KSyo5RKXVj1aeTVDfl83kqpEs14ekfRrlYNsHKA
UlejdF8kPKaIWhbLX++xTMC6/AH8+ccNO98QJH0iw6oSd0SMBnStKxZHt2vf+FZoAvmsgc+fH4oD
5dAImr97TWM6yh+uswb4ld+i7Pt9m1t0z8xc5P2JgKV8CcwGk3w5ecaR4CJPPdftWz98WXY2cBn6
tkW/LX6dEfcUu69KYunUVCwBn++AXYHAffv/HkDxqry/TS/9kPVWziojMK0a09zObh9XSUYUqL4P
/Vni8Mw7oM9hDcw6kvY47gLX3ls5gAc0KR6swjEOS1feftWASfJk3XO7ut1sZvf/aTTkBaPvIw7j
L8jyT5OrBRgrxgGvswB6ojbk/ZEO75D/oOc1i0qGmvdqcgOll8NXJzlUHapGlEbg/8UDJPRFTEdG
2mktIDjhEVdiz5lJcafJn16Ie0lezfUqRF2FhakWt/x42QQNDJAdFXXtb2F6lBeRMT4ruJDSMwmT
3cMlMenvQqfgOjldKSSpF2QoQjW5QdYyZU+Stwwvdk56tc9pjbEzbrkuCmfO87Fdx/abRLfX1Xzz
WrG4WAi8eXmR9Gn0HNIrilI3RYATfYdgfhxtUvgxNz39envij1cob6BJMhewbtRKJH9C8W2DP9pb
Am5Rzd4payXvOfe4pEPouSdCcSJbPhFeArgf4yLp9weCSozRtFqP1A+DfX6rka4v3pxXFQnIbqHg
Sax0uBx090EW/r7d8iAoyHFL9tUFNfpk4Oee5zdlOuO0oPGt+LDVB44RFoQAJ/hyZbzXtWDlX4wp
CEaEsy8rhMMKzpYBIfnnkjcSXnvRn5F2U2HlfuNs1DY7TjhMlQLsrl2NJRPlf+k1vnuB/9atCJ4L
SzubiXFuBLvBv9vbfk15RcTNqODrAMBGSj9tTvu2xBNjFy/tcqtoyN1K3cLvkfq6d6t+vQFZjU7e
o0yf7pEN7RO5ItBBYjJurk+wUYf0b3BkYjqjVrtvAQAAw6NDxit/IWl8ToCq/tiJYEWCP2n3D/aO
W3N1CfJ+Su3GtmXP9ZOwXV2aD9mzc7VqDA+pMA1Zzt/KycdRve6ZogoWEqu407nDlrHv2RQHoKQr
pLwcVePryaz3y9a0zxAp0eM/Muq2xcP67pcUWxgib98zysu2YXuxhUUDd2InD9DUbN3tsVwdNVHY
PHfrPmdoGmG7jIkWt5rDtgYi/oqhYW6LpKMvGv8lmNVhP9ZHthCHhcnPC3QWrPnQLxLVT0LkS+88
iZ0SSvuHtdx7Ey1uzm0TU/1p68dN/8Esb5o8iO/zTd4whz60PQJssqm8/LqA1QrKlH0EQYeB2v+y
BueBxD0GKoCQ1v5JFAsA1j2H1Wt/G3rnOR+EIzCU5JIjoGjOEjZ3+5p+EF6J2y718BdJ+21ZJ0ZY
ZKLDzvcmROKPHQlRBcuknSIEnjsNB78r6fvukoTelBAG0yInXV1/o2Msf93H1JbBCRWEnVV8EdGZ
pK3z1p8nbLyYQG/mBx62tImbxwSvLbDZlzU+Mp7mGRG3pvUjcWbhiX14roOFUkz9zjAsRZvbYzEo
yr+UWKW8PSApUhtivEsb762LHhPgejnu6xYT3kk6w5jKwqoNDi5rVcrip7xg611zpKhAJy/FLGk5
SpdbfrX4PFciRmXj/ZMdJMw7Wywte/wk/VizNvHDAeFMWi2EhSOiaTDeRy7YbXXIaQEC3M425Dfu
BADRh4+ojcvqFpje6JP0/I1N8+eZZBWj1x74Xn5ELb2pTV2FmsWkjKtlKwU1HwmBT9BArdILt3wZ
XpUDca0e68qm1fCCori1lPw+KHBgzKzgNbo6ii0JDGzhxUBtm1nXCbIyJCJOf2ccmbU/hejCVrrJ
bHHEy0z7ViGpHbN+lYJ5J9ywXm+LhLPViZh06Z9tunOk2O3GPYoZvKJWIj9zmWACWNSK9brEhrBj
9INA8jxOMvFofzL7P6zhGpBluQrBJLnEzB6aQR6RzkWSBGS1/uX7wcxWlzMce4exaUtXFvntcMRC
LTSn5h6z61MMa6ptmDPjQSbatdID7ue0XsWuW4PEzejWat+Jadz2FTgFFhWApXFND9kg2i4rlOfI
ekhvO5aQCg5ccVPrTMKGbw7/X2XLPx43Ft0Y+rpIav55OYfeZIfUSwn6Y3WQ7MVdwLp+9ns0KtI1
zn83KrqlIbnLjtx3H6XBcOBcQwMuSBIJlAQOVWLZLbd+yCk9iQXQR1FmCuzOM+kIh4609Xv1XHyw
Thamt0qGDVsBDD9P85EEpX/ZTze016NyqTarCuSLq+pSW7qapz1FXYv12ht8SirU24/XeFI4Bkch
hYMyWEnq3JN0XuuyxZvdRm8WlpeAmDDBuB4mCjbcHyZ1zQNDZqCtn4cRnZRukufYNDj6bJFKbZpt
114+q9gY1tAMsaoWU2b4qI7WwhzOk+e1GDJdZ/9+Wb748ZjiUw+YQxnAHCH5Hc5ZxgqJZEcdZU1U
TtMHjWcYm8VAHSKhJhxX+Vlz84lLwsiJbY/gxjjbt4my77jFy1Nr+juPwBukL1GLAYuQ8y8ceGAs
D2QcDk0A72ppWXzHAdsmfId2TFcUK/OBEFMzleN2TZmlDk0w4v7Lw2LnW3Bx7CV+B++wEZGJo1yH
mfEUfRffrztjEZqvsOUKZVq4kTW3zHTxKlneaF5QWhEBSac9xHeXuM1X9TDTYthWeqU/GCFBYa0k
KRqTVQUWAb/kqG9ohxIW2KdXrYeATChHoyXwkV3B92gNkZQUx71ok00A5ptu9sRqe1t9wZrkHwBu
+7xFboOVdTXxAjOViPe+kvhyaWQ0h5PCWpX74/IdosvGy3/IKn7OPVcXMpfzkF/osWBPj5ufIiYU
Y9bDpRs5oI6NPj70wDDLa80uruRemIgUG4hYBd/zFw4DuvPY9JAJDs1KMm0ClYvRtS70hebGpP7V
md0VfR0FZ9cjw46ug1KQyTWzLjkNRogNwwjVGHsi4fHuR156sog0mLHR5t8YxE3VoFKvNsRcZns/
7FDKdQAAAAC3XMTu+l3ZqgAB8jG8yAEAYvpN1rHEZ/sCAAAAAARZWg==
EOF
echo '73137f36415bde470b3f05c296e3b435d4f8987c735c33dc5183832c0e13b096  cc1.m0' | sha256sum -c
```

Build it with the pipeline you now own:

```bash
cd ~/lemfs
./m0 < cc1.m0 | ./hex2 > cc1
chmod +x cc1
wc -c cc1
sha256sum cc1 | tee -a hashes.txt
```

`wc` should say 2872, and the hash should be `1b8aae2662850bf4aa833a950b466c240f05570cd5c894a7c0c9038b7f11bbcb`. If `wc` disagrees with the `filesz` line, patch the line as before and build again.

If `m0` answers `M0: error` and nothing more, you've used a name you never defined with `DEFINE`. It doesn't say which one. That's a rough edge of our own tool, and a fair first job for a later chapter. While writing this file I hit it exactly once, for `mov_edx_eax`.

**Checkpoint:** `~/lemfs/cc1` is 2872 bytes with the hash above.

**Next, §8.3:** give it something to compile.

### §8.3 FizzBuzz, Without Strings

We have no strings yet, only characters, so we'll cheat in the most honest way available: `F` means Fizz, `B` means Buzz, and `FB` means FizzBuzz. Numbers are printed by a recursive function that prints the leading digits first, which is a small proof that recursion works.

```text
cd ~/lemfs
set +H
cat > fizz.c <<'EOF'
// FizzBuzz, printed with putchar only
int print(int n) { if (n > 9) print(n / 10); putchar(48 + n % 10); return 0; }
int main() {
  int i = 1;
  while (i <= 30) {
    if (i % 15 == 0) { putchar('F'); putchar('B'); }
    else if (i % 3 == 0) putchar('F');
    else if (i % 5 == 0) putchar('B');
    else print(i);
    putchar('\n');
    i = i + 1;
  }
  return 0;
}
EOF
```

```bash
cd ~/lemfs
./cc1 < fizz.c > fizz
chmod +x fizz
./fizz | head -15 | tr '\n' ' '; echo
```

You should see this, and then your screen should feel mildly smug:

```text
1 2 F 4 B F 7 8 F B 11 F 13 14 FB
```

Now a program that decides something harder, and returns the answer as its exit status. It prints every prime below 100, and then returns how many there were:

```bash
cd ~/lemfs
set +H
cat > primes.c <<'EOF'
int is_prime(int n) {
  int d = 2;
  if (n < 2) return 0;
  while (d * d <= n) { if (n % d == 0) return 0; d = d + 1; }
  return 1;
}
int print(int n) { if (n > 9) print(n / 10); putchar(48 + n % 10); return 0; }
int main() {
  int n = 2; int count = 0;
  while (n < 100) {
    if (is_prime(n)) { print(n); putchar(' '); count = count + 1; }
    n = n + 1;
  }
  putchar('\n');
  return count;
}
EOF
```

```bash
cd ~/lemfs
./cc1 < primes.c > primes
chmod +x primes
./primes; echo "status=$?"
printf 'int f(int n) { if (n < 2) return n; return f(n-1) + f(n-2); } int main() { return f(10); }\n' | ./cc1 > fib
chmod +x fib
./fib; echo "fib(10) status=$?"
```

The primes should be `2 3 5 7 11 13 17 19 23 29 31 37 41 43 47 53 59 61 67 71 73 79 83 89 97` with `status=25`, and `fib(10)` should come back as 55.

Bad programs are refused the same way they were in Chapter 7, and the rules that matter most are checked:

```bash
cd ~/lemfs
printf 'int main() { return x; }\n' | ./cc1 > /dev/null; echo "status=$?"
printf 'int main() { return f(1); }\n' | ./cc1 > /dev/null; echo "status=$?"
printf 'int main() { int iff = 3; if (iff) return iff; return 0; }\n' | ./cc1 > p; chmod +x p; ./p; echo "status=$?"
```

The first two print `cc1: error` and `status=1`: one variable we never declared, one function we haven't met yet. The third should print `status=3`, because `iff` is a variable and not the keyword `if` with an extra letter on its end.

And, as ever, the real test: inside the tree that has nothing else in it.

```bash
cd ~/lemfs
. ./env.sh
cp cc1 $LEMFS/bin/
chroot $LEMFS /bin/cc1 < fizz.c > $LEMFS/bin/fizz
chmod +x $LEMFS/bin/fizz
chroot $LEMFS /bin/fizz | tail -3
```

The last three lines should be `28`, `29` and `FB`.

#### What I tested, and what it doesn't do

I compiled FizzBuzz, the primes, a Collatz search and a grab-bag of arithmetic and calls with `cc1`, and also with gcc on my own Debian test machine (after changing `int` to `long`, because our `int` is 64 bits), and compared the output and exit status. All four matched. gcc was the referee there, not part of the chain. You do not need gcc, or any compiler, to follow this book. I also checked a recursion 10,000 calls deep, and the chroot run above.

The limits you should know about:

- Blocks don't scope. `int c = 5; { int c = 9; } return c;` returns 9. Real C returns 5. A later declaration just hides the earlier one for the rest of the function.
- A function has to be defined before it is called.
- Everything is a 64-bit `int`. No other types.
- A function that takes more arguments than it was given just reads whatever was on the stack. Nothing checks the count.
- Division by zero crashes the compiled program, as in Chapter 7.
- Input and output are 64 KiB each.

**Checkpoint:** `cc1` compiles FizzBuzz and the primes, recursion works, bad programs exit 1, and `cc1` itself works inside `$LEMFS`.

**Host dependency removed:** programs that can only be an expression. We can now write something that loops, decides and calls itself.

**Next, Chapter 9:** give the compiler strings, raw memory and system calls, and then use it to rewrite one of our own tools in C.

## Chapter 9: Tools in C

`cc1` can compute, loop and call, but it can't hold a string, read a file, or touch a byte of memory. That's the difference between a toy and something you can write a tool in. This chapter adds just enough to cross it, and then proves it by rewriting one of our own tools, `hex0`, in C, and checking that it produces the same bytes as the one we typed in Chapter 3.

**Host dependency removed in this chapter:** tools that can only be written as machine code or `M0`. From here on a tool can be C.

### §9.1 What cc2 Adds

| New piece | What it does |
| --- | --- |
| `"text"` | A string literal. Its value is the address of the bytes, which end in a zero. `\n` works inside it. |
| `&&`  `\|\|`  `!` | Logic, with C's short-circuit rule: in `a && b`, if `a` is false, `b` never runs. |
| `peek(a)` | Read one byte at address `a`. |
| `poke(a, v)` | Write one byte at address `a`. |
| `peekq(a)`  `pokeq(a, v)` | The same, eight bytes at a time. |
| `syscall(n, a, b, c)` | Ask the kernel to do something, and get its answer back. This is how a program reads and writes files. |
| `mem()` | The address of a stretch of zeroed scratch memory, about 1.8 MiB of it. |

Be clear-eyed about what this is. Real C has types: a `char *` is a different thing from an `int`, and `p[i]` knows how wide an element is. We have one type and a pair of functions for poking at addresses. It's C the way a bicycle with a motor is a motorcycle. Part 2 gives it types properly.

The cheap trick behind `peek`, `poke`, `syscall` and `mem` is that they aren't compiler features at all. They are small functions, written in machine code, that `cc2` places after the ELF header of every program it writes, right next to `putchar`. The compiler's function table starts out with seven entries instead of one, and a call to `peek` is then a perfectly ordinary call. A string literal is nearly as easy: the compiler writes a jump over the bytes, and pushes their address. The kernel loads our programs at `0x400000`, so a byte's address is its offset in the file plus that.

The short-circuit rule is the only part that costs real code. `a && b` is compiled to: run `a`; if it was zero, jump to a `push 0`; run `b`; if it was zero, jump to the same place; otherwise `push 1` and jump over it. There are three holes to patch, and `cc2` keeps them on its own stack.

**Checkpoint:** you can say what `peek("A")` is without running anything. It is 65, the first byte of the string.

**Next, §9.2:** make `cc2`.

### §9.2 Patching cc1 into cc2

`cc2` is `cc1` with about a hundred and forty lines added and a few changed. Instead of printing the whole file a second time, the book gives you the difference, and you apply it with your build host's `patch`. `patch` is a text tool: it edits a source file according to a list of changes. It doesn't compile or link anything, so it stays inside our rules, and it's what LFS itself uses all the time. If you'd rather type all of `cc2.m0`, the patch is a precise description of it.

Same trick here: xz plus base64, with a checksum line at the end. Unpacked, it's the plain-text diff, which you can read with `less cc2.patch` before you apply it.

```text
cd ~/lemfs
set +H
base64 -d <<'EOF' | xz -d > cc2.patch
/Td6WFoAAATm1rRGAgAhARwAAAAQz1jM4CuhDXldABboBAx4MRcXKE9B+dpnYDQE9utD7Hb5+3v6
SSu6PxcgCe918+3IZ+PAiUVOpvpBVaAdhsC2Ja3YABGXurw1rex4QA7qNCkGTEHNM7KGNX/XN+Ze
SVdk9TShYn01uS7/1BydzJE2y47qMvQhoTMtXBBPczzRUDFpdxYjGCO8xMuSXOBRcBUulyr41tnM
DbHSKtZbDJeP2XJr9FIwU/hRfzPUh3T0Jqn299AYBYCr/Q6JEWlF3pJtGSTEdj2+K3MzE+xYbciM
4QS7dRC8+LIP0bg51pBAj9vJdJiIm4tFDbCLp5QHJq333BoQYXqaimkkJ0n8X2sazsSbDeySPkqT
RQCG3/JzRDrJkTkw/b2aeDUIj0NYpCqtEU1J9hGRfYwz4go10OZrjtkbdg2FK81t5E2YiRQMmwuX
URIQj5mXzwSjeIfigUYXLRZOL0izB/bKwvLcjygTnOmPN17c8bIXAXB+cTjpMcR2msmwNGHfFc95
hFhSRK6NPVZNP+qgZvBUwGGp3PwXyo8/WWCkxSU7rHBUcdhWr/gohiDqa9wZE6JYN9X4SBmKOVEB
WDrsdgrG/odS0I8BFhTHHuNOHzlwqJAOsvfY3inau4wIE7jZMxRE9scw7f9t/lBg+BtL7yUYNJ3D
gfKKVMu53v5cYC1bJQH2waIKzmJCZRbqHzFchMPj/xVElyE5U1B7DmxGjaIPkOepPcLtNpVDTDRu
2xXECnVwdOyngyRAaxsI4q1HZ2i2Nd6ywOBkYS9UtE52nsYnwJW2h4dgfRMskcixOiXmaEbP99KA
NQGdIHAmmL/JB28WZBpoLUSJnnxQLyDOtjSmzvh09ON4XiQsGqxTDzm7foP59vd6RwxwUWiqCN0m
QfkDD4KFNQpeXHh0f0PvqeegMMBsM40p/Q0iqDR53FDIdcT+4Dnrumc0CmkoDTD0zmkEwluL9PAK
6wjgv9F8hP4DHUHtzaFHXbwWRQCkIB43CbgrIOy6P7LhQolWyIoXE86JH49EIj42NZpZEGCjFzSm
DQBO+HbjxXvd9L8ois2AgJkkgGDpbhM1Ig8qE7PJLvLtnfhjpmZN6Di1jhdtfWda8+eeD7HOILDs
eAAOd4i2YSr1/7HBwGHOTdKSP2SdVMSh2LqSMwxU15mAf58yowlPZXkVgs8GJOK7jSlafC9nogO/
xknKYI8DCGJtfnmSTuoX9htLCIGZ7R8eLPaG3CIxYtLaQH/zAyH3PS8pUObdZyUlEDB+ojwhL8mB
nE1MdNKphgE5VgsDd+KP/6miHGYBWijKYMM4wdv6jG8WlA763uRBR854T66kOWRkq5dHQttF+fuW
/TNNoj6kV12Z5zDNhpqQcYbZsYmjF1VgN9fDNIzs7LL61BGMOILD7LmveHhXUfLCnWBynHXo7a10
ar4UtWrE5pbz68MT4kx0CbIIhQaRvHcotprLv2a+kLdqkghP+fcGkm1RN57pNi6P4YBhl6UIalw+
2oE5UCzb608o3Hd/NAIf6ywu/lKIWSutkWXj2/FW6uvz/9Wbj4IJpO3fgOzbKVKhJra6q2qkc0xt
rRbDMzvvXIh4hQz3p4rcwUPZ0juNFQnvnKFoJ3TZfm59YPRVjcHmhyFBMQrxwGvNwO8V9vQotmMV
5Tb7CmAlf5bOR+UGRQ4XO+7MwbBGMcbBHClGYZlTY36muon4IjZ1KQbJ+VCt5hkM0Ngk7pywnOVt
fJnAV+PkRwfGAN2FDbbdOfKOmVJrtrJmmfjE4Bow86tz5c2LH77Zrz0eLvjNXyGkDZj2/ZSAtczC
oTHgLH/7rLT9QffjeTZuC1UdgbbWn2j4VJOTGgQIZf8kJUW8HOMhSqKjcg0WEues446anLeYoAMj
esrGoBasnqPJBqCnWvxxoIzt7c7uq4GEX1xuQqzUeuCarHgqdYJHO9vkzgIEIyGA4LmV22aguRin
j4613B2AiYuZnwKfOHsa2YXfqZAQkEnRQn47IUykV70w//HweWxlPPam6p625iL8+2VtSpLwHlCq
kgvhlVxi8nexwoedlUkM5w0gleNhFPYz6AegczHn5SkP+g9pwRxHZEGRxRRa6g5UW5vKHLhg0m0P
eJsvPSjT75CecI0rTW39cKFlQpPEazeYqJ8iKibYBRsRvKv9NG6uwA6ww8VBzvFPoH9F77fotB21
fSdTecC2RgkGzK0M96rQgoOa7mxaj4Dq1Ej1SQ7pnArbsUd3eLPX02RB7VIqbpuRuE0Ar1khvrJ9
4MngJHCHp27LOe78vJlWy7Or3E8EsT43/avWmeCgZZNnycc6JkWzvjJzGjz4HdBmclNT9ED0ny0O
yU1mQx6duAQCpYFQ/sKHBCq7vyQ6HR5h/DhtGzGR40r4iM8sZ96C0BCcN6P9RaA15z8603DWMBs+
Pcd9LGPimCOaFw9zBLLiqrEgWHAscXdHHAUJJkBC3MFaZioEWMh7OO72XvA4l0YgYpAMCFv7me0d
Iw7mCIEuYMUtn2fM2+hRRf/4kpiJsHLaBwJFI3Hm2wM/NrEXCGlzJWtI5siCiG6oKABwWgldxjcA
ycfyZzDZvm0i5syOS60FcXg2KKN/xC6Yc9I9qa/+BWgFDy0XHWWMPaSPn+Rb+hUNMWUXW1IXL+ci
v0qyULjiKmq8/50s8zWzX0rRszkVY0v+cOjVfBiJZSsc4msNTvbKdvViVjJrkvcOyY6Z6HAYOH+y
nCmrELLqQ5UgMqN24W01/bi3ZRMx3STQZuXDoXrt+Ij8MAW569bFG+77LIEews8DtWsuyYDXjkl6
/zPLnhsXEUZxbCi9Y1w7sA1Y04yGdtQQ61uyhqxDO/3M3gFU4URGNHWb6ik5AycqGGkYOFJDHgpm
lWlpWHJ5vTcYq15JvFylJz2GKzVqa2iqZxppHL8H2MWxS4Q7aeuODr+xSCsyhCEo6G+5d4XfG8Ih
JyefZDaovo6xhm6OxxSaS7Yqj1VoKqLj9ZuWWIU6JLehIJrx+M30EMpdVd90zTIHgpOA2e6ab+gY
X1dnHhyC9WFciH7avg+eoJpeOCzB7jhgcXYKRDV5JhcvHABJyfYWdQxsE6hrvkFyEjR4ITc3ATrT
bP27kpDTM+Yzq/kfaHAa/QD/YAHsTSiLXlbF9uAXtbkZ9auO29V6OgZgtGM5g9ZndDKEHgQKDkhh
RpWmw0LHifIFodL63BLWmdojCQGlRKfQDlF9yn6B+hT4ty9SBhWJnIhxsdMNE/t95IbdclGUbXtK
pnZYSP8Ixsykf8OFd2jGYesm+BnHSAy2+5N6FCnI3c3h6QNbyer42xA18lFeGjDu10aGzUzR22jO
jvcU6D76PBhA/h/rXh6mAM0F4pf7mJ4ySAAXPjacOvEi8RByREJRj30Q6DYUZtMI5aRJwZwLyXDX
wSf9teqgF++GtX1F56VQAg32PjW87S9vEYBdul71uZMP6crHH1X6khyZjWRs36zeUsPrYy4cwYJj
utwKoMm+Tf48dvDCrszcsGQmGCTJPpm3jxFqeYRqVpjEQz1ke264TipzYqHSJOXDcB0w2O2Ic3fr
BlKVmZRg3q9xw7eSCJnnoEUWj0J7WtqCo6DmYeUw5U2ScHx3c1xrdE0aqlYqQpkYGOyLzd5lYzIB
8oq0L6hakY6e02qlQ7qfMMXYXisePAvxq/ZFHAU29LsDUWAAt/1nxh/VMieK8ODdarXyuHg68fXV
1QbCoRXnqyiHynB5Qb+e2lBxre1+RGpDh8w6Z+Rg7Y0xVGeInVKLGWfejEUAUZNdJt1wK3HFJZ7e
8IOAaJQMbfV15iAt6v/vpGUguCqHEkY3e2hUsyeL9f8MRGlKiCFBBXnEV+tk4cEeoWKeYvu8Ak/3
RRjYt3VCRG+YUBaUXC2Uh0cJw1OGj7aLJ7cwt/UTMWsQIgky3NuY0zTeqP1Qg1fG6cdEET04aTtG
vZs8pRxeXs60v4FtTn163KcHkD1sbPDGYjRDLmWKjYaANnyzOjEKKOtVqenVMQJyCdmujkqzJR8L
rZXRA9if8bJtyrI4fby0wKr1om9fTQOKrlCz+TlqMdhdUToIw7JpuZWR5MiqXvnrgMJv8Y9Onlb4
rR8ohdsuFq0yXoZ/xXcX8t4nB4TZNZvh7N6aLXM4Pjg+4y+aZ/v69RRTPBhFJCtiM+2Bvb75itZJ
VKVM5cXhttAZCa3WV01KqRT2D2hcpXbLZDKmoEVpF5/NB+RaDFJKBLy/HN37kvu6WJNAveOCpwN8
q9iBPgHsjwZD3LyS2UJ4P+5i+GQU/7RLRvzgVS3aBv887xmm1APsdMhKZOVby8l4G1quTS6SXNjA
A23HL9t6Sm8XTarGkPBzCsgSAEK5ewyb9Ian1rRJD+NvYyvSyF0wL6rBiWQMDyZ0jJoQ/vJOgoEG
1Cef6LkKB6has77wWF/nkXR3idW0QiVif8eeBFRqKTgi8+FKh4uWAmQsYWyqUG4HrwqcIMGqWO+R
ZbetFUulvnAgtdNK8mLaPd3G2ngjR3LJSra+pctaWsNSL/NAQbxXHuwzIG7qxzeCqcOy8oUj4EC8
kTMYQ+IG8r6vyWzeQV8KxnlLs471wh5fFZZ86YnJ8eD0uEaX+biXmGhwBmyaHbgsCKGAI+4tMdC8
nS4TAAAAAEFu9a49xtE2AAGVG6JXAAAFHF8XscRn+wIAAAAABFla
EOF
echo '73f9ad9291b8e19a0cfa3a4c61c6a3ff1d813b642fa24f31aff13700366e4506  cc2.patch' | sha256sum -c
```

Apply it and build:

```bash
cd ~/lemfs
cp cc1.m0 cc2.m0
patch cc2.m0 < cc2.patch
./m0 < cc2.m0 | ./hex2 > cc2
chmod +x cc2
wc -c cc2
sha256sum cc2 | tee -a hashes.txt
```

`wc` should say 3474, and the hash should be `d3860a472db13916485480464422d5044b0874ca1e8bda01981080039148f387`. `patch` should print `patching file cc2.m0` and nothing alarming. If it complains about a hunk, a line of `cc1.m0` was mistyped: `cmp` it against the listing in Chapter 8.

The table at the bottom of the patch is the seven functions that every compiled program starts out knowing. Each entry is a name, its length, its address, and a spare. The addresses are the 120-byte header plus the position of each routine in the runtime block, and you can check them by adding up the bytes.

Now try the new pieces:

```text
cd ~/lemfs
set +H
cat > hello.c <<'EOF'
int puts(int s) { while (peek(s)) { putchar(peek(s)); s = s + 1; } return 0; }
int main() {
  puts("Hello, \"cc2\"!\n");
  puts("second");
  putchar('\n');
  return 5;
}
EOF
```

```bash
cd ~/lemfs
./cc2 < hello.c > hello2
chmod +x hello2
./hello2; echo "status=$?"
printf 'int boom() { putchar(33); return 1; } int main() { int a = 0 && boom(); int b = 1 || boom(); putchar(10); return a + b * 10; }\n' | ./cc2 > p
chmod +x p
./p; echo "status=$?"
printf 'int main() { poke(mem(), 65); poke(mem() + 1, 10); syscall(1, 1, mem(), 2); return 0; }\n' | ./cc2 > p
chmod +x p
./p
./cc2 < fizz.c > fizz2
chmod +x fizz2
./fizz > a.txt; ./fizz2 > b.txt; cmp a.txt b.txt && echo "fizz: cc1 and cc2 agree"
```

You should see:

```text
Hello, "cc2"!
second
status=5

status=10
A
fizz: cc1 and cc2 agree
```

The blank line is the proof. If `boom()` had run, there would be a `!` on it. `a` is `0 && boom()`, so `boom` never ran, and `b` is `1 || boom()`, so it didn't either. `a` is 0 and `b` is 1, hence `status=10`. The `A` came from `syscall(1, ...)`, which is the kernel's `write`, called by hand.

**Checkpoint:** `cc2` is 3474 bytes with the hash above, and it still compiles everything `cc1` compiled.

**Next, §9.3:** use it for something real.

### §9.3 hex0, Again

The `hex0` we typed in Chapter 3 is 258 bytes of hand-counted machine code. Here it is again, in C. It does what the original did: read hex digits, ignore everything else, and treat `#` as the start of a comment that runs to the end of the line.

```text
cd ~/lemfs
set +H
cat > hex0.c <<'EOF'
// hex0, again, but written in C.  Reads hex digits on stdin and writes the bytes they spell.
// A # starts a comment that runs to the end of the line.  Every other character is ignored.

int nibble(int c) {                      // the value of a hex digit, or -1 if it isn't one
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return 0 - 1;
}

int main() {
  int buf = mem();                       // one byte of scratch space, for reading and writing
  int high = 0 - 1;                      // the first digit of a pair, or -1 while we wait for one
  int comment = 0;                       // 1 while we are inside a # comment
  while (syscall(0, 0, buf, 1) > 0) {    // read(0, buf, 1)
    int c = peek(buf);
    if (comment) {
      if (c == '\n') comment = 0;
    } else if (c == '#') {
      comment = 1;
    } else {
      int v = nibble(c);
      if (v >= 0) {
        if (high < 0) {
          high = v;
        } else {
          poke(buf, high * 16 + v);
          syscall(1, 1, buf, 1);         // write(1, buf, 1)
          high = 0 - 1;
        }
      }
    }
  }
  return 0;
}
EOF
```

There is no `-1` because we have no negative literals worth the name yet, so `0 - 1` it is. The program reads one byte at a time with the `read` system call, which is slow and entirely adequate.

Compile it, and then ask it to rebuild the tools we built by hand:

```bash
cd ~/lemfs
./cc2 < hex0.c > hex0c
chmod +x hex0c
wc -c hex0c
sha256sum hex0c | tee -a hashes.txt
./hex0c < hex0.hex0 | cmp - hex0 && echo "hex0c rebuilds hex0, byte for byte"
./hex0c < hex1.hex0 | cmp - hex1 && echo "hex0c rebuilds hex1, byte for byte"
```

`hex0c` is 1216 bytes with the hash `6611ef168e2f6468988e4af65cc997297ade916613e69d34b04ede9c7bf1a4fa`, and both `cmp`s should be silent, followed by the two messages.

So a tool written in C, compiled by a compiler written in `M0`, assembled by `hex2`, itself built by `hex1` from `hex0` from a few hundred hand-typed bytes, produces the same machine code as the tool at the bottom of that stack. And it's five times the size, because `cc2` makes no attempt to be clever: every expression goes through the stack. Smaller code is a problem for a different decade.

The usual test, in the tree that has nothing else in it:

```bash
cd ~/lemfs
. ./env.sh
cp cc2 hex0c $LEMFS/bin/
chroot $LEMFS /bin/cc2 < hello.c > $LEMFS/bin/hello2
chmod +x $LEMFS/bin/hello2
chroot $LEMFS /bin/hello2
printf '48 69 0a' | chroot $LEMFS /bin/hex0c
```

You should see the two lines from `hello.c`, and then `Hi`.

#### What I tested, and what it doesn't do

Besides the checks above, I fed 300 random strings of hex digits, `#`, newlines, spaces, `;`, and stray letters to both the hand-built `hex0` and `hex0c`, and compared the output. No differences. (That's where I learned `;` isn't a comment in our `hex0`, only `#` is, and the C version agrees.) The comparison program is Python on my test machine, a referee and not part of the chain. You do not need Python for this; it was only a cross-check.

- No way to open a file by name. Programs read standard input and write standard output; the shell does the plumbing. A tool that takes file names needs `argv` (the list of words typed after the program's name).
- No real types, no arrays, no structs, no globals. State lives in locals or in `mem()`.
- Still no `for`, `break`, `++`, or bitwise operators.
- `peek` and `poke` will happily read and write anywhere. So will your bugs.

**Checkpoint:** `hex0c` rebuilds `hex0` and `hex1` byte for byte, and everything runs in `$LEMFS`.

**Host dependency removed:** tools that can only be written as machine code or `M0`.

**Next, §9.4:** take stock.

### §9.4 What Part 1 Built

| Tool | Size | Written in | Built by |
| --- | --- | --- | --- |
| `hex0` | 258 B | Hex, with comments | The Bash crutch, then itself |
| `hex1` | 427 B | `hex0` text | `hex0` |
| `hex2` | 625 B | `hex1` text | `hex1` |
| `m0` | 677 B | `hex2` text | `hex2` |
| `cc0` | 902 B | `M0` | `m0` and `hex2` |
| `cc1` | 2872 B | `M0` | `m0` and `hex2` |
| `cc2` | 3474 B | `M0` (`cc1` plus a patch) | `m0` and `hex2` |
| `hex0c` | 1216 B | C | `cc2` |

Every one of these was typed, or generated by something we typed. None of them was compiled by your build host's compiler.

What this tree is not, yet:

- It can't build anyone else's C. Real programs use types, structs, arrays, pointers, a preprocessor and a standard library, and `cc2` has none of them.
- It can't run its own build. The commands that turn `cc2.m0` into `cc2` are run by your build host's Bash. A shell that lives inside LEMFS is a job for Part 2.
- Nothing in it can open a file by name.

That's the honest edge of Part 1. It ends here.

# Part 2: A Real C Compiler

Part 1 ended with a tree where everything was typed by us. From here on we stop typing every tool by hand. We build other people's source code using our tools, one stage at a time, until Debian's toolchain is no longer needed. LEMFS takes five parts in all, and this is the second.

There is a wall in the way, and it's better to say so now. The things we want to build next (M2-Planet, GNU Mes, TinyCC) are written in real C: with `char`, pointers, arrays, structs, global variables and a preprocessor. `cc2` has none of those. So Part 2 opens by reading M2-Planet's source to find out exactly how much C we have to understand. Then it grows our assembler and our compiler until they can build M2-Planet, and finally lets M2-Planet rebuild the seed tools. The design of the compiler chapter is still an open choice, and Chapter 10 ends by setting it out.

The rules don't change. Source is allowed. A prebuilt compiler isn't.

## Chapter 10: Reading M2-Planet

Before we write a line of the next compiler, we read the thing it has to compile. M2-Planet is the C compiler that the bootstrappable-builds community uses as its first "real" one. Everything above it (Mes, TinyCC, GCC) is built through it, so it is the wall our compiler has to climb. This chapter doesn't build anything. It fetches the source, counts what is in it, and ends with a list of exactly what `cc3` must understand. Rule of the chapter: no guessing what C features it uses, we count them.

**Host dependency removed in this chapter:** none. We use your build host's `git` to fetch source. Source is allowed.

### §10.1 Fetching the Source

We pin both projects to exact commits, so the text you read is the text I read. A commit hash covers every byte of the tree, so `git` itself is the checksum.

```bash
cd ~/lemfs
mkdir -p src && cd src
git clone -q https://github.com/oriansj/M2-Planet
git clone -q https://github.com/oriansj/M2libc
git -C M2-Planet checkout -q 23344df2c783f85ef63fcd07154e492d52c13a00
git -C M2libc    checkout -q ca023d8dc855171fd0618951add5817e0e568fca
git -C M2-Planet rev-parse HEAD
git -C M2libc    rev-parse HEAD
```

The last two lines must print exactly the two hashes from the `checkout` lines. If `git` isn't installed, `apt install git` fixes that. It's a host tool that fetches text, and it never touches the LEMFS disk. M2libc is the small C library that M2-Planet is written against. The M2-Planet repository records that same M2libc commit as its submodule, which is why we pin that one.

**Checkpoint:** two hashes printed, matching what you typed.

**Next, §10.2:** make one big file out of it.

### §10.2 The Pile

A small compiler can't follow `#include` lines around a file system, so the standard bootstrap doesn't ask it to. The `stage0-posix` project builds M2-Planet's first copy by gluing its source files together in one fixed order and feeding that single file to its seed compiler (the tiny hand-made compiler the whole chain starts from). Here is the same list, in the same order, from their `mescc-tools-mini-kaem.kaem` script:

```bash
cd ~/lemfs/src
cat M2libc/amd64/linux/bootstrap.c M2libc/bootstrap.c \
    M2-Planet/cc.h M2libc/bootstrappable.c \
    M2-Planet/cc_globals.c M2-Planet/cc_reader.c M2-Planet/cc_strings.c \
    M2-Planet/cc_types.c M2-Planet/cc_emit.c M2-Planet/cc_core.c \
    M2-Planet/cc_macro.c M2-Planet/cc.c > m2.c
wc -lc m2.c
sha256sum m2.c | tee -a ../hashes.txt
```

They use their own `catm` to glue and we use `cat`, because we haven't built `catm` yet. That's a text tool and nothing more. `wc` should say `9242` lines and `234224` bytes, and the hash should start `e0d58ad9` and end `a24374`. The full hash is `e0d58ad949825b2a4962119d7378f4f2abbd68eddd4c8baa51f4f319c8a24374`.

That's 9,242 lines, much of it comments. The `#include` lines are still in there. The compiler that eats this file has to skip them gracefully, which is a hint about its preprocessor (the stage that deals with lines starting with #) needs.

**Checkpoint:** `m2.c` is 234224 bytes with the hash above.

**Next, §10.3:** count what's in it.

### §10.3 The Census

We'll write a small shell script that strips the comments and string contents, and then counts how many lines use each C feature. It's grep, not a parser, so it's approximate (a line with two features counts once per feature), but it's good enough to tell "used 859 times" from "never".

```text
cd ~/lemfs/src
set +H
cat > census.sh <<'EOF'
#!/bin/sh
# census.sh FILE... : count the C features used by the given sources.
# Step 1: strip comments (even multi-line ones) and string/char contents with awk.
# Step 2: count lines matching each feature with grep.
cat "$@" | awk '
  BEGIN { incomment = 0 }
  {
    line = $0; out = ""
    while (length(line) > 0) {
      if (incomment) {
        i = index(line, "*/")
        if (i == 0) { line = ""; break }
        line = substr(line, i + 2); incomment = 0
      } else {
        a = index(line, "/*"); b = index(line, "//")
        if (b > 0 && (a == 0 || b < a)) { out = out substr(line, 1, b - 1); line = ""; break }
        if (a == 0) { out = out line; line = ""; break }
        out = out substr(line, 1, a - 1); line = substr(line, a + 2); incomment = 1
      }
    }
    print out
  }' | sed -e 's/"\([^"\\]\|\\.\)*"/""/g' -e "s/'\(\\\\.\|[^'\\\\]\)'/'c'/g" > census.txt
c() { printf '%-26s %s\n' "$1" "$(grep -E -c -- "$2" census.txt)"; }
echo "lines of code              $(grep -c '[^[:space:]]' census.txt)"
c "struct"                '\<struct\>'
c "union"                 '\<union\>'
c "enum"                  '\<enum\>'
c "typedef"               '\<typedef\>'
c "switch or case"        '\<(switch|case)\>'
c "goto"                  '\<goto\>'
c "for"                   '\<for *\('
c "while"                 '\<while *\('
c "do"                    '\<do\>'
c "break or continue"     '\<(break|continue)\>'
c "sizeof"                '\<sizeof\>'
c "arrow ->"              '->'
c "dot member"            '[A-Za-z_)\]][.][A-Za-z_]'
c "casts (type) value"    '[=(,] *\((struct [a-z_]+|char|int|void|FILE|unsigned) *[*]*\) *[A-Za-z_(&*]'
c "pointer to pointer"    '[*][*]'
c "function pointer"      '\( *[*] *[A-Za-z_]+ *\) *\('
c "ternary ? :"           ' [?] '
c "++ or --"              '(\+\+|--)'
c "compound assignment"   '(\+=|-=|\*=|/=|%=|&=|\|=|\^=|<<=|>>=)'
c "shifts"                '(<<|>>)'
c "bitwise & | ^ ~"       '([^&]&[^&]|[^|]\|[^|]|\^|~)'
c "logical && or ||"      '(&&|\|\|)'
c "not !"                 '![^=]'
c "asm(...)"              '\<asm *\('
c "global variables"      '^(struct [a-z_]+ *[*]*|char *[*]*|int|FILE *[*]*|unsigned|void *[*]*) *[A-Za-z_]+( *=[^=].*)?;'
c "arrays declared char x[N]" '^[[:space:]]*(char|int|unsigned|struct [a-z_]+ *[*]*|void *[*]*) *[*]*[A-Za-z_]+\[[^]]*\] *(=|;)'
c "subscripts p[i]"       '[A-Za-z_]\[[^]]+\]'
c "function prototypes"   '^[a-z].*\);$'
c "#include lines"        '^[[:space:]]*#[[:space:]]*include'
c "#define lines"         '^[[:space:]]*#[[:space:]]*define'
c "#ifdef/#ifndef/#endif" '^[[:space:]]*#[[:space:]]*(ifdef|ifndef|endif|if|else)'
EOF
sh census.sh m2.c
```

What comes out (and what yours should match):

| Feature | Lines | What it means for our compiler |
| --- | --- | --- |
| `struct` | 272 | Needed. Structs are everywhere. |
| `->` | 859 | Needed. Every struct is reached through a pointer. |
| `.` member access | 0 | Not needed. M2-Planet never uses a struct by value. |
| `subscripts p[i]` | 236 | Needed, on pointers. |
| `arrays declared char x[N]` | 0 | Not needed. Memory comes from `calloc`. |
| global variables | 62 | Needed. |
| function prototypes | 79 | Needed: a function can be named before it's defined. |
| `enum` | 14 | Needed, but only as named constants: `enum { A = 1, B = 2 };`. |
| `while`, `do`, `for` | 99, 9, 5 | Needed. |
| `goto` | 13 | Needed (labels and jumps). |
| `break`, `continue` | 16 | Needed. |
| `sizeof` | 50 | Needed. |
| logical operators `&&`, `\|\|`, `!` | 193 (`&&` and `\|\|`), 42 (`!`) | Needed. We have those from Chapter 9. |
| bitwise and shifts | 80, 11 | Needed. We have none of them yet. |
| `asm(...)` | 6 | Needed. See below. |
| `#include`, `#define`, `#ifndef` | 20, 3, 2 | A tiny preprocessor. |
| `union`, `switch`, `typedef`, ternary, `++`, `--`, compound assignment (`+=`), function pointers, casts | 0 each | Not needed. |

One more count that matters isn't in the script. The type names in the file are `int`, `char`, `unsigned`, `void`, `FILE`, `struct` pointers, and one `char**`. So "types" here means a small, fixed set: a byte, a machine word, and pointers to them and to structs, with array indexing and `sizeof` that know the size.

**Checkpoint:** your numbers match the table. If a number is off by one or two, the pile is wrong (check the `wc` line), not the script.

**Next, §10.4:** read the strange part.

### §10.4 The Inline Assembly, and a Choice

Six lines in the pile say `asm(...)`. Here is the first one:

```bash
cd ~/lemfs/src
sed -n 18,29p m2.c
```

That prints the C library's `read` function, where the body is a string of assembler text instead of C:

```text
unsigned read(FILE* f, char* buffer, unsigned count) {
	asm(
			"mov_rax, %0"
			"lea_rsi,[rsp+DWORD] %16"
			...
			"syscall");
}
```

None of that is C, and none of it is machine code either. It's M1 assembly: a mnemonic like `lea_rsi,[rsp+DWORD]` that a table of `DEFINE`s (in `amd64_defs.M1` in M2libc) turns into bytes, and a number written `%16` that the assembler turns into a little-endian (lowest byte first) 32-bit value. M2-Planet itself writes M1 assembly, not bytes, and its output is assembled by `M1` and linked by `hex2`. In the standard bootstrap, a hand-made 5,500-line compiler (`cc_amd64`) does this job first, then M2-Planet takes over.

Our `M0` can do `DEFINE` and strings, but it has no idea what `%16` means. So there are two real ways to go for Chapter 12, and this is a design choice we have to make before we write it:

- **Option A: our `cc3` writes M1 assembly, like the standard bootstrap does.** The `asm` strings work as they are. We build an assembler that understands `%`, `!` and `@` numbers and a long `DEFINE` table (Chapter 11). Two stages, and everything later (M2-Planet's own output, M1 in C) is the same shape.
- **Option B: our `cc3` writes machine code directly, like `cc0` to `cc2` do.** One stage, and no new assembler. But `cc3` then needs its own table of instruction names to cope with the `asm` strings, and the M2-Planet it builds would still write M1, so we'd need the assembler anyway one chapter later.

My pick is A, and Chapter 11 is that pick. The one thing that could make it wrong is size: two growing programs instead of one is more typing before anything runs.

**Checkpoint:** you can say why a C compiler that only understands C can't compile this file (the `asm` strings aren't C).

**Host dependency removed:** none, and that's the point of the chapter. We now know the size of the wall.

**Next, Chapter 11:** an assembler that reads numbers, written in the C that `cc2` compiles.

## Chapter 11: Assembly With Numbers

M2-Planet doesn't write bytes. It writes lines like `mov_rax, %1` and `lea_rsi,[rsp+DWORD] %16`: a name from a table, then a number that somebody has to turn into four little-endian bytes. `M0` can't, because `M0` has no idea what a number is. This chapter builds the thing that does, and for the first time it is written in C, because `cc2` finally lets us.

We could have grown `M0`, which is a program written in `hex2`. That is how you end up with a 600-byte binary and a very bad afternoon. A C source file you can read is the better deal. The new tool is called `m1`, after the assembler that the real bootstrap uses, and it speaks the same dialect where it matters.

**Host dependency removed in this chapter:** none yet. `m1` doesn't replace `M0` in the chain until a later chapter needs it, but from here on every assembler we write is C.

### §11.1 What m1 Understands

Everything `M0` did, plus numbers:

| Word | What `m1` writes |
| --- | --- |
| `DEFINE name 4889c7` | nothing now. Later, `name` becomes those bytes. |
| `%16` or `%0x10` | four bytes, little-endian: `10000000` |
| `!16` | one byte: `10` |
| `@16` | two bytes: `1000` |
| `%-1`, `!-1`, `@-2` | negatives wrap: `ffffffff`, `ff`, `feff` |
| `"Hi"` | the bytes of the text, then a zero byte: `486900` |
| `'a1 b2'` | the hex digits as they are: `a1b2` |
| `:name`, `&name`, `%name`, `!name` | passed to `hex2` untouched, because a `%` or `!` followed by a letter is a label, not a number |
| `7f45` | raw hex digits, passed through |

A `#` or `;` starts a comment. Anything else is an error, and the error names the word.

Two differences from `M0` to remember. First, a `"string"` here ends with a zero byte, the way a C string does and the way M1 does it. `M0` never added one, which is why `cc2.m0` spells its own `00` after names. Second, an unknown word stops the build instead of slipping through, so a typo in an instruction name can't quietly become a wrong program.

**Checkpoint:** you can say why `%12` is a number and `%main` is a label.

**Next, §11.2:** the program.

### §11.2 The Listing

It is 264 lines of C, most of them small. `cc2` has no globals, no arrays and no pointers, so every bit of state lives in the scratch memory that `mem()` returns, at fixed offsets that the header comment lists. The functions all take that base address as `m`. It is slightly ridiculous and entirely honest.

```bash
cd ~/lemfs
set +H
cat > m1.c <<'EOF'
// m1.c: a small assembler, written in C, for compilers that write assembly.
// Reads text on stdin, writes hex2 text on stdout.  It is M0 plus numbers:
//   DEFINE name hexbytes    gives a name to some bytes
//   "text"                  the bytes of the text (no escapes), plus a zero byte, as in C
//   'a1 b2'                 hex digits (spaces allowed inside), kept as they are
//   %16  !16  @16           a number as 4, 1 or 2 little-endian bytes (decimal, 0x.., or -n)
//   %label  !label  @label  anything else starting with % ! @ : & $ goes to hex2 untouched
//   7f45 0a                 raw hex digits pass through
// A # or ; starts a comment that runs to the end of the line.
//
// There are no globals in cc2, so everything lives in the scratch memory from mem(), at m:
//   m+0 input position   m+8 input end   m+16 end of the DEFINE table   m+24 output end
//   m+256 the current token   m+4096 the DEFINE table   m+65536 input   m+589824 output
// Limits: 512 KiB of input, 960 KiB of output.  Too much of either stops with "m1: error".

int fail(int m) {
  syscall(1, 2, "m1: error\n", 10);
  syscall(60, 1, 0, 0);
  return 0;
}

int cur(int m) {                            // the next input byte, or -1 at the end
  if (peekq(m) >= peekq(m + 8)) return 0 - 1;
  return peek(peekq(m));
}

int skip(int m) {                           // step over one input byte
  pokeq(m, peekq(m) + 1);
  return 0;
}

int space(int c) { return c == ' ' || c == 10 || c == 9 || c == 13; }   // cc2 only knows \n as an escape

int put(int m, int c) {                     // append one byte to the output
  if (peekq(m + 24) >= m + 1572864) fail(m);   // out of scratch memory
  poke(peekq(m + 24), c);
  pokeq(m + 24, peekq(m + 24) + 1);
  return 0;
}

int digit(int n) {                          // 0..15 as a hex digit character
  if (n < 10) return '0' + n;
  return 'a' + n - 10;
}

int puthex(int m, int v) {                  // one byte, as two hex digits
  put(m, digit(v / 16));
  put(m, digit(v % 16));
  return 0;
}

int len(int s) {
  int n = 0;
  while (peek(s + n)) n = n + 1;
  return n;
}

int same(int a, int b) {                    // do two zero-ended strings match?
  int i = 0;
  while (peek(a + i) == peek(b + i)) {
    if (peek(a + i) == 0) return 1;
    i = i + 1;
  }
  return 0;
}

int token(int m) {                          // read the next word into m+256, return its length
  int t = m + 256;
  int n = 0;
  int c = cur(m);
  while (c >= 0 && (space(c) || c == '#' || c == ';')) {
    if (c == '#' || c == ';') {
      while (c >= 0 && c != '\n') { skip(m); c = cur(m); }
    } else {
      skip(m);
      c = cur(m);
    }
  }
  if (c < 0) return 0;
  if (c == '"' || c == 39) {                // a string is a word of its own: just the quote
    skip(m);                                // (39 is the single quote, which cc2 can't spell)
    poke(t, c);
    poke(t + 1, 0);
    return 1;
  }
  while (c >= 0 && !space(c)) {
    poke(t + n, c);
    n = n + 1;
    skip(m);
    c = cur(m);
  }
  poke(t + n, 0);
  return n;
}

int isnum(int s) {                          // does the word at s look like a number?
  if (peek(s) == '-') s = s + 1;
  return peek(s) >= '0' && peek(s) <= '9';
}

int nibble(int c) {                         // value of a hex digit, or -1
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return 0 - 1;
}

int number(int m, int s) {                  // value of a decimal, 0x or -n word
  int neg = 0;
  int v = 0;
  if (peek(s) == '-') { neg = 1; s = s + 1; }
  if (peek(s) == '0' && peek(s + 1) == 'x') {
    s = s + 2;
    while (peek(s)) {
      if (nibble(peek(s)) < 0) fail(m);
      v = v * 16 + nibble(peek(s));
      s = s + 1;
    }
  } else {
    while (peek(s)) {
      if (peek(s) < '0' || peek(s) > '9') fail(m);
      v = v * 10 + peek(s) - '0';
      s = s + 1;
    }
  }
  if (neg) return 0 - v;
  return v;
}

int immediate(int m, int v, int size) {     // v as size little-endian bytes (negatives wrap)
  int mod = 1;
  int i = 0;
  while (i < size) { mod = mod * 256; i = i + 1; }
  if (v < 0) v = v + mod;
  i = 0;
  while (i < size) {
    puthex(m, v % 256);
    v = v / 256;
    i = i + 1;
  }
  return 0;
}

int lookup(int m, int name) {               // the value of a DEFINEd name, or 0
  int p = m + 4096;
  while (peek(p)) {
    int v = p + len(p) + 1;
    if (same(p, name)) return v;
    p = v + len(v) + 1;
  }
  return 0;
}

int copy(int to, int from) {                // copy a zero-ended string, return its length
  int n = len(from);
  int i = 0;
  while (i <= n) { poke(to + i, peek(from + i)); i = i + 1; }
  return n;
}

int define(int m) {
  int t = m + 256;
  int p = m + 4096;
  while (peek(p)) p = p + len(p) + 1;       // walk to the end of the table
  if (token(m) == 0) fail(m);
  p = p + copy(p, t) + 1;
  if (token(m) == 0) fail(m);
  p = p + copy(p, t) + 1;
  poke(p, 0);
  return 0;
}

int string(int m) {                         // after an opening quote: bytes up to the closing one
  int c = cur(m);
  while (c != '"') {
    if (c < 0) fail(m);
    puthex(m, c);
    skip(m);
    c = cur(m);
  }
  skip(m);
  puthex(m, 0);                             // like M1, a "string" ends with a zero byte
  return 0;
}

int quoted(int m) {                         // after an opening ': hex digits up to the closing '
  int c = cur(m);
  while (c != 39) {
    if (c < 0) fail(m);
    if (nibble(c) >= 0) put(m, c);          // spaces and line breaks inside the quotes are ignored
    else if (!space(c)) fail(m);
    skip(m);
    c = cur(m);
  }
  skip(m);
  return 0;
}

int hexword(int s) {                        // is the whole word made of hex digit pairs?
  int n = len(s);
  int i = 0;
  if (n % 2) return 0;
  while (i < n) {
    if (nibble(peek(s + i)) < 0) return 0;
    i = i + 1;
  }
  return 1;
}

int word(int m) {                           // translate the word in m+256
  int t = m + 256;
  int c = peek(t);
  int v = lookup(m, t);
  if (c == '"') { string(m); return 0; }
  if (c == 39) { quoted(m); return 0; }
  if (same(t, "DEFINE")) { define(m); return 0; }
  if (v) {                                  // a DEFINEd name: its bytes
    int i = 0;
    while (peek(v + i)) { put(m, peek(v + i)); i = i + 1; }
    return 0;
  }
  if ((c == '%' || c == '!' || c == '@') && isnum(t + 1)) {
    int size = 4;
    if (c == '!') size = 1;
    if (c == '@') size = 2;
    immediate(m, number(m, t + 1), size);
    return 0;
  }
  if (c == ':' || c == '&' || c == '%' || c == '!' || c == '@' || c == '$') {
    int i = 0;                              // a label or reference: hex2's business
    while (peek(t + i)) { put(m, peek(t + i)); i = i + 1; }
    return 0;
  }
  if (hexword(t)) {                         // raw hex
    int i = 0;
    while (peek(t + i)) { put(m, peek(t + i)); i = i + 1; }
    return 0;
  }
  syscall(1, 2, "m1: unknown word: ", 18);   // say which word, then stop
  syscall(1, 2, t, len(t));
  fail(m);
  return 0;
}

int main() {
  int m = mem();
  int n = 0;
  int got = 1;
  pokeq(m, m + 65536);                      // read all of stdin into the input area
  pokeq(m + 8, m + 65536);
  while (got > 0) {
    got = syscall(0, 0, peekq(m + 8), 65536);
    if (got > 0) pokeq(m + 8, peekq(m + 8) + got);
    if (peekq(m + 8) > m + 589824) fail(m);       // more than 512 KiB of input does not fit
  }
  pokeq(m + 24, m + 589824);
  while (token(m) > 0) {
    word(m);
    put(m, ' ');
  }
  put(m, '\n');
  syscall(1, 1, m + 589824, peekq(m + 24) - m - 589824);
  return 0;
}
EOF
wc -l m1.c
sha256sum m1.c | tee -a hashes.txt
```

The `wc` line should say `264`, and the hash should start `a017dda9` and end `b406869`. The full hash is `a017dda91d95179cd6055194b70933a9235321118827f1a49b12981f1b406869`.

A few things in there are not accidents. The character `'` is written as `39` and `'\t'` as `9`, because `cc2` only understands `\n` as an escape: I found that out the hard way, when every `t` and `r` in a name turned into a space. And `cur`, `skip` and `put` are three functions where a normal compiler would have `*p++`, because `cc2` doesn't have `++`.

**Checkpoint:** `m1.c` is 264 lines with the hash above.

**Next, §11.3:** compile it with our own compiler.

### §11.3 Building m1

```bash
cd ~/lemfs
./cc2 < m1.c > m1
chmod +x m1
wc -c m1
sha256sum m1 | tee -a hashes.txt
```

The binary should be `8923` bytes, with the hash `a9d3b63a3a80ecf50bea105834f2841c6cc7e8802d8b3ba548dfb9e76303ff57`. It is 8.9 KB because `cc2` writes plain, unclever code. We don't mind.

**Checkpoint:** `m1` is 8923 bytes with that hash.

**Next, §11.4:** feed it some numbers.

### §11.4 Numbers, and Errors

```bash
cd ~/lemfs
printf 'DEFINE nop 90\n%%16 !16 @16 %%-1 !-1 @-2 %%0x1234 %%4294967295 "Hi" nop :l &l %%l !l 7f\n' | ./m1
printf 'bogus\n' | ./m1; echo " status=$?"
printf '%%12ab\n' | ./m1; echo " status=$?"
```

The first command prints one line:

```text
 10000000 10 1000 ffffffff ff feff 34120000 ffffffff 486900 90 :l &l %l !l 7f 
```

Read it against the table in §11.1: `%16` is `10000000`, `"Hi"` is `4869` plus the zero byte, `nop` is its `DEFINE`, and the labels pass through for `hex2`. The second command prints `m1: unknown word: bogus` with `m1: error` jammed onto the end of the same line (I never gave the first message a newline), then `status=1`. The third prints `m1: error` and `status=1`, because `%12ab` isn't a number.

**Checkpoint:** the line matches character for character, and both errors stop with status 1.

**Next, §11.5:** a program in M2-Planet's own vocabulary.

### §11.5 Hello, With Numbers

This is the Chapter 6 hello program again, but written the way M2-Planet writes: instruction names from M2libc's real table (`amd64_defs.M1`, which §10.1 already fetched), and numbers where `M0` needed hex.

```bash
cd ~/lemfs
set +H
cat > hello.m1 <<'EOF'
# hello.m1: the hello program again, in the style M2-Planet writes assembly.
# The instruction names come from M2libc's amd64_defs.M1, so the build is:
#   cat amd64_defs.M1 hello.m1 | ./m1 | ./hex2 > hello_m1
# ELF header (64 bytes) and program header (56 bytes), as in Chapter 6.
7f454c46 02010100 00000000 00000000
0200 3e00 %1
&_start %0
%64 %0                             # program headers start at 64
%0 %0                              # no section headers
%0                                 # flags
@64 @56 @1 @64 @0 @0               # sizes and counts, written as numbers now
%1 %5                              # PT_LOAD, read and execute
%0 %0                              # offset
%4194304 %0                        # vaddr 0x400000
%4194304 %0                        # paddr
%190 %0                            # filesz
%190 %0                            # memsz
%4096 %0                           # align

:_start
mov_rax, %1                        # write
mov_rdi, %1                        # to stdout
mov_rsi, &message                  # this text
mov_rdx, %23                       # this many bytes
syscall
mov_rax, %60                       # exit
mov_rdi, %7                        # with status 7
syscall

:message
"Hello from M1 numbers!
"
EOF
cat src/M2libc/amd64/amd64_defs.M1 hello.m1 | ./m1 | ./hex2 > hello_m1
chmod +x hello_m1
wc -c hello_m1
./hello_m1; echo "status=$?"
```

Expected: `190` bytes, the line `Hello from M1 numbers!`, and `status=7`. Notice `mov_rax, %1`: the name is `mov_rax,` with the comma, because that is how M2libc spells it, and a word ends at whitespace. And look at the last two lines of the source: the string really contains a line break, and the zero byte comes free.

**Checkpoint:** `hello_m1` is 190 bytes, prints the line, and exits with 7.

**Next, §11.6:** what I checked against the real thing, and what is still too small.

### §11.6 Against the Real M1, and the Limits

The real assembler is `M1`, and I wanted to know that ours agrees with it on something bigger than a toy. The test, run on the author's machine with gcc as the referee (the same role it played for `cc1`, and still never in the chain): compile `blood-elf.c` with M2-Planet into 8,269 lines of M1 assembly, prepend M2libc's two definition files, and assemble it twice. Once with the real `M1`, once with `m1`. Merge neighbouring hex tokens and uppercase them, and the two outputs are the same 2,240 words. Link both with the reference `hex2` and the executables are byte-identical, 24,753 bytes each, and the result runs. That is the author's check. You never need gcc in this book, so treat it as an optional cross-check, not something to paste on your build host. It is not for `your build host`, because it needs gcc.

It also found the limits, which matter for what comes next:

- **`m1` takes 512 KiB of input.** `blood-elf` is 258 KB. M2-Planet compiling *itself* produces 2.3 MB of assembly (I measured it with the gcc-built one). Chapter 13 will need an `m1` that reads a piece at a time.
- **The `hex2` from Chapter 5 has a 64 KiB input buffer.** The `blood-elf` assembly comes out at 74 KB, and our `hex2` stops with its usual `hex2: error`. This is Chapter 14's problem, or sooner if it bites.
- **Real `hex2` has more label kinds** than ours (the ELF header that ships with M2libc uses `%a>b`, relative to a base label). Same chapter.

`m1` is also not fast: the `DEFINE` table is searched from the start for every word. It assembled the 258 KB file in 0.14 seconds. That's fine.

**Checkpoint:** you know why `m1` can't build M2-Planet yet, and it's three separate reasons.

**Host dependency removed:** none. `M0` is still the only assembler in the chain that anything depends on. `m1` earns its place in Chapter 14, as the base of m1b.

**Next, Chapter 12:** `cc3`, a C compiler that knows what a pointer is.

## Chapter 12: C With Types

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

## Chapter 13: Teaching cc3 the Pile's Dialect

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

## Chapter 14: M2-Planet Joins the Crew

Chapter 13 ended with a compiler that can read the pile and a linker that chokes on the result. This chapter fixes the linker, builds M2-Planet with our own tools, and runs it on its own source. If this works, the C compiler in the book is no longer ours: it is the real one, built by us, from source, without any prebuilt help from your distribution.

### §14.1 Two Tools That Are Too Small

The numbers, from running `ls -l` on what Chapter 13 produced: `m2.M1` is about 1 MB, which M1 turns into roughly 680 KB of hex2 text. `m1` from Chapter 11 reads 512 KiB; `hex2` from Chapter 5 reads 64 KiB. Neither of them survives.

We could patch the old ones, but they are hex-built or cc2-built, and cc2 has no heap (no memory it can ask for while running): `mem()` hands out exactly 1.5 MiB. So we do the thing the whole book has been heading toward and write the replacements in the C that cc3 speaks, with a real heap (`malloc`, from `rt12.M1`) and real globals.

### §14.2 m1b: The Old Assembler, With Room to Breathe

We do not rewrite `m1.c`; we keep it and change the numbers. `m1.c` uses six built-ins that cc2 supplied for free: `peek`, `poke`, `peekq`, `pokeq`, `mem` and `syscall`. cc3 has none of them built in, so `lib14.c` writes them as ordinary functions. `mem()` now returns a 32 MiB block from `malloc` instead of 1.5 MiB. `syscall` has to be assembly: it is a function whose whole body is `asm(...)`, with the arguments fetched from the stack the way M2-Planet's convention leaves them.

Then four `sed` substitutions grow the layout: input may be 4 MiB (it was 512 KiB), the output moves to `m+8 MiB`, and the scratch limit becomes 32 MiB.

```sh
cd ~/lemfs
set +H
cat > lib14.c <<'EOF'
// lib14.c: the built-ins that cc2 programs had for free (peek, poke, peekq, pokeq, mem, syscall),
// written as ordinary functions so cc3 programs can have them too.  mem() is now 32 MiB, not 1.5.
char* arena;

int mem() {
  if (arena == 0) arena = malloc(33554432);
  return arena;
}

int peek(int a) {                              // one byte, 0 to 255
  char* p = a;
  return p[0] & 255;
}

int poke(int a, int c) {
  char* p = a;
  p[0] = c;
  return 0;
}

int peekq(int a) {                             // eight bytes
  int* p = a;
  return p[0];
}

int pokeq(int a, int v) {
  int* p = a;
  p[0] = v;
  return 0;
}

// syscall(number, a, b, c): the arguments are on the stack, last one nearest the top
int syscall(int n, int a, int b, int c) {
  asm("mov_rax,[rsp+DWORD] %32"
      "lea_rdi,[rsp+DWORD] %24"
      "mov_rdi,[rdi]"
      "lea_rsi,[rsp+DWORD] %16"
      "mov_rsi,[rsi]"
      "lea_rdx,[rsp+DWORD] %8"
      "mov_rdx,[rdx]"
      "syscall");
}
EOF
sed -e 's/m + 1572864/m + 33554432/' \
    -e 's/peekq(m + 8) > m + 589824/peekq(m + 8) > m + 4194304/' \
    -e 's/pokeq(m + 24, m + 589824)/pokeq(m + 24, m + 8388608)/' \
    -e 's/syscall(1, 1, m + 589824, peekq(m + 24) - m - 589824)/syscall(1, 1, m + 8388608, peekq(m + 24) - m - 8388608)/' \
    m1.c > m1body.c
cat lib14.c m1body.c > m1b.c
d=src/M2libc/amd64
./cpp3 < m1b.c | ./cc3 > m1b.M1 && cat elf.M1 $d/amd64_defs.M1 $d/libc-core.M1 rt12.M1 m1b.M1 end.M1 | ./m1 | ./hex2 > m1b
chmod +x m1b
wc -c m1b | tee -a hashes.txt
sha256sum m1b | tee -a hashes.txt
```

**Checkpoint:** `11120 m1b` and `f657b444ef5f317256b1c1147b0276da7b1499b39ef433a84a23ba5d839ff139`. If a `sed` pattern did not match, the file is quietly unchanged; `grep -c 8388608 m1body.c` should say 2 (the two lines that moved). **Next, §14.3:** the linker.

### §14.3 hex2b: A Linker With Labels and a Heap

The old `hex2` knew the labels from our programs and nothing else, in a 64 KiB box. `hex2b` is written in C, reads everything into a 16 MiB buffer, and makes two passes: the first learns where every label is, the second writes the bytes. It understands everything M1 and M2-Planet send it: hex pairs, comments, `:label`, `%label` and `&label` (four bytes), `!label` and `@label` (one and two), `$label`, and the one new form `%a>b`, meaning "the distance from label b to label a". That last one lets the ELF header say how big the file really is, instead of the shortcut from Chapter 12.

One behaviour is copied from the real hex2 on purpose: when a label is defined twice, the later definition wins. M2libc's startup code and M2-Planet's own source both define `exit`; if we picked the first one, the program would still run, but it would not be the program the real tools build. (We learned this the hard way: with first-wins, the stage-two compiler in §14.6 behaved differently for a reason that looked like a linker bug and was not.)

```bash
cd ~/lemfs
set +H
cat > hex2b.c <<'EOF'
// hex2b.c: a hex2 linker for programs of any size, written in the C that cc3 speaks.
// Reads hex2 text on stdin and writes the program on stdout.  What it understands:
//   7f 45 4c46     hex digits, in pairs, spaces between them optional
//   # ...  ; ...   comments to the end of the line
//   :name          a label: here, at this address
//   %name  &name   4 bytes: the distance from the end of the field to name, or name's address
//   !name  @name   1 or 2 bytes of distance
//   $name          the low 2 bytes of name's address
//   %a>b           (or any of the above with a >) the distance from label b to label a
// A label defined twice means the later one: M2libc's startup code and M2-Planet's own source both
// define exit, and the real hex2 lets the later one win, so we do too.
// Everything is placed at 0x400000, where the ELF header from elf14.M1 says we are loaded.
// Two passes over the text: the first learns where every label is, the second writes bytes.

char* inp;                                     // the whole input
int inlen;su -

char* outp;                                    // the whole output
int outlen;
int ip;                                        // the address of the next byte, as the program will see it
int pass;
char** lptr;                                   // label table: where its name is in the input,
int* llen;                                     // how long the name is,
int* laddr;                                    // and its address
int nlab;

int fail(char* msg) {
  write(2, "hex2b: ", 7);
  write(2, msg, strlen(msg));
  write(2, "\n", 1);
  exit(1);
}

int strlen(char* s) {
  int n = 0;
  while (s[n]) n = n + 1;
  return n;
}

int isspace(int c) { return c == ' ' || c == 10 || c == 9 || c == 13; }

int hexval(int c) {                            // 0 to 15, or -1 when c is not a hex digit
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return 0 - 1;
}

int wordend(int i) {                           // the index just past the word that starts at i
  while (i < inlen && !isspace(inp[i])) i = i + 1;
  return i;
}

int lookup(int start, int n) {                 // the address of the label spelled inp[start .. start+n)
  int i = nlab;                                // newest first, so a later definition wins
  int k;
  int ok;
  while (i > 0) {
    i = i - 1;
    if (llen[i] == n) {
      ok = 1;
      k = 0;
      while (k < n) {
        if (lptr[i][k] != inp[start + k]) ok = 0;
        k = k + 1;
      }
      if (ok) return laddr[i];
    }
  }
  if (pass == 2) fail("unknown label");
  return 0;                                    // the first pass does not know yet, and does not need to
}

int put(int v, int count) {                    // count bytes of v, lowest first; they only land on pass two
  int k = 0;
  while (k < count) {
    if (pass == 2) outp[outlen] = (v >> (8 * k)) & 255;
    outlen = outlen + 1;
    k = k + 1;
  }
  ip = ip + count;
  return 0;
}

int run() {
  int i = 0;
  int j;
  int c;
  int d;
  int e;
  int gt;
  int a;
  int v;
  int size;
  ip = 4194304;
  outlen = 0;
  while (i < inlen) {
    c = inp[i];
    if (isspace(c)) i = i + 1;
    else if (c == '#' || c == ';') {
      while (i < inlen && inp[i] != 10) i = i + 1;
    } else if (c == ':') {
      j = wordend(i + 1);
      if (pass == 1) {
        if (nlab >= 65536) fail("too many labels");
        lptr[nlab] = inp + i + 1;
        llen[nlab] = j - i - 1;
        laddr[nlab] = ip;
        nlab = nlab + 1;
      }
      i = j;
    } else if (c == '%' || c == '&' || c == '!' || c == '@' || c == '$') {
      j = wordend(i + 1);
      gt = i + 1;                              // is there a > in the word?
      while (gt < j && inp[gt] != '>') gt = gt + 1;
      if (gt < j) {
        v = lookup(i + 1, gt - i - 1) - lookup(gt + 1, j - gt - 1);
        if (c == '%') size = 4;
        else if (c == '@') size = 2;
        else size = 1;
      } else {
        a = lookup(i + 1, j - i - 1);
        if (c == '%') { size = 4; v = a - (ip + 4); }
        else if (c == '&') { size = 4; v = a; }
        else if (c == '!') { size = 1; v = a - (ip + 1); }
        else if (c == '@') { size = 2; v = a - (ip + 2); }
        else { size = 2; v = a; }
      }
      put(v, size);
      i = j;
    } else {
      d = hexval(c);
      e = hexval(inp[i + 1]);
      if (d < 0 || e < 0 || i + 1 >= inlen) fail("not a hex pair");
      put(d * 16 + e, 1);
      i = i + 2;
    }
  }
  return 0;
}

int main() {
  int n = 1;
  inp = malloc(16777216);                      // 16 MiB of input, 8 MiB of program: plenty for the pile
  outp = malloc(8388608);
  lptr = malloc(524288);
  llen = malloc(524288);
  laddr = malloc(524288);
  while (n > 0) {
    n = read(0, inp + inlen, 65536);
    if (n < 0) fail("cannot read");
    inlen = inlen + n;
    if (inlen > 16711680) fail("input too big");
  }
  pass = 1;
  run();
  pass = 2;
  run();
  n = 0;
  while (n < outlen) n = n + write(1, outp + n, outlen - n);
  return 0;
}
EOF
d=src/M2libc/amd64
./cpp3 < hex2b.c | ./cc3 > hex2b.M1 && cat elf.M1 $d/amd64_defs.M1 $d/libc-core.M1 rt12.M1 hex2b.M1 end.M1 | ./m1 | ./hex2 > hex2b
chmod +x hex2b
wc -c hex2b | tee -a hashes.txt
sha256sum hex2b | tee -a hashes.txt
```

**Checkpoint:** `6139 hex2b` and `af1b492f77a064bfe0f0a91b82502d50ceaf7814fda5a3e86cc3b59b32ea5576`. Note what just happened: the tool that links big programs was itself linked by the tiny one. That is the last time the tiny `hex2` is in the build. On the author's machine, `hex2b` and the real hex2 (built from mescc-tools by gcc, used as a referee) produced byte-identical programs for every test in this chapter. (That check needs gcc, so it is optional for you.) **Next, §14.4:** a proper ELF header and the rest of the plumbing.

### §14.4 A Proper ELF Header, and the New Build Script

In Chapter 12 the header said the program was `&ELF_end` bytes long, which is 0x400000 too many, and we relied on Linux not noticing. `hex2b` can subtract labels, so the header now says `%ELF_end>ELF_base`: the real size. The new `mk14.sh` is `mk13.sh` with the better assembler, linker and header, and the three tests run through it unchanged.

```sh
cd ~/lemfs
set +H
cat > elf14.M1 <<'EOF'
# elf14.M1: the 120 bytes that start every program, now with the sizes done properly.
# %ELF_end>ELF_base is hex2b's "distance from ELF_base to ELF_end": the real size of the file.
:ELF_base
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
%ELF_end>ELF_base %0               # filesz: the whole file
%ELF_end>ELF_base %0               # memsz: the same
%4096 %0                           # align
EOF
cat > mk14.sh <<'EOF'
# mk14.sh: like mk13.sh, but with the big assembler (m1b) and linker (hex2b) and the proper ELF header.
#   usage: sh mk14.sh prog      (prog.c becomes prog)
d=src/M2libc/amd64
./cpp3 < $1.c | ./cc3 > $1.M1 || exit 1
cat elf14.M1 $d/amd64_defs.M1 $d/libc-core.M1 rt12.M1 $1.M1 end.M1 | ./m1b | ./hex2b > $1
chmod +x $1
EOF
for t in t4 t5 t6; do sh mk14.sh $t; done
./t4 | diff - expect.txt && echo T4SAME
./t5 | diff - t5.expect && echo T5SAME
./t6 | diff - t6.expect && echo T6SAME
ls -l t4 | cut -d' ' -f5
```

**Checkpoint:** three `SAME`s, and `6504` for the size of `t4` (the file is now exactly as long as its header says). **Next, §14.5:** the pile, linked.

### §14.5 Building M2-Planet

No tricks now. We compile the pile, add M2libc's startup code (`_start` calls `main` with `argc` and `argv`, then falls into `exit`), and link.

```sh
cd ~/lemfs
d=src/M2libc/amd64
./cpp3 < src/m2.c | ./cc3 > m2.M1
cat elf14.M1 $d/amd64_defs.M1 $d/libc-core.M1 m2.M1 end.M1 | ./m1b | ./hex2b > m2
chmod +x m2
wc -c m2 | tee -a hashes.txt
sha256sum m2 | tee -a hashes.txt
./m2 --help | head -3
```

**Checkpoint:** `231094 m2`, `70defbafadfd05eb309643555635fad2e0f088b820c5980acb2397c60aeaf26b`, and

```
Usage: M2-Planet [options] file...
Options:
 --file,-f                      input file
```

That is M2-Planet, a real C compiler, as a file we built from its own source, starting from nothing but the hex we typed in Chapters 2 and 3. (Notice that this file has no `rt12.M1`: the pile brings its own `read`, `write`, `brk`, `open`, `close` and `exit` as `asm()`, which is why we taught cc3 about `asm()`.)

### §14.6 M2-Planet Compiles Itself

Now the test that matters. M2-Planet, built by us, reads its own source and writes M1 assembly. The flag `--bootstrap-mode` is how the M2-Planet authors ask it to behave like the tiny compilers it was bootstrapped with. On the author's machine, the real M2-Planet built by gcc gave a reference output for this exact command, and the question is whether ours matches it to the byte. (You do not need gcc; the hash below is the reference.)

```sh
cd ~/lemfs
./m2 --architecture amd64 --bootstrap-mode -f src/m2.c -o m2self.M1; echo "rc=$?"
wc -c m2self.M1
grep -c '^:FUNCTION_' m2self.M1
sha256sum m2self.M1 | tee -a hashes.txt
```

**Checkpoint:** `rc=0`, `2295136 m2self.M1`, `245` functions, and `fe8f5a171af2ae641f590a1329d6b78da67d6f77a5ef4be124f2245d18959f62`. That hash is the one the gcc-built M2-Planet produces. Same compiler logic, same output, bit for bit, even though the two binaries were built by completely different compilers: ours came from the hex0 seed, theirs from gcc. That is what a successful bootstrap looks like.

If you typo the `-f` path, M2-Planet does not complain. It hangs, politely, forever. `Ctrl-C` and check the path.

**The fixed point that isn't.** The classic next test is: assemble `m2self.M1` into a second M2-Planet, run *that* on the pile, and compare. It should give the same output a third time. It does not, and the difference, found after an hour of suspecting our tools, is educational. Our `hex2b` links `m2self.M1` into exactly the same bytes as the real hex2 does, so the tools are off the hook. The cause is a long-standing quirk of M2-Planet itself: its `&&` compiles to a bitwise `and`, not a logical one. With the program below, gcc says the answer is 27. M2-Planet's own code makes it 63.

```sh
cd ~/lemfs
set +H
cat > t8.c <<'EOF'
enum { ARCH_FAMILY_X86 = 12, AMD64 = 8 };
enum { REGISTER_ZERO = 0, REGISTER_STACK = 5 };
int Architecture;
int g(int reg, int value)
{
	if((Architecture & ARCH_FAMILY_X86) && (reg == REGISTER_STACK || reg == REGISTER_ZERO))
	{
		if(127 >= value && value >= -128) return 1;
		return 2;
	}
	return 3;
}
int main()
{
	Architecture = AMD64;
	return g(REGISTER_STACK, 8) * 16 + g(REGISTER_ZERO, 500) * 4 + g(3, 1);
}
EOF
d=src/M2libc/amd64
./m2 --architecture amd64 --bootstrap-mode -f t8.c -o t8.M1
cat elf14.M1 $d/amd64_defs.M1 $d/libc-core.M1 t8.M1 end.M1 | ./m1b | ./hex2b > t8x
chmod +x t8x; ./t8x; echo "t8 exit status: $?"
```

**Checkpoint:** `t8 exit status: 63`. In real C, the condition `(8 & 12) && (reg == 5 || ...)` is true (8 is non-zero, and so is 1), so the answer is 27. M2-Planet computes `8 & 12 & 1`, which is 0. So a compiler built by cc3 or gcc from the pile behaves one way, and a compiler built by M2-Planet from the pile behaves another. We are in the first camp, which is where the world's reference outputs come from. (This is also why cc3 has a real short-circuit `&&`: we built it right, and it turned out the thing it was built to compile cuts a corner.)

### §14.7 What We Have, and Where It Stops

We now own a C compiler that produces the same assembly as the one distributed with the bootstrappable-builds project, and a linker and assembler that could handle it. We did not need Debian's gcc for any of it.

What we do not have: `m1b` and `hex2b` are ours, not the real M1 and hex2, and there is no `blood-elf`, no `kaem`, no `catm`. Those are the other mescc-tools. They are plain C, small enough to compile with the M2-Planet we just built.

**Next, Chapter 15:** build the real mescc-tools (M1, hex2r, blood-elf, catm, kaem) with M2-Planet, retire `m1b` and `hex2b`, and check that the real tools give the same bytes.

## Chapter 15: The Real Tools

`m1b` and `hex2b` got us this far, but they are ours, and every later chapter (Mes, TinyCC, GCC) expects the real `M1`, `hex2r`, `blood-elf`, `catm` and `kaem` from the mescc-tools project. They are ordinary C. We have a C compiler. This chapter builds them, checks they agree with what we have, and then throws `m1b` and `hex2b` away.

### §15.1 Fetching mescc-tools

The same trick as the M2-Planet sources: clone, then pin a commit so everybody gets the same bytes.

```sh
cd ~/lemfs/src
git clone -q https://github.com/oriansj/mescc-tools
git -C mescc-tools checkout -q e87ce28d80f07c6e4991542a33ff5768202abac6
git -C mescc-tools rev-parse HEAD
cd ~/lemfs
```

**Checkpoint:** `e87ce28d80f07c6e4991542a33ff5768202abac6`.

### §15.2 A Header the Real M1 Accepts

One snag, found by trying. The real M1 refuses the raw hex digits in `elf14.M1` (`Received invalid other`): in the real toolchain the ELF header is a separate hex2 file that gets glued on after M1 has finished. So `elf15.hex2` is the same 120 bytes as `elf14.M1`, written as hex2. It also needs `--base-address 0x400000` whenever the real hex2 uses it.

```sh
cd ~/lemfs
set +H
cat > elf15.hex2 <<'EOF'
# elf15.hex2: the ELF header from elf14.M1, written for hex2 (the real M1 does not take raw hex).
# 120 bytes: the file header, then one program header that loads the whole file at 0x400000.
:ELF_base
7f454c46 02010100 00000000 00000000
0200 3e00 01000000
&_start 00000000                   # entry point
40000000 00000000                  # program headers start at 64
00000000 00000000                  # no section headers
00000000                           # flags
4000 3800 0100 4000 0000 0000      # sizes and counts
01000000 07000000                  # PT_LOAD, read, write and execute
00000000 00000000                  # offset
00004000 00000000                  # vaddr 0x400000
00004000 00000000                  # paddr
%ELF_end>ELF_base 00000000         # filesz: the whole file
%ELF_end>ELF_base 00000000         # memsz: the same
00100000 00000000                  # align
EOF
wc -c elf15.hex2
```

**Checkpoint:** `888 elf15.hex2`.

### §15.3 M1, the First Time

M2-Planet has a `--bootstrap-mode` for building tools with only the tiny bootstrap library (`bootstrap.c`, `bootstrappable.c`). M1 is simple enough to build that way. We assemble and link it with `m1b` and `hex2b`, since that is all we have yet.

```sh
cd ~/lemfs
d=src/M2libc
t=src/mescc-tools
./m2 --architecture amd64 --bootstrap-mode -f $d/amd64/linux/bootstrap.c -f $d/bootstrap.c -f $d/bootstrappable.c -f $t/stringify.c -f $t/M1-macro.c -o M1-0.M1
cat elf14.M1 $d/amd64/amd64_defs.M1 $d/amd64/libc-core.M1 M1-0.M1 end.M1 | ./m1b | ./hex2b > M1-0
chmod +x M1-0
wc -c M1-0 | tee -a hashes.txt
sha256sum M1-0 | tee -a hashes.txt
./M1-0 --version
```

**Checkpoint:** `32114 M1-0`, `215cf21fe702d5ef811ddb6f1a4209dea0669e2690f1a6617d64ec7392c7f127`, and `M1 1.7.0`. The first real M1 is alive. (If your frame sizes come out as zero somewhere later, you have a `cc3` from before this chapter: Chapter 13's `cc3d.c` now writes them in hex. The real M1 reads a leading zero as octal, so `%00000008` meant `0`. Our own `m1` never noticed.)

### §15.4 hex2, the Real One

This one is bigger: it uses the C input/output library, `stdio`, so we build it in normal mode against M2libc's full C library (`libc-full.M1` supplies the system calls). M1-0 assembles it, `hex2b` links it.

```sh
cd ~/lemfs
d=src/M2libc
t=src/mescc-tools
./m2 --architecture amd64 -f $d/sys/types.h -f $d/stddef.h -f $d/sys/utsname.h -f $d/amd64/linux/unistd.c -f $d/amd64/linux/fcntl.c -f $d/fcntl.c -f $d/amd64/linux/sys/stat.c -f $d/ctype.c -f $d/stdlib.c -f $d/stdarg.h -f $d/stdio.h -f $d/stdio.c -f $d/bootstrappable.c -f $t/hex2.h -f $t/hex2_linker.c -f $t/hex2_word.c -f $t/hex2.c -o hex2r.M1
./M1-0 --architecture amd64 --little-endian -f $d/amd64/amd64_defs.M1 -f $d/amd64/libc-full.M1 -f hex2r.M1 -f end.M1 -o hex2r.hex2
cat elf15.hex2 hex2r.hex2 | ./hex2b > hex2r
chmod +x hex2r
wc -c hex2r | tee -a hashes.txt
sha256sum hex2r | tee -a hashes.txt
./hex2r --version
```

**Checkpoint:** `57659 hex2r`, `2913fa3ca891e35ae92d546dc66d4b7ac5aee6d87ee374aeb76e50e488500753`, `hex2 1.7.0`. (It is called `hex2r`, r for real, so it does not trample our old `hex2`.)

### §15.5 M1, the Full One

Now the proper M1, built against the full library, assembled by `M1-0` and linked by the real `hex2r`. From here on, `m1b` and `hex2b` are not used by anything we build.

```sh
cd ~/lemfs
d=src/M2libc
t=src/mescc-tools
./m2 --architecture amd64 -f $d/sys/types.h -f $d/stddef.h -f $d/sys/utsname.h -f $d/amd64/linux/unistd.c -f $d/amd64/linux/fcntl.c -f $d/fcntl.c -f $d/string.c -f $d/stdarg.h -f $d/ctype.c -f $d/stdlib.c -f $d/stdio.h -f $d/stdio.c -f $d/bootstrappable.c -f $t/stringify.c -f $t/M1-macro.c -o M1.M1
./M1-0 --architecture amd64 --little-endian -f $d/amd64/amd64_defs.M1 -f $d/amd64/libc-full.M1 -f M1.M1 -f end.M1 -o M1.hex2
./hex2r --architecture amd64 --little-endian --base-address 0x400000 -f elf15.hex2 -f M1.hex2 -o M1
chmod +x M1
wc -c M1 | tee -a hashes.txt
sha256sum M1 | tee -a hashes.txt
./M1 --version
```

**Checkpoint:** `58830 M1`, `d7c536935ae37e1f60a24b10a17395a97d9158a3cc84b802dbf561805b131c72`, `M1 1.7.0`.

### §15.6 catm, kaem and blood-elf

Three more mescc-tools, all the same recipe. `catm` joins files (what `cat` did for us), `kaem` is a tiny shell that runs a script, and `blood-elf` writes the debug-symbol footer (a table of names tacked onto the end of a program) that Mes will want in Part 3.

```sh
cd ~/lemfs
d=src/M2libc
t=src/mescc-tools
./m2 --architecture amd64 -f $d/sys/types.h -f $d/stddef.h -f $d/amd64/linux/unistd.c -f $d/amd64/linux/fcntl.c -f $d/fcntl.c -f $d/string.c -f $d/ctype.c -f $d/stdlib.c -f $d/stdarg.h -f $d/stdio.h -f $d/stdio.c -f $d/bootstrappable.c -f $t/catm.c -o catm.M1
./m2 --architecture amd64 -f $d/sys/types.h -f $d/stddef.h -f $d/sys/utsname.h -f $d/amd64/linux/unistd.c -f $d/amd64/linux/fcntl.c -f $d/fcntl.c -f $d/ctype.c -f $d/stdlib.c -f $d/string.c -f $d/stdarg.h -f $d/stdio.h -f $d/stdio.c -f $d/bootstrappable.c -f $t/Kaem/kaem.h -f $t/Kaem/variable.c -f $t/Kaem/kaem_globals.c -f $t/Kaem/kaem.c -o kaem.M1
./m2 --architecture amd64 -f $d/sys/types.h -f $d/stddef.h -f $d/sys/utsname.h -f $d/amd64/linux/unistd.c -f $d/amd64/linux/fcntl.c -f $d/fcntl.c -f $d/ctype.c -f $d/stdlib.c -f $d/string.c -f $d/stdarg.h -f $d/stdio.h -f $d/stdio.c -f $d/bootstrappable.c -f $t/stringify.c -f $t/blood-elf.c -o blood-elf.M1
for p in catm kaem blood-elf; do
  ./M1 --architecture amd64 --little-endian -f $d/amd64/amd64_defs.M1 -f $d/amd64/libc-full.M1 -f $p.M1 -f end.M1 -o $p.hex2
  ./hex2r --architecture amd64 --little-endian --base-address 0x400000 -f elf15.hex2 -f $p.hex2 -o $p
  chmod +x $p
  wc -c $p | tee -a hashes.txt
  sha256sum $p | tee -a hashes.txt
done
cat > try.kaem <<'EOK'
echo kaem is running this
./catm joined.hex2 elf15.hex2 elf15.hex2
EOK
./kaem --verbose --file try.kaem
wc -c joined.hex2
```

**Checkpoint:** `35510 catm` (`c0299f9c…`), `66727 kaem` (`d589a846…`), `51381 blood-elf` (`2073711a…`), then kaem says `kaem is running this` and `joined.hex2` is `1776` bytes, twice the header. Those four lines are the first script run by a shell we built.

### §15.7 Do the Real Tools Agree With Ours?

A new build script, `mk15.sh`, uses the real `M1` and `hex2r`. If the tests still pass, and the compiler rebuilt through the real tools is the same file as before, the tools agree.

```sh
cd ~/lemfs
set +H
cat > mk15.sh <<'EOF'
# mk15.sh: compile a C file with cc3 and build it with the real M1 and hex2.
#   usage: sh mk15.sh prog      (prog.c becomes prog)
d=src/M2libc/amd64
./cpp3 < $1.c | ./cc3 > $1.M1 || exit 1
./M1 --architecture amd64 --little-endian -f $d/amd64_defs.M1 -f $d/libc-core.M1 -f rt12.M1 -f $1.M1 -f end.M1 -o $1.hex2 || exit 1
./hex2r --architecture amd64 --little-endian --base-address 0x400000 -f elf15.hex2 -f $1.hex2 -o $1
chmod +x $1
EOF
d=src/M2libc
for t in t4 t5 t6; do sh mk15.sh $t; done
./t4 | diff - expect.txt && echo T4SAME
./t5 | diff - t5.expect && echo T5SAME
./t6 | diff - t6.expect && echo T6SAME
# the compiler, rebuilt with the real tools, is the same file
./cpp3 < src/m2.c | ./cc3 > m2.M1
./M1 --architecture amd64 --little-endian -f $d/amd64/amd64_defs.M1 -f $d/amd64/libc-core.M1 -f m2.M1 -f end.M1 -o m2.hex2
./hex2r --architecture amd64 --little-endian --base-address 0x400000 -f elf15.hex2 -f m2.hex2 -o m2.real
cmp m2 m2.real && echo M2SAME
# and the real hex2, rebuilt by the real hex2, is the same file
./M1 --architecture amd64 --little-endian -f $d/amd64/amd64_defs.M1 -f $d/amd64/libc-full.M1 -f hex2r.M1 -f end.M1 -o hex2r.again.hex2
./hex2r --architecture amd64 --little-endian --base-address 0x400000 -f elf15.hex2 -f hex2r.again.hex2 -o hex2r.again
cmp hex2r hex2r.again && echo HEX2SAME
```

**Checkpoint:** `T4SAME`, `T5SAME`, `T6SAME`, `M2SAME`, `HEX2SAME`. That is the end of the seed: the rest of the book assumes `~/lemfs` holds `m2`, `M1`, `hex2r`, `catm`, `kaem` and `blood-elf`, all built from source by tools we built from source.

### §15.8 What We Have, and Where It Stops

Part 2 is done. We started with 0 bytes of compiler and have a C compiler (M2-Planet) plus the whole mescc-tools suite, none of it from your distribution. M2-Planet is deliberately small C: no `float`, no `typedef`, and, as far as we know, no function-like macros (macros that take arguments), so it cannot build anything big. For that we need something that reads real C. The next step on the bootstrappable road is **Mes**, a Scheme interpreter and C compiler written in a restricted C that M2-Planet can build, and then **TinyCC**, built by Mes. That is Part 3.

**Next, Part 3:** `mes-m2`, from source, with the tools we have just built.

# Part 3: Mes and TinyCC

Part 2 ends with M2-Planet and the small tools around it, all built from source by our own compiler. Part 3 climbs from there to a C compiler that people recognize. First comes GNU Mes 0.28, a small interpreter for Scheme (a tiny, old programming language) that M2-Planet 1.13.1 can build. On top of it runs MesCC, a C compiler written in Scheme, which builds the real Mes and a C library. Then we try TinyCC, a small but real C compiler. Built for 64-bit, it compiles a little and then crashes on function calls (Chapter 20, kept in the book as a documented experiment). So Chapters 21 and 22 repeat the climb as 32-bit programs, which end in a TinyCC built by itself. That order is the one the `stage0-posix` and live-bootstrap projects (two other bootstrapping efforts) document.

**Status of this Part.** Chapters 16 to 19, 21 and 22 were run end to end in the author's sandbox, a throwaway 64-bit Linux test machine, against the same pinned downloads (exact versions, checked by hash) you will use, and every checkpoint below passed. They have not been run on `lemfs-host` yet. Chapter 20 is an honest experiment: it works halfway, and says where it stops. Chapters 21 and 22 take the 32-bit route around that.

## Chapter 16: The Version Dance

Mes 0.28 is a program written in M2-Planet's dialect of C, so we can build it with the `m2` from Chapter 14. Reasonable plan. Also wrong, in a way that took an afternoon to find. Our `m2` is a *newer* M2-Planet than the one Mes was written against. Newer means a few corrected rules, and Mes quietly leaned on the old behavior. The result is a `mes-m2` that starts, prints its greeting, and then segfaults (crashes with a memory error) the moment it does real work. No error, no hint. Charming.

The fix is boring and correct: build the exact M2-Planet release (1.13.1, and its exact git snapshot, called a commit: `bd2fe4b`) that the live-bootstrap project uses for Mes 0.28, using our own `m2`. We keep both. The new one lives in `~/lemfs/mes/bin/` under the name Mes's build script expects: `M2-Planet`.

### 16.1 Build the Right M2-Planet (5 min)

This fetches two small repositories, pins them to exact commits, compiles with the `m2` from Chapter 12, assembles with the real `M1`, links with `hex2r`, and sets up a `bin/` directory of tools under the names Mes expects.

```sh
cd ~/lemfs
set +H
cat > ch16-1.sh <<'EOF'
# ch16-1.sh: build M2-Planet 1.13.1 and set up the Mes workspace
cd ~/lemfs
set -e
mkdir -p mes/bin && cd mes

# 1. Get the exact M2-Planet release that Mes 0.28 was written against
[ -d M2-Planet ] || git clone -q https://github.com/oriansj/M2-Planet
git -C M2-Planet checkout -q bd2fe4b0659fd0ad3f476a5ad0ef801bd134665d
[ -d M2libc ] || git clone -q https://github.com/oriansj/M2libc
git -C M2libc checkout -q 68a23cfd05d5a355ba7a30c770d684cbe86fcc4e

# 2. Compile it with OUR m2 (the one from Chapter 14), in bootstrap mode
P=M2-Planet
../m2 --architecture amd64 --bootstrap-mode \
  -f M2libc/amd64/linux/bootstrap.c -f $P/cc.h -f M2libc/bootstrappable.c \
  -f $P/cc_globals.c -f $P/cc_reader.c -f $P/cc_strings.c -f $P/cc_types.c \
  -f $P/cc_emit.c -f $P/cc_core.c -f $P/cc_macro.c -f $P/cc.c -o m2old.M1

# 3. Assemble and link with the real M1 and hex2
../M1 --architecture amd64 --little-endian \
  -f M2libc/amd64/amd64_defs.M1 -f M2libc/amd64/libc-core.M1 \
  -f m2old.M1 -f ../end.M1 -o m2old.hex2
../hex2r --architecture amd64 --little-endian --base-address 0x400000 \
  -f ../elf15.hex2 -f m2old.hex2 -o bin/M2-Planet
chmod +x bin/M2-Planet

# 4. The rest of the toolbox, under the names Mes's build script expects
for t in M1 catm kaem blood-elf; do ln -sf ../../$t bin/$t; done
ln -sf ../../hex2r bin/hex2

bin/M2-Planet --version
EOF
sh ch16-1.sh
```

**Checkpoint:** the last line printed is `M2-Planet v1.13.1`.

**Next:** Chapter 17, where Mes itself finally shows up.

## Chapter 17: mes-m2, a Scheme Interpreter in Disguise

GNU Mes is two things: a small interpreter (a program that runs source code directly) for Scheme, a minimal programming language, and a C compiler (MesCC) written in that Scheme. The interpreter is written in the C subset M2-Planet can digest, so it is the foothold. The first build is called `mes-m2` ("Mes, built by M2"). It is slow and feeble and the only thing standing between us and a real C compiler.

This chapter also introduces a gift: the live-bootstrap project publishes the SHA-256 (a fingerprint of a file's exact bytes) of what this build should produce on x86-64. If our `mes-m2` matches, we did not just build *a* Mes, we built *the* Mes, bit for bit, from a toolchain we grew ourselves. That is the kind of checkpoint this book likes.

### 17.1 Fetch, Verify, Build (about a minute)

Two tarballs: Mes 0.28 and the nyacc parser library (which MesCC uses). The script refuses to continue unless both SHA-256 hashes match. One build quirk, copied from live-bootstrap: `mes-m2` is linked to load at memory address `0x8048000` instead of Mes's default, which is what makes the binary identical to theirs.

```sh
cd ~/lemfs
set +H
cat > ch17-1.sh <<'EOF'
# ch17-1.sh: fetch GNU Mes 0.28 + nyacc, check hashes, build mes-m2
cd ~/lemfs/mes
set -e

# 1. Download, then refuse to continue unless the hashes match live-bootstrap's pins
wget -q -nc https://ftp.gnu.org/gnu/mes/mes-0.28.tar.gz
wget -q -nc -O nyacc-1.00.2-lb1.tar.gz \
  https://github.com/Googulator/nyacc/releases/download/V1.00.2-lb1/nyacc-1.00.2-lb1.tar.gz
cat > SHA256SUMS <<'SUMS'
22d92e0b76d413dacd2eaa6db864093926f111389aa515a447555d4a2ff07842  mes-0.28.tar.gz
708c943f89c972910e9544ee077771acbd0a2c0fc6d33496fe158264ddb65327  nyacc-1.00.2-lb1.tar.gz
SUMS
sha256sum -c SHA256SUMS

# 2. Unpack (fresh each time)
rm -rf mes-0.28 nyacc-1.00.2
tar xzf mes-0.28.tar.gz
tar xzf nyacc-1.00.2-lb1.tar.gz
cd mes-0.28

# 3. Two small preparations live-bootstrap also does:
#    - use the "build number" config.h instead of configure's
#    - load mes-m2 at 0x8048000, so our binary is byte-identical to theirs
printf '#undef SYSTEM_LIBC\n#define MES_VERSION "0.28"\n' > include/mes/config.h
sed -i 's/0x1000000/0x8048000/' kaem.run
mkdir -p include/arch
cp include/linux/x86_64/kernel-stat.h include/linux/x86_64/signal.h include/linux/x86_64/syscall.h include/arch/
rm -f mes/module/mes/psyntax.pp mes/module/mes/psyntax.pp.header

# 4. Build mes-m2 with kaem; the build script calls "M2-Planet" from PATH
export PATH=$HOME/lemfs/mes/bin:$PATH
rm -rf m2 bin
kaem --verbose --strict --file kaem.x86_64 > ../mes-m2.log 2>&1 || { tail -20 ../mes-m2.log; exit 1; }
tail -3 ../mes-m2.log

# 5. The checkpoint: live-bootstrap publishes the hash of this exact binary
echo 'da49a0d6ea5c4c7b046787818f00c63a0c51301dfb3f987a88388fca52962ae5  bin/mes-m2' | sha256sum -c -
EOF
sh ch17-1.sh
```

**Checkpoint:** you see `Hello,M2-mes!` and the final line `bin/mes-m2: OK`. Builds in a couple of seconds. The wait is not the interesting part.

**Next:** Chapter 18. Mes needs its parser tables, and we are going to make them ourselves.

## Chapter 18: Parser Tables, Hand-Made

MesCC does not parse C by hand. It uses nyacc, a parser generator written in Scheme (a tool that builds the part of a compiler that reads C and works out its structure), and nyacc ships with its parser tables already generated. Pre-generated tables are exactly the sort of thing we promised not to trust. So we delete them, ask our new `mes-m2` to generate them again, and compare against the originals.

This is the slowest step in Part 3. A small Scheme interpreter written in a small C subset, working out the lookup tables a parser uses to read C (LALR tables, in the jargon). Go refill something.

### 18.1 Delete, Regenerate, Compare (5 min, mostly waiting)

First the script writes `env.sh`, which tells Mes where its Scheme modules live. Later chapters source it too.

```sh
cd ~/lemfs
set +H
cat > ch18-1.sh <<'EOF'
# ch18-1.sh: regenerate nyacc's parser tables with our own mes-m2 (about 5 minutes)
cd ~/lemfs/mes
set -e

# 1. An environment file the next chapters will source too
cat > env.sh <<'ENV'
# env.sh: where Mes finds its Scheme modules, and how big its heap is
B=$HOME/lemfs/mes
export PATH=$B/bin:$PATH
export MES_PREFIX=$B/mes-0.28
export MES_ARENA=20000000 MES_MAX_ARENA=20000000
export GUILE_LOAD_PATH=$B/mes-0.28/mes/module:$B/mes-0.28/module:$B/nyacc-1.00.2/module
MES=$B/mes-0.28/bin/mes-m2
ENV
. ./env.sh

# 2. Keep the tables that shipped in the tarball, then delete them from the tree
D=nyacc-1.00.2/module/nyacc/lang/c99/mach.d
rm -rf shipped-tables && mkdir shipped-tables && cp $D/*.scm shipped-tables/
rm -f $D/*.scm

# 3. Generate them again: three generator scripts, run by mes-m2 itself
cd nyacc-1.00.2
$MES -L module gen-cpp-files.scm
MES_ARENA=32000000 $MES -L module gen-c99-files.scm
$MES -L module gen-c99cx-files.scm
cd ..

# 4. Checkpoint: the generated *-tab.scm files must equal the shipped ones
for f in cpp-tab c99-tab c99x-tab c99cx-tab; do
  cmp shipped-tables/$f.scm $D/$f.scm && echo "$f: identical"
done
EOF
sh ch18-1.sh
```

**Checkpoint:** four lines, `cpp-tab: identical`, `c99-tab: identical`, `c99x-tab: identical`, `c99cx-tab: identical`. (The `*-act.scm` files differ in formatting from the shipped ones, because a different Scheme printed them. The tables are what matters, and they match byte for byte.)

**Next:** Chapter 19. MesCC wakes up.

## Chapter 19: MesCC, and a C Library We Compiled Ourselves

Now the payoff. `mes-m2` runs `mescc.scm`, which is a C compiler. We point it at Mes's own C library sources and let it compile them: first `crt1.o` (the code that runs before `main`), then a minimal C library, then the real one. Every output has a published SHA-256, and we check all of them.

The file lists are long because a C library is a lot of small functions. The script keeps them in two list files so the commands stay short. (Files ending in .o are compiled pieces, a .a file is a bundle of them, which is a library, and .s files are the assembly text MesCC writes on the way.)

### 19.1 Build the Library, Run a Real Program (5 min)

```sh
cd ~/lemfs
set +H
cat > ch19-1.sh <<'EOF'
# ch19-1.sh: MesCC builds the Mes C library, then compiles and links a real program
cd ~/lemfs/mes
set -e
. ./env.sh
cd mes-0.28
export MES_ARCH=x86_64

# 1. Write mescc.scm from its template
sed -e "s|@prefix@|$PWD|g" -e "s|@VERSION@|0.28|g" \
    -e "s|@mes_cpu@|x86_64|g" -e "s|@mes_kernel@|linux|g" \
    scripts/mescc.scm.in > bin/mescc.scm

# 2. "mescc" = mes-m2 running mescc.scm, compile-only (-c)
mescc() { $MES -e main bin/mescc.scm -D HAVE_CONFIG_H=1 \
          -I include -I include/linux/x86_64 -c "$@"; }
L=lib/x86_64-mes
C=lib/linux/x86_64-mes-mescc

# 3. crt1.o: the code that runs before main
mescc $C/crt1.c -o $L/crt1.o

# 4. libc-mini.a: just enough C library to print and exit
catm libc-mini.c lib/mes/__init_io.c lib/mes/eputs.c lib/mes/oputs.c \
  lib/mes/globals.c lib/stdlib/exit.c $C/_exit.c $C/_write.c \
  lib/stdlib/puts.c lib/string/strlen.c
mescc libc-mini.c && cp libc-mini.o $L/libc-mini.a && cp libc-mini.s $L/libc-mini.s

# 5. libmescc.a: the compiler's own support routines
catm libmescc.c lib/mes/globals.c $C/syscall-internal.c
mescc libmescc.c && cp libmescc.o $L/libmescc.a && cp libmescc.s $L/libmescc.s

# 6. libc.a: the real C library (list of source files, in order)
cat > ../libc.list <<'LIST'
lib/ctype/isnumber.c
lib/mes/abtol.c
lib/mes/cast.c
lib/mes/eputc.c
lib/mes/fdgetc.c
lib/mes/fdputc.c
lib/mes/fdputs.c
lib/mes/fdungetc.c
lib/mes/itoa.c
lib/mes/ltoa.c
lib/mes/ltoab.c
lib/mes/mes_open.c
lib/mes/ntoab.c
lib/mes/oputc.c
lib/mes/ultoa.c
lib/mes/utoa.c
lib/ctype/isdigit.c
lib/ctype/isspace.c
lib/ctype/isxdigit.c
lib/mes/assert_msg.c
lib/posix/write.c
lib/stdlib/atoi.c
lib/linux/lseek.c
lib/mes/__assert_fail.c
lib/mes/__buffered_read.c
lib/mes/__mes_debug.c
lib/posix/execv.c
lib/posix/getcwd.c
lib/posix/getenv.c
lib/posix/isatty.c
lib/posix/open.c
lib/posix/buffered-read.c
lib/posix/setenv.c
lib/posix/wait.c
lib/dirent/closedir.c
lib/dirent/opendir.c
lib/stdio/fgetc.c
lib/stdio/fputc.c
lib/stdio/fputs.c
lib/stdio/getc.c
lib/stdio/getchar.c
lib/stdio/putc.c
lib/stdio/putchar.c
lib/stdio/ungetc.c
lib/stdlib/calloc.c
lib/stdlib/free.c
lib/stdlib/realloc.c
lib/string/memchr.c
lib/string/memcmp.c
lib/string/memcpy.c
lib/string/memmove.c
lib/string/memset.c
lib/string/strcmp.c
lib/string/strcpy.c
lib/string/strncmp.c
lib/posix/raise.c
lib/linux/access.c
lib/linux/brk.c
lib/linux/chdir.c
lib/linux/chmod.c
lib/linux/clock_gettime.c
lib/linux/dup.c
lib/linux/dup2.c
lib/linux/execve.c
lib/linux/fork.c
lib/linux/fsync.c
lib/linux/_getcwd.c
lib/linux/gettimeofday.c
lib/linux/ioctl3.c
lib/linux/malloc.c
lib/linux/_open3.c
lib/linux/_read.c
lib/linux/readdir.c
lib/linux/rename.c
lib/linux/time.c
lib/linux/umask.c
lib/linux/uname.c
lib/linux/unlink.c
lib/linux/utimensat.c
lib/linux/wait4.c
lib/linux/waitpid.c
lib/linux/x86_64-mes-mescc/syscall.c
lib/linux/getpid.c
lib/linux/kill.c
lib/linux/pipe.c
lib/linux/stat.c
lib/linux/lstat.c
lib/linux/mkdir.c
lib/linux/rmdir.c
lib/linux/link.c
lib/linux/symlink.c
lib/linux/close.c
lib/linux/nanosleep.c
lib/linux/fcntl.c
lib/linux/fstat.c
lib/linux/getdents.c
LIST
catm libc.c $(cat ../libc.list)
mescc libc.c
catm $L/libc.a $L/libc-mini.a libc.o
catm $L/libc.s $L/libc-mini.s libc.s

# 7. libc+tcc.a: the extra functions TinyCC will want in Chapter 20
cat > ../libctcc.list <<'LIST'
lib/ctype/islower.c
lib/ctype/isupper.c
lib/ctype/tolower.c
lib/ctype/toupper.c
lib/mes/abtod.c
lib/mes/dtoab.c
lib/mes/search-path.c
lib/posix/execvp.c
lib/stdio/fclose.c
lib/stdio/fdopen.c
lib/stdio/ferror.c
lib/stdio/fflush.c
lib/stdio/fopen.c
lib/stdio/fprintf.c
lib/stdio/fread.c
lib/stdio/fseek.c
lib/stdio/ftell.c
lib/stdio/fwrite.c
lib/stdio/printf.c
lib/stdio/remove.c
lib/stdio/snprintf.c
lib/stdio/sprintf.c
lib/stdio/sscanf.c
lib/stdio/vfprintf.c
lib/stdio/vprintf.c
lib/stdio/vsnprintf.c
lib/stdio/vsprintf.c
lib/stdio/vsscanf.c
lib/stdlib/abort.c
lib/stdlib/qsort.c
lib/stdlib/strtod.c
lib/stdlib/strtof.c
lib/stdlib/strtol.c
lib/stdlib/strtold.c
lib/stdlib/strtoll.c
lib/stdlib/strtoul.c
lib/stdlib/strtoull.c
lib/string/memmem.c
lib/string/strcat.c
lib/string/strchr.c
lib/string/strlwr.c
lib/string/strncpy.c
lib/string/strrchr.c
lib/string/strstr.c
lib/string/strupr.c
lib/stub/sigaction.c
lib/stub/ldexp.c
lib/stub/mprotect.c
lib/stub/localtime.c
lib/stub/sigemptyset.c
lib/x86_64-mes-mescc/setjmp.c
lib/linux/close.c
lib/linux/rmdir.c
lib/linux/stat.c
LIST
catm libc+tcc.c $(cat ../libctcc.list)
mescc libc+tcc.c
catm $L/libc+tcc.a $L/libc.a libc+tcc.o
catm $L/libc+tcc.s $L/libc.s libc+tcc.s

# 8. Checkpoint 1: live-bootstrap publishes the SHA-256 of every file made so far
cat > ../mes-0.28.sums <<'SUMS'
c66de1ba72b8019eee113271638e4e30543aa7d34f45c9cc751346dba0d8817c  lib/x86_64-mes/crt1.s
d0a80b94228deb99bda15244f0ed3736badd0632c78a3379195ba24a78f68a75  lib/x86_64-mes/crt1.o
d0f691ad803ed00530297456086e8b820cda4faec3e7dbde767b4558e71a1b47  lib/x86_64-mes/x86_64.M1
98c873907df1f600223a75e8e4efe4d08674983f75455147f53f539fb0b6f85a  lib/x86_64-mes/libmescc.s
85a2c793b9aac2004d9587a373199c2853262a108c4706b9b09acb82dc459b8d  lib/x86_64-mes/libc+tcc.s
e5063914990ec7c8880c1a76937cf615a673029031d8858214b3fb103adaf389  lib/x86_64-mes/libc.s
17f653ee533be66e5cc9e6034d666d01eb33e74709550efe6eb7c1a4a90f4ecd  lib/x86_64-mes/libmescc.a
701c351b080015e513fee3ecc279fac738093285e10528309668daf53607f388  lib/x86_64-mes/libc+tcc.a
4f76015ada1837f9b9e13e129fc321e3e683749e2ec74361294b557c6be36367  lib/x86_64-mes/libc.a
SUMS
sha256sum -c ../mes-0.28.sums

# 9. Checkpoint 2: compile, link and run a real C program with MesCC
cat > ../hi.c <<'SRC'
#include <stdio.h>
int main (int argc, char **argv)
{
  puts ("Hello from MesCC!");
  return 42;
}
SRC
$MES -e main bin/mescc.scm -D HAVE_CONFIG_H=1 -I include -I include/linux/x86_64 \
     -L lib -L $L ../hi.c -o ../hi
../hi || echo "exit code: $?"
EOF
sh ch19-1.sh
```

**Checkpoint:** nine `OK` lines from `sha256sum`, then `Hello from MesCC!` and `exit code: 42`. About a minute and a half. The 42 is deliberate: it proves the exit status made it out of a program that was compiled by a C compiler written in Scheme, interpreted by a program built by M2-Planet, built by `m2`, built by cc3, built by hex2, built by us typing hex.

**Next:** Chapter 20, where we try to climb one more rung and learn exactly where the rung is missing.

## Chapter 20: TinyCC, First Contact (and Where the Rung Is Missing)

TinyCC (`tcc`) is a C compiler small enough to be built by MesCC and good enough to build real software, including, eventually, itself. In the 32-bit x86 world this is a well-trodden path. On x86-64, it is not. live-bootstrap publishes reference checksums for this step only on 32-bit x86 and RISC-V (another CPU family), and now we know why. This chapter does the experiment anyway, because a book that only shows the parts that worked is a brochure.

### 20.1 Build tcc-mes (5 min)

Same idea as Chapter 19: fetch a pinned tarball, check its hash, apply one small patch, let MesCC compile all of TinyCC into assembly (readable machine instructions), then link it. MesCC grumbles a lot while doing this (it prints type warnings), so the grumbling goes into a log file.

```bash
cd ~/lemfs
set +H
cat > ch20-1.sh <<'EOF'
# ch20-1.sh: TinyCC 0.9.26, compiled by MesCC (about 4 minutes)
cd ~/lemfs/mes
set -e
. ./env.sh
M=$B/mes-0.28su -


# 1. Fetch the exact tarball live-bootstrap uses, and check it
wget -q -nc https://lilypond.org/janneke/tcc/tcc-0.9.26-1147-gee75a10c.tar.gz
echo '6b8cbd0a5fed0636d4f0f763a603247bc1935e206e1cc5bda6a2818bab6e819f  tcc-0.9.26-1147-gee75a10c.tar.gz' | sha256sum -c -
rm -rf tcc-0.9.26-1147-gee75a10c
tar xzf tcc-0.9.26-1147-gee75a10c.tar.gz
cd tcc-0.9.26-1147-gee75a10c

# 2. One small patch: tcc's "ar" opens its output file too early for MesCC.
#    Move the fopen block down to just before "// write header".
python3 - <<'PY'
t = open('tcctools.c').read()
block = '''    if ((fh = fopen(argv[i_lib], "wb")) == NULL)
    {
        fprintf(stderr, "tcc: ar: can't open file %s \\n", argv[i_lib]);
        goto the_end;
    }
'''
assert block + '\n' in t
t = t.replace(block + '\n', '', 1)
t = t.replace('    // write header', block + '\n    // write header', 1)
open('tcctools.c', 'w').write(t)
PY
: > config.h

# 3. MesCC compiles all of tcc (one big file) to assembly, then links it
L=$M/lib/x86_64-mes
$MES --no-auto-compile -e main $M/bin/mescc.scm -- -S -o tcc.s \
  -I $M/include -I . -D BOOTSTRAP=1 -D HAVE_LONG_LONG=1 \
  -D TCC_TARGET_X86_64=1 -D inline= \
  -D CONFIG_TCCDIR=\"$L/tcc\" -D CONFIG_SYSROOT=\"/\" \
  -D CONFIG_TCC_CRTPREFIX=\"$L\" -D CONFIG_TCC_ELFINTERP=\"/mes/loader\" \
  -D CONFIG_TCC_SYSINCLUDEPATHS=\"$M/include/mes\" \
  -D TCC_LIBGCC=\"$L/libc.a\" -D CONFIG_TCC_LIBTCC1_MES=0 \
  -D CONFIG_TCCBOOT=1 -D CONFIG_TCC_STATIC=1 -D CONFIG_USE_LIBGCC=1 \
  -D TCC_VERSION=\"0.9.26\" -D ONE_SOURCE=1 tcc.c > ../tcc-mescc.log 2>&1
$MES --no-auto-compile -e main $M/bin/mescc.scm -- \
  --base-address 0x08048000 -o tcc-mes -L $L tcc.s -l c+tcc

# 4. Checkpoint: the compiler announces itself
./tcc-mes -version
EOF
sh ch20-1.sh
```

**Checkpoint:** the last line is `tcc version 0.9.26 (x86_64 Linux)`. Four minutes in, we have a C compiler that identifies itself. That is a real milestone: `tcc-mes` is a 660 KB x86-64 program produced by MesCC from TinyCC's source.

### 20.2 Does It Actually Compile Things? (2 min)

Four tiny probes, each asking `tcc-mes` to compile a one-line program into an object file.

```sh
cd ~/lemfs
set +H
cat > ch20-2.sh <<'EOF'
# ch20-2.sh: what can tcc-mes do? Four tiny probes.
cd ~/lemfs/mes/tcc-0.9.26-1147-gee75a10c
T=./tcc-mes

probe() {   # probe "label" "C source"
  printf '%s\n' "$2" > ../probe.c
  if $T -c ../probe.c -o ../probe.o 2>/dev/null; then
    echo "ok     $1"
  else
    echo "CRASH  $1 (exit code $?)"
  fi
}

probe "return a constant"          'int main(){return 42;}'
probe "take arguments"             'int main(int argc,char**argv){return argc;}'
probe "global string"              'char *s="a b"; int main(){return 0;}'
probe "call a function"            'int puts(char*); int main(){puts("x");return 0;}'
EOF
sh ch20-2.sh
```

**Checkpoint, as observed in** **the author's sandbox:** three `ok` lines and then `CRASH  call a function (exit code 139)`. Exit code 139 is a segmentation fault: the program touched memory it had no right to, and Linux killed it.

So: `tcc-mes` can read C, parse it, and write an ELF object file (the compiled-but-not-yet-linked form Linux uses) (the first probe really does produce one), but it dies the moment it has to emit a call to a function. That is a miscompilation (the compiler producing wrong machine code) somewhere in the 64-bit MesCC output for TinyCC. It is not one of ours: the Mes library, the tables and `mes-m2` all match the published checksums. We have not found the exact cause, and this book will not pretend otherwise.

### 20.3 The Fork in the Road

There are two honest ways forward. We take route B, because it is the one with published checksums to check ourselves against:

| Route | What it means | Cost |
| --- | --- | --- |
| **A. Debug the 64-bit path** | Find what MesCC gets wrong in TinyCC's call code on x86-64 and work around it (a patch, or a different TinyCC revision). | Unknown. Possibly an afternoon, possibly a week. |
| **B. Take the 32-bit detour** | Build Mes and TinyCC as 32-bit x86 programs, the route live-bootstrap tests and publishes checksums for, then use that `tcc` to build 64-bit software. Debian runs 32-bit programs happily. | Everything in Chapters 16 to 19 repeats with `x86` in place of `x86_64`, and later chapters get a cross-compiling twist. |

**Next:** Chapter 21, the 32-bit detour. Before that, you own a bit-for-bit reproduction of GNU Mes 0.28, a working C compiler written in Scheme, and a C library compiled by it, all grown from `0` bytes of compiler. Not bad for a weekend.

## Chapter 21: The 32-bit Detour, Part 1: Mes in x86

Chapter 20 ended with a TinyCC that can parse C and write object files but crashes as soon as it must emit a function call. The published, tested route runs the same recipe as **32-bit x86 programs**. A 64-bit Linux kernel runs 32-bit programs happily, so nothing about the machine changes. What changes is the word size (32 or 64 bits, how wide the program's native numbers are) of the tools we are building *right now*. Once we have a working 32-bit TinyCC, it is a perfectly good C compiler for building bigger things.

This chapter repeats Chapters 17 to 19 for `x86`. Same tarballs, same `M2-Planet`, same nyacc tables (the parser tables do not care about word size), same recipe. It is a single script, because the interesting parts are the differences and you have already seen the rest.

### 21.1 Mes, 32-bit (5 min)

The differences from before: `kaem.x86` instead of `kaem.x86_64`, `x86` directory names, and the library file lists are Chapter 19's with `x86_64` changed to `x86` by `sed`. At the end the script installs everything into a little private `/usr` (`~/lemfs/mes/x86/usr`), which is the layout the next chapter expects. It also checks the results against live-bootstrap's published x86 hashes.

```sh
cd ~/lemfs
set +H
cat > ch21-1.sh <<'EOF'
# ch21-1.sh: the 32-bit detour, part 1: mes-m2, MesCC and the Mes library, built as x86
cd ~/lemfs/mes
set -e
. ./env.sh                       # gives us $B, M2-Planet on PATH, and nyacc's tables
X=$B/x86
U=$X/usr                         # the little /usr this 32-bit world will live in

# 1. A fresh Mes tree, prepared exactly like Chapter 17, but for x86
rm -rf $X && mkdir -p $X && cd $X
tar xzf $B/mes-0.28.tar.gz
cd mes-0.28
printf '#undef SYSTEM_LIBC\n#define MES_VERSION "0.28"\n' > include/mes/config.h
sed -i 's/0x1000000/0x8048000/' kaem.run
mkdir -p include/arch
cp include/linux/x86/kernel-stat.h include/linux/x86/signal.h include/linux/x86/syscall.h include/arch/
rm -f mes/module/mes/psyntax.pp mes/module/mes/psyntax.pp.header

# 2. mes-m2, 32-bit edition: same build script, different architecture file
kaem --verbose --strict --file kaem.x86 > ../mes-m2.log 2>&1 || { tail -20 ../mes-m2.log; exit 1; }
tail -1 ../mes-m2.log
file bin/mes-m2 | cut -c1-70

# 3. Point Mes at this tree, then write mescc.scm for the little /usr
export MES_PREFIX=$X/mes-0.28
export GUILE_LOAD_PATH=$MES_PREFIX/mes/module:$MES_PREFIX/module:$B/nyacc-1.00.2/module
export MES_ARENA=20000000 MES_MAX_ARENA=20000000
MES=$MES_PREFIX/bin/mes-m2
sed -e "s|@prefix@|$U|g" -e "s|@VERSION@|0.28|g" \
    -e "s|@mes_cpu@|x86|g" -e "s|@mes_kernel@|linux|g" \
    scripts/mescc.scm.in > bin/mescc.scm
mescc() { $MES -e main bin/mescc.scm -D HAVE_CONFIG_H=1 \
          -I include -I include/linux/x86 -c "$@"; }
L=lib/x86-mes
C=lib/linux/x86-mes-mescc

# 4. The same library recipe as Chapter 19. The file lists are Chapter 19's,
#    with x86_64 changed to x86 by sed.
mescc $C/crt1.c -o $L/crt1.o
catm libc-mini.c lib/mes/__init_io.c lib/mes/eputs.c lib/mes/oputs.c \
  lib/mes/globals.c lib/stdlib/exit.c $C/_exit.c $C/_write.c \
  lib/stdlib/puts.c lib/string/strlen.c
mescc libc-mini.c && cp libc-mini.o $L/libc-mini.a && cp libc-mini.s $L/libc-mini.s
catm libmescc.c lib/mes/globals.c $C/syscall-internal.c
mescc libmescc.c && cp libmescc.o $L/libmescc.a && cp libmescc.s $L/libmescc.s
sed 's/x86_64/x86/g' $B/libc.list > ../libc32.list
sed 's/x86_64/x86/g' $B/libctcc.list > ../libctcc32.list
catm libc.c $(cat ../libc32.list)
mescc libc.c
catm $L/libc.a $L/libc-mini.a libc.o
catm $L/libc.s $L/libc-mini.s libc.s
catm libc+tcc.c $(cat ../libctcc32.list)
mescc libc+tcc.c
catm $L/libc+tcc.a $L/libc.a libc+tcc.o
catm $L/libc+tcc.s $L/libc.s libc+tcc.s

# 5. Checkpoint 1: the published SHA-256s for the x86 library files
cat > ../mes-0.28-x86.sums <<'SUMS'
234c264965116a24583dd569050adc766d7cc2da83b1db38085210f26031b70c  lib/x86-mes/crt1.s
494f184a87175abc485a898c250c3831b2b5dcf5aead46591e00b39d1c5529fc  lib/x86-mes/crt1.o
8afe05c3e1e8848b6f3e8de751524de5f69818eb8524659827918e3fddde3e1e  lib/x86-mes/x86.M1
28b254fead40753e9f4f098eeee5013784c42fa366ea47465e45a4eb64d2bae4  lib/x86-mes/libmescc.s
1eee93e8321c43635c12ce504bf8d0fcffe128e45c5e7f3d7e225387f96b43ce  lib/x86-mes/libc+tcc.s
b88bf572e56377bf5c7a4f9a82bc81cfad574bcc9235bcf843318c9c2225ad7d  lib/x86-mes/libc.s
58c2111bb5997d592de58595f6d60e3bfb326fc7edf9811b49f50f837db35293  lib/x86-mes/libmescc.a
26e1255401eb8313d6cb38eed52d73ebd4429573f1d151d62f15d6b4cdd50145  lib/x86-mes/libc+tcc.a
cd4469a62040ad19cfc06ad664da9119b271402d215405758a816438ab0a5216  lib/x86-mes/libc.a
SUMS
sha256sum -c ../mes-0.28-x86.sums

# 6. Install: the layout TinyCC's build expects (headers flat, libs in two places)
mkdir -p $U/bin $U/lib/mes $U/lib/x86-mes $U/lib/linux/x86-mes $U/include/mes
cp bin/mes-m2 bin/mescc.scm $U/bin/
cp $L/libc.a $L/libc+tcc.a $L/libmescc.a $L/libc.s $L/libc+tcc.s $L/libmescc.s \
   $L/x86.M1 $L/crt1.o $L/crt1.s $U/lib/x86-mes/
cp lib/linux/x86-mes/elf32-header.hex2 lib/linux/x86-mes/elf32-footer-single-main.hex2 \
   $U/lib/linux/x86-mes/
cp -r include/. $U/include/mes/
: > $U/include/mes/mes/config.h       # TinyCC's world wants this one empty

# 7. Checkpoint 2: MesCC links a 32-bit program, and the kernel runs it
cat > ../hi.c <<'SRC'
#include <stdio.h>
int main (int argc, char **argv)
{
  puts ("Hello from 32-bit MesCC!");
  return 42;
}
SRC
$MES -e main bin/mescc.scm -D HAVE_CONFIG_H=1 -I include -I include/linux/x86 \
     -L lib -L $L ../hi.c -o ../hi
file ../hi | cut -c1-60
../hi || echo "exit code: $?"
EOF
sh ch21-1.sh
```

**Checkpoint:** `bin/mes-m2: ELF 32-bit LSB executable, Intel 80386`, nine `OK` lines, then `../hi: ELF 32-bit LSB executable, Intel 80386`, `Hello from 32-bit MesCC!` and `exit code: 42`. About three minutes.

One honest oddity: for x86, live-bootstrap's published hash for `mes-m2` itself does not match ours, while all nine library files do. We did not chase it, since the libraries are produced *by* `mes-m2`, and getting them bit-identical is the stronger proof that it works.

**Next:** Chapter 22. TinyCC, take two.

## Chapter 22: The 32-bit Detour, Part 2: TinyCC, Three Generations

Now the climb that stalled in Chapter 20. `tcc-mes` (TinyCC compiled by MesCC) compiles the Mes C library as one big file and then compiles TinyCC again, giving `tcc-boot0`. `boot0` rebuilds the library and compiles `boot1`; `boot1` does the same for `boot2`. After three generations every compiler from boot0 on has been compiled by a TinyCC instead of by MesCC, which is about as close as a C compiler gets to a pedigree. The result is installed as `tcc`.

The script has more going on than any so far, so here is its shape: fetch and patch TinyCC (hash-checked), paste the whole C library into one file, build `tcc-mes` with MesCC, then loop through `rebuild_libs` and `build_tcc` three times.

### 22.1 Build the Chain (10 min)

A note on noise: you will see `warning: SYS_exit redefined` and `SYS_write redefined` lines go by. They are harmless; the C library defines those names twice.

```sh
cd ~/lemfs
set +H
cat > ch22-1.sh <<'EOF'
# ch22-1.sh: TinyCC 0.9.26 in 32-bit, from mes-m2 up through three generations
cd ~/lemfs/mes
set -e
. ./env.sh
X=$B/x86
U=$X/usr
LIBDIR=$U/lib/mes
INCDIR=$U/include/mes
export PATH=$U/bin:$PATH
export MES_PREFIX=$X/mes-0.28            # the finished mes tree from Chapter 21
export GUILE_LOAD_PATH=$MES_PREFIX/mes/module:$MES_PREFIX/module:$B/nyacc-1.00.2/module
export MES_ARENA=30000000 MES_MAX_ARENA=30000000
MES=$U/bin/mes-m2

# 1. Fresh sources: TinyCC (hash-checked) and a second, untouched Mes tree
cd $X
rm -rf build && mkdir build && cd build
wget -q -O tcc.tar.gz https://lilypond.org/janneke/tcc/tcc-0.9.26-1147-gee75a10c.tar.gz
echo '6b8cbd0a5fed0636d4f0f763a603247bc1935e206e1cc5bda6a2818bab6e819f  tcc.tar.gz' | sha256sum -c -
tar xzf tcc.tar.gz
tar xzf $B/mes-0.28.tar.gz
: > mes-0.28/include/mes/config.h        # TinyCC's Mes wants an empty config.h
: > tcc-0.9.26-1147-gee75a10c/config.h

# 2. The same one-line patch as Chapter 20 (move tcc's "ar" fopen block down)
python3 - <<'PY'
t = open('tcc-0.9.26-1147-gee75a10c/tcctools.c').read()
block = """    if ((fh = fopen(argv[i_lib], "wb")) == NULL)
    {
        fprintf(stderr, "tcc: ar: can't open file %s \\n", argv[i_lib]);
        goto the_end;
    }
"""
assert block + "\n" in t
t = t.replace(block + "\n", "", 1)
t = t.replace("    // write header", block + "\n    // write header", 1)
open('tcc-0.9.26-1147-gee75a10c/tcctools.c', 'w').write(t)
PY

# 3. The C library again, but as ONE big file (every .c pasted together, in this order)
cat > unified.list <<'LIST'
ctype/isalnum.c ctype/isalpha.c ctype/isascii.c ctype/iscntrl.c ctype/isdigit.c ctype/isgraph.c
ctype/islower.c ctype/isnumber.c ctype/isprint.c ctype/ispunct.c ctype/isspace.c ctype/isupper.c
ctype/isxdigit.c ctype/tolower.c ctype/toupper.c dirent/closedir.c dirent/__getdirentries.c dirent/opendir.c
linux/readdir.c linux/access.c linux/brk.c linux/chdir.c linux/chmod.c linux/clock_gettime.c
linux/close.c linux/dup2.c linux/dup.c linux/execve.c linux/fcntl.c linux/fork.c
linux/fsync.c linux/fstat.c linux/_getcwd.c linux/getdents.c linux/getegid.c linux/geteuid.c
linux/getgid.c linux/getpid.c linux/getppid.c linux/getrusage.c linux/gettimeofday.c linux/getuid.c
linux/ioctl.c linux/ioctl3.c linux/kill.c linux/link.c linux/lseek.c linux/lstat.c
linux/malloc.c linux/mkdir.c linux/mknod.c linux/nanosleep.c linux/_open3.c linux/pipe.c
linux/_read.c linux/readlink.c linux/rename.c linux/rmdir.c linux/setgid.c linux/settimer.c
linux/setuid.c linux/signal.c linux/sigprogmask.c linux/symlink.c linux/stat.c linux/time.c
linux/unlink.c linux/waitpid.c linux/wait4.c linux/x86-mes-gcc/_exit.c linux/x86-mes-gcc/syscall.c linux/x86-mes-gcc/_write.c
math/ceil.c math/fabs.c math/floor.c mes/abtod.c mes/abtol.c mes/__assert_fail.c
mes/assert_msg.c mes/__buffered_read.c mes/__init_io.c mes/cast.c mes/dtoab.c mes/eputc.c
mes/eputs.c mes/fdgetc.c mes/fdgets.c mes/fdputc.c mes/fdputs.c mes/fdungetc.c
mes/globals.c mes/itoa.c mes/ltoab.c mes/ltoa.c mes/__mes_debug.c mes/mes_open.c
mes/ntoab.c mes/oputc.c mes/oputs.c mes/search-path.c mes/ultoa.c mes/utoa.c
posix/alarm.c posix/buffered-read.c posix/execl.c posix/execlp.c posix/execv.c posix/execvp.c
posix/getcwd.c posix/getenv.c posix/isatty.c posix/mktemp.c posix/open.c posix/pathconf.c
posix/raise.c posix/sbrk.c posix/setenv.c posix/sleep.c posix/unsetenv.c posix/wait.c
posix/write.c stdio/clearerr.c stdio/fclose.c stdio/fdopen.c stdio/feof.c stdio/ferror.c
stdio/fflush.c stdio/fgetc.c stdio/fgets.c stdio/fileno.c stdio/fopen.c stdio/fprintf.c
stdio/fputc.c stdio/fputs.c stdio/fread.c stdio/freopen.c stdio/fscanf.c stdio/fseek.c
stdio/ftell.c stdio/fwrite.c stdio/getc.c stdio/getchar.c stdio/perror.c stdio/printf.c
stdio/putc.c stdio/putchar.c stdio/remove.c stdio/snprintf.c stdio/sprintf.c stdio/sscanf.c
stdio/ungetc.c stdio/vfprintf.c stdio/vfscanf.c stdio/vprintf.c stdio/vsnprintf.c stdio/vsprintf.c
stdio/vsscanf.c stdlib/abort.c stdlib/abs.c stdlib/alloca.c stdlib/atexit.c stdlib/atof.c
stdlib/atoi.c stdlib/atol.c stdlib/calloc.c stdlib/__exit.c stdlib/exit.c stdlib/free.c
stdlib/mbstowcs.c stdlib/puts.c stdlib/qsort.c stdlib/realloc.c stdlib/strtod.c stdlib/strtof.c
stdlib/strtol.c stdlib/strtold.c stdlib/strtoll.c stdlib/strtoul.c stdlib/strtoull.c string/bcmp.c
string/bcopy.c string/bzero.c string/index.c string/memchr.c string/memcmp.c string/memcpy.c
string/memmem.c string/memmove.c string/memset.c string/rindex.c string/strcat.c string/strchr.c
string/strcmp.c string/strcpy.c string/strcspn.c string/strdup.c string/strerror.c string/strlen.c
string/strlwr.c string/strncat.c string/strncmp.c string/strncpy.c string/strpbrk.c string/strrchr.c
string/strspn.c string/strstr.c string/strupr.c stub/atan2.c stub/bsearch.c stub/chown.c
stub/__cleanup.c stub/cos.c stub/ctime.c stub/exp.c stub/fpurge.c stub/freadahead.c
stub/frexp.c stub/getgrgid.c stub/getgrnam.c stub/getlogin.c stub/getpgid.c stub/getpgrp.c
stub/getpwnam.c stub/getpwuid.c stub/gmtime.c stub/ldexp.c stub/localtime.c stub/log.c
stub/mktime.c stub/modf.c stub/mprotect.c stub/pclose.c stub/popen.c stub/pow.c
stub/putenv.c stub/rand.c stub/realpath.c stub/rewind.c stub/setbuf.c stub/setgrent.c
stub/setlocale.c stub/setvbuf.c stub/sigaction.c stub/sigaddset.c stub/sigblock.c stub/sigdelset.c
stub/sigemptyset.c stub/sigsetmask.c stub/sin.c stub/sys_siglist.c stub/system.c stub/sqrt.c
stub/strftime.c stub/times.c stub/ttyname.c stub/umask.c stub/utime.c x86-mes-gcc/setjmp.c
LIST
cd mes-0.28/lib
catm ../unified-libc.c $(cat ../../unified.list)
cd ../../tcc-0.9.26-1147-gee75a10c

# 4. tcc-mes: TinyCC compiled by MesCC (32-bit this time)
CFG="-D CONFIG_TCCDIR=\"$LIBDIR/tcc\" -D CONFIG_TCC_CRTPREFIX=\"$LIBDIR\" \
 -D CONFIG_TCC_ELFINTERP=\"/mes/loader\" -D CONFIG_TCC_SYSINCLUDEPATHS=\"$INCDIR\" \
 -D TCC_LIBGCC=\"$LIBDIR/libc.a\" -D CONFIG_TCCBOOT=1 -D CONFIG_TCC_STATIC=1 \
 -D CONFIG_USE_LIBGCC=1 -D TCC_VERSION=\"0.9.26\" -D ONE_SOURCE=1 -D TCC_TARGET_I386=1"
$MES --no-auto-compile -e main $U/bin/mescc.scm -- -S -o tcc.s \
  -I $INCDIR -D BOOTSTRAP=1 -D HAVE_LONG_LONG=0 -I . -D inline= \
  -D CONFIG_SYSROOT=\"/\" -D CONFIG_TCC_LIBTCC1_MES=0 $CFG tcc.c > ../tcc-mescc.log 2>&1
$MES --no-auto-compile -e main $U/bin/mescc.scm -- --base-address 0x08048000 \
  -o tcc-mes -L $LIBDIR tcc.s -l c+tcc
cp tcc-mes $U/bin/
$U/bin/tcc-mes -version

# 5. Two helpers: (a) rebuild the C library with a given tcc, (b) build tcc with a given tcc
mkdir -p $LIBDIR/tcc
rebuild_libs() {          # usage: rebuild_libs <compiler>
  (cd $X/build/mes-0.28
   $1 -c -D HAVE_CONFIG_H=1 -I include -I include/linux/x86 -o $LIBDIR/crt1.o lib/linux/x86-mes-gcc/crt1.c
   $1 -c -D HAVE_CONFIG_H=1 -I include -I include/linux/x86 -o $LIBDIR/crtn.o lib/linux/x86-mes-gcc/crtn.c
   $1 -c -D HAVE_CONFIG_H=1 -I include -I include/linux/x86 -o $LIBDIR/crti.o lib/linux/x86-mes-gcc/crti.c
   $1 -c -D HAVE_CONFIG_H=1 -D HAVE_LONG_LONG=1 -D HAVE_FLOAT=1 -I include -I include/linux/x86 -o libtcc1.o lib/libtcc1.c
   $1 -ar cr $LIBDIR/tcc/libtcc1.a libtcc1.o
   $1 -c -D HAVE_CONFIG_H=1 -I include -I include/linux/x86 -o unified-libc.o unified-libc.c
   $1 -ar cr $LIBDIR/libc.a unified-libc.o)
}
build_tcc() {             # usage: build_tcc <compiler> <output name>
  $1 -g -v -static -o $2 -D BOOTSTRAP=1 -D HAVE_FLOAT=1 -D HAVE_BITFIELD=1 \
     -D HAVE_LONG_LONG=1 -D HAVE_SETJMP=1 -I . -I $INCDIR $CFG \
     -D CONFIG_TCC_LIBPATHS=\"$LIBDIR:$LIBDIR/tcc\" -D TCC_LIBTCC1=\"libtcc1.a\" \
     -L . -L $LIBDIR tcc.c > ../$2.log 2>&1
  cp $2 $U/bin/ && chmod 755 $U/bin/$2
  $U/bin/$2 -version
}

# 6. The climb. Each generation rebuilds the C library and then the next compiler.
rebuild_libs tcc-mes                 # libc made by tcc-mes ...
build_tcc tcc-mes tcc-boot0          # ... boot0: TinyCC built by TinyCC-built-by-MesCC
rebuild_libs tcc-boot0
build_tcc tcc-boot0 tcc-boot1
rebuild_libs tcc-boot1
build_tcc tcc-boot1 tcc-boot2
rebuild_libs tcc-boot2
cp $U/bin/tcc-boot2 $U/bin/tcc && cp $U/bin/tcc $U/bin/tcc-0.9.26

# 7. getopt, which nothing links against until later
(cd $X/build/mes-0.28
 tcc -c -D HAVE_CONFIG_H=1 -I include -I include/linux/x86 lib/posix/getopt.c
 tcc -ar cr $LIBDIR/libgetopt.a getopt.o)

# 8. Checkpoint 1: live-bootstrap publishes the hashes of these library files
cd $LIBDIR
cat > $X/tcc-x86.sums <<'SUMS'
a6172e528e296086517dde85ec44dbec00cccedf391fe78859be6ed7c23eb6bb  libc.a
12c07ae103e7e3b390150a79e5c600d88de14e9bb73a066f6342582729ef5a3f  libgetopt.a
76d280e0733f2c84aad180968167d789a825ac56526bddba4f100d6d74851027  crt1.o
09d4f9821a2566f7e56381a19259c41bd97f3c5ed83f490705acbfd1139a7736  crti.o
461ca1494737fab86fe1c1d3addeaf9d0ece413e353abcdea8674db3f700cda3  crtn.o
136f97c356445ef95c35ae1b6fb2f7a0546e3cf47b45cb4ee79d0a8f29cd04b4  tcc/libtcc1.a
SUMS
sha256sum -c $X/tcc-x86.sums

# 9. Checkpoint 2: the final tcc compiles and links a real program by itself
cat > $X/hi.c <<'SRC'
#include <stdio.h>
int main (int argc, char **argv)
{
  printf ("Hello from tcc! argc=%d\n", argc);
  return 7;
}
SRC
tcc -static -o $X/hi-tcc $X/hi.c
$X/hi-tcc || echo "exit code: $?"
EOF
sh ch22-1.sh
```

**Checkpoint:** four lines reading `tcc version 0.9.26 (i386 Linux)` (i386 is the old name for 32-bit x86; one per generation, each followed by the harmless warnings), then six `OK` lines from `sha256sum` (`libc.a`, `libgetopt.a`, `crt1.o`, `crti.o`, `crtn.o`, `tcc/libtcc1.a`), then `Hello from tcc! argc=1` and `exit code: 7`. Those six hashes are live-bootstrap's own, so matching them means our TinyCC compiled the C library to exactly the same bytes as theirs.

The compilers themselves (`tcc-boot0` to `tcc`) will not match published hashes, because TinyCC bakes its install paths into itself and ours is `~/lemfs/mes/x86/usr`, not `/usr`. The libraries contain no paths, so they are the right thing to compare.

**Next:** Chapter 23. A newer TinyCC, and our first fixed point.

## Chapter 23: A Newer TinyCC, and Our First Fixed Point

We have a working 32-bit TinyCC, version 0.9.26, built by a compiler written in Scheme. It is a miracle, but it is also a fairly old one. This chapter asks that compiler to build the next release, 0.9.27, and then asks the result to build itself until it stops changing. Whatever we build after this uses 0.9.27.

The whole chapter takes about four seconds of computer time. Writing it down took longer.

### 23.1 What a Fixed Point Is (5 min)

Imagine a copying machine that can copy itself. Machine A (built by someone else's tools) makes machine B. B makes machine C. If B and C are exactly the same, down to the last byte, then the compiler has reached a **fixed point**: it makes itself, and the result makes itself again, and nothing changes. That is a good sign: the compiler is stable under its own cooking. (It is not a proof of anything, and we will not pretend otherwise.)

Notice that A and B are *allowed* to differ. A came out of a different compiler (our 0.9.26), so it may be arranged differently inside. The test is B against C.

The script builds three generations (`gen1`, `gen2`, `gen3`) and compares `gen2` with `gen3`. Then it rebuilds the C library with the new compiler, and does the climb a second time against that library (`fin1`, `fin2`, `fin3`), because a compiler built against a different library is a different binary. Only when `fin2` and `fin3` match does it install anything.

### 23.2 Build It (5 min)

Same listing rules as always: paste the whole block, and it writes `ch23-1.sh` and runs it. It needs the same host tools as Chapter 22 (`wget`, `tar`, `bzip2`, `sha256sum`); the source tarball is hash-checked before anything is unpacked.

```sh
cd ~/lemfs
set +H
cat > ch23-1.sh <<'EOF'
# ch23-1.sh: TinyCC 0.9.27, built by our 0.9.26, until it reproduces itself
cd ~/lemfs/mes
set -e
. ./env.sh
X=$B/x86
U=$X/usr
LIBDIR=$U/lib/mes
INCDIR=$U/include/mes
export PATH=$U/bin:$PATH
export MES_PREFIX=$X/mes-0.28

# 1. The new sources, hash-checked, in a fresh directory
cd $X
rm -rf build27 && mkdir build27 && cd build27
wget -q -O tcc-0.9.27.tar.bz2 https://download.savannah.gnu.org/releases/tinycc/tcc-0.9.27.tar.bz2
echo 'de23af78fca90ce32dff2dd45b3432b2334740bb9bb7b05bf60fdbfc396ceb9c  tcc-0.9.27.tar.bz2' | sha256sum -c -
tar xjf tcc-0.9.27.tar.bz2
cd tcc-0.9.27
: > config.h                               # tcc.h wants a config.h, an empty one will do

# 2. One function that builds TinyCC with whatever compiler you hand it
CFG="-D CONFIG_TCCDIR=\"$LIBDIR/tcc\" -D CONFIG_TCC_CRTPREFIX=\"$LIBDIR\" \
 -D CONFIG_TCC_ELFINTERP=\"/mes/loader\" -D CONFIG_TCC_SYSINCLUDEPATHS=\"$INCDIR\" \
 -D CONFIG_TCC_LIBPATHS=\"$LIBDIR:$LIBDIR/tcc\" -D TCC_LIBGCC=\"$LIBDIR/libc.a\" \
 -D CONFIG_TCC_STATIC=1 -D CONFIG_USE_LIBGCC=1 -D TCC_VERSION=\"0.9.27\" \
 -D ONE_SOURCE=1 -D TCC_TARGET_I386=1"
build_tcc() {        # usage: build_tcc <compiler> <output name>
  $1 -g -static -o $2 -D BOOTSTRAP=1 -D HAVE_BITFIELD=1 -D HAVE_FLOAT=1 \
     -D HAVE_LONG_LONG=1 -D HAVE_SETJMP=1 -D __SIZEOF_LONG_LONG__=8 \
     -I . -I $INCDIR $CFG -L . -L $LIBDIR tcc.c
}

# 3. The climb: our 0.9.26 builds gen1, gen1 builds gen2, gen2 builds gen3
build_tcc tcc gen1
build_tcc ./gen1 gen2
build_tcc ./gen2 gen3
sha256sum gen1 gen2 gen3
cmp gen2 gen3 && echo "gen2 and gen3 are identical: the compiler reproduces itself"
./gen3 -version

# 4. Remake the C library and the helper library with the new compiler.
#    (0.9.27 ships its own libtcc1.c, with the long-long helpers the new code needs)
NEW=$PWD/gen3
MES28=$X/build/mes-0.28
for f in crt1 crti crtn; do
  $NEW -c -D HAVE_CONFIG_H=1 -I $MES28/include -I $MES28/include/linux/x86 \
       -o $LIBDIR/$f.o $MES28/lib/linux/x86-mes-gcc/$f.c
done
(cd $MES28
 $NEW -c -D HAVE_CONFIG_H=1 -I include -I include/linux/x86 -o unified-libc.o unified-libc.c
 $NEW -ar cr $LIBDIR/libc.a unified-libc.o
 $NEW -c -D HAVE_CONFIG_H=1 -I include -I include/linux/x86 -o getopt.o lib/posix/getopt.c
 $NEW -ar cr $LIBDIR/libgetopt.a getopt.o)
(cd lib
 $NEW -c -I $INCDIR -I .. -D TCC_TARGET_I386=1 -o libtcc1.o libtcc1.c
 $NEW -c -o alloca86.o alloca86.S
 $NEW -c -o alloca86-bt.o alloca86-bt.S
 $NEW -ar cr $LIBDIR/tcc/libtcc1.a libtcc1.o alloca86.o alloca86-bt.o)

# 5. One more lap, now linked against the new libraries, then install
build_tcc ./gen3 fin1
build_tcc ./fin1 fin2
build_tcc ./fin2 fin3
cmp fin2 fin3 && echo "fin2 and fin3 are identical"
cp fin3 $U/bin/tcc-0.9.27
cp fin3 $U/bin/tcc
chmod 755 $U/bin/tcc-0.9.27 $U/bin/tcc
sha256sum $U/bin/tcc

# 6. Checkpoint: the new compiler compiles and links a program
cat > $X/hi27.c <<'SRC'
#include <stdio.h>
int main (int argc, char **argv)
{
  printf ("Hello from tcc 0.9.27! argc=%d\n", argc);
  return 7;
}
SRC
tcc -version
tcc -static -o $X/hi27 $X/hi27.c
$X/hi27 || echo "exit code: $?"
EOF
sh ch23-1.sh
```

**Checkpoint:** you should see `tcc-0.9.27.tar.bz2: OK`, three hashes where the last two are identical, then `gen2 and gen3 are identical: the compiler reproduces itself`, then `tcc version 0.9.27 (i386 Linux)`, then `fin2 and fin3 are identical`, a hash for `tcc`, `tcc version 0.9.27 (i386 Linux)` again, and finally `Hello from tcc 0.9.27! argc=1` with `exit code: 7`. The two `SYS_exit redefined` and `SYS_write redefined` warnings are expected, same as Chapter 22. In the author's sandbox the whole script takes about four seconds, and a second run gives the same final hash.

Do not compare the hash of `tcc` itself with mine. The compiler has your home directory baked into it (that is where it looks for its libraries), so yours will differ if your path differs. The "identical" lines are the real check.

### 23.3 Two Things That Went Wrong First (3 min)

Neither made it into the final script as a surprise, but you should know what they were, because you will meet the same kind of problem again.

**The compiler could not read its own source.** The first self-build died with an error about `Elf32_Xword` in `elf.h`. Mes's `stdint.h` only defines `uint64_t` when the compiler says `__SIZEOF_LONG_LONG__ == 8`, and TinyCC 0.9.27 does not say that by itself. The fix is `-D __SIZEOF_LONG_LONG__=8` on the command line, which is the `build_tcc` function's job now.

**The old helper library was missing a function.** After the first library rebuild, linking even a hello-world failed with `undefined symbol '__fixdfdi'`. That is a helper the compiler calls to turn a `double` into a `long long`. The `libtcc1.c` we used in Chapter 22 came from Mes and lacks it; TinyCC 0.9.27 ships its own `lib/libtcc1.c`, which has it, so step 4 builds the helper library from that instead (plus the two small `alloca86` assembly files, which TinyCC assembles itself).

**Honest note.** Unlike the Chapter 22 libraries, nobody publishes reference hashes for this stage that I know of. The fixed point (a compiler that reproduces itself) is our evidence here, and it is good evidence, but it is a different kind of evidence than "matches the published hash".

**Next:** Chapter 24. GNU make, which is the first thing we build with the new compiler.

## Chapter 24: GNU make 3.82

Everything so far has been built by one long script. Real software comes with a `Makefile`, and a Makefile needs a program that reads it. That program is GNU make. This chapter builds version 3.82 with our new TinyCC, and then uses it to rebuild something, to prove that it can.

### 24.1 The Problem With ./configure (3 min)

Most GNU programs ship with a `configure` script that probes your system and writes a file called `config.h`: "does this machine have `fork`? does it have `strdup`? is `alloca` in a header?" We cannot sensibly run `configure` yet. It wants a whole toolbox of programs we have not built, and it would be answering questions about the *Debian host*, not about our little Mes C library, which is what the code will actually run against.

So we do what the early bootstrappers do: write `config.h` by hand. It is about fifty lines of "yes, this exists". We got the list by compiling, reading the first error, adding one line, and compiling again. Three lines in it are worth a comment:

- `#define vfork fork`: Mes has no `vfork`. `fork` does the same job, only a little slower.
- `#define HAVE_MKTEMP 1`: make wants a temporary file name, and Mes has `mktemp` but no `mkstemp` or `tmpnam`.
- `#define FILE_TIMESTAMP_HI_RES 0`: make will compare file times in whole seconds, not nanoseconds. We will meet the consequence below.

We changed no line of make's own source.

### 24.2 Build It (5 min)

```sh
cd ~/lemfs
set +H
cat > ch24-1.sh <<'EOF'
# ch24-1.sh: GNU make 3.82, compiled by our TinyCC 0.9.27 with a hand-written config.h
cd ~/lemfs/mes
set -e
. ./env.sh
X=$B/x86
U=$X/usr
export PATH=$U/bin:$PATH

# 1. The source, hash-checked
cd $X
rm -rf make-3.82 && mkdir make-3.82 && cd make-3.82
wget -q -O make-3.82.tar.bz2 https://ftp.gnu.org/gnu/make/make-3.82.tar.bz2
echo 'e2c1a73f179c40c71e2fe8abf8a8a0688b8499538512984da4a76958d0402966  make-3.82.tar.bz2' | sha256sum -c -
tar xjf make-3.82.tar.bz2
cd make-3.82

# 2. The config.h that ./configure would have written. We cannot run configure
#    (it needs a real shell toolbox we have not built), so we state the facts by hand.
cat > config.h <<'CONF'
#define HAVE_ANSI_COMPILER 1
#define STDC_HEADERS 1
#define HAVE_STDARG_H 1
#define HAVE_STDLIB_H 1
#define HAVE_STRING_H 1
#define HAVE_UNISTD_H 1
#define HAVE_FCNTL_H 1
#define HAVE_LIMITS_H 1
#define HAVE_SYS_TYPES_H 1
#define HAVE_SYS_STAT_H 1
#define HAVE_SYS_WAIT_H 1
#define HAVE_SYS_TIME_H 1
#define HAVE_DIRENT_H 1
#define HAVE_ALLOCA 1
#define HAVE_ALLOCA_H 1
#define HAVE_SA_RESTART 1
#define HAVE_STRERROR 1
#define HAVE_STRDUP 1
#define HAVE_DUP2 1
#define HAVE_GETCWD 1
#define HAVE_FORK 1
#define HAVE_PIPE 1
#define HAVE_WAITPID 1
#define HAVE_SETVBUF 1
#define HAVE_FILENO 1
#define HAVE_FDOPEN 1
#define HAVE_MEMMOVE 1
#define HAVE_ATEXIT 1
#define HAVE_VPRINTF 1
#define HAVE_GETTIMEOFDAY 1
#define HAVE_STRCASECMP 1
#define HAVE_STRNCASECMP 1
#define HAVE_MKTEMP 1
#define FILE_TIMESTAMP_HI_RES 0
#define RETSIGTYPE void
#define vfork fork
#define PACKAGE "make"
#define PACKAGE_NAME "GNU make"
#define PACKAGE_VERSION "3.82"
#define VERSION "3.82"
#define MAKE_HOST "i686-pc-linux-gnu"
#define PATH_SEPARATOR_CHAR ':'
#define SCCS_GET "get"
#define MAKE_JOBSERVER 1
#define LIBDIR "/usr/lib"
#define LOCALEDIR "/usr/share/locale"
#define INCLUDEDIR "/usr/include"
CONF

# 3. Compile every source file, one at a time (this is what a Makefile will do for us soon)
for s in ar arscan commands default dir expand file function getopt getopt1 \
         implicit job main misc read remake rule signame strcache variable \
         version vpath hash remote-stub getloadavg; do
  tcc -c -DHAVE_CONFIG_H -I . -I glob -o $s.o $s.c 2>&1 | grep -v '^In file' || true
done
for s in fnmatch glob; do
  tcc -c -DHAVE_CONFIG_H -I . -I glob -o glob-$s.o glob/$s.c 2>&1 | grep -v '^In file' || true
done

# 4. Link, install, and ask it who it is
tcc -static -o make *.o -lgetopt
cp make $U/bin/make-3.82 && cp make $U/bin/make
chmod 755 $U/bin/make
sha256sum $U/bin/make
make --version | head -1

# 5. Checkpoint: make reads a Makefile, builds, notices nothing changed, then rebuilds
mkdir -p $X/mt && cd $X/mt
cat > hello.c <<'SRC'
#include <stdio.h>
int main (void) { puts ("built by make 3.82 + tcc"); return 0; }
SRC
cat > Makefile <<'MK'
CC = tcc
hello: hello.o
	$(CC) -static -o $@ hello.o
hello.o: hello.c
	$(CC) -c -o $@ hello.c
MK
rm -f hello hello.o
make
./hello
make                                   # nothing to do
sleep 1; touch hello.c                 # make counts whole seconds only (see the book)
make -j2
EOF
sh ch24-1.sh
```

**Checkpoint:** `make-3.82.tar.bz2: OK`, a hash for `make`, and `GNU Make 3.82`. Then the little project at the bottom: first `tcc -c -o hello.o hello.c` and `tcc -static -o hello hello.o` (make building the program), then `built by make 3.82 + tcc`, then ``make: `hello' is up to date.`` (make deciding there was nothing to do), then the same two `tcc` lines again after the `touch` (make noticing that the source is newer and rebuilding). The script takes about two seconds. Some `warning:` lines about `vfork`, `tmpnam` or `getloadavg` may scroll past while it compiles; they are not errors.

### 24.3 Why the `sleep 1` (2 min)

Delete the `sleep 1` from the last block and try it by hand. You will usually see ``make: `hello' is up to date.`` right after you touched the source, which looks like a bug and is not. We told make to compare times in whole seconds. If `hello.o` was written in the same second as the `touch`, then source and object have the *same* time, and "same" is not "newer". Real systems avoid this with nanoseconds; we avoided it with `FILE_TIMESTAMP_HI_RES 0` and a one-second pause. The `-j2` at the end asks for two jobs at once, which works because `fork` and `pipe` work.

**Honest note.** This chapter was run in the author's sandbox, not yet on `lemfs-host`. The build is also reproducible there: running it twice gives a `make` binary with the identical hash.

**Next:** Chapter 25. The small tools every `configure` expects: `sed`, `gzip` and `tar`, built by our own TinyCC.

## Chapter 25: The Small Tools Every configure Expects

By now we have a C compiler (TinyCC 0.9.27) and `make`. Almost every package we want next starts with "run `./configure`", and `configure` is a shell script that quietly assumes you own `sed`, `tar` and `gzip`. This chapter builds those three, with our own compiler, so the assumption becomes true.

### 25.1 What We Are Building, and Why These Versions (3 min)

We pick old, small versions on purpose: **sed 4.0.9**, **gzip 1.2.4** and **tar 1.12**. They are plain C, they do not need `configure` themselves, and they fit in our tiny C library. Newer versions would want things Mes does not have yet.

Honest note: this chapter still uses Debian's `wget`, `tar`, `gzip` and `sha256sum` to download and unpack the three source archives (they are host glue tools, allowed by the rules in Read Me First). Our new tools are used only for the checkpoint at the end. No Debian compiler, assembler or linker is involved.

A few things Mes's C library does not do, and what we do about each:

- `stdin` is the number 0, which looks exactly like NULL, so sed thought piped input did not exist. One-line patch: open a copy of file 0 instead.
- It already has `memmove`, `strerror`, `alloca` and friends, so we must not link the packages' own copies a second time.
- It has no `utime.h`, `mkfifo` or `ftruncate`. We say so with a compiler flag, or write the few lines ourselves.
- It has no real calendar code, so tar's date-string parser (`--newer`) becomes a stub that says "cannot parse". Archives still carry the right dates; only tar's own listing prints `1900-01-00`.

### 25.2 Build Them (5 min)

Paste the whole block. It checks every download against a pinned hash and stops if one is wrong.

```
cd ~/lemfs
set +H
cat > ch25-3.sh <<'EOF'
# ch25-3.sh: sed 4.0.9, gzip 1.2.4 and tar 1.12, built by TinyCC 0.9.27
cd ~/lemfs/mes
set -e
. ./env.sh
X=$B/x86
U=$X/usr
export PATH=$U/bin:$PATH
W=$X/tools25
rm -rf $W && mkdir -p $W && cd $W

# A little helper: download, then refuse to go on unless the hash matches
fetch() {   # usage: fetch <file> <url> <sha256>
  wget -q -O $1 $2
  echo "$3  $1" | sha256sum -c -
}
fetch sed-4.0.9.tar.gz  https://ftp.gnu.org/gnu/sed/sed-4.0.9.tar.gz   c365874794187f8444e5d22998cd5888ffa47f36def4b77517a808dec27c0600
fetch gzip-1.2.4.tar.gz https://ftp.gnu.org/gnu/gzip/gzip-1.2.4.tar.gz 1ca41818a23c9c59ef1d5e1d00c0d5eaa2285d931c0fb059637d7c0cc02ad967
fetch tar-1.12.tar.gz   https://ftp.gnu.org/gnu/tar/tar-1.12.tar.gz    c6c37e888b136ccefab903c51149f4b7bd659d69d4aea21245f61053a57aa60a

# ---------------------------------------------------------------- sed
tar xzf sed-4.0.9.tar.gz
cd sed-4.0.9
# One patch. In Mes's C library a FILE* is just a file number, so stdin is 0, which
# looks exactly like NULL. sed asks "is there an open file?" and gets the wrong answer
# for piped input. Opening a copy of file 0 gives it a non-zero FILE*.
sed -i 's|input->fp = stdin;|input->fp = fdopen (dup (0), "r");|' sed/execute.c
cat > config.h <<'CONF'
#define PACKAGE "sed"
#define VERSION "4.0.9"
#define SED_FEATURE_VERSION "4.0"
#define BOOTSTRAP 1
#define HAVE_UNISTD_H 1
#define HAVE_FCNTL_H 1
#define HAVE_STDLIB_H 1
#define HAVE_STRING_H 1
#define HAVE_ALLOCA_H 1
#define HAVE_ALLOCA 1
CONF
# sed ships its own "no make, no sed" build script; run it, but ignore its final link
# (it also compiles copies of memchr, memcmp, memmove, strerror and alloca, which Mes
# already has, so the link complains and we do the link ourselves, without them)
CC='tcc -static' sh bootstrap.sh > ../sed-build.log 2>&1 || true
cd sed
tcc -static -o sed compile.o execute.o fmt.o regexp.o sed.o ../lib/getline.o \
    ../lib/getopt.o ../lib/getopt1.o ../lib/mkstemp.o ../lib/obstack.o \
    ../lib/regex.o ../lib/strverscmp.o ../lib/utils.o
cp sed $U/bin/sed
cd $W

# ---------------------------------------------------------------- gzip
tar xzf gzip-1.2.4.tar.gz
cd gzip-1.2.4
mkdir ../gzip-obj
for f in gzip zip deflate trees bits unzip inflate util crypt lzw unlzw unlzh unpack getopt; do
  tcc -c -Dstrlwr=gz_strlwr -DSTDC_HEADERS=1 -DHAVE_UNISTD_H=1 -DDIRENT=1 \
      -DNO_ASM -DNO_UTIME_H=1 -I. -o ../gzip-obj/$f.o $f.c 2>&1 | grep -v warning || true
done
tcc -static -o gzip ../gzip-obj/*.o
cp gzip $U/bin/gzip
cd $W

# ---------------------------------------------------------------- tar
tar xzf tar-1.12.tar.gz
cd tar-1.12
cat > config.h <<'CONF'
#define PACKAGE "tar"
#define VERSION "1.12"
#define STDC_HEADERS 1
#define HAVE_ALLOCA 1
#define HAVE_ALLOCA_H 1
#define HAVE_FNMATCH 1
#define HAVE_DIRENT_H 1
#define HAVE_FCNTL_H 1
#define HAVE_LIMITS_H 1
#define HAVE_STRING_H 1
#define HAVE_UNISTD_H 1
#define HAVE_SYS_PARAM_H 1
#define HAVE_SYS_TIME_H 1
#define HAVE_SYS_WAIT_H 1
#define HAVE_GETCWD 1
#define HAVE_MEMSET 1
#define HAVE_MKDIR 1
#define HAVE_RENAME 1
#define HAVE_RMDIR 1
#define HAVE_STRCHR 1
#define HAVE_STRERROR 1
#define HAVE_STRSTR 1
#define HAVE_MKFIFO 1
#define HAVE_MKNOD 1
#define HAVE_GETGRGID 1
#define HAVE_GETPWUID 1
#define HAVE_VPRINTF 1
#define HAVE_ST_BLOCKS 1
#define HAVE_ST_BLKSIZE 1
#define PROTOTYPES 1
#define RETSIGTYPE void
#define SIZEOF_UNSIGNED_LONG 4
#define SIZEOF_LONG_LONG 8
#define DEFAULT_ARCHIVE "-"
#define DEFAULT_BLOCKING 20
#define REMOTE_SHELL "/usr/bin/rsh"
CONF
# Three things Mes's C library lacks, written the simple way. get_date (tar's parser for
# date strings, used by --newer) is a stub that says "cannot parse"; the rest are real.
cat > stubs.c <<'CODE'
#include <sys/types.h>
#include <sys/stat.h>
int mkfifo (const char *path, int mode) { return mknod (path, (mode & 07777) | 010000, 0); }
int ftruncate (int fd, long length) { return -1; }
long get_date (const char *p, const void *now) { return -1; }
CODE
mkdir ../tar-obj
for f in arith buffer compare create delete extract incremen list mangle misc names open3 tar update rtapelib; do
  tcc -c -DHAVE_CONFIG_H '-DS_ISLNK(m)=(((m)&0170000)==0120000)' -I. -Ilib -Isrc \
      -o ../tar-obj/$f.o src/$f.c 2>&1 | grep -v warning || true
done
for f in argmatch backupfile basename dirname error fnmatch getopt getopt1 getversion modechange xgetcwd xmalloc xstrdup; do
  tcc -c -DHAVE_CONFIG_H -I. -Ilib -Isrc -o ../tar-obj/lib-$f.o lib/$f.c 2>&1 | grep -v warning || true
done
tcc -c -o ../tar-obj/stubs.o stubs.c 2>&1 | grep -v warning || true
tcc -static -o tar ../tar-obj/*.o
cp tar $U/bin/tar
cd $W

# ---------------------------------------------------------------- Checkpoints
# The shell remembers where it found "sed" and "tar" earlier (Debian's), so forget that
# and prove that the ones we run now are ours.
hash -r
for tool in sed gzip tar; do command -v $tool; done
echo "--- sed"
sed --version | head -1
echo 'hello world' | sed 's/world/LEMFS/'
printf 'a1\nb2\nc3\n' | sed -n '$p'          # the line that used to go wrong
echo "--- gzip"
gzip --version 2>&1 | head -1
echo 'squeeze me squeeze me squeeze me' > squeeze.txt
gzip -c squeeze.txt > squeeze.gz
gzip -dc squeeze.gz
mkdir -p trial/dir && echo hi > trial/dir/a.txt && ln -sf dir/a.txt trial/link
echo "--- tar"
tar --version | head -1
tar cf trial.tar trial
tar tvf trial.tar
mkdir out && tar xf trial.tar -C out
readlink out/trial/link && cat out/trial/dir/a.txt
tar cf - trial | gzip | gzip -dc | tar tf - | head -2
echo "--- host check: do the real gzip and tar accept what ours made?"
/usr/bin/gzip -dc squeeze.gz
/usr/bin/tar tf trial.tar | head -2
EOF
sh ch25-3.sh
```

### 25.3 Checkpoint (2 min)

The first line after the downloads must show three paths ending in `/usr/bin/sed`, `/usr/bin/gzip` and `/usr/bin/tar` inside our `x86` tree, not `/usr/bin/...` on Debian. Then you should see:

- `GNU sed version 4.0.9`, then `hello LEMFS`, then `c3`.
- `gzip 1.2.4 (18 Aug 93)` and your sentence back, three times squeezed.
- `tar (GNU tar) 1.12`, a listing with a symlink line `trial/link -> dir/a.txt`, then `dir/a.txt`, `hi`.
- At the end, Debian's own `gzip` and `tar` read what ours wrote.

The dates in our tar's listing read `1900-01-00 00:00`. That is Mes having no real calendar code, not a broken archive: Debian's `tar tvf` shows the right dates for the same file.

The author ran Chapters 23, 24 and 25 back to back in the sandbox from a clean Chapter 22 state, twice; the `sed`, `gzip` and `tar` binaries had identical hashes both times. Not yet run on lemfs-host.

### 25.4 A Bug We Almost Shipped (1 min)

Our first checkpoint printed `sed 4.9` and `tar 1.35`. Those are Debian's. The shell had remembered where it found `sed` and `tar` earlier in the script and kept running the old ones, even though ours now sat first in `PATH`. `hash -r` makes it forget. Lesson: when a test passes suspiciously easily, ask who actually ran.

**Next:** Chapter 26. `patch`, and all four small tools working together.

## Chapter 26: patch, and the Four Tools Together

Most software you will ever build arrives as a tarball plus a few small fixes written as *diffs*. The tool that applies a diff is called `patch`. This is the last of the four small tools, and after it we check that all four cooperate.

### 26.1 Build patch (4 min)

Same recipe as Chapter 25, with three new wrinkles: we unpack the source with our own `gzip` and `tar` (that is the first real job for them), the `config.h` is written by hand, and two compiler flags quiet two fussy files. `-Dmbstate_t=int` says "no multibyte characters, thanks", and `HAVE_MKTEMP` in `config.h` makes `patch` use `mktemp` because Mes has no `tmpnam` (the same trick as `make` in Chapter 24).

```
cd ~/lemfs
set +H
cat > ch26-2.sh <<'EOF'
# ch26-2.sh: patch 2.5.9, built by TinyCC 0.9.27, then all four small tools working together
cd ~/lemfs/mes
set -e
. ./env.sh
X=$B/x86
U=$X/usr
export PATH=$U/bin:$PATH
W=$X/tools26
rm -rf $W && mkdir -p $W && cd $W

# Download and verify (Debian's wget and sha256sum are glue tools, as before)
wget -q -O patch-2.5.9.tar.gz https://ftp.gnu.org/gnu/patch/patch-2.5.9.tar.gz
echo "ecb5c6469d732bcf01d6ec1afe9e64f1668caba5bfdb103c28d7f537ba3cdb8a  patch-2.5.9.tar.gz" | sha256sum -c -

# From here on we unpack with OUR gzip and tar
hash -r
gzip -dc patch-2.5.9.tar.gz | tar xf -
cd patch-2.5.9

cat > config.h <<'CONF'
#define PACKAGE_NAME "patch"
#define PACKAGE_VERSION "2.5.9"
#define PACKAGE_STRING "patch 2.5.9"
#define PACKAGE_TARNAME "patch"
#define PACKAGE_BUGREPORT "none"
#define STDC_HEADERS 1
#define HAVE_DIRENT_H 1
#define HAVE_FCNTL_H 1
#define HAVE_LIMITS_H 1
#define HAVE_STDLIB_H 1
#define HAVE_STRING_H 1
#define HAVE_SYS_STAT_H 1
#define HAVE_SYS_TYPES_H 1
#define HAVE_UNISTD_H 1
#define HAVE_SYS_TIME_H 1
#define HAVE_MEMCHR 1
#define HAVE_MKDIR 1
#define HAVE_RMDIR 1
#define HAVE_STRERROR 1
#define HAVE_VPRINTF 1
#define HAVE_MALLOC 1
#define HAVE_REALLOC 1
#define HAVE_STRNCASECMP 1
#define HAVE_DECL_FREE 1
#define HAVE_DECL_MALLOC 1
#define HAVE_DECL_GETENV 1
#define HAVE_DECL_STRERROR 1
#define HAVE_STDBOOL_H 1
#define RETSIGTYPE void
#define PROTOTYPES 1
#define __PROTOTYPES 1
#define HAVE_SIGACTION 1
#define HAVE_SIGPROCMASK 1
#define TIME_WITH_SYS_TIME 1
#define HAVE_LONG_FILE_NAMES 1
#define HAVE_MKTEMP 1
CONF
# patch wants a stdbool.h; its template only needs one blank filled in.
sed 's/@HAVE__BOOL@/1/' stdbool.h.in > stdbool.h

# Two small patches for Mes's C library (the book explains why in Section 26.1):
#  1. Mes's mktemp makes the same name every time, so put the process number in it.
#  2. patch closes its input once it has copied a piped diff. That frees file number 0,
#     the next file opened gets number 0, and Mes reads 0 as NULL ("no file at all").
#     So: just do not close it.
sed -i 's|xmalloc (strlen (tmpdir) + 10);|xmalloc (strlen (tmpdir) + 24);|' patch.c
sed -i 's|sprintf (r, "%s/p%cXXXXXX", tmpdir, letter);|sprintf (r, "%s/p%c%dXXXXXX", tmpdir, letter, (int) getpid ());|' patch.c
sed -i 's/if (ferror (stdin) || fclose (stdin) != 0)/if (ferror (stdin))/' pch.c

# Flags for the fussy files:
#   -Ded_PROGRAM : where patch would find "ed" (we never use ed-style patches here)
#   -Dmbstate_t=int : Mes has no multibyte state type; single-byte text is all we need
mkdir ../obj
for f in addext argmatch backupfile basename dirname error getopt getopt1 inp maketime partime patch pch quote quotearg quotesys util version xmalloc; do
  tcc -c -DHAVE_CONFIG_H -DHAVE_UTIME_H=0 -Ded_PROGRAM='"/bin/ed"' -Dmbstate_t=int -I. \
      -o ../obj/$f.o $f.c 2>&1 | grep -v warning || true
done
tcc -static -o patch ../obj/*.o
cp patch $U/bin/patch
cd $W

# ---------------------------------------------------------------- Checkpoint
# One short story that uses all four small tools:
#   tar + gzip pack a tiny "package", tar + gzip unpack it again,
#   patch applies a fix to a file inside it, and sed checks the result.
hash -r
command -v patch
patch --version | head -1

mkdir -p pkg-1
printf 'int main (void)\n{\n  return 1;\n}\n' > pkg-1/main.c
tar cf - pkg-1 | gzip > pkg-1.tar.gz       # pack
mkdir unpacked
gzip -dc pkg-1.tar.gz | tar xf - -C unpacked   # unpack

# A fix written out by hand, in the diff format patch understands
cat > fix.diff <<'DIFF'
--- pkg-1/main.c
+++ pkg-1/main.c
@@ -1,4 +1,4 @@
 int main (void)
 {
-  return 1;
+  return 0;
 }
DIFF

cd unpacked
patch -p0 < ../fix.diff                     # apply the fix
sed -n 's/^ *return \(.*\);/it now returns \1/p' pkg-1/main.c
patch -R -p0 < ../fix.diff                  # take it back out again
sed -n 's/^ *return \(.*\);/it returns \1 again/p' pkg-1/main.c
cat ../fix.diff | patch -p0                  # the same fix, but through a pipe
sed -n 's/^ *return \(.*\);/through a pipe it now returns \1/p' pkg-1/main.c
EOF
sh ch26-2.sh
```

**The two patches in the middle, in plain words.** Both come from the same weakness in Mes's C library, found by running a diff through a pipe (`diff ... | patch`), which is how people really use `patch`.

- **File number 0 looks like "nothing".** In Mes a file handle is just its number, and the number of standard input is 0, which the program also uses to mean "no file". `patch` closes standard input once it has copied a piped diff into a temporary file. The next file it opens then gets number 0, and `patch` reports "Can't create file" even though the file was created. We simply skip that one `fclose`. (`sed` in Chapter 25 had the same trouble, and the same family of fix.)
- **Mes's `mktemp` is not random.** It builds the name from the address of the string, so the same run makes the same name. We put the process number in the template so two copies of `patch` cannot collide.

The `command -v` in the checkpoint is now a loop for the same sort of reason: the shell prints only the first answer when you hand it three names, and we want to see all three.

### 26.2 Checkpoint (2 min)

You should see, after "patch-2.5.9.tar.gz: OK":

- a path ending `/usr/bin/patch` inside our `x86` tree (ours, not Debian's),
- `patch 2.5.9`,
- `patching file pkg-1/main.c` then `it now returns 0`,
- `patching file pkg-1/main.c` then `it returns 1 again`.

That last pair is the whole point of a patch tool: apply, and undo.

The listing ends with one more pair of lines: `patching file pkg-1/main.c`, then `through a pipe it now returns 0`. That is the same fix applied by a diff that came in through a pipe, the case that used to fail.

The author ran Chapters 23 to 26 back to back from a clean Chapter 22 state, twice, in the sandbox; `patch` had the same hash both times. Not yet run on lemfs-host.

### 26.3 What We Now Own (1 min)

| Tool | Version | Built by | Job |
| --- | --- | --- | --- |
| `tcc` | 0.9.27 | TinyCC (itself) | C compiler |
| `make` | 3.82 | `tcc` | runs Makefiles |
| `sed` | 4.0.9 | `tcc` | edits text streams |
| `gzip` | 1.2.4 | `tcc` | squeezes files |
| `tar` | 1.12 | `tcc` | bundles files |
| `patch` | 2.5.9 | `tcc` | applies diffs |

Still borrowed from Debian: the shell (`sh`), `wget`, `sha256sum`, `diff` and friends. Replacing the shell is the next big step, and it is a big one: every `configure` script is written for it.

**Next:** Chapter 27. `diff`, `cmp` and `grep`.

## Chapter 27: diff, cmp and grep

Three more everyday tools, and the first chapter where our own tools build our own tools: `gzip` and `tar` unpack the sources, and `patch` gets a real workout against a diff made by our own `diff`.

### 27.1 What We Are Building (3 min)

- **`diff`** shows what changed between two files. The `-u` (unified) form is the one people send to each other, and the one `patch` eats.
- **`cmp`** says whether two files are the same, and where the first difference is.
- **`grep`** finds lines that match a pattern. It is the tool you will reach for most.

We use **diffutils 2.7** and **grep 2.4**. Old and small, like the last chapter, for the same reason: they fit in our tiny C library.

Mes's C library has one more gap that matters here. Its `ctime` function, which turns a file's time into text, answers with the single word "now" and no newline. `diff -u` prints that straight into the top two lines of its output, which then look like `--- a\tnow+++ b\tnow`, and `patch` cannot read that. So the listing includes a 25-line date function of our own (it prints UTC, like `2026-12-14 16:23:05 +0000`) and one `sed` line that points `diff` at it. If you ever wondered why a real C library is a big deal, this is a small answer.

### 27.2 Build Them (5 min)

```
cd ~/lemfs
set +H
cat > ch27-3.sh <<'EOF'
# ch27-3.sh: diffutils 2.7 (diff, cmp) and grep 2.4, built by TinyCC 0.9.27
cd ~/lemfs/mes
set -e
. ./env.sh
X=$B/x86
U=$X/usr
export PATH=$U/bin:$PATH
W=$X/tools27
rm -rf $W && mkdir -p $W && cd $W

# Download and verify (wget and sha256sum are still Debian's glue tools)
fetch() {   # usage: fetch <file> <url> <sha256>
  wget -q -O $1 $2
  echo "$3  $1" | sha256sum -c -
}
fetch diffutils-2.7.tar.gz https://ftp.gnu.org/gnu/diffutils/diffutils-2.7.tar.gz d5f2489c4056a31528e3ada4adacc23d498532b0af1a980f2f76158162b139d6
fetch grep-2.4.tar.gz      https://ftp.gnu.org/gnu/grep/grep-2.4.tar.gz           a32032bab36208509466654df12f507600dfe0313feebbcd218c32a70bf72a16

# From here on, unpacking is done by OUR gzip and tar
hash -r
for t in diffutils-2.7 grep-2.4; do gzip -dc $t.tar.gz | tar xf -; done

# ---------------------------------------------------------------- diffutils
cd diffutils-2.7
cat > config.h <<'CONF'
#define STDC_HEADERS 1
#define HAVE_ALLOCA_H 1
#define HAVE_VPRINTF 1
#define HAVE_ST_BLKSIZE 1
#define HAVE_SYS_WAIT_H 1
#define HAVE_DUP2 1
#define HAVE_MEMCHR 1
#define HAVE_SIGACTION 1
#define HAVE_STRCHR 1
#define HAVE_STRERROR 1
#define HAVE_DIRENT_H 1
#define HAVE_FCNTL_H 1
#define HAVE_LIMITS_H 1
#define HAVE_STDLIB_H 1
#define HAVE_STRING_H 1
#define HAVE_SYS_FILE_H 1
#define HAVE_TIME_H 1
#define HAVE_UNISTD_H 1
#define RETSIGTYPE void
#define vfork fork
CONF

# Mes's ctime() just returns the word "now" (with no newline), which wrecks the
# "--- file  date" lines at the top of every unified diff. So here is a small date
# function of our own (it prints UTC, which patch understands), and diff is told to use it.
cat > lemfs_time.c <<'CODE'
#include <stdio.h>
char *
lemfs_ctime (long t)
{
  static char text[40];
  long days = t / 86400;
  long secs = t % 86400;
  long z, era, doe, yoe, y, doy, mp, d, m;
  /* days since 1970-01-01 to a calendar date (Howard Hinnant's algorithm) */
  z = days + 719468;
  era = z / 146097;
  doe = z - era * 146097;
  yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  y = yoe + era * 400;
  doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
  mp = (5 * doy + 2) / 153;
  d = doy - (153 * mp + 2) / 5 + 1;
  m = mp < 10 ? mp + 3 : mp - 9;
  if (m <= 2)
    y = y + 1;
  sprintf (text, "%d-%02d-%02d %02d:%02d:%02d +0000\n",
           (int) y, (int) m, (int) d,
           (int) (secs / 3600), (int) ((secs % 3600) / 60), (int) (secs % 60));
  return text;
}
CODE
sed -i 's|ctime (&inf->stat.st_mtime)|lemfs_ctime ((long) inf->stat.st_mtime)|' context.c
sed -i 's|^static void print_context_label PARAMS|extern char *lemfs_ctime (long);\n&|' context.c

# diff: its own files. (error.c, xmalloc.c and waitpid.c are left out on purpose:
# util.c already defines error and xmalloc, and Mes's libc already has waitpid.)
mkdir ../diff-obj
for f in diff analyze context dir ed ifdef io normal side util version cmpbuf fnmatch getopt getopt1 regex; do
  tcc -c -DHAVE_CONFIG_H -DPR_PROGRAM='"/usr/bin/pr"' -DDIFF_PROGRAM='"diff"' -I. \
      -o ../diff-obj/$f.o $f.c 2>&1 | grep -v warning | grep -v '^In file' || true
done
tcc -c -o ../diff-obj/lemfs_time.o lemfs_time.c
tcc -static -o diff ../diff-obj/*.o

# cmp: a different, smaller set of the same files (it uses error.c and xmalloc.c)
mkdir ../cmp-obj
for f in cmp cmpbuf error xmalloc getopt getopt1 version; do
  tcc -c -DHAVE_CONFIG_H '-DNULL_DEVICE="/dev/null"' -I. -o ../cmp-obj/$f.o $f.c 2>&1 | grep -v warning | grep -v '^In file' || true
done
tcc -static -o cmp ../cmp-obj/*.o
cp diff cmp $U/bin/
cd $W

# ---------------------------------------------------------------- grep
cd grep-2.4
cat > config.h <<'CONF'
#define PACKAGE "grep"
#define VERSION "2.4"
#define STDC_HEADERS 1
#define HAVE_ALLOCA 1
#define HAVE_ALLOCA_H 1
#define HAVE_DIRENT_H 1
#define HAVE_LIMITS_H 1
#define HAVE_STDLIB_H 1
#define HAVE_STRING_H 1
#define HAVE_UNISTD_H 1
#define HAVE_SYS_PARAM_H 1
#define HAVE_MEMCHR 1
#define HAVE_MEMMOVE 1
#define HAVE_STRCHR 1
#define HAVE_STRDUP 1
#define HAVE_STRERROR 1
#define HAVE_STRCASECMP 1
#define HAVE_GETCWD 1
#define HAVE_ISASCII 1
#define PROTOTYPES 1
CONF
# Mes's libc has no getpagesize; one boring line supplies it.
cat > src/lemfs_stub.c <<'CODE'
int getpagesize (void) { return 4096; }
CODE
mkdir ../grep-obj
for f in grep grepmat dfa kwset obstack regex search getopt getopt1 savedir stpcpy lemfs_stub; do
  tcc -c -DHAVE_CONFIG_H -I src -I . -o ../grep-obj/$f.o src/$f.c 2>&1 | grep -v warning | grep -v '^In file' || true
done
tcc -static -o grep ../grep-obj/*.o
cp grep $U/bin/grep
cd $W

# ---------------------------------------------------------------- Checkpoint
hash -r
for tool in diff cmp grep; do command -v $tool; done

mkdir demo && cd demo
printf 'one\ntwo\nthree\n' > a.txt
printf 'one\nTWO\nthree\nfour\n' > b.txt

echo "--- cmp"
cmp a.txt a.txt && echo "same file: silent, exit 0"
cmp a.txt b.txt || true

echo "--- diff, normal and unified"
diff a.txt b.txt || true
diff -u a.txt b.txt | sed 's/\t.*$/   DATE/'    # DATE hides today's date (and only on the two top lines it exists on)

echo "--- diff into patch, the whole round trip"
cp a.txt c.txt
diff -u a.txt b.txt | patch c.txt          # a diff made by us, applied by us, through a pipe
cmp b.txt c.txt && echo "c.txt is now identical to b.txt"

echo "--- grep"
grep --version | head -1
grep -n 'T' b.txt
grep -c e a.txt
mkdir -p tree/sub && echo 'needle in a haystack' > tree/sub/x.txt && echo 'nothing' > tree/y.txt
grep -r needle tree
printf 'x1\ny22\n' | grep '[0-9][0-9]'
EOF
sh ch27-3.sh
```

### 27.3 Checkpoint (2 min)

After the two `: OK` lines you should see three paths ending `/usr/bin/diff`, `/usr/bin/cmp` and `/usr/bin/grep` inside our `x86` tree. Then:

- **cmp:** `same file: silent, exit 0`, then `a.txt b.txt differ: char 5, line 2`.
- **diff:** the normal form (`2c2`, `< two`, `---`, `> TWO`, `3a4`, `> four`), then the unified form with `--- a.txt   DATE` and `+++ b.txt   DATE` at the top and `-two`, `+TWO`, `+four` below.
- **The round trip:** `patching file c.txt` and `c.txt is now identical to b.txt`. Our `diff` made the diff, our `patch` applied it through a pipe, our `cmp` proved the result.
- **grep:** `grep (GNU grep) 2.4`, then `2:TWO`, then `2`, then `tree/sub/x.txt:needle in a haystack`, then `y22`.

The author ran Chapters 23 to 27 back to back from a clean Chapter 22 state, twice, in the sandbox. The seven tools from Chapters 25 to 27 (`sed`, `gzip`, `tar`, `patch`, `diff`, `cmp`, `grep`) had identical hashes both times. Not yet run on lemfs-host.

### 27.4 What Is Different From the Real Ones (1 min)

Small honesty list, so nobody is surprised later:

- **`diff`** here prints dates in UTC (`+0000`) and does not know about time zones.
- **`tar`'s `tvf`** listing still shows `1900-01-00` dates (Chapter 25); archives are correct.
- **`grep`** is the 2.4 of 2000: basic and extended regular expressions, `-r`, `-i`, `-v`, `-c`, `-n`, `-l`, `-w`, `-F`. No `-P`, and no Unicode-aware matching.
- **`diff3`** and `sdiff` from the same package are not built. Nothing we need next uses them.

## Chapter 28: gawk, and Fixing the C Library’s Arithmetic

### 28.1 What We Are Building (4 min)

A real `gawk` 3.1.8. It is the first program in the book that does arithmetic on fractions, and that is exactly where Mes’s C library falls over. Our first attempt printed `3.14159` as `1418.9`, summed `2.5 + 4.75` as `14`, and said `sqrt(144)` is `0`.

So this chapter is half detective story. The culprits, in order of embarrassment:

- **`va_arg`.** Mes’s `stdarg.h` moves 4 bytes per argument. A `double` is 8 bytes, so every float handed to `printf` arrives scrambled.
- **`strtod`.** Mes reads most decimal fractions wrong. This includes **TinyCC itself**, which reads `3.14159` in source code with the same broken function. Our compiler has been miscompiling decimal constants since Chapter 20 and nobody noticed, because nothing needed one.
- **Math.** `sqrt`, `pow`, `exp`, `log`, `sin`, `cos`, `atan2` and `modf` are stubs. `floor` of a negative number is garbage. `fmod` is not even declared in Mes’s `math.h`, so callers assume it returns an `int`.

The fix is three small commented C files (`printf`, `strtod`, `math`), a TinyCC that reads decimals correctly, and a `libc.a` rebuilt with our files in place of Mes’s. Then gawk builds without a single trick.

### 28.2 Build It (5 min)

The three C files total about 1,100 lines, so they live in the book’s repo instead of this page. The script downloads them and checks their SHA-256 sums. `wget` and `sha256sum` are host glue, as ever. Read the files if you are curious; every function has a comment saying what it does and where it cuts corners.

```bash
cd ~/lemfs
set +H
cat > ch28-1.sh <<'EOF'
# ch28-1.sh: fix the C library's numbers, rebuild TinyCC, then build gawk 3.1.8
#
# Part A fetches three C files (printf, strtod, math), hash-checked.
# Part B rebuilds TinyCC so it reads decimal constants correctly.
# Part C rebuilds the C library with the three files in place of Mes's,
#         then laps the compiler until it reproduces itself.
# Part D builds gawk and checks it.
cd ~/lemfs/mes
set -e
. ./env.sh
X=$B/x86
U=$X/usr
LIBDIR=$U/lib/mes
INCDIR=$U/include/mes
export PATH=$U/bin:$PATH
export MES_PREFIX=$X/mes-0.28
W=$X/tools28
rm -rf $W && mkdir -p $W && cd $W

# ------------------------------------------------------------------ Part A
R=https://raw.githubusercontent.com/JJtmc1234/LEMFS/main/src
wget -q $R/lemfs_printf.c $R/lemfs_strtod.c $R/lemfs_math.c
cat > files.sums <<'SUMS'
83151d6d1e000f4cfe4c7f4d6633ca07317f821a21bed6ffd490830e8644e2d7  lemfs_printf.c
0a64f9d0514b477dd449b19bd7d470ebc98b5136e028cd4581b054672e5d6875  lemfs_strtod.c
f475958730edcc78a6a1bd037c39292d875bf70fda23d228993ef8fc3314a95b  lemfs_math.c
SUMS
sha256sum -c files.sums

# ------------------------------------------------------------------ Part B
# A TinyCC that reads decimal numbers properly.
#  1. compile our strtod with the old tcc (it only uses 1.0 and 10.0),
#  2. rename it with -D so it does not clash with the strtod inside libc.a,
#  3. link it into a new TinyCC, "gen4".
T=$X/build27/tcc-0.9.27
cd $T
CFG="-D CONFIG_TCCDIR=\"$LIBDIR/tcc\" -D CONFIG_TCC_CRTPREFIX=\"$LIBDIR\" \
 -D CONFIG_TCC_ELFINTERP=\"/mes/loader\" -D CONFIG_TCC_SYSINCLUDEPATHS=\"$INCDIR\" \
 -D CONFIG_TCC_LIBPATHS=\"$LIBDIR:$LIBDIR/tcc\" -D TCC_LIBGCC=\"$LIBDIR/libc.a\" \
 -D CONFIG_TCC_STATIC=1 -D CONFIG_USE_LIBGCC=1 -D TCC_VERSION=\"0.9.27\" \
 -D ONE_SOURCE=1 -D TCC_TARGET_I386=1"
build_tcc() {        # usage: build_tcc <compiler> <output name> [extra args]
  out=$2; cc=$1; shift 2
  $cc -static -o $out -D BOOTSTRAP=1 -D HAVE_BITFIELD=1 -D HAVE_FLOAT=1 \
      -D HAVE_LONG_LONG=1 -D HAVE_SETJMP=1 -D __SIZEOF_LONG_LONG__=8 \
      -I . -I $INCDIR $CFG -L . -L $LIBDIR "$@" tcc.c
}
RENAMES='-Dstrtod=lf_strtod -Dstrtof=lf_strtof -Dstrtold=lf_strtold -Datof=lf_atof'
tcc -c $RENAMES -o $W/lemfs_strtod.o $W/lemfs_strtod.c
build_tcc tcc gen4 $RENAMES $W/lemfs_strtod.o

# Test: wrong answers if the compiler misreads decimals.
cat > $W/lit.c <<'SRC'
#include <stdio.h>
int main (void)
{
  double a = 3.14159, b = 1e-5, c = 0.999999;
  printf ("%d %d %d\n", (int) (a * 100000), (int) (b * 1000000000), (int) (c * 1000000));
  return 0;
}
SRC
echo "old tcc (wrong answers expected):"
tcc -static -o $W/lit-old $W/lit.c && $W/lit-old
echo "gen4  (must print 314159 10000 999999):"
./gen4 -static -o $W/lit-new $W/lit.c && $W/lit-new | tee $W/lit.out
test "$(cat $W/lit.out)" = "314159 10000 999999"

# ------------------------------------------------------------------ Part C
# Rebuild the C library with our files in place of Mes's.
M=$X/build/mes-0.28
cp -n $LIBDIR/libc.a $LIBDIR/libc.a.mes            # keep the original, once
mkdir -p $M/lib/lemfs
cp $W/lemfs_printf.c $M/lib/lemfs/printf.c
cp $W/lemfs_strtod.c $M/lib/lemfs/strtod.c
cp $W/lemfs_math.c   $M/lib/lemfs/math.c

# The Mes files that make up libc.a, minus the ones we replace, plus our three.
DROP="math/ceil.c math/fabs.c math/floor.c
stdio/snprintf.c stdio/sprintf.c stdio/vsnprintf.c stdio/vsprintf.c stdio/vfprintf.c
stdlib/atof.c stdlib/strtod.c stdlib/strtof.c stdlib/strtold.c
stub/atan2.c stub/cos.c stub/exp.c stub/frexp.c stub/ldexp.c stub/log.c
stub/modf.c stub/pow.c stub/sin.c stub/sqrt.c"
tr ' ' '\n' < $X/build/unified.list | grep -v '^$' > $W/list.all
for f in $DROP; do grep -qx "$f" $W/list.all || { echo "not in list: $f"; exit 1; }; done
echo "$DROP" | tr ' ' '\n' | grep -v '^$' > $W/list.drop
grep -v -x -F -f $W/list.drop $W/list.all > $W/list.new
printf '%s\n' lemfs/printf.c lemfs/strtod.c lemfs/math.c >> $W/list.new
wc -l $W/list.all $W/list.new

(cd $M/lib && catm ../unified-libc.c $(cat $W/list.new))
cd $M
$T/gen4 -c -D HAVE_CONFIG_H=1 -I include -I include/linux/x86 -o unified-libc.o unified-libc.c
rm -f $LIBDIR/libc.a
$T/gen4 -ar cr $LIBDIR/libc.a unified-libc.o

# Mes's math.h forgets to declare fmod and frexp. Without a declaration a
# call to fmod() assumes it returns an int, and gawk's % operator breaks.
grep -q fmod $INCDIR/math.h || sed -i \
  's|^double floor (double x);|double floor (double x);\ndouble fmod (double x, double y);\ndouble frexp (double x, int *exponent);|' \
  $INCDIR/math.h

# Checkpoint: printf, strtod and math, all through the new libc.
cat > $W/t1.c <<'SRC'
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
int main (void)
{
  char b[80];
  sprintf (b, "%.3f %e %g", 3.14159, 12345.678, 0.0001234);
  puts (b);
  printf ("%g %g %g %g\n", sqrt (144.0), pow (2.0, 0.5), floor (-7.9), fmod (10.0, 3.0));
  printf ("%g %g\n", atof ("4.75"), strtod ("1e-5", 0));
  return 0;
}
SRC
$T/gen4 -static -o $W/t1 $W/t1.c
$W/t1 | tee $W/t1.out
cat > $W/t1.want <<'WANT'
3.142 1.234568e+04 0.0001234
12 1.41421 -8 1
4.75 1e-05
WANT
cmp $W/t1.out $W/t1.want && echo "libc numbers: OK"

# The compiler laps again: no renames, no extra objects, because the new
# libc already has the right strtod inside it.
cd $T
build_tcc ./gen4 gen5
build_tcc ./gen5 gen6
sha256sum gen5 gen6
cmp gen5 gen6 && echo "gen5 and gen6 are identical: the compiler reproduces itself again"
cp gen6 $U/bin/tcc && cp gen6 $U/bin/tcc-0.9.27 && chmod 755 $U/bin/tcc $U/bin/tcc-0.9.27
hash -r
tcc -static -o $W/lit-final $W/lit.c && test "$($W/lit-final)" = "314159 10000 999999" \
  && echo "installed tcc reads decimals correctly"

# ------------------------------------------------------------------ Part D
# gawk 3.1.8
cd $X
rm -rf build28 && mkdir build28 && cd build28
wget -q -O gawk-3.1.8.tar.gz https://ftp.gnu.org/gnu/gawk/gawk-3.1.8.tar.gz
echo '2146b3cc7a2d2b16a9457e73f14a3cb51a4292575425ed8f16f7e0a5e4f1a50d  gawk-3.1.8.tar.gz' | sha256sum -c -
gzip -dc gawk-3.1.8.tar.gz | tar xf -               # our gzip, our tar
cd gawk-3.1.8

CC='tcc -static' sh ./configure --disable-nls > ../configure.log 2>&1
tail -2 ../configure.log

# Four small fixes to the configuration:
sed -i 's|^#define HAVE_LOCALE_H 1|/* #undef HAVE_LOCALE_H */|' config.h   # Mes has no usable struct lconv
sed -i 's|^LIBOBJS = .*|LIBOBJS =|' Makefile                                  # use libc's mktime, not gawk's copy
grep -q 'define HAVE_MKTIME' config.h || echo '#define HAVE_MKTIME 1' >> config.h
sed -i 's|^#define DYNAMIC 1|/* #undef DYNAMIC */|' config.h                  # no dlopen in Mes libc

# libc mentions two time variables that Mes never defines.
cat > lemfs_stub.c <<'SRC'
long timezone = 0;
int daylight = 0;
SRC
tcc -c -o lemfs_stub.o lemfs_stub.c

# awkgram.c redeclares malloc (so name it), and strcoll is missing (so use
# strcmp: fine for the C locale, which is the only one we have).
make CFLAGS="-DYYMALLOC=malloc -DYYFREE=free -Dstrcoll=strcmp" LIBS=lemfs_stub.o \
  > ../make.log 2>&1 || true                        # the extra "pwcat" tool fails; gawk itself is fine
test -x gawk
cp gawk $U/bin/gawk && chmod 755 $U/bin/gawk
hash -r

# Checkpoint: the things that were wrong before.
gawk 'BEGIN { print 3.14159, 1/3, 1e-5, 0.1+0.2, 2^0.5, sqrt(144), int(-7.9), 10%3, 2^31 }' | tee $W/g1.out
echo "3.14159 0.333333 1e-05 0.3 1.41421 12 -7 1 2147483648" > $W/g1.want
cmp $W/g1.out $W/g1.want && echo "gawk numbers: OK"
printf '1.5 a\n2.5 b\n3.25 c\n' | gawk '{ s += $1 } END { printf "sum=%.2f avg=%.4f n=%d\n", s, s/NR, NR }' | tee $W/g2.out
test "$(cat $W/g2.out)" = "sum=7.25 avg=2.4167 n=3"
echo "foo bar baz" | gawk '{ gsub(/a/, "A"); print NF, $0 }' | grep -qx '3 foo bAr bAz'
echo "gawk 3.1.8 is installed: $(gawk --version | head -1)"
EOF
sh ch28-1.sh
```

About 15 seconds on the author’s sandbox. The script stops at the first failed check (`set -e`), so if it ends without the last line, the line above the silence is your clue.

### 28.3 Checkpoint (2 min)

The last lines must be:

```
libc numbers: OK
gen5 and gen6 are identical: the compiler reproduces itself again
installed tcc reads decimals correctly
...
gawk numbers: OK
gawk 3.1.8 is installed: GNU Awk 3.1.8
```

The old `tcc` line near the top (“wrong answers expected”) should print different, wrong numbers. If it prints `314159 10000 999999` already, great, you are better off than we were.

**Hash note.** The Chapter 23 checkpoint compared `libc.a` against live-bootstrap’s published hash. From here on, `libc.a` is deliberately different, because it contains our `printf`, `strtod` and math. Don’t re-run that checkpoint. The original library is kept as `libc.a.mes` next to it.

### 28.4 What Is Different From the Real Ones (2 min)

Honesty list:

- **Digits.** `printf` of a `double` is exact to about 15 to 17 significant digits; past that the digits are close, not the exact binary expansion glibc prints. `%#g` of 999999.5 gives `1.00000e+06` (correct C) where glibc gives `1.e+06`. `%p` of NULL prints `0`. Checked against glibc on 712 format cases: 2 differences, those.
- **strtod.** Correctly rounded for the common cases (up to 19 digits, powers of ten up to 22). The largest doubles, such as `1.7976931348623157e308`, can be off in the last digit.
- **Math.** Textbook series (Newton for `sqrt`, Taylor for `exp`, `sin`, `cos`, `atanh`-style for `log`). Relative error was at most about 1e-15, except `sin`/`cos`, which lose accuracy for arguments in the thousands and up because we reduce by subtracting multiples of 2 pi without extra precision. Good enough for awk, not for a navigation system.
- **gawk** has no NLS, no dynamic extensions, and the C locale only. `strcoll` is `strcmp`. The `pwcat` helper that ships with gawk is not built.
- **tcc `-g`.** The rebuilt tcc crashes when linking a large program with `-g` (found while linking gawk). We leave `-g` off from here on. It is a bug to chase later.
- **Still the 32-bit route.** The 64-bit `tcc-mes` crash from Chapter 20 is unsolved.
- Tested in the author’s sandbox, not yet on lemfs-host.

**Next:** Chapter 29: a real shell, bash 2.05b, built by TinyCC.

## Chapter 29: bash, a Real Shell

### 29.1 What We Are Building (3 min)

So far, every script in this book has been run by the host’s `sh`. That was the honest cheat of the whole project: a shell is the one tool we have been borrowing from Debian since page one. This chapter builds `bash` 2.05b (2002 vintage, the one live-bootstrap uses) with our TinyCC, our `make`, our `sed` and our `gawk`.

The test is not “does it print hello”. The test is: run gawk’s 330-line `configure` script under our bash and under the host’s `sh`, and demand identical answers. A shell that survives a GNU `configure` script is a shell.

The build needs six small patches, each one a place where Mes’s thin headers and libc surprise a real program:

- Mes only defines `_POSIX_VERSION` when asked, and has no `WIFEXITED` family of macros.
- bash’s fallback `gethostname()` has an old K&R prototype that says the buffer is an `int`.
- bash’s own `snprintf.c` wants fields of `struct lconv` that Mes does not have.
- bash’s own `getcwd` clashes with the one inside our one-object `libc.a`.
- `long double` does not survive our `printf`, so bash’s `printf` builtin uses plain `double`.
- Mes has no `endpwent`, and the build’s helper programs need `getopt`.

### 29.2 Build It (5 min)

```bash
cd ~/lemfs
set +H
cat > ch29-1.sh <<'EOF'
# ch29-1.sh: bash 2.05b, built by our TinyCC, our make, sed and gawk
cd ~/lemfs/mes
set -e
. ./env.sh
X=$B/x86
U=$X/usr
export PATH=$U/bin:$PATH
export MES_PREFIX=$X/mes-0.28

# 1. Fetch, check, unpack (our gzip and tar)
cd $X
rm -rf build29 && mkdir build29 && cd build29
wget -q -O bash-2.05b.tar.gz https://ftp.gnu.org/gnu/bash/bash-2.05b.tar.gz
echo 'ba03d412998cc54bd0b0f2d6c32100967d3137098affdc2d32e6e7c11b163fe4  bash-2.05b.tar.gz' | sha256sum -c -
gzip -dc bash-2.05b.tar.gz | tar xf -
cd bash-2.05b

# 2. configure, run by the host's sh this one last time. No readline, no
#    history, no NLS: those are extras we can add later.
CC='tcc -static' sh ./configure --disable-nls --without-bash-malloc \
   --disable-readline --disable-history --disable-net-redirections > ../configure.log 2>&1
tail -1 ../configure.log

# 3. Six small fixes for Mes's thin headers and libc.
#    a. Mes only defines _POSIX_VERSION when asked, and has no WIFEXITED family.
cat >> config.h <<'CFG_EOF'

/* lemfs: Mes libc's headers are thin. These fill the gaps. */
#define _POSIX_VERSION 199009L
#include <unistd.h>
#include <sys/wait.h>
#ifndef WIFEXITED
#define WIFEXITED(s)    (((s) & 0x7f) == 0)
#define WEXITSTATUS(s)  (((s) >> 8) & 0xff)
#define WIFSIGNALED(s)  (((s) & 0x7f) != 0 && ((s) & 0x7f) != 0x7f)
#define WTERMSIG(s)     ((s) & 0x7f)
#define WIFSTOPPED(s)   (((s) & 0xff) == 0x7f)
#define WSTOPSIG(s)     (((s) >> 8) & 0xff)
#endif
CFG_EOF
#    b. bash's fallback gethostname() has a K&R prototype that says "int name".
sed -i '/^gethostname (name, namelen)/{n;s|int name, namelen;|char *name; int namelen;|}' lib/sh/oslib.c
#    c. bash's own snprintf.c wants fields of struct lconv that Mes lacks.
sed -i 's|^#if defined (HAVE_LOCALE_H)$|#if 0   /* lemfs: Mes has no struct lconv fields */|' lib/sh/snprintf.c
#    d. configure thinks getcwd is broken and adds bash's copy, which clashes
#       with the one in our (single-object) libc.a.
sed -i 's|^LIBOBJS = \(.*\) getcwd.o$|LIBOBJS = \1|' lib/sh/Makefile
#    e. long double through our printf is not supported: use plain double.
sed -i 's|^#define HAVE_LONG_DOUBLE 1|/* #undef HAVE_LONG_DOUBLE */|; s|^#define HAVE_DECL_STRTOLD 1|#define HAVE_DECL_STRTOLD 0|' config.h
#    f. bash calls endpwent(), which Mes libc lacks; and the helper programs
#       the build compiles for itself need getopt, which lives in libgetopt.
cat > lemfs_stub.c <<'STUB_EOF'
void endpwent (void) { }
STUB_EOF
tcc -c -o lemfs_stub.o lemfs_stub.c
cat > ../tccg <<TCCG_EOF
#!/bin/sh
# tcc, plus our getopt whenever the command is linking a program
for a in "\$@"; do [ "\$a" = -c ] && exec tcc -static "\$@"; done
exec tcc -static "\$@" $X/build/mes-0.28/getopt.o
TCCG_EOF
chmod +x ../tccg

# 4. Build, with our make
make CC_FOR_BUILD=$PWD/../tccg LDFLAGS=$PWD/lemfs_stub.o > ../make.log 2>&1
test -x bash
cp bash $U/bin/bash && chmod 755 $U/bin/bash
hash -r

# 5. Checkpoint: the shell does shell things.
cat > $X/b1.sh <<'B1_EOF'
x=5; echo $((x * 7))
for i in 1 2 3; do echo -n "$i "; done; echo
f() { echo "in f $1"; }; f z
case abc in a*) echo glob ok;; esac
a=(1 2 3); echo ${a[1]} ${#a[@]}
cat <<E
heredoc $x
E
(exit 3); echo sub=$?
echo `echo bq` $(echo cs)
printf '%s %d %5.2f\n' abc 42 3.14159
B1_EOF
cat > $X/b1.want <<'WANT_EOF'
35
1 2 3 
in f z
glob ok
2 3
heredoc 5
sub=3
bq cs
abc 42  3.14
WANT_EOF
bash $X/b1.sh > $X/b1.out
cmp $X/b1.out $X/b1.want && echo "bash behaves: OK"

# 6. The real test: run gawk's configure with bash, and with the host sh,
#    and demand identical answers.
cd $X/build29
for s in bash sh; do
  rm -rf g-$s && mkdir g-$s && cd g-$s
  gzip -dc $X/build28/gawk-3.1.8.tar.gz | tar xf -
  cd gawk-3.1.8
  CC='tcc -static' CONFIG_SHELL=$(command -v $s) $s ./configure --disable-nls > ../conf.log 2>&1
  cd ../..
done
diff g-bash/gawk-3.1.8/config.h g-sh/gawk-3.1.8/config.h && echo "configure under bash and sh agree: OK"
echo "bash is installed: $(bash --version | head -1)"
EOF
sh ch29-1.sh
```

About 40 seconds, most of it the two `configure` runs. The script stops at the first failed check.

### 29.3 Checkpoint (2 min)

The last three lines must be:

```
bash behaves: OK
configure under bash and sh agree: OK
bash is installed: GNU bash, version 2.05b.0(1)-release (x86_64-unknown-linux-gnu)
```

The `(1)` after `2.05b.0` is bash’s build counter and may differ. The `x86_64` is bash’s guess about the host it was built on; it is a label, not a promise.

### 29.4 What Is Different From the Real One (2 min)

- **No readline, no history, no `/dev/tcp`.** `bash` here has no line editing or history recall, which makes it a poor interactive shell for now. It is a very good script shell.
- **`printf` and `$RANDOM`** work; floating-point `printf` uses plain `double` instead of `long double`.
- **No NLS, no locale fields.** C locale only.
- **Not yet `/bin/sh`.** We install it as `bash` only. Making it the system’s `sh` is a decision for when the rest of the userland is in place.
- **Only the host’s `sh` ran `configure` for bash itself.** That was the last time. From here on, `configure` scripts run under our own bash.
- Tested in the author’s sandbox, not yet on lemfs-host.

**Next:** Chapter 30: coreutils 5.0, and a C library that knows what day it is.

## Chapter 30: coreutils, and a Libc That Knows the Date

### 30.1 What We Are Building (3 min)

We now have a compiler, `make`, `sed`, `gawk` and a real shell. What we do not have is the boring daily furniture: `ls`, `cp`, `mv`, `rm`, `sort`, `date`, `install`, `touch`, `wc` and about ninety friends. Until now the book borrowed those from Debian whenever a script needed one. This chapter builds **GNU coreutils 5.0** (2003 vintage) with our TinyCC, our `make` and our bash, and installs the lot next to our other tools.

A program that prints dates exposed an embarrassing fact: Mes’s C library does not know what day it is. `localtime` returns zeros, so every date comes out as `1900-01-00`. `mktime` returns 0, `ctime` always says “now”, and `umask`, `utime`, `rand`, `putenv` and `system` are empty stubs. So the chapter has two halves:

- **Libc, round two.** Real `gmtime`, `localtime`, `mktime`, `ctime`, `asctime` and `strftime` (UTC only, English only), plus `uname`, `sync`, `umask`, `utime`, `rand`, `putenv` and `system`. The time code was checked against the host’s glibc on 4,860 timestamps (0 differences), and `strftime` on 1,624 formatted strings (0 differences).
- **coreutils.** A few header shims, a stub or two, and some small patches.

The patches are worth knowing about, because each one is a lesson about Mes:

- **`FILE*` is a file descriptor number in Mes.** So `stdin` is `0`, which is `NULL`. Programs that say “if the stream is NULL, opening failed” therefore fail on `-` (standard input). `uniq`, `fold`, `comm` and `join` get a one-line patch each.
- **Our `tar` leaves odd file dates**, so `make` decides everything is out of date and tries to run autoconf, bison and help2man. One `find . -type f -exec touch {} +` after unpacking fixes it.
- **You cannot overwrite a program that is running.** Installing a new `cp` with the old `cp` fails with `ETXTBSY`. We copy to a temporary name and rename it into place.
- **`configure` cannot find the mounted-filesystem list.** We tell it a `getmntent` exists and give it a header and a stub that report no filesystems.

### 30.2 Build It (6 min)

```bash
cd ~/lemfs
set +H
cat > ch30-1.sh <<'EOF'
# ch30-1.sh: a C library that knows what time it is, then coreutils 5.0
cd ~/lemfs/mes
set -e
. ./env.sh
X=$B/x86
U=$X/usr
LIBDIR=$U/lib/mes
export PATH=$U/bin:$PATH
export MES_PREFIX=$X/mes-0.28
W=$X/tools30
rm -rf $W && mkdir -p $W/inc/sys && cd $W

# ------------------------------------------------------------------ Part A
# Seven small files from the book's repo, hash-checked: two C library files
# (time and system calls) and the header shims coreutils needs.
R=https://raw.githubusercontent.com/JJtmc1234/LEMFS/main/src
wget -q $R/lemfs_time.c $R/lemfs_sys.c $R/lemfs_compat.h $R/termios.h \
       $R/mntent.h $R/mtio.h $R/lemfs_cu_stub.c
cat > files.sums <<'SUMS_EOF'
dfa739f17a457212238ecbfa3fc62101d22f54b85ffb132709d6d5bf409d258a  lemfs_time.c
ab3e346fd49d48966a7f6d9756a0cd23206ac412ce5615dfbd7f582e7dd982bd  lemfs_sys.c
f5ad9e50912456cb7a071f6dc102d5a01ead05c044c3d7ff1be67c0481106af7  lemfs_compat.h
ac9851796041bf966911c94c875514375dd56b456ec680d4aa1f839b77cbe182  termios.h
3cb58e9651b901e48da315abcbe60c9f994ac63599f6a2c65a663151be32eb89  mntent.h
c31614b4ec7c319ed51eb1a2d40d66ff5a4b58727ae77ac36573b1f06a34677a  mtio.h
d506d3a2dfd333fcf0778c62e10263cb297be8110c5e9f768885b33154da79e2  lemfs_cu_stub.c
SUMS_EOF
sha256sum -c files.sums
mv lemfs_compat.h termios.h mntent.h inc/ && mv mtio.h inc/sys/

# ------------------------------------------------------------------ Part B
# C library, round two: real gmtime/localtime/mktime/ctime/strftime (UTC only),
# uname, sync, umask, utime, rand, putenv and system, in place of Mes's stubs.
M=$X/build/mes-0.28
cp -n $LIBDIR/libc.a $LIBDIR/libc.a.ch28 2>/dev/null || true
cp $W/lemfs_time.c $M/lib/lemfs/time.c
cp $W/lemfs_sys.c  $M/lib/lemfs/sys.c
DROP="stub/gmtime.c stub/localtime.c stub/mktime.c stub/ctime.c stub/umask.c
stub/utime.c stub/rand.c stub/putenv.c stub/system.c stub/strftime.c"
echo $DROP | tr ' ' '\n' > $W/list.drop
for f in $DROP; do grep -qx "$f" $X/tools28/list.new || { echo "not in list: $f"; exit 1; }; done
grep -v -x -F -f $W/list.drop $X/tools28/list.new > $W/list.new
printf '%s\n' lemfs/time.c lemfs/sys.c >> $W/list.new
(cd $M/lib && catm ../unified-libc.c $(cat $W/list.new))
cd $M
tcc -c -D HAVE_CONFIG_H=1 -I include -I include/linux/x86 -o unified-libc.o unified-libc.c
rm -f $LIBDIR/libc.a
tcc -ar cr $LIBDIR/libc.a unified-libc.o

# Checkpoint: 2000-02-29 (a leap day) must come out right.
cat > $W/t1.c <<'CKPT_EOF'
#include <stdio.h>
#include <time.h>
#include <sys/utsname.h>
int main (void)
{
  time_t t = 951782400;
  struct tm *g = gmtime (&t);
  struct utsname u;
  printf ("%04d-%02d-%02d %02d:%02d:%02d wd=%d\n", g->tm_year + 1900, g->tm_mon + 1,
          g->tm_mday, g->tm_hour, g->tm_min, g->tm_sec, g->tm_wday);
  printf ("%s", ctime (&t));
  uname (&u);
  printf ("%s\n", u.sysname);
  return 0;
}
CKPT_EOF
tcc -static -o $W/t1 $W/t1.c
$W/t1 | tee $W/t1.out
printf '2000-02-29 00:00:00 wd=2\nTue Feb 29 00:00:00 2000\nLinux\n' | cmp - $W/t1.out && echo "libc time and uname: OK"

# ------------------------------------------------------------------ Part C
# coreutils 5.0
cd $W
wget -q -O coreutils-5.0.tar.gz https://ftp.gnu.org/gnu/coreutils/coreutils-5.0.tar.gz
echo 'c27ce75e3f62455f4facf4f3fd55bc9e3877d0ab1d5c0426c94da168cc349883  coreutils-5.0.tar.gz' | sha256sum -c -
gzip -dc coreutils-5.0.tar.gz | tar xf -
cd coreutils-5.0

# Our tar leaves the files with odd dates, and make would then try to
# regenerate things with autoconf, automake, bison and help2man. Give every
# file the same date: equal dates count as "up to date".
find . -type f -exec touch {} +

# configure, run by our own bash this time. It cannot find a list of mounted
# filesystems (Mes has no mntent), so we tell it a one-argument getmntent exists
# and give it a header and a stub that report "none".
tcc -c -I$W/inc -o $W/lemfs_cu_stub.o $W/lemfs_cu_stub.c
CC="tcc -static -I$W/inc" CONFIG_SHELL=$U/bin/bash \
  ac_cv_func_getmntent=yes fu_cv_sys_mounted_getmntent1=yes \
  bash ./configure --disable-nls > ../configure.log 2>&1
tail -1 ../configure.log

# Patches: three places that assume more than Mes provides.
sed -i 's|uint64_t|unsigned long long|g' lib/tempname.c                 # 32-bit Mes: spell the type out
sed -i 's#decimal_point = \*lconvp->decimal_point;#decimal_point = C_DECIMAL_POINT;#; s#if (! decimal_point || lconvp->decimal_point\[1\])#if (! decimal_point)#; s#th_sep = \*lconvp->thousands_sep;#th_sep = 0;#; s#if (! th_sep || lconvp->thousands_sep\[1\])#if (! th_sep)#; s#struct lconv \*lconvp = localeconv ();##' src/sort.c   # sort: C locale only
# Mes quirk: FILE* is the file descriptor number, so stdin is 0, which is NULL,
# and "if the stream is NULL, it failed" checks wrongly fail on "-".
sed -i 's#  if (istream == NULL)$#  if (istream == NULL \&\& ! STREQ (infile, "-"))#; s#  if (ostream == NULL)$#  if (ostream == NULL \&\& ! STREQ (outfile, "-"))#' src/uniq.c
sed -i 's#  if (istream == NULL)$#  if (istream == NULL \&\& ! STREQ (filename, "-"))#' src/fold.c
sed -i 's#      if (!streams\[i\])$#      if (!streams[i] \&\& ! STREQ (infiles[i], "-"))#' src/comm.c
sed -i 's#  if (!fp1)$#  if (!fp1 \&\& ! STREQ (names[0], "-"))#; s#  if (!fp2)$#  if (!fp2 \&\& ! STREQ (names[1], "-"))#' src/join.c
sed -i 's| stat\$(EXEEXT)||g; s| stty\$(EXEEXT)||g' src/Makefile       # stat and stty need statfs and termios: skipped

# Build.
make -k SHELL=$U/bin/bash CFLAGS="-include $W/inc/lemfs_compat.h" LIBS=$W/lemfs_cu_stub.o \
  > ../make.log 2>&1 || true
for p in cat cp ls mv rm sort tr wc date uname touch ginstall; do
  test -x src/$p || { echo "missing: $p"; exit 1; }
done

# Install into our tree: every program that was built, with ginstall as install.
for f in src/*; do
  [ -f $f ] && [ -x $f ] || continue
  case $f in *.o|*.c|*.h|*.sh|*.in|*.def|*.am) continue;; esac
  n=$(basename $f)
  [ $n = ginstall ] && n=install
  cp $f $U/bin/.new.$n && mv -f $U/bin/.new.$n $U/bin/$n   # rename, so a running cp or mv can replace itself
done
hash -r

# Checkpoint: things that were wrong or missing before.
cd $W
printf 'b 2\na 10\nc 3\na 10\n' > f
sort f | uniq -c | tr -s ' ' > c1.out
printf ' 2\ta 10\n 1\tb 2\n 1\tc 3\n' | cmp - c1.out && echo "sort, uniq, tr: OK"
touch -d '2000-02-29 12:34:56' f
ls -l --time-style=long-iso f | grep -q ' 2000-02-29 12:34 f$' && echo "touch and ls dates: OK"
test "$(date -u -d '2000-02-29 13:14:15' '+%a %b %e %T %Y')" = "Tue Feb 29 13:14:15 2000" && echo "date names: OK"
test "$(date -u -d '2000-02-29 00:00:00' +%s)" = 951782400 && echo "date: OK"
test "$(uname -s)" = Linux && echo "uname: OK"
install -d inst && install -m 755 f inst/f && ls -l inst/f | cut -c1-10 | grep -q '^-rwxr-xr-x$' && echo "install: OK"
printf 'a b\nc d\n' > h
printf 'a b\n' | comm - h | grep -q . && printf 'x\n' | fold -w1 | grep -q x && printf 'a 1\n' | join - h > /dev/null && echo "stdin tools: OK"
echo "coreutils 5.0 is installed: $(ls $U/bin | wc -l) programs in $U/bin"
EOF
sh ch30-1.sh
```

About 70 seconds. The script stops at the first failed check. The `wget` lines need the network; the first seven files come from this book’s own repository and are hash-checked like everything else.

### 30.3 Checkpoint (2 min)

These lines must appear, in this order (other output in between is `configure` and `make` chatter):

```
libc time and uname: OK
coreutils-5.0.tar.gz: OK
sort, uniq, tr: OK
touch and ls dates: OK
date names: OK
date: OK
uname: OK
install: OK
stdin tools: OK
coreutils 5.0 is installed:     100 programs in ...
```

The program count can differ by a few. Try a few by hand: `date -u`, `ls -l ~/lemfs`, `uname -a`, `echo hello | tr a-z A-Z`.

### 30.4 What Is Different From the Real One (3 min)

- **UTC only.** `localtime` is `gmtime`; there is no time-zone database. `date` prints `UTC`.
- **English only, C locale.** `strftime` knows the usual conversions (`%a %A %b %B %d %e %H %I %j %m %M %p %S %y %Y %F %T %D %R %r %c %s %z %Z` and a few more). Anything else is copied through unchanged, so a typo shows up in the output instead of vanishing.
- **No `stat` and no `stty`.** They need `statfs` and terminal control, which Mes does not have.
- **`df` lists no filesystems.** The mount-list stub reports none. `su` uses a fake `crypt`, so do not trust it with anything.
- **`od`, `expand` and `unexpand` cannot read standard input.** They hit the same `stdin == NULL` trap as the four programs we patched, but need bigger patches. Give them a file for now. The real cure is a proper buffered stdio for our libc, which also makes everything faster (Mes’s stdio does one system call per character). That is a good candidate for a later chapter.
- **`uniq`, `fold`, `comm` and `join` are patched** to treat `-` as standard input.
- **`date -d @1234`** (seconds since 1970) is not supported by coreutils 5.0 itself; use `date -u -d '2000-02-29 13:14:15'`.
- **`libc.a` no longer matches** the hash checked in Chapter 23. The old copies are kept as `libc.a.mes` and `libc.a.ch28`.
- Tested in the author’s sandbox, not yet on lemfs-host.

**Next:** Chapter 31. Not written yet. Plan: the other small tools (`find`, `xargs` and friends, from findutils), and a decision about the buffered stdio, then on to the compiler ladder of Part 4.

Chapters 16 to 30 are written; Chapter 31 is next. Chapter 30 builds coreutils 5.0 and teaches the C library what day it is. Chapter 29 builds bash 2.05b. Chapter 28 builds gawk 3.1.8 and, on the way, replaces Mes's broken printf, strtod and math library and teaches TinyCC to read decimal numbers. Chapters 23 to 30 have been run in the author's sandbox but not yet on lemfs-host. The book is written the way the first two parts were: one stage at a time, each one run before the next is allowed to use it.

# Part 4: A Modern Toolchain

TinyCC can build an old GNU toolchain. The old toolchain builds a newer one, and so on up to the compiler, linker and C library that real software expects. This is the longest climb in the book, and the one where we depend most on other people's source. It isn't worked out yet. Which versions to use, and in what order, will come from reading the build recipes of the projects that have already done it, not from memory.

# Part 5: Linux, Userspace and Booting Alone

The last part makes LEMFS stand on its own. It has three sub-parts, and none of them is worked out yet.

## Part 5A: A Kernel

Build a Linux kernel from source with the toolchain from Part 4. The goal is a kernel that was compiled entirely by tools that we built, and that boots to a prompt.

## Part 5B: Userspace

An init, a shell and the commands a person needs, built with the same toolchain. What "enough userspace" means is a design choice we'll make with you when we get there.

## Part 5C: Booting Alone

The ESP we made in §1.5 gets a boot loader and the kernel. Debian stops being the thing that starts LEMFS. Then, before we call it independent: networking, and a way in. A booted LEMFS that you can only reach from the console isn't much of an independent system, so this part ends with it getting an address, running an SSH server, and letting you paste commands into it from another machine. When this works, LEMFS (tier 1) is complete, and the next tier is LEMEMFS: the booted LEMFS builds it. None of this is worked out yet. An SSH server needs a C library and a crypto library, so it can only come after Part 4.

## Roadmap and Status

This table says what is written, what is tested, and what is still a plan. A stage doesn't move to "written" until its bytes have run.

| Chapter | Goal | Status | Host dependency it removes |
| --- | --- | --- | --- |
| **Part 1: A Bootstrap Environment** |  |  |  |
| 1. Break Ground | GPT disk, FAT32 ESP, ext4 root, tiny tree. No machine code. | Written. Run on lemfs-host: everything later is built on it. | None yet. This is the construction site. |
| 2. First Bytes | exit42 built from a commented hex file with a Bash crutch, then run inside the chroot | Written. The bytes ran on x86-64 Linux, including inside a chroot. | None yet. The crutch is temporary. |
| 3. Teach the Machine to Read Hex | hex0, a decoder that reproduces itself | Written. Both fixed-point checks passed. | Bash as the hex-to-bytes tool |
| 4. Labels | hex1, built by hex0: single-character labels and relative jumps | Written. Run on lemfs-host: rebuilt itself, and later chapters were built with it. | Hand-counted jump distances |
| 5. Long Names | hex2, built by hex1: long label names, absolute addresses, error checking | Written. Run on lemfs-host: every later chapter was assembled with it. | Tools that silently accept bad input |
| 6. Names for Bytes | M0, a macro layer written in hex2: DEFINE, string literals, labels passed through | Written. Run on lemfs-host: every later compiler was built with it. catm (joining files) is still not built. | Raw hex as the only way to spell a program |
| 7. A First C | cc0, a small C compiler written in M0: one function, integer expressions, real ELF output | Written. Run on lemfs-host: 42, the error cases and the chroot run all matched. | Working out arithmetic by hand and writing it as machine code |
| 8. Loops and Functions | cc1: functions, locals, if, while, recursion, putchar | Written. FizzBuzz, primes, Collatz and a grab-bag matched gcc output (gcc used only as a referee). On lemfs-host, its source was patched into cc2, but its own demos haven't been reported from there yet. | Programs that can only be an expression |
| 9. Tools in C | cc2: strings, logic operators, peek and poke, syscall; hex0 rewritten in C | Written. Run on lemfs-host: cc2 built, hex0c rebuilt hex0 and hex1 byte for byte, and the chroot demo printed the expected lines. | Tools that can only be written as machine code or M0 |
| **Part 2: A Real C Compiler** |  |  |  |
| 10. Reading M2-Planet | Fetch pinned M2-Planet and M2libc, glue them into one file, count which C features they use | Written and run on lemfs-host. | None. We read before we build. |
| 11. Numbers in Assembly | m1, an assembler written in C and compiled by cc2: numbers with % ! @, string and hex literals, M2libc's DEFINE tables | Written and run on lemfs-host. On M2-Planet's output for blood-elf it matches the real M1 word for word. Limits: 512 KiB of input, so M2-Planet's own assembly (2.3 MB) will need a streaming version. | None yet. cat stays until catm exists. |
| 12. C With Types | cc3: char, pointers, structs, globals, enums, bitwise operators, a tiny preprocessor, inline asm | Written and run on lemfs-host: the 58-line test matches gcc's output line for line. | cc2's one-type C |
| 13. cc3 Builds M2-Planet | cc3 compiles the pile, M2-Planet then rebuilds itself | Written. Run on lemfs-host, and in the author's sandbox. cc3 compiles the whole M2-Planet source: 245 functions and 64 globals, the same names as the real compiler's output. Cannot be linked yet (Chapter 14). | Any C compiler that isn't ours |
| 14. The Rest of the Seed Tools | M1, final hex2r, blood-elf and kaem, built by M2-Planet from C | Written. Run in the author's sandbox only, not yet on lemfs-host. Big assembler and linker in cc3's C; M2-Planet built by us reproduces the reference compiler's output on its own source, byte for byte. | The hand-built tool binaries |
| 15. The Real Tools | M1, hex2r, catm, kaem and blood-elf from the mescc-tools project, built from C; our stand-ins m1b and hex2b retire | Written. Run on lemfs-host, and in the author's sandbox. The checkpoints match the numbers in the chapter, and the rebuilt tools reproduce our earlier outputs. | Our own stand-in assembler and linker (m1b, hex2b) |
| **Part 3: Mes and TinyCC** | mes-m2 (built by M2-Planet), then MesCC builds the real Mes and its C library, then TinyCC: a 64-bit attempt that crashes (documented), and a 32-bit route that ends in a TinyCC built by itself. Then a newer TinyCC (0.9.27) that reproduces itself, and GNU make 3.82 built with it | Chapters 16 and 17 have run on lemfs-host. Chapters 18, 19, 21, 22, 23 and 24 run end to end in the author's sandbox, not yet on lemfs-host. Chapter 20 is an experiment that ends in a documented crash. | Debian's shell and download tools (wget, tar, bzip2, sha256sum, and python3 for one small patch). No Debian compiler, assembler or linker. |
| 16. The Version Dance | M2-Planet 1.13.1, the exact release Mes 0.28 expects, built by our m2 and set up with the tools Mes calls by name | Written. Run end to end in the author's sandbox, not yet on lemfs-host. Checkpoint passed. | None. This is setup for Mes. |
| 17. mes-m2, a Scheme Interpreter in Disguise | GNU Mes 0.28 and nyacc, hash-checked; mes-m2 built by M2-Planet and compared with live-bootstrap's published hash | Written. Run end to end in the author's sandbox, not yet on lemfs-host. Checkpoint passed. | A Scheme interpreter we did not build |
| 18. Parser Tables, Hand-Made | nyacc's pre-made parser tables deleted and regenerated by mes-m2, then compared byte for byte | Written. Run end to end in the author's sandbox, not yet on lemfs-host. Checkpoint passed. Slowest step in Part 3. | Pre-generated tables we had to trust |
| 19. MesCC, and a C Library We Compiled Ourselves | MesCC (a C compiler written in Scheme) builds Mes's C library, then compiles and runs a real program | Written. Run end to end in the author's sandbox, not yet on lemfs-host. All nine published hashes matched. | Any C compiler we did not build, for Mes's C library |
| 20. TinyCC, First Contact (and Where the Rung Is Missing) | A 64-bit TinyCC (tcc-mes) built by MesCC; four probes to see what it can compile | Experiment. Builds, announces its version, compiles three of the four probes, then crashes (exit code 139) when asked to emit a function call. Documented, cause not found, not fixed. | None. A dead end on purpose; Chapters 21 and 22 go around it. |
| 21. The 32-bit Detour, Part 1: Mes in x86 | Chapters 17 to 19 repeated as 32-bit x86, installed into a private /usr | Written. Run end to end in the author's sandbox, not yet on lemfs-host. The nine library hashes matched; mes-m2's own hash did not, and that is noted in the chapter. | None yet. Prepares the ground for 22. |
| 22. The 32-bit Detour, Part 2: TinyCC, Three Generations | 32-bit TinyCC built by MesCC, then rebuilt by itself twice (tcc-boot0, boot1, boot2), installed as tcc | Written. Run end to end in the author's sandbox, not yet on lemfs-host. The six library hashes matched live-bootstrap's. | Debian's shell and download tools (wget, tar, sha256sum, and python3 for one small patch). No Debian compiler, assembler or linker. |
| 23. What TinyCC Builds Next | A newer TinyCC, GNU make and the rest of the gcc-bootstrap ladder | Plan only. Not written, not run. | Not yet |
| **Part 4: A Modern Toolchain** | TinyCC builds an old GNU toolchain (binutils, glibc, GCC), which builds newer ones | Not worked out. | Debian's GCC, binutils and glibc |
| **Part 5A: A Kernel** | Linux built from source with the LEMFS toolchain, booting to a prompt | Not worked out. | Debian's kernel as the only kernel in the story |
| **Part 5B: Userspace** | An init, a shell and the commands a person needs | Not worked out. | Debian's userspace |
| **Part 5C: Booting Alone** | LEMFS boots from its own ESP without Debian, brings up networking and runs an SSH server, so you can paste commands into it | Not worked out. The ESP from §1.5 is waiting. | Debian as the thing that starts LEMFS |
| LEMEMFS and LEMEMEMFS (tier 2) | The same build, repeated on the previous round's result | Later. LEMEMFS removes Debian as the build host. | See "The chain" in Read Me First |

We don't claim a chapter until it runs. Chapters 1 to 13, 15, 16 and 17 have been run on the author's build host (lemfs-host). Chapter 14, Chapters 18 and 19, and Chapters 21 to 27 were run in the author's sandbox against the same pinned downloads and not yet on lemfs-host. Chapter 20 is an honest experiment that ends in a crash we explain. Chapter 28 and Parts 4 and 5 are plans. The rules from Read Me First hold for every one of them: no quiet use of Debian's compiler, assembler or linker to fill a gap.

**A note on the path:** Chapters 4 to 6 follow the route the bootstrappable-builds community uses: `hex0`, `hex1`, `hex2`, `M0`. From there we deviate. The usual route goes straight to M2-Planet, a C compiler that is itself built from a hand-made one. We type three small stepping-stone compilers instead (`cc0`, `cc1`, `cc2`) so that you see a compiler grow. The standard route instead starts from cc\_amd64, a hand-written compiler of about 5,500 lines of assembly. Part 2 has to grow a fourth compiler of ours (cc3) before M2-Planet is reachable. Then comes GNU Mes, then TinyCC, with the order taken from their documentation, and the bytes ours. Each tool is built and tested in this book before the next one is allowed to use it. Stages too big to type by hand (Mes, TinyCC, GCC) are built from source by the stage before them. Source is allowed. A prebuilt compiler isn't. Through Chapter 9 we have typed every tool ourselves. Where that stops being sensible is still an open design choice, and we'll make it when we get there.

One honesty note: gcc on my test machine was used as a test referee for `cc1` and `cc2` (compile the same program both ways and compare output). You do not need gcc to follow the book. It is never in the build chain, and the book's chapters say so where it happened.
