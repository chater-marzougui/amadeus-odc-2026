exec(open("load.py").read())
for name in ('logs','logs3'):
  for ac,side in (('op',2),('me',0)):
    C=collections.Counter()
    for g in games(name):
        adj=g['adj'];S=g['S'][0];st_=[i for i in range(len(adj)) if S[i][side]>0][0]
        ao,sp=g[ac][0];tg=ao[0] if len(set(ao))==1 else None
        key=('target=start' if tg==st_ else 'target=nbr' if tg in adj[st_] else 'split' if tg is None else 'other',
             'nospread' if sp is None else 'sp=start' if sp==st_ else 'sp=target' if sp==tg else 'sp=other')
        C[key]+=1
        # degree of start vs target
    print(name,ac,dict(C))
