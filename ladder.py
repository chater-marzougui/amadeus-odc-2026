import json,os,re,urllib.request,collections
API="https://www.codingame.com/api/v1";C="odc-2026-qualifications-moj684"
TOK=open(os.path.expanduser("~/.config/codingame/token")).read().strip()
def get(p,raw=False):
    r=urllib.request.urlopen(urllib.request.Request(API+p,headers={"Authorization":"Bearer "+TOK}),timeout=60).read().decode()
    return r if raw else json.loads(r)
bs=[];before=None
while True:
    d=get(f"/challenges/{C}/battles?limit=100"+(f"&before={before}" if before else ""))
    bs+=d["battles"]; before=d.get("next_before")
    if not before: break
done=[b for b in bs if b["done"]]
print("battles",len(bs),"done",len(done))
rows=[]
for b in done:
    fn=f"ladder/{b['game_id']}.txt"
    if not os.path.exists(fn):
        try: open(fn,"w",encoding="utf-8").write(get(f"/games/{b['game_id']}",raw=True))
        except Exception as e: continue
    log=open(fn,encoding="utf-8").read()
    me=[p for p in b["players"] if p["agent_id"]==6964342][0]; opp=[p for p in b["players"] if p["agent_id"]!=6964342][0]
    sc=re.search(r"scores: (.*)",log); nums=dict(re.findall(r"(\d)=(-?\d+)",sc.group(1))) if sc else {}
    P=re.search(r"\n(\d+) (\d+)\n",log)
    to="timeout" in log.lower() or "in due time" in log
    mi=str(b["players"].index(me)) if False else None
    m2=re.search(r"^\s*(\d) Raisin Menthe",log,re.M); mi=m2.group(1) if m2 else None
    rows.append((me.get("position")==0, nums.get(mi) if mi else None, nums.get(str(1-int(mi))) if mi else None, opp["nickname"], to, len(log)))
w=sum(r[0] for r in rows); print("won",w,"of",len(rows))
print("timeouts",sum(1 for r in rows if r[4]))
for r in rows[:60]: print(r)
