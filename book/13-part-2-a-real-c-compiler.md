---
title: "Part 2: A Real C Compiler"
slug: 13-part-2-a-real-c-compiler
kind: part
order: 13
part: 2
---

# Part 2: A Real C Compiler

Part 1 ended with a tree where everything was typed by us. From here on we stop typing every tool by hand. We build other people's source code using our tools, one stage at a time, until Debian's toolchain is no longer needed. LEMFS takes five parts in all, and this is the second.

There is a wall in the way, and it's better to say so now. The things we want to build next (M2-Planet, GNU Mes, TinyCC) are written in real C: with `char`, pointers, arrays, structs, global variables and a preprocessor. `cc2` has none of those. So Part 2 opens by reading M2-Planet's source to find out exactly how much C we have to understand. Then it grows our assembler and our compiler until they can build M2-Planet, and finally lets M2-Planet rebuild the seed tools. The design of the compiler chapter is still an open choice, and Chapter 10 ends by setting it out.

The rules don't change. Source is allowed. A prebuilt compiler isn't.
