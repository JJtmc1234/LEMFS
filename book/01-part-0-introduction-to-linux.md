---
title: "Part 0: Introduction to Linux (Start Here If You Have Never Used It)"
slug: 01-part-0-introduction-to-linux
kind: part
order: 1
part: 0
---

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
