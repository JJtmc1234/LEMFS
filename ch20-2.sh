# ch20-2.sh: what can tcc-mes do? Three tiny probes.
cd ~/lemfs/mes/tcc-0.9.26-1147-gee75a10c
T=./tcc-mes

probe() {   # probe "label" "C source"
  printf '%s\n' "$2" > ../probe.c
  if $T -c ../probe.c -o ../probe.o 2>/dev/null; then
    echo "ok     $1"
  else
    echo "CRASH  $1 (exit code $?)"
  fi
}

probe "return a constant"          'int main(){return 42;}'
probe "take arguments"             'int main(int argc,char**argv){return argc;}'
probe "global string"              'char *s="a b"; int main(){return 0;}'
probe "call a function"            'int puts(char*); int main(){puts("x");return 0;}'
