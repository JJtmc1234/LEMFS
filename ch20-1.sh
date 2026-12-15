# ch20-1.sh: TinyCC 0.9.26, compiled by MesCC (about 4 minutes)
cd ~/lemfs/mes
set -e
. ./env.sh
M=$B/mes-0.28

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
