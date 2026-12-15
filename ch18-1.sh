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
