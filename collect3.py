import sys,json
exec(open('cgbatch.py').read().split("def main")[0])
code=open('submission_dbg.cpp',encoding='utf-8').read()
st,d,_=call("GET",f"/challenges/{C}/opponents")
opps=d["opponents"]
for rk in range(int(sys.argv[1]),int(sys.argv[2])+1):
    for g in range(int(sys.argv[3])):
        r=run(code,opps[rk-1]["agent_id"])
        open(f"logs3/r{rk}_g{g}.txt","w",encoding="utf-8").write(r.get("log",""))
        print(rk,g,flush=True)
