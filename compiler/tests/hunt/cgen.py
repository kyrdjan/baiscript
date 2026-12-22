import subprocess, tempfile, os
PRE = r'''#include <stdio.h>
#include <limits.h>
#include <stdlib.h>
static long long D(long long a,long long b){ if(!b){printf("DIV0");exit(0);} if(a==LLONG_MIN&&b==-1)return LLONG_MIN; return a/b;}
static long long M(long long a,long long b){ if(!b){printf("DIV0");exit(0);} if(a==LLONG_MIN&&b==-1)return 0; return a%b;}
int main(void){
'''
def c_out(body):
    with tempfile.TemporaryDirectory() as d:
        open(d+'/a.c','w').write(PRE+body+'\nreturn 0;}\n')
        r=subprocess.run(['gcc','-O0','-fwrapv','-w','-o',d+'/a',d+'/a.c'],capture_output=True,text=True)
        if r.returncode: raise SystemExit(r.stderr)
        return subprocess.run([d+'/a'],capture_output=True,text=True).stdout
