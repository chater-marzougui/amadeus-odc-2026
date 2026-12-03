exec(open("load.py").read())
import statistics as st
def outcome(adj,S,ao,sp,am,spm,side,oth):
    n=len(adj)
    o=[s[side] for s in S];m=[s[oth] for s in S]
    for x in ao:o[x]+=1
    for x in am:m[x]+=1
    if sp is not None:
        o[sp]-=5
        for q in adj[sp]:o[q]+=1
    if spm is not None:
        m[spm]-=5
        for q in adj[spm]:m[q]+=1
    ctl=[1 if o[i]>m[i] else (-1 if m[i]>o[i] else 0) for i in range(n)]
    o2=o[:];m2=m[:]
    for i in range(n):
        ownn=sum(1 for q in adj[i] if ctl[q]==1);enn=sum(1 for q in adj[i] if ctl[q]==-1)
        if o[i]>0 and enn>ownn:o2[i]-=1
        if m[i]>0 and ownn>enn:m2[i]-=1
    P=sum(1 for i in range(n) if o2[i]>m2[i]);Q=sum(1 for i in range(n) if m2[i]>o2[i])
    return P-Q,sum(o2)-sum(m2),P
C=collections.Counter();R=[]
for ac,side,oth,oc in (('op',2,0,'me'),('me',0,2,'op')):
  C=collections.Counter()
  for name in ('logs','logs3'):
    for g in games(name):
        adj=g['adj'];N=min(len(g['S']),len(g['op']),len(g['me']))
        for t in range(N):
            S=g['S'][t];ao,sp=g[ac][t];am,spm=g[oc][t]
            opts=[None]+[p for p in range(len(adj)) if S[p][side]+ao.count(p)>=5]
            res={p:outcome(adj,S,ao,p,am,spm,side,oth) for p in opts}
            a=res[sp]
            for key,idx in (('P-Q',0),):
                mx=max(r[0] for r in res.values())
                C['n']+=1
                C['optimal_PQ']+=a[0]==mx
                C['optimal_PQ_then_units']+=(a[0],a[1])==max((r[0],r[1]) for r in res.values())
                C['spread_when_none_better']+= (sp is not None and res[None][0]>=a[0])
                C['nospread']+=sp is None
                C['nospread_and_spread_would_improve']+=(sp is None and mx>res[None][0])
                C['spread_improves_over_none']+=(sp is not None and a[0]>res[None][0])
                C['spread']+=sp is not None
  print(ac,dict(C))
