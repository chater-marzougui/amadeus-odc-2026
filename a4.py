exec(open("load.py").read())
import statistics as st
pat=collections.Counter();cat=collections.defaultdict(collections.Counter);flip=collections.Counter()
tolx=collections.defaultdict(list);rows=[]
def status(o,m):
    if o==0 and m==0:return 'neutral'
    if o>m: return 'own_safe' if o-m>=4 else 'own_thin'
    if o==m: return 'tie'
    return 'enemy_weak' if m-o<=5 else 'enemy_strong'
for name in ('logs','logs3'):
  for g in games(name):
    adj=g['adj'];N=min(len(g['S']),len(g['op']),len(g['me']))
    for t in range(N):
        S=g['S'][t];ao,sp=g['op'][t];am,_=g['me'][t]
        cnt=collections.Counter(ao);cm=collections.Counter(am)
        shape=tuple(sorted(cnt.values(),reverse=True));pat[shape]+=1
        phase='early' if t<10 else ('end' if t>=N-5 else 'mid')
        for p,k in cnt.items():
            o,m=S[p][2],S[p][0]
            s=status(o,m);big='main' if k==max(cnt.values()) else 'minor'
            cat[(phase,k>=4)][s]+=1
            o2=o+k;m2=m+cm.get(p,0)
            wasown=o>m;nowown=o2>m2
            flip[(phase,'gain' if (not wasown and nowown) else 'lose?' if (wasown and not nowown) else 'keep_own' if nowown else 'still_not')]+=1
            # defence necessity: would own planet flip without it
            if wasown and nowown and not (o+0>m2): flip[(phase,'defended')]+=1
            # frontier: any neighbour with enemy>own or neutral
            nb=adj[p];fr=sum(1 for q in nb if S[q][0]>S[q][2]);neu=sum(1 for q in nb if S[q][0]==0 and S[q][2]==0)
            rows.append((phase,k,s,S[p][3],fr,neu,len(nb)))
print(pat.most_common(10),sum(pat.values()))
for k,v in sorted(cat.items()): print(k,dict(v),sum(v.values()))
for k,v in sorted(flip.items()): print(k,v)
for ph in ('early','mid','end'):
    R=[r for r in rows if r[0]==ph];print(ph,len(R),'tol of targets avg %.2f'%st.mean(r[3] for r in R),'tol dist',sorted(collections.Counter(r[3] for r in R).items()),'own enemy-neigh>0 %.2f'%(sum(r[4]>0 for r in R)/len(R)),'neutral-neigh>0 %.2f'%(sum(r[5]>0 for r in R)/len(R)))
