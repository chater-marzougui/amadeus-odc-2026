exec(open("load.py").read())
import statistics as st
def bfs(adj,src):
    d=[99]*len(adj);q=list(src)
    for s in q:d[s]=0
    for u in q:
        for v in adj[u]:
            if d[v]==99:d[v]=d[u]+1;q.append(v)
    return d
dist=collections.Counter();ch=collections.defaultdict(list);al=collections.defaultdict(list);rk=collections.Counter()
for name in ('logs','logs3'):
  for g in games(name):
    adj=g['adj'];N=min(len(g['S']),len(g['op']),len(g['me']))
    for t in range(N):
        S=g['S'][t];ao,sp=g['op'][t]
        d=bfs(adj,[i for i in range(len(adj)) if S[i][2]>0])
        for p in set(ao): dist[d[p]]+=1
        def feat(p):
            nb=adj[p]
            return (len(nb),sum(1 for q in nb if S[q][2]>S[q][0]),sum(1 for q in nb if S[q][0]>S[q][2]),sum(1 for q in nb if S[q][0]==S[q][2]==0))
        neu=[p for p in range(len(adj)) if S[p][0]==0 and S[p][2]==0 and S[p][3]>0 and d[p]==1]
        chosen=[p for p in set(ao) if S[p][0]==0 and S[p][2]==0]
        if chosen and len(neu)>len(chosen):
            for p in chosen: ch['x'].append(feat(p))
            for p in neu:
                if p not in chosen: al['x'].append(feat(p))
            # rank by own-neighbours among options
            for p in chosen:
                f=feat(p);rk[(sum(1 for q in neu if feat(q)[1]>f[1])+0.0)/len(neu)>0.5]+=1
print('dist of targets from opp-held planets',sorted(dist.items()))
for k in ('x',):
    for i,nm in enumerate(('deg','ownNb','enemyNb','neutralNb')):
        print(nm,'chosen neutral %.2f'%st.mean(f[i] for f in ch[k]),'other frontier neutral %.2f'%st.mean(f[i] for f in al[k]),len(ch[k]),len(al[k]))
