---
title: "Chapter 16: The Version Dance"
slug: 21-ch16-the-version-dance
kind: chapter
order: 21
part: 3
---

# Chapter 16: The Version Dance

Mes 0.28 is a program written in M2-Planet's dialect of C, so we can build it with the `m2` from Chapter 14. Reasonable plan. Also wrong, in a way that took an afternoon to find. Our `m2` is a *newer* M2-Planet than the one Mes was written against. Newer means a few corrected rules, and Mes quietly leaned on the old behavior. The result is a `mes-m2` that starts, prints its greeting, and then segfaults (crashes with a memory error) the moment it does real work. No error, no hint. Charming.

The fix is boring and correct: build the exact M2-Planet release (1.13.1, and its exact git snapshot, called a commit: `bd2fe4b`) that the live-bootstrap project uses for Mes 0.28, using our own `m2`. We keep both. The new one lives in `~/lemfs/mes/bin/` under the name Mes's build script expects: `M2-Planet`.

### 16.1 Build the Right M2-Planet (5 min)

This fetches two small repositories, pins them to exact commits, compiles with the `m2` from Chapter 12, assembles with the real `M1`, links with `hex2r`, and sets up a `bin/` directory of tools under the names Mes expects.

```sh
cd ~/lemfs
set +H
cat > ch16-1.sh <<'EOF'
# ch16-1.sh: build M2-Planet 1.13.1 and set up the Mes workspace
cd ~/lemfs
set -e
mkdir -p mes/bin && cd mes

# 1. Get the exact M2-Planet release that Mes 0.28 was written against
[ -d M2-Planet ] || git clone -q https://github.com/oriansj/M2-Planet
git -C M2-Planet checkout -q bd2fe4b0659fd0ad3f476a5ad0ef801bd134665d
[ -d M2libc ] || git clone -q https://github.com/oriansj/M2libc
git -C M2libc checkout -q 68a23cfd05d5a355ba7a30c770d684cbe86fcc4e

# 2. Compile it with OUR m2 (the one from Chapter 14), in bootstrap mode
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
EOF
sh ch16-1.sh
```

**Checkpoint:** the last line printed is `M2-Planet v1.13.1`.

**Next:** Chapter 17, where Mes itself finally shows up.
