import re,collections
exec(open('analyze.py').read().split("stats=")[0])
fn='logs/r1_g0.txt'
frames,sc=parse(fn)
adj=collections.defaultdict(list); states=[]; cur=None
for f in frames:
    if f['agent']=='0':
        for ln in f['err']:
            p=ln.split()
            if not p: continue
            if p[0]=='E': a,b=int(p[1]),int(p[2]); adj[a].append(b); adj[b].append(a)
            elif p[0]=='T': cur=[]; states.append(cur)
            elif p[0]=='S' and cur is not None: cur.append(tuple(map(int,p[1:5])))
opp=[f for f in frames if f['agent']=='1']
print("opp turn0 action", opp[0]['out'])
p=int(opp[0]['out'][5]); print("spread planet",p,"neighbors",adj[p])
for t in (0,1):
    S=states[t]; print("turn",t,"opp units at p:",S[p][2],"neighbors opp units:",[S[q][2] for q in adj[p]], "opp tol at p", S[p][3])
