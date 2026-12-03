exec(open("load.py").read())
import statistics as st
D=collections.defaultdict(lambda:collections.defaultdict(list))
for name in ('logs','logs3'):
  for g in games(name):
    adj=g['adj'];n=len(adj);N=min(len(g['S']),len(g['op']),len(g['me']))
    for t in range(N):
        S=g['S'][t];b=min(t*5//N,4)
        for nm,side,oth in (('me',0,2),('op',2,0)):
            tot=sum(s[side] for s in S) or 1
            dead=sum(s[side] for s in S if s[side]<=s[oth])  # units on non-controlled planets
            ctl=[1 if s[side]>s[oth] else -1 if s[oth]>s[side] else 0 for s in S]
            hold=[i for i in range(n) if S[i][side]>0]
            att=sum(1 for i in hold if sum(1 for q in adj[i] if ctl[q]==-1)>sum(1 for q in adj[i] if ctl[q]==1))
            D[nm]['deadfrac'+str(b)].append(dead/tot);D[nm]['attfrac'+str(b)].append(att/max(1,len(hold)))
            # planets controlled with 'isolated' (>=1 enemy nb & 0 own nb)
for nm in('me','op'):
    print(nm,'units on lost/tied planets frac by quintile',['%.2f'%st.mean(D[nm]['deadfrac%d'%b]) for b in range(5)])
    print(nm,'frac unit-holding planets attrited',['%.2f'%st.mean(D[nm]['attfrac%d'%b]) for b in range(5)])
