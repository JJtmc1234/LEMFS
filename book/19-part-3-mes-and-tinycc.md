---
title: "Part 3: Mes and TinyCC"
slug: 19-part-3-mes-and-tinycc
kind: part
order: 19
part: 3
---

# Part 3: Mes and TinyCC

Part 2 ends with M2-Planet and the small tools around it, all built from source by our own compiler. Part 3 climbs from there to a C compiler that people recognize. First comes GNU Mes 0.28, a small interpreter for Scheme (a tiny, old programming language) that M2-Planet 1.13.1 can build. On top of it runs MesCC, a C compiler written in Scheme, which builds the real Mes and a C library. Then we try TinyCC, a small but real C compiler. Built for 64-bit, it compiles a little and then crashes on function calls (Chapter 20, kept in the book as a documented experiment). So Chapters 21 and 22 repeat the climb as 32-bit programs, which end in a TinyCC built by itself. That order is the one the `stage0-posix` and live-bootstrap projects (two other bootstrapping efforts) document.

**Status of this Part.** Chapters 16 to 19, 21 and 22 were run end to end in the author's sandbox, a throwaway 64-bit Linux test machine, against the same pinned downloads (exact versions, checked by hash) you will use, and every checkpoint below passed. They have not been run on `lemfs-host` yet. Chapter 20 is an honest experiment: it works halfway, and says where it stops. Chapters 21 and 22 take the 32-bit route around that.
