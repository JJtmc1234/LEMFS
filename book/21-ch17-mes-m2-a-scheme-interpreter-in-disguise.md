---
title: "Chapter 17: mes-m2, a Scheme Interpreter in Disguise"
slug: 21-ch17-mes-m2-a-scheme-interpreter-in-disguise
kind: chapter
order: 21
part: 3
---

# Chapter 17: mes-m2, a Scheme Interpreter in Disguise

GNU Mes is two things: a small interpreter (a program that runs source code directly) for Scheme, a minimal programming language, and a C compiler (MesCC) written in that Scheme. The interpreter is written in the C subset M2-Planet can digest, so it is the foothold. The first build is called `mes-m2` ("Mes, built by M2"). It is slow and feeble and the only thing standing between us and a real C compiler.

This chapter also introduces a gift: the live-bootstrap project publishes the SHA-256 (a fingerprint of a file's exact bytes) of what this build should produce on x86-64. If our `mes-m2` matches, we did not just build *a* Mes, we built *the* Mes, bit for bit, from a toolchain we grew ourselves. That is the kind of checkpoint this book likes.

### 17.1 Fetch, Verify, Build (about a minute)

Two tarballs: Mes 0.28 and the nyacc parser library (which MesCC uses). The script refuses to continue unless both SHA-256 hashes match. One build quirk, copied from live-bootstrap: `mes-m2` is linked to load at memory address `0x8048000` instead of Mes's default, which is what makes the binary identical to theirs.

```sh
cd ~/lemfs
set +H
cat > ch17-1.sh <<'EOF'
# ch17-1.sh: fetch GNU Mes 0.28 + nyacc, check hashes, build mes-m2
cd ~/lemfs/mes
set -e

# 1. Download, then refuse to continue unless the hashes match live-bootstrap's pins
wget -q -nc https://ftp.gnu.org/gnu/mes/mes-0.28.tar.gz
wget -q -nc -O nyacc-1.00.2-lb1.tar.gz \
  https://github.com/Googulator/nyacc/releases/download/V1.00.2-lb1/nyacc-1.00.2-lb1.tar.gz
cat > SHA256SUMS <<'SUMS'
22d92e0b76d413dacd2eaa6db864093926f111389aa515a447555d4a2ff07842  mes-0.28.tar.gz
708c943f89c972910e9544ee077771acbd0a2c0fc6d33496fe158264ddb65327  nyacc-1.00.2-lb1.tar.gz
SUMS
sha256sum -c SHA256SUMS

# 2. Unpack (fresh each time)
rm -rf mes-0.28 nyacc-1.00.2
tar xzf mes-0.28.tar.gz
tar xzf nyacc-1.00.2-lb1.tar.gz
cd mes-0.28

# 3. Two small preparations live-bootstrap also does:
#    - use the "build number" config.h instead of configure's
#    - load mes-m2 at 0x8048000, so our binary is byte-identical to theirs
printf '#undef SYSTEM_LIBC\n#define MES_VERSION "0.28"\n' > include/mes/config.h
sed -i 's/0x1000000/0x8048000/' kaem.run
mkdir -p include/arch
cp include/linux/x86_64/kernel-stat.h include/linux/x86_64/signal.h include/linux/x86_64/syscall.h include/arch/
rm -f mes/module/mes/psyntax.pp mes/module/mes/psyntax.pp.header

# 4. Build mes-m2 with kaem; the build script calls "M2-Planet" from PATH
export PATH=$HOME/lemfs/mes/bin:$PATH
rm -rf m2 bin
kaem --verbose --strict --file kaem.x86_64 > ../mes-m2.log 2>&1 || { tail -20 ../mes-m2.log; exit 1; }
tail -3 ../mes-m2.log

# 5. The checkpoint: live-bootstrap publishes the hash of this exact binary
echo 'da49a0d6ea5c4c7b046787818f00c63a0c51301dfb3f987a88388fca52962ae5  bin/mes-m2' | sha256sum -c -
EOF
sh ch17-1.sh
```

**Checkpoint:** you see `Hello,M2-mes!` and the final line `bin/mes-m2: OK`. Builds in a couple of seconds. The wait is not the interesting part.

**Next:** Chapter 18. Mes needs its parser tables, and we are going to make them ourselves.
