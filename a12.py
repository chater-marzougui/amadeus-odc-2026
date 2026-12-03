exec(open("load.py").read())
import statistics as st
# verify attrition rule and measure
for name in ('logs3',):
    pass
def step(adj,S,ao,sp,am,spm,side,oth):
    o=[s[side] for s in S];m=[s[oth] for s in S]
    for x in ao:o[x]+=1
    for x in am:m[x]+=1
    if sp is not None:
        o[sp]-=5
        for q in adj[sp]:o[q]+=1
    if spm is not None:
        m[spm]-=5
        for q in adj[spm]:m[q]+=1
    return o,m
ok=bad=0;att=collections.defaultdict(lambda:collections.defaultdict(list))
for name in ('logs','logs3'):
  for g in games(name):
    adj=g['adj'];n=len(adj);N=min(len(g['S']),len(g['op']),len(g['me']))
    for t in range(N-1):
        S=g['S'][t];S2=g['S'][t+1]
        for ac,side,oth,nm in (('op',2,0,'op'),('me',0,2,'me')):
            oc='me' if ac=='op' else 'op'
            o,m=step(adj,S,g[ac][t][0],g[ac][t][1],g[oc][t][0],g[oc][t][1],side,oth)
            if min(o)<0 or min(m)<0: bad+=1;continue
            ctl=[1 if o[i]>m[i] else (-1 if m[i]>o[i] else 0) for i in range(n)]
            loss=0;lossp=0
            pred=o[:]
            for i in range(n):
                if o[i]>0:
                    ownn=sum(1 for q in adj[i] if ctl[q]==1);enn=sum(1 for q in adj[i] if ctl[q]==-1)
                    if enn>ownn: pred[i]-=1;lossp+=1
            actual=[S2[i][side] for i in range(n)]
            if pred==actual: ok+=1
            else: bad+=1
            b=t*10//N
            att[nm][b].append(lossp)
            att[nm+'_units'][b].append(sum(S[i][side] for i in range(n)))
print('model matches',ok,'mismatch',bad)
for nm in('me','op'):
    print(nm,'attrition units/turn by decile',['%.1f'%st.mean(att[nm][b]) for b in range(10)])
    print(nm,'total units by decile',['%.0f'%st.mean(att[nm+'_units'][b]) for b in range(10)])
