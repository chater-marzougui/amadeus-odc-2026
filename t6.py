exec(open("load.py").read())
for ac,side in (('op',2),('me',0)):
  C=collections.Counter();D=[];M=[]
  for name in ('logs','logs3'):
    for g in games(name):
        adj=g['adj'];S=g['S'][0];st_=[i for i in range(len(adj)) if S[i][side]>0][0]
        ao,sp=g[ac][0]
        if len(set(ao))==1 and ao[0] in adj[st_]:
            nb=sorted(adj[st_],key=lambda q:-len(adj[q]))
            C['target is max-degree nbr (ties incl)']+= len(adj[ao[0]])==len(adj[nb[0]])
            C['n']+=1;D.append(len(adj[ao[0]]));M.append(len(adj[nb[0]]))
            # does target neighbours include enemy start? 
  print(ac,dict(C),'avg target deg %.2f max nbr deg %.2f'%(sum(D)/len(D),sum(M)/len(M)))
