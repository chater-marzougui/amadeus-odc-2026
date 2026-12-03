exec(open("load.py").read())
import statistics as st
def bfs(adj,src):
    d=[99]*len(adj);q=list(src)
    for s in q:d[s]=0
    for u in q:
        for v in adj[u]:
            if d[v]==99:d[v]=d[u]+1;q.append(v)
    return d
chT=[];alT=[];flipch=[];flipal=[]
tl=collections.defaultdict(lambda:collections.defaultdict(list))
for name in ('logs','logs3'):
  for g in games(name):
    adj=g['adj'];N=min(len(g['S']),len(g['op']),len(g['me']))
    for t in range(N):
        S=g['S'][t];ao,sp=g['op'][t];cnt=collections.Counter(ao)
        d=bfs(adj,[i for i in range(len(adj)) if S[i][2]>0])
        cand=[p for p in range(len(adj)) if d[p]<=1 and S[p][3]>0]
        for p in cnt:
            chT.append(S[p][3])
        alT+= [S[p][3] for p in cand]
        # flip candidates with need<=5
        fc=[p for p in cand if S[p][2]<=S[p][0] and S[p][0]-S[p][2]+1<=5]
        flipal+=[S[p][3] for p in fc]
        flipch+=[S[p][3] for p in cnt if p in fc]
        for side,nm in ((2,'op'),(0,'me')):
            tl[nm][t*10//N].append(sum(S[p][side+1] for p in range(len(adj)))/len(adj))
        # zero-tol planets that opp holds
print('chosen tol mean %.2f vs candidates(dist<=1,tol>0) %.2f ; flippable chosen %.2f vs flippable cands %.2f'%(st.mean(chT),st.mean(alT),st.mean(flipch),st.mean(flipal)))
print('tol dist chosen',sorted(collections.Counter(chT).items()));print('tol dist cands',sorted(collections.Counter(alT).items()))
print('avg tol per planet by decile  op',['%.2f'%st.mean(v) for k,v in sorted(tl['op'].items())])
print('                              me',['%.2f'%st.mean(v) for k,v in sorted(tl['me'].items())])
# planets lost tol0: fraction of own planets with tol 0 at last turn
for side,nm in ((2,'op'),(0,'me')):
    z=[];tot=[]
    for g in games('logs')+games('logs3'):
        S=g['S'][-1]; z.append(sum(1 for s in S if s[side+1]==0)/len(S))
    print(nm,'frac planets tol0 at last turn %.2f'%st.mean(z))
