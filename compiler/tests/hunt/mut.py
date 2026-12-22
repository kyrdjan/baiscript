import random, re, subprocess, os, sys, tempfile, glob, collections
ASAN=os.environ.get('BAIC_ASAN', os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'baic')); env=dict(os.environ, ASAN_OPTIONS='detect_leaks=0')
samples=[open(f).read() for f in sorted(glob.glob(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'ide', 'samples', '*.bai')))]
TOK=re.compile(r'"(?:\\.|[^"\\\n])*"|//[^\n]*|/\*|\*/|\d+|[A-Za-z_]\w*|\+\+|--|[+\-*/%]=|[=!<>]=|[^\s]')
INS=['(',')','{','}','!',',','=','+','KUNG','KUNDILI','SAMTANG','PRENT','ENTEGER','UG','OR','DILI','"x"','5','x','++','/*','*/','"','//','==',';']
def mutate(r, s):
    toks=[(m.start(),m.end()) for m in TOK.finditer(s)]
    if not toks: return s
    a,b=r.choice(toks); k=r.random()
    if k<0.3: return s[:a]+s[b:]
    if k<0.55: return s[:a]+r.choice(INS)+' '+s[a:]
    if k<0.75: return s[:a]+r.choice(INS)+s[b:]
    if k<0.9: return s[:b]+' '+s[a:b]+s[b:]
    c,d=r.choice(toks); return s[:a]+s[c:d]+s[b:] 
def main(n, seed):
    r=random.Random(seed); stats=collections.Counter(); worst=[]
    for i in range(n):
        s=r.choice(samples)
        for _ in range(r.randint(1,3)): s=mutate(r,s)
        with tempfile.TemporaryDirectory() as d:
            p=d+'/p.bai'; open(p,'w').write(s)
            try: res=subprocess.run([ASAN,'-S','-o',d+'/p.s',p],capture_output=True,env=env,timeout=60)
            except subprocess.TimeoutExpired: print('TIMEOUT\n',s); continue
        e=res.stderr.decode('utf-8','replace')
        if 'Sanitizer' in e or 'runtime error:' in e or res.returncode not in (0,1):
            print('CRASH', res.returncode, e[-1200:], '\n----\n', s); stats['crash']+=1; continue
        nerr=e.count(': error:'); stats['errs%d'%min(nerr,6)]+=1
        lines=s.count('\n')+1
        for m in re.finditer(r'p\.bai:(\d+):(\d+)', e):
            if int(m.group(1))>lines+1: print('BAD LINE', m.group(0), lines, '\n', s); stats['badline']+=1
        worst.append((nerr, s, e))
    worst.sort(key=lambda x:-x[0])
    print(stats)
    for nerr,s,e in worst[:3]: print('=== most errors:',nerr,'\n',e.replace(d,'')[:1500])
if __name__=='__main__': main(int(sys.argv[1]), int(sys.argv[2]))
