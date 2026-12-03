import re,glob,collections
exec(open('analyze.py').read().split("stats=")[0])
res=collections.defaultdict(collections.Counter); ex=[]
for fn in sorted(glob.glob('logs/*.txt')):
    rk=re.search(r'r(\d+)_',fn).group(1)
    frames,sc=parse(fn)
    adj=collections.defaultdict(list); n=None
    states=[]; cur=None
    for f in frames:
        if f['agent']=='0':
            e=f['err']
            for ln in e:
                p=ln.split()
                if not p: continue
                if p[0]=='INIT': n=int(p[1])
                elif p[0]=='E': a,b=int(p[1]),int(p[2]); adj[a].append(b); adj[b].append(a)
                elif p[0]=='T': cur=[]; states.append(cur)
                elif p[0]=='S' and cur is not None: cur.append(tuple(map(int,p[1:5])))
    opp=[f for f in frames if f['agent']=='1']
    for t,f in enumerate(opp):
        if t>=len(states) or len(f['out'])<6 or len(states[t])!=n: continue
        S=states[t]   # (myU,myTol,opU,opTol)
        sp=f['out'][5]; pl=[int(x) for x in f['out'][:5]]
        elig=[i for i in range(n) if S[i][2]>=5]
        c=res[rk]
        c['turns']+=1
        # after placement units
        pu=[S[i][2] for i in range(n)]
        for x in pl: pu[x]+=1
        elig2=[i for i in range(n) if pu[i]>=5]
        if elig: c['elig_pre']+=1
        if sp!='NONE':
            p=int(sp); c['spread']+=1
            if S[p][2]>=5: c['spread_pre_ok']+=1
            elif pu[p]>=5: c['spread_needs_placement']+=1
            deg=len(adj[p]); c['deg_sum']+=deg
            if deg>=6: c['deg>=6']+=1
            if deg<=3: c['deg<=3']+=1
            neu=sum(1 for q in adj[p] if S[q][0]==0 and S[q][2]==0); c['neutral_nb']+=neu
            c['enemy_nb']+=sum(1 for q in adj[p] if S[q][0]>S[q][2])
            c['own_nb']+=sum(1 for q in adj[p] if S[q][2]>S[q][0])
            # was it the max degree among eligible?
            if elig2 and deg==max(len(adj[i]) for i in elig2): c['maxdeg']+=1
            if t<=3: ex.append((rk,t,p,deg,S[p][2],pl))
        else:
            if elig2: c['nospread_but_elig']+=1
for rk,c in sorted(res.items()):
    s=max(c['spread'],1)
    print(rk,dict(c),'avgdeg=%.1f'%(c['deg_sum']/s),'neutral/spread=%.1f'%(c['neutral_nb']/s))
print(ex[:12])
