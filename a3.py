exec(open("load.py").read())
for name in ('logs','logs3'):
  for g in games(name):
    S=g['S'][-1];n=len(S)
    print(g['fn'][-10:],g['sc'],'n',n,'turns',len(g['S']),'ctl me/op',sum(s[0]>s[2] for s in S),sum(s[2]>s[0] for s in S),'units',sum(s[0] for s in S),sum(s[2] for s in S),'edges',sum(len(a) for a in g['adj'])//2)
