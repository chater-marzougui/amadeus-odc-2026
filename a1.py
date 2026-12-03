exec(open("load.py").read())
import statistics as st
def bfs(adj,src):
    d=[99]*len(adj);q=list(src)
    for s in q:d[s]=0
    for u in q:
        for v in adj[u]:
            if d[v]==99:d[v]=d[u]+1;q.append(v)
    return d
def own(S,i,side): # side 2 = opp,0 = me
    a,b=(S[i][2],S[i][0]) if side==2 else (S[i][0],S[i][2]); return a>b
def planets(S,side): return sum(own(S,i,side) for i in range(len(S)))
for name in ('logs','logs3'):
    G=games(name)
    print('=====',name,len(G))
    res=[]
    for g in G:
        sc=g['sc'];m=re.findall(r'(\d)=(-?\d+)',sc);res.append((int(m[0][1]),int(m[1][1])))
    print('scores me/opp',res, 'wins',sum(a>b for a,b in res),'losses',sum(a<b for a,b in res))
    # opening 0-8 per turn
    for side,ac in ((2,'op'),(0,'me')):
        print('--',ac)
        rows=collections.defaultdict(list)
        for g in G:
            adj=g['adj'];S=g['S']
            for t in range(min(12,len(S))):
                
                if t>=len(g[ac]) or t>=len(S): continue
                st_=S[t];a,sp=g[ac][t]
                src=[i for i in range(len(adj)) if st_[i][side]>0]
                d=bfs(adj,src)
                rows[t].append((planets(st_,side),planets(st_,2-side),sum(d[x]for x in a)/5,len(set(a)),1 if sp is not None else 0,st.mean(len(adj[x]) for x in set(a)),sum(1 for x in set(a) if d[x]==0)/len(set(a))))
        print('t own opp_own distAvg distinctTargets spreadRate avgDeg fracAlreadyHeld')
        for t in range(12): print(t,' '.join('%.2f'%st.mean(r[k] for r in rows[t]) for k in range(7)))
