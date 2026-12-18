---
title: "Part 5C: Booting Alone"
slug: 37-part-5c-booting-alone
kind: part
order: 37
part: 5
---

# Part 5C: Booting Alone

The ESP we made in §1.5 gets a boot loader and the kernel. Debian stops being the thing that starts LEMFS. Then, before we call it independent: networking, and a way in. A booted LEMFS that you can only reach from the console isn't much of an independent system, so this part ends with it getting an address, running an SSH server, and letting you paste commands into it from another machine. When this works, LEMFS (tier 1) is complete, and the next tier is LEMEMFS: the booted LEMFS builds it. None of this is worked out yet. An SSH server needs a C library and a crypto library, so it can only come after Part 4.
