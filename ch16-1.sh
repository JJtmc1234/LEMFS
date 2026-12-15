# ch16-1.sh: build M2-Planet 1.13.1 and set up the Mes workspace
cd ~/lemfs
set -e
mkdir -p mes/bin && cd mes

# 1. Get the exact M2-Planet release that Mes 0.28 was written against
[ -d M2-Planet ] || git clone -q https://github.com/oriansj/M2-Planet
git -C M2-Planet checkout -q bd2fe4b0659fd0ad3f476a5ad0ef801bd134665d
[ -d M2libc ] || git clone -q https://github.com/oriansj/M2libc
git -C M2libc checkout -q 68a23cfd05d5a355ba7a30c770d684cbe86fcc4e

# 2. Compile it with OUR m2 (the one from Chapter 12), in bootstrap mode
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
