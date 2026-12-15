# Chapter 28 notes: gawk 3.1.8, first sandbox run (NOT a finished chapter)

Run in the author's sandbox on top of the Chapter 22-27 tree. Not yet on lemfs-host.
gawk-3.1.8.tar.gz sha256 2146b3cc7a2d2b16a9457e73f14a3cb51a4292575425ed8f16f7e0a5e4f1a50d

## What worked

- Unpacked with OUR gzip and tar.
- gawk's own `configure` ran to the end (about 7 seconds) with
  `CC='tcc -static' sh ./configure --disable-nls`, with our sed, grep and make first on PATH.
  First time in the book that a real `configure` script has run.
- `make` works with these six fixes:
  1. `awkgram.c` redeclares malloc: build with `CFLAGS='-g -DYYMALLOC=malloc -DYYFREE=free'`.
  2. `builtin.c` needs `struct lconv.thousands_sep`, which Mes lacks:
     `sed -i 's|^#define HAVE_LOCALE_H 1|/* #undef HAVE_LOCALE_H */|' config.h`
  3. configure's mktime test fails, so the Makefile adds gawk's own mktime.o, which duplicates libc's:
     `sed -i 's|^LIBOBJS = .*|LIBOBJS =|' Makefile` and set `#define HAVE_MKTIME 1` in config.h.
  4. Dynamic loading (dlopen) is not in Mes libc: `/* #undef DYNAMIC */` in config.h.
  5. `strcoll` is missing: add `-Dstrcoll=strcmp` to CFLAGS.
  6. libc references `timezone` and `daylight`: a stub object with
     `long timezone = 0; int daylight = 0;` passed as `LIBS=lemfs_stub.o`.
- Resulting gawk runs: fields, arrays, `for (k in a)`, gsub, match, substr, index, toupper, length,
  integer arithmetic.

## What is broken (why this is not a chapter yet)

- Mes libc has no floating-point formatting: `printf("%f", 3.14159)` prints garbage
  (`1418.9`), so `print 3.5`, `sqrt(2)` and `%f` output are wrong in gawk.
- `printf "%d"` inside gawk pads wrongly (`sum=    55`), and `%05.1f` triggers
  `vsnprintf: not supported`. gawk builds a `%*.*ld` style format; plain `%*d` works in a C
  test, so the problem is in how Mes handles the combined width and precision.
- `print systime() > 1000000000 ? ...` is a gawk grammar quirk (redirection), not a bug; ignore.

## Next

Either teach our libc a minimal vsnprintf (integers, strings, `*`, and a simple double formatter),
or patch gawk to avoid the cases. Then write the chapter with a verified script.
