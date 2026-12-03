import re,glob,collections
exec(open('analyze.py').read().split("stats=")[0])
out=open('dataset.txt','w')
games=0;turns=0
for fn in sorted(glob.glob('logs/*.txt')+glob.glob('logs3/*.txt')):
    frames,sc=parse(fn)
    adj=[];n=None;edges=[];states=[];cur=None
    for f in frames:
        if f['agent']=='0':
            for ln in f['err']:
                p=ln.split()
                if not p: continue
                if p[0]=='INIT': n=int(p[1])
                elif p[0]=='E': edges.append((int(p[1]),int(p[2])))
                elif p[0]=='T': cur=[]; states.append(cur)
                elif p[0]=='S' and cur is not None: cur.append(tuple(map(int,p[1:5])))
    if n is None: continue
    me=[f for f in frames if f['agent']=='0']; op=[f for f in frames if f['agent']=='1']
    T=min(len(states),len(me),len(op))
    good=[]
    for t in range(T):
        if len(states[t])!=n or len(op[t]['out'])<6 or len(me[t]['out'])<6: continue
        try:
            oa=[int(x) for x in op[t]['out'][:5]]; osp=-1 if op[t]['out'][5]=='NONE' else int(op[t]['out'][5])
            ma=[int(x) for x in me[t]['out'][:5]]; msp=-1 if me[t]['out'][5]=='NONE' else int(me[t]['out'][5])
        except: continue
        good.append((t,oa,osp,ma,msp))
    out.write(f"G {n} {len(edges)} {len(good)}\n")
    for a,b in edges: out.write(f"{a} {b}\n")
    for t,oa,osp,ma,msp in good:
        out.write(f"T {t}\n"); out.write("O "+" ".join(map(str,oa))+f" {osp}\n"); out.write("M "+" ".join(map(str,ma))+f" {msp}\n")
        for x in states[t]: out.write("%d %d %d %d\n"%x)
    games+=1;turns+=len(good)
print(games,turns)
