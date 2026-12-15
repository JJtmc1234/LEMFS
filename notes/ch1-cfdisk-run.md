# Chapter 1: cfdisk, run for real (sandbox, util-linux 2.39.3)

Driven with tools/cfdisk_drive.py on a 2 GiB sparse image. Both recipes ended with the same table as fdisk.

## UEFI keys that worked
Enter (gpt) | Enter (New) | Backspace x6, 512M, Enter | Right, Enter (Type) | Home, Enter (EFI System)
| Down, Enter, Enter (second partition, defaults) | Right x3, Enter (Write), yes, Enter | Enter (Quit)

Result: p1 start 2048 size 1048576 type C12A7328-F81F-11D2-BA4B-00A0C93EC93B (EFI System);
p2 start 1050624 (Linux filesystem).

## BIOS differences
Size 1M; in the type list press Home then Down x3 (BIOS boot).
Result: p1 start 2048 size 2048 type 21686148-6449-6E6F-744E-656564454649; p2 start 4096.

## Things the book had wrong before this run
- The size box is pre-filled with the whole free space; typing 512M gives "2G512M" and "Failed to parse size". Backspace first.
- After a new partition the menu highlight starts on Quit, so Type is one Right away.
- A bare `y` at the write prompt is refused ("Did not write partition table to disk").
- Backspace erases text in a box; Esc backs out of a prompt.
