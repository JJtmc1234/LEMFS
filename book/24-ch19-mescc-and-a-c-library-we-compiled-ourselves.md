---
title: "Chapter 19: MesCC, and a C Library We Compiled Ourselves"
slug: 24-ch19-mescc-and-a-c-library-we-compiled-ourselves
kind: chapter
order: 24
part: 3
---

# Chapter 19: MesCC, and a C Library We Compiled Ourselves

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
