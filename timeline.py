import re,glob,collections
exec(open('analyze.py').read().split("stats=")[0])
for fn in sorted(glob.glob('logs3/*.txt')):
    frames,sc=parse(fn); states=[];cur=None;n=0
    for f in frames:
        if f['agent']=='0':
            for ln in f['err']:
                p=ln.split()
                if p and p[0]=='T': cur=[];states.append(cur)
                elif p and p[0]=='S' and cur is not None: cur.append(tuple(map(int,p[1:5])))
    row=[]
    for t,S in enumerate(states):
        if t%4==0 or t==len(states)-1:
            a=sum(1 for x in S if x[0]>x[2]); b=sum(1 for x in S if x[2]>x[0]); row.append(f"{t}:{a}-{b}")
    print(fn.split('/')[-1],sc,' '.join(row), 'n=',len(states[0]) if states else 0)
