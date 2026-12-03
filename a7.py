exec(open("load.py").read())
import statistics as st
hits=collections.Counter();uniq=collections.Counter();tot=0
feats=[]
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
        def sc(p):
            c=0;thin=0;own=0;rem=o[p]-5
            for q in adj[p]:
                if o[q]<=m2[q] and o[q]+1>m2[q]:c+=1
                if o[q]>m2[q] and o[q]-m2[q]<=1 : thin+=1   # own but margin<=1 -> reinforcement matter
                if o[q]>m2[q]: own+=1
            # selfloss: planet p itself loses control after spread?
            lose=1 if (o[p]>m2[p] and rem<=m2[p]) else 0
            return dict(claim=c,thin=thin,own=own,deg=len(adj[p]),lose=lose,rem=rem)
        F={p:sc(p) for p in elig}
        if sp is None:
            feats.append((0,max(f['claim'] for f in F.values()),max(f['thin'] for f in F.values()),t,N)); continue
        tot+=1;f=F[sp]
        feats.append((1,f['claim'],f['thin'],t,N))
        for key,fn in (('claim',lambda f:f['claim']),('claim+thin',lambda f:f['claim']+f['thin']),('deg',lambda f:f['deg']),('claim*2+thin+deg*.1',lambda f:2*f['claim']+f['thin']+.1*f['deg']),('rem',lambda f:f['rem']),('-lose',lambda f:-f['lose'])):
            mx=max(fn(x) for x in F.values())
            if fn(f)==mx:
                hits[key]+=1
                if sum(1 for x in F.values() if fn(x)==mx)==1: uniq[key]+=1
        hits['lose_self']+=f['lose']
        hits['n_elig_avg']+=len(elig)
print(tot,dict(hits),dict(uniq))
# spread vs not by claim and thin
for lab,fl in (('spread',[f for f in feats if f[0]==1]),('none',[f for f in feats if f[0]==0])):
    print(lab,len(fl),'avg claim %.2f thin %.2f'%(st.mean(f[1] for f in fl),st.mean(f[2] for f in fl)),'zero(claim,thin) %.2f'%(sum(1 for f in fl if f[1]==0 and f[2]==0)/len(fl)))
