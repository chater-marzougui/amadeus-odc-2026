import re,glob,sys,collections
def parse(fn):
    L=open(fn,encoding='utf-8').read().split('\n')
    frames=[];cur=None
    for ln in L:
        m=re.match(r'frame (\d+)(?: agent (\d))?',ln)
        if m: cur={'agent':m.group(2),'out':[],'err':[]};frames.append(cur);continue
        if cur is None: continue
        if ln.startswith('  stdout:'): cur['out'].append(ln[len('  stdout:'):].strip()); cur['mode']='o'
        elif ln.startswith('  stderr:'): cur['err'].append(ln[len('  stderr:'):].strip()); cur['mode']='e'
        elif ln.startswith('      ') and cur.get('mode')=='o': cur['out'].append(ln.strip())
        elif ln.startswith('      ') and cur.get('mode')=='e': cur['err'].append(ln.strip())
    sc=re.search(r'scores: (.*)',open(fn,encoding='utf-8').read())
    return frames, (sc.group(1) if sc else '')
stats=collections.defaultdict(lambda: collections.Counter())
for fn in sorted(glob.glob('logs/*.txt')):
    rk=re.search(r'r(\d+)_',fn).group(1)
    frames,sc=parse(fn)
    opp=[f for f in frames if f['agent']=='1']
    me=[f for f in frames if f['agent']=='0']
    for who,fl in (('opp',opp),('me',me)):
        for f in fl:
            o=f['out']
            if len(o)<6: stats[(rk,who)]['bad']+=1; continue
            pl=o[:5]; sp=o[5]
            stats[(rk,who)]['turns']+=1
            stats[(rk,who)]['distinct%d'%len(set(pl))]+=1
            if sp!='NONE': stats[(rk,who)]['spread']+=1
    print(fn,sc,len(opp),len(me))
for k,v in sorted(stats.items()): print(k,dict(v))
