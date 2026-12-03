exec(open("load.py").read())
import statistics as st
Ch=collections.defaultdict(list);Ot=collections.defaultdict(list);ph=collections.defaultdict(lambda:[0,0])
NS=collections.defaultdict(list)
for name in ('logs','logs3'):
  for g in games(name):
    adj=g['adj'];N=min(len(g['S']),len(g['op']),len(g['me']))
    for t in range(N):
        S=g['S'][t];ao,sp=g['op'][t];am,spm=g['me'][t]
        o=[s[2] for s in S];m=[s[0] for s in S]
        for x in ao:o[x]+=1
        for x in am:m[x]+=1
        elig=[p for p in range(len(adj)) if o[p]>=5]
        if not elig: continue
        m2=m[:]
        if spm is not None:
            for q in adj[spm]:m2[q]+=1
        def F(p):
            nb=adj[p]
            return dict(units=o[p],deg=len(nb),margin=o[p]-m2[p],enemy_nb=sum(1 for q in nb if m2[q]>o[q]),own_nb=sum(1 for q in nb if o[q]>m2[q]),neu_nb=sum(1 for q in nb if o[q]==0 and m2[q]==0),
                        claim=sum(1 for q in nb if o[q]<=m2[q] and o[q]+1>m2[q]),assigned=int(p in ao),tol=S[p][3],mytol_unused=0)
        ph[(t*100//N)//20][0]+=1
        if sp is not None:
            ph[(t*100//N)//20][1]+=1
            for p in elig:
                (Ch if p==sp else Ot)[0].append(F(p)) if False else None
            Ch['x'].append(F(sp))
            for p in elig:
                if p!=sp: Ot['x'].append(F(p))
        else:
            for p in elig: NS['x'].append(F(p))
for k in Ch['x'][0]:
    print('%-9s chosen %.2f  eligible-not-chosen(spread turns) %.2f  eligible(nospread turns) %.2f'%(k,st.mean(f[k] for f in Ch['x']),st.mean(f[k] for f in Ot['x']),st.mean(f[k] for f in NS['x'])))
print('spread rate by game progress quintile',{k:'%.2f'%(v[1]/v[0]) for k,v in sorted(ph.items())})
