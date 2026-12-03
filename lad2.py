import re,glob,collections
def moves(log):
    fr=re.split(r"\nframe \d+",log); out={0:[],1:[]}
    for f in fr:
        m=re.match(r" agent (\d)\n\s*stdout: (.*?)(?:\n\s*stderr|\Z)",f,re.S)
        if not m: continue
        toks=m.group(2).split()
        if len(toks)>=6: out[int(m.group(1))].append(toks[:6])
    return out
agg=collections.defaultdict(lambda: collections.Counter())
for fn in glob.glob("ladder/*.txt"):
    log=open(fn,encoding="utf-8",errors="replace").read()
    m=re.search(r"^\s*(\d) Raisin Menthe",log,re.M)
    sc=re.search(r"scores: 0=(-?\d+) 1=(-?\d+)",log)
    if not m or not sc: continue
    me=int(m.group(1)); s=[int(sc.group(1)),int(sc.group(2))]
    res="W" if s[me]>s[1-me] else ("L" if s[me]<s[1-me] else "D")
    if res=="L" and s[me]*3<s[1-me]: res="BLOWOUT"
    mv=moves(log)
    for who,tag in ((me,"us"),(1-me,"them")):
        for t,a in enumerate(mv[who]):
            ph="early" if t<8 else "late"
            agg[(res,tag,ph)]["turns"]+=1
            agg[(res,tag,ph)]["distinct"]+=len(set(a[:5]))
            agg[(res,tag,ph)]["spread"]+=a[5]!="NONE"
            agg[(res,tag,ph)]["selfsp"]+=a[5]!="NONE" and a[5] in a[:5]
for k in sorted(agg):
    c=agg[k];n=c["turns"]
    print(k, "turns",n, "distinct %.2f"%(c["distinct"]/n), "spread %.2f"%(c["spread"]/n), "selfspread %.2f"%(c["selfsp"]/n))
