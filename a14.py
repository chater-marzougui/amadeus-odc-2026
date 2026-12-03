exec(open("load.py").read())
import statistics as st
for name in ('logs','logs3'):
    print('==',name)
    for ac,side in (('op',2),('me',0)):
        C=collections.Counter();degs=[];first=[];sdeg=[]
        for g in games(name):
            adj=g['adj'];S=g['S'];start=[i for i in range(len(adj)) if S[0][i][side]>0][0]
            ao,sp=g[ac][0]
            C['t0_all5_on_start']+= (set(ao)=={start})
            C['t0_spread_from_start']+= sp==start
            C['t0_target_deg_is_max_nb']+= 0
            degs.append(len(adj[start]))
            sps=[t for t in range(min(len(g[ac]),len(S))) if g[ac][t][1] is not None]
            first.append(sps[0] if sps else 99)
            C['spread_in_t0-2']+=len([t for t in sps if t<3])
            C['spread_in_t0-8']+=len([t for t in sps if t<9])
            C['games']+=1
            # t1 pattern
            if len(g[ac])>1:
                a1,s1=g[ac][1];C['t1_spread']+=s1 is not None;C['t1_distinct%d'%len(set(a1))]+=1
        print(ac,dict(C),'startdeg %.1f'%st.mean(degs),'first spread turn median',st.median(first))
