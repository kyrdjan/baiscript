import json, subprocess, glob, re, collections
BAIC=os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'baic')
stats=collections.Counter(); ex={}
for f in sorted(glob.glob('/tmp/dump/*.bai')):
    j=json.loads(subprocess.run([BAIC,'--json','-O1',f],capture_output=True).stdout)
    if not j.get('ok'): continue
    lines=[l.split(';')[0].strip() for l in j['asm'].split('.code',1)[1].splitlines()]
    lines=[l for l in lines if l]
    labels_used=set()
    for l in lines:
        m=re.match(r'(beq|bne)\s+\S+,\s*\S+,\s*(\w+)|j\s+(\w+)',l)
        if m: labels_used.add(m.group(2) or m.group(3))
    for i,l in enumerate(lines):
        m=re.match(r'(?:(beq|bne)\s+\S+,\s*\S+,\s*(\w+)|j\s+(\w+))$',l)
        if m:
            tgt=m.group(2) or m.group(3)
            k=i+1
            if k<len(lines) and lines[k]=='nop': k+=1
            nxt=[]
            while k<len(lines) and lines[k].endswith(':'): nxt.append(lines[k][:-1]); k+=1
            if tgt in nxt: stats['branch_to_next']+=1; ex.setdefault('branch_to_next',(f,l))
            if m.group(1) and k<len(lines) and not nxt and lines[k]=='j '+tgt: stats['cond_then_j_same']+=1; ex.setdefault('cond_then_j_same',(f,l))
            if m.group(3):  # unconditional: anything after nop until a label is dead
                k=i+2
                if k<len(lines) and not lines[k].endswith(':'): stats['dead_after_j']+=1; ex.setdefault('dead_after_j',(f,lines[k]))
        if l=='nop' and (i==0 or not re.match(r'(beq|bne|j)\s',lines[i-1])): stats['stray_nop']+=1; ex.setdefault('stray_nop',(f,i))
        if l.endswith(':') and l[:-1] not in labels_used and l[:-1].startswith('L'): stats['unused_label']+=1; ex.setdefault('unused_label',(f,l))
        m=re.match(r'(\w+)\s+(r\d+),\s*(r\d+)$',l)  # e.g. daddu r4, r2  (2-op copies)
    for a,b in zip(lines,lines[1:]):
        ma=re.match(r'sd\s+(r\d+),\s*(\w+)\(r0\)$',a); mb=re.match(r'ld\s+(r\d+),\s*(\w+)\(r0\)$',b)
        if ma and mb and ma.group(2)==mb.group(2): stats['store_then_reload']+=1; ex.setdefault('store_then_reload',(f,a+' / '+b))
print(stats); [print(k, v) for k,v in ex.items()]
