exec(open("load.py").read())
import statistics as st
for name in ('logs','logs3'):
    G=games(name);print('=====',name)
    gap=collections.defaultdict(list);gm=collections.defaultdict(list);go=collections.defaultdict(list)
    M=collections.defaultdict(lambda:collections.defaultdict(list))
    for g in G:
        adj=g['adj'];n=len(adj);N=min(len(g['S']),len(g['op']),len(g['me']))
        for t in range(N):
            S=g['S'][t];b=t*10//N
            mp=sum(s[0]>s[2] for s in S);op=sum(s[2]>s[0] for s in S)
            gap[b].append(mp-op);gm[b].append(mp);go[b].append(op)
        for ac,side,oth in(('me',0,2),('op',2,0)):
            prev=None
            for t in range(N):
                S=g['S'][t];ao,sp=g[ac][t];am,spm=g['op' if ac=='me' else 'me'][t]
                cnt=collections.Counter(ao)
                M[ac]['repeat'].append(1 if prev==(tuple(sorted(ao)),sp) else 0);prev=(tuple(sorted(ao)),sp)
                o=[s[side] for s in S];m=[s[oth] for s in S]
                for x in ao:o[x]+=1
                for x in am:m[x]+=1
                M[ac]['gain'].append(sum(1 for p in cnt if S[p][side]<=S[p][oth] and o[p]>m[p]))
                M[ac]['wastedOnSafe'].append(sum(k for p,k in cnt.items() if S[p][side]-S[p][oth]>=4))
                M[ac]['alreadyOwnedTargets'].append(sum(1 for p in cnt if S[p][side]>S[p][oth])/len(cnt))
                M[ac]['stack5'].append(1 if len(cnt)==1 else 0)
                if sp is not None:
                    mm=m[:]
                    sm=g['op' if ac=='me' else 'me'][t][1]
                    if sm is not None:
                        for q in adj[sm]:mm[q]+=1
                    c=sum(1 for q in adj[sp] if o[q]<=mm[q] and o[q]+1>mm[q])
                    M[ac]['spreadClaim'].append(c);M[ac]['spreadClaim0'].append(1 if c==0 else 0)
                    M[ac]['spreadSelfLoss'].append(1 if (o[sp]>mm[sp] and o[sp]-5<=mm[sp]) else 0)
                    M[ac]['spreadDeg'].append(len(adj[sp]))
                M[ac]['spread'].append(1 if sp is not None else 0)
    print('decile me opp gap:',' '.join('%d:%.1f/%.1f'%(b,st.mean(gm[b]),st.mean(go[b])) for b in range(10)))
    for ac in('me','op'): print(ac,{k:round(st.mean(v),2) for k,v in M[ac].items()})
