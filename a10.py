exec(open("load.py").read())
import statistics as st
R=collections.defaultdict(list)
for name in ('logs','logs3'):
  for g in games(name):
    adj=g['adj'];n=len(adj);N=min(len(g['S']),len(g['op']),len(g['me']))
    if len(g['S'])<n: continue
    for t in range(N-6,N):
        off=t-N
        S=g['S'][t]
        for side,ac,oth in ((2,'op',0),(0,'me',2)):
            ao,sp=g[ac][t];am,spm=g['me' if ac=='op' else 'op'][t]
            o=[s[side] for s in S];m=[s[oth] for s in S]
            cnt=collections.Counter(ao)
            for x in ao:o[x]+=1
            for x in am:m[x]+=1
            gain=sum(1 for p,k in cnt.items() if S[p][side]<=S[p][oth] and o[p]>m[p])
            R[(ac,off)].append((sp is not None,len(cnt),gain,sum(1 for p in range(n) if S[p][side]>S[p][oth]),
              sum(1 for p,k in cnt.items() if S[p][side]>S[p][oth]) ))
for ac in('op','me'):
    print(ac,'off spreadRate distinct gains/turn planetsHeldBefore targetsAlreadyOwned')
    for off in range(-6,0):
        L=R[(ac,off)];print(off,len(L),'%.2f %.2f %.2f %.1f %.2f'%tuple(st.mean(x[i] for x in L) for i in range(5)))
