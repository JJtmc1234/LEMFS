---
title: "Chapter 18: Parser Tables, Hand-Made"
slug: 23-ch18-parser-tables-hand-made
kind: chapter
order: 23
part: 3
---

# Chapter 18: Parser Tables, Hand-Made

MesCC does not parse C by hand. It uses nyacc, a parser generator written in Scheme (a tool that builds the part of a compiler that reads C and works out its structure), and nyacc ships with its parser tables already generated. Pre-generated tables are exactly the sort of thing we promised not to trust. So we delete them, ask our new `mes-m2` to generate them again, and compare against the originals.

This is the slowest step in Part 3. A small Scheme interpreter written in a small C subset, working out the lookup tables a parser uses to read C (LALR tables, in the jargon). Go refill something.

### 18.1 Delete, Regenerate, Compare (5 min, mostly waiting)

First the script writes `env.sh`, which tells Mes where its Scheme modules live. Later chapters source it too.

```sh
cd ~/lemfs
set +H
cat > ch18-1.sh <<'EOF'
# ch18-1.sh: regenerate nyacc's parser tables with our own mes-m2 (about 5 minutes)
cd ~/lemfs/mes
set -e

# 1. An environment file the next chapters will source too
cat > env.sh <<'ENV'
# env.sh: where Mes finds its Scheme modules, and how big its heap is
B=$HOME/lemfs/mes
export PATH=$B/bin:$PATH
export MES_PREFIX=$B/mes-0.28
export MES_ARENA=20000000 MES_MAX_ARENA=20000000
export GUILE_LOAD_PATH=$B/mes-0.28/mes/module:$B/mes-0.28/module:$B/nyacc-1.00.2/module
MES=$B/mes-0.28/bin/mes-m2
ENV
. ./env.sh

# 2. Keep the tables that shipped in the tarball, then delete them from the tree
D=nyacc-1.00.2/module/nyacc/lang/c99/mach.d
rm -rf shipped-tables && mkdir shipped-tables && cp $D/*.scm shipped-tables/
rm -f $D/*.scm

# 3. Generate them again: three generator scripts, run by mes-m2 itself
cd nyacc-1.00.2
$MES -L module gen-cpp-files.scm
MES_ARENA=32000000 $MES -L module gen-c99-files.scm
$MES -L module gen-c99cx-files.scm
cd ..

# 4. Checkpoint: the generated *-tab.scm files must equal the shipped ones
for f in cpp-tab c99-tab c99x-tab c99cx-tab; do
  cmp shipped-tables/$f.scm $D/$f.scm && echo "$f: identical"
done
EOF
sh ch18-1.sh
```

**Checkpoint:** four lines, `cpp-tab: identical`, `c99-tab: identical`, `c99x-tab: identical`, `c99cx-tab: identical`. (The `*-act.scm` files differ in formatting from the shipped ones, because a different Scheme printed them. The tables are what matters, and they match byte for byte.)

**Next:** Chapter 19. MesCC wakes up.
