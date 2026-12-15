---
title: "Chapter 1: Break Ground"
slug: 03-ch01-break-ground
kind: chapter
order: 3
part: 1
---

# Chapter 1: Break Ground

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
