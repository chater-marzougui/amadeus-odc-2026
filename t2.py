exec(open("load.py").read())
import sys
g=load(sys.argv[1]);adj=g['adj'];print(g['sc'],len(adj),'deg',[len(a) for a in adj])
for t in range(int(sys.argv[2]),int(sys.argv[3])):
    S=g['S'][t]
    ow=sum(1 for s in S if s[2]>s[0]);mw=sum(1 for s in S if s[0]>s[2])
    o=g['op'][t];m=g['me'][t]
    print(t,'own op/me',ow,mw,'OP',dict(collections.Counter(o[0])),'sp',o[1],'| ME',dict(collections.Counter(m[0])),'sp',m[1], 'opU',sum(s[2] for s in S),'myU',sum(s[0] for s in S))
