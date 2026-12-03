exec(open("load.py").read())
import statistics as st
def info(g,t,side='op'):
    adj=g['adj'];S=g['S'][t];n=len(adj)
    o=[s[2] for s in S];m=[s[0] for s in S]
    ao,sp=g['op'][t];am,spm=g['me'][t]
    for x in ao:o[x]+=1
    for x in am:m[x]+=1
    return adj,S,o,m,ao,sp,am,spm
def claim(adj,o,m,p,mspread=None):
    # number of neighbours that become opp-controlled due to p's spread (given my spread too)
    m2=m[:]
    if mspread is not None:
        for q in adj[mspread]:m2[q]+=1
    c=0;neu=0;own=0;en=0;tie=0
    for q in adj[p]:
        if o[q]==0 and m[q]==0:neu+=1
        elif o[q]>m[q]:own+=1
        elif m[q]>o[q]:en+=1
        else:tie+=1
        if o[q]<=m2[q] and o[q]+1>m2[q]:c+=1
    return c,neu,own,en,tie
rows=[]
for name in ('logs','logs3'):
  for g in games(name):
    N=min(len(g['S']),len(g['op']),len(g['me']))
    for t in range(N):
        adj,S,o,m,ao,sp,am,spm=info(g,t)
        elig=[p for p in range(len(adj)) if o[p]>=5]
        best=max([(claim(adj,o,m,p,spm)[0],p) for p in elig],default=(0,-1))
        r=dict(t=t,n=len(adj),sp=sp,elig=len(elig),best=best[0],name=name,N=N)
        if sp is not None:
            c,neu,own,en,tie=claim(adj,o,m,sp,spm)
            r.update(deg=len(adj[sp]),claim=c,neu=neu,own=own,en=en,tie=tie,u_before=S[sp][2],u_after=o[sp],elig_ok=o[sp]>=5,
                     isbest=(c==best[0]),assigned_here=sp in ao)
        rows.append(r)
import pickle;pickle.dump(rows,open('rows.pkl','wb'))
for name in ('logs','logs3',None):
    R=[r for r in rows if name is None or r['name']==name]
    S_=[r for r in R if r['sp'] is not None];NS=[r for r in R if r['sp'] is None]
    print('==',name,'turns',len(R),'spread',len(S_),'rate %.2f'%(len(S_)/len(R)))
    print('spread invalid (units<5 after assign):',sum(1 for r in S_ if not r['elig_ok']))
    for lab,L in (('spread',S_),('nospread',NS)):
        print(lab,'elig planets avg %.2f'%st.mean(r['elig'] for r in L),'best claim avg %.2f'%st.mean(r['best'] for r in L), 'dist best', dict(sorted(collections.Counter(min(r['best'],6) for r in L).items())))
    print('P(spread | best claim=k):',{k:'%.2f(%d)'%(sum(1 for r in R if min(r['best'],6)==k and r['sp'] is not None)/max(1,sum(1 for r in R if min(r['best'],6)==k)),sum(1 for r in R if min(r['best'],6)==k)) for k in range(7)})
    print('P(spread | elig=0)',sum(1 for r in R if r['elig']==0 and r['sp'] is not None))
    for key in ('deg','claim','neu','own','en','tie','u_before','u_after'):
        print(key,'mean %.2f'%st.mean(r[key] for r in S_),collections.Counter(min(r[key],9) for r in S_).most_common(6))
    print('chosen is best-claim: %.2f'%(sum(r['isbest'] for r in S_)/len(S_)),'assigned onto spread planet this turn %.2f'%(sum(r['assigned_here'] for r in S_)/len(S_)))
    print('claim==0 spreads',sum(1 for r in S_ if r['claim']==0))
