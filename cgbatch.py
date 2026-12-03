import json, os, sys, time, urllib.request, urllib.error, re
API = "https://www.codingame.com/api/v1"
C = "odc-2026-qualifications-moj684"
TOK = open(os.path.expanduser("~/.config/codingame/token")).read().strip()
def call(method, path, body=None):
    req = urllib.request.Request(API + path, method=method, data=json.dumps(body).encode() if body is not None else None,
                                 headers={"Authorization": "Bearer " + TOK, "Content-Type": "application/json"})
    try:
        with urllib.request.urlopen(req, timeout=120) as r:
            return r.status, json.loads(r.read().decode() or "{}"), r.headers
    except urllib.error.HTTPError as e:
        try: b = json.loads(e.read().decode())
        except Exception: b = {}
        return e.code, b, e.headers
def run(code, opp, lang="C++"):
    while True:
        st, d, h = call("POST", f"/challenges/{C}/test-games?wait=30", {"language": lang, "code": code, "opponents": [opp]})
        if st == 429 or st == 409:
            time.sleep(int(h.get("Retry-After", 5)) + 1); continue
        break
    tid = d.get("test_game_id")
    while d.get("status") not in ("done", "failed") and tid:
        st, d, h = call("GET", f"/test-games/{tid}?wait=30")
    return d
def parse(d):
    log = d.get("log", "") or ""
    if d.get("status") == "failed" or not log: return None, d.get("hint", "") or d.get("status")
    me = 0
    m = re.search(r"^\s*(\d) .*\(me", log, re.M)
    if m: me = int(m.group(1))
    sc = re.search(r"scores: (.*)", log)
    rk = re.search(r"ranking.*: ([\d ]+)", log)
    err = "timed out" if "in time" in log or "timeout" in log.lower() else ""
    win = None
    if rk:
        order = rk.group(1).split()
        win = (order[0] == str(me))
        if sc:
            nums = re.findall(r"(\d)=(-?\d+)", sc.group(1)); s = {a: int(b) for a, b in nums}
            if s.get(str(me)) == s.get(str(1 - me)): win = 0.5
    return win, (sc.group(1) if sc else "") + (" " + err if err else "")
def main():
    files = sys.argv[1].split(",")
    ngames = int(sys.argv[2]); nopp = int(sys.argv[3])
    st, d, _ = call("GET", f"/challenges/{C}/opponents")
    opps = [o["agent_id"] for o in d["opponents"][:nopp]]
    out = open("cgbatch_results.jsonl", "a")
    for f in files:
        code = open(f, encoding="utf-8").read()
        tot = 0; n = 0; fails = 0
        for oi in range(len(opps)):
            res = []
            def cur():
                st2, d2, _ = call("GET", f"/challenges/{C}/opponents")
                return d2["opponents"][oi]["agent_id"]
            opp = cur()
            for g in range(ngames):
                for attempt in range(4):
                    r = run(code, opp); w, info = parse(r)
                    if w is not None: break
                    opp = cur()
                    out.write(json.dumps({"file": f, "opp": opp, "fail": info, "status": r.get("status"), "attempt": attempt}) + "\n"); out.flush()
                    time.sleep(8)
                if w is None: fails += 1; res.append("F"); continue
                tot += w; n += 1; res.append({1: "W", 0.5: "D", 0: "L", True: "W", False: "L"}[w])
                out.write(json.dumps({"file": f, "opp_rank": oi + 1, "opp": opp, "win": w, "info": info}) + "\n"); out.flush()
            print(f"{f} vs rank{oi+1}: {''.join(res)}", flush=True)
        print(f"== {f}: {tot}/{n} = {100*tot/max(n,1):.1f}%  failed={fails}", flush=True)
main()
