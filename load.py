import re,glob,collections
exec(open('analyze.py').read().split("stats=")[0])
def load(fn):
    frames,sc=parse(fn); adj=None;states=[];cur=None
    for f in frames:
        if f['agent']=='0':
            for ln in f['err']:
                p=ln.split()
                if p and p[0]=='INIT': n=int(p[1]);adj=[[] for _ in range(n)]
                elif p and p[0]=='E': a,b=int(p[1]),int(p[2]);adj[a].append(b);adj[b].append(a)
                elif p and p[0]=='T': cur=[];states.append(cur)
                elif p and p[0]=='S' and cur is not None: cur.append(tuple(map(int,p[1:5])))
    def acts(ag):
        r=[]
        for f in frames:
            if f['agent']==ag and len(f['out'])>=6:
                o=f['out'];r.append(([int(x) for x in o[:5]], None if o[5]=='NONE' else int(o[5])))
        return r
    return dict(adj=adj,S=states,me=acts('0'),op=acts('1'),sc=sc,fn=fn)
def games(d): return [load(f) for f in sorted(glob.glob(d+'/*.txt'))]
