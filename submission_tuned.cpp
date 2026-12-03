// Amadeus: core engine + bots (self-contained, no local includes)
#include <bits/stdc++.h>
using namespace std;
#define MAXN 90

struct Rng {
    uint64_t s;
    Rng(uint64_t x = 88172645463325252ULL) : s(x ? x : 1) { for (int i = 0; i < 4; i++) next(); }
    inline uint64_t next() { s ^= s << 13; s ^= s >> 7; s ^= s << 17; return s; }
    inline int r(int n) { return (int)(next() % (uint64_t)n); }
    inline double f() { return (next() >> 11) * (1.0 / 9007199254740992.0); }
};

struct Graph {
    int n = 0;
    vector<int> adj[MAXN];
    int dist[MAXN][MAXN];
    int st[2] = {0, 0};
    bool has(int a, int b) const { for (int x : adj[a]) if (x == b) return true; return false; }
    void addEdge(int a, int b) {
        if (a == b || has(a, b)) return;
        adj[a].push_back(b); adj[b].push_back(a);
    }
    int edges() const { int e = 0; for (int i = 0; i < n; i++) e += adj[i].size(); return e / 2; }
    void finalize() {
        for (int s = 0; s < n; s++) {
            for (int i = 0; i < n; i++) dist[s][i] = 1000000;
            int q[MAXN], h = 0, t = 0; q[t++] = s; dist[s][s] = 0;
            while (h < t) { int x = q[h++]; for (int y : adj[x]) if (dist[s][y] > dist[s][x] + 1) { dist[s][y] = dist[s][x] + 1; q[t++] = y; } }
        }
    }
};

struct Act {
    int p[5];
    int sp;
    Act() { for (int i = 0; i < 5; i++) p[i] = -1; sp = -1; }
};

struct State {
    short u[2][MAXN];
    signed char tol[2][MAXN];
    int turn;
};

static void initState(const Graph& g, State& s) {
    memset(&s, 0, sizeof(s));
    for (int p = 0; p < 2; p++) for (int i = 0; i < g.n; i++) s.tol[p][i] = 5;
    s.u[0][g.st[0]] = 5; s.tol[0][g.st[0]] = 4;
    s.u[1][g.st[1]] = 5; s.tol[1][g.st[1]] = 4;
    s.turn = 0;
}

static inline bool canReach(const Graph& g, const State& s, int p, int i) {
    if (s.tol[p][i] <= 0) return false;
    if (s.u[p][i] > 0) return true;
    int o = 1 - p;
    for (int nb : g.adj[i]) if (s.u[p][nb] > s.u[o][nb]) return true;
    return false;
}

// no validation; p<0 slots ignored
static void stepFast(const Graph& g, State& s, const Act& a0, const Act& a1) {
    const Act* a[2] = {&a0, &a1};
    for (int p = 0; p < 2; p++) {
        const Act& A = *a[p];
        for (int i = 0; i < 5; i++) {
            int n = A.p[i];
            if (n < 0) continue;
            s.u[p][n]++;
            bool seen = false;
            for (int j = 0; j < i; j++) if (A.p[j] == n) { seen = true; break; }
            if (!seen && s.tol[p][n] > 0) s.tol[p][n]--;
        }
        if (A.sp >= 0) {
            s.u[p][A.sp] -= 5;
            for (int nb : g.adj[A.sp]) s.u[p][nb]++;
        }
    }
    signed char own[MAXN];
    for (int i = 0; i < g.n; i++) own[i] = s.u[0][i] > s.u[1][i] ? 1 : (s.u[0][i] < s.u[1][i] ? -1 : 0);
    for (int i = 0; i < g.n; i++) {
        int sum = 0;
        for (int nb : g.adj[i]) sum += own[nb];
        if (s.u[1][i] > 0 && sum > 0) s.u[1][i]--;
        if (s.u[0][i] > 0 && sum < 0) s.u[0][i]--;
    }
    s.turn++;
}

// validation against the pre-step state; returns number of ignored/invalid entries
static int sanitize(const Graph& g, const State& s, int p, Act& A) {
    int bad = 0;
    for (int i = 0; i < 5; i++) {
        if (A.p[i] < 0 || A.p[i] >= g.n || !canReach(g, s, p, A.p[i])) { A.p[i] = -1; bad++; }
    }
    if (A.sp >= 0 && (A.sp >= g.n || s.u[p][A.sp] < 5)) { A.sp = -1; bad++; }
    return bad;
}

static void count(const Graph& g, const State& s, int& c0, int& c1) {
    c0 = c1 = 0;
    for (int i = 0; i < g.n; i++) { if (s.u[0][i] > s.u[1][i]) c0++; else if (s.u[0][i] < s.u[1][i]) c1++; }
}

// ---------------------------------------------------------------------------------
// Evaluation
// ---------------------------------------------------------------------------------
struct W {
    double own = 100;       // per planet owned diff
    double margin = 6;      // per unit of clipped margin
    double cap = 4;         // margin clip
    double danger = 30;     // my planet that the opponent can flip next turn
    double opp = 20;        // opp planet I can flip next turn
    double vor = 8;         // voronoi
    double tolw = 2;        // tolerance on my present planets
    double distinct = 12;   // per distinct target planet
    double lowtol = 15;     // extra penalty for targeting low tolerance planets
    double press = 0;       // future kill pressure
    double units = 0;       // total unit difference
    double pot = 0;         // tolerance-potential smooth ownership
    double k = 0.3;         // weight of tolerance potential difference
    double c = 4;           // smoothing
};

static double evalState(const Graph& g, const State& s, int me, const W& w) {
    int op = 1 - me, N = g.n;
    int myP = 0, opP = 0;
    for (int i = 0; i < N; i++) { int d = s.u[me][i] - s.u[op][i]; if (d > 0) myP++; else if (d < 0) opP++; }
    int tm = 0, to = 0;
    for (int i = 0; i < N; i++) { tm += s.u[me][i]; to += s.u[op][i]; }
    if (tm == 0) return -1e9;
    // (units term added below)
    if (to == 0) return 1e9;
    if (myP == N) return 1e8;
    if (opP == N) return -1e8;
    int rem = N - s.turn;
    if (rem <= 0) return (myP > opP ? 1e6 : (myP < opP ? -1e6 : 0)) + (myP - opP);
    double f = w.own * (myP - opP) + w.units * (tm - to);
    double fut = rem >= 6 ? 1.0 : rem / 6.0;
    double m = 0;
    int dm[MAXN], dopp[MAXN], q[MAXN];
    int qh = 0, qt = 0;
    for (int i = 0; i < N; i++) { dm[i] = dopp[i] = 1000; }
    for (int i = 0; i < N; i++) {
        int d = s.u[me][i] - s.u[op][i];
        double dd = d > w.cap ? w.cap : (d < -w.cap ? -w.cap : d);
        m += dd;
        if (d > 0) { dm[i] = 0; q[qt++] = i; }
    }
    f += w.margin * m;
    while (qh < qt) { int x = q[qh++]; for (int y : g.adj[x]) if (dm[y] > dm[x] + 1) { dm[y] = dm[x] + 1; q[qt++] = y; } }
    qh = qt = 0;
    for (int i = 0; i < N; i++) if (s.u[me][i] - s.u[op][i] < 0) { dopp[i] = 0; q[qt++] = i; }
    while (qh < qt) { int x = q[qh++]; for (int y : g.adj[x]) if (dopp[y] > dopp[x] + 1) { dopp[y] = dopp[x] + 1; q[qt++] = y; } }
    int vor = 0;
    for (int i = 0; i < N; i++) { if (dm[i] < dopp[i]) vor++; else if (dm[i] > dopp[i]) vor--; }
    f += w.vor * vor * fut;
    // flip threats (next turn; opponent/me can add <= 5 to one planet)
    double thr = 0;
    for (int i = 0; i < N; i++) {
        int d = s.u[me][i] - s.u[op][i];
        if (d > 0 && d <= 5) { if (canReach(g, s, op, i)) thr -= w.danger * (6 - d) / 5.0; }
        else if (d <= 0 && d >= -5) { if (canReach(g, s, me, i)) thr += w.opp * (6 + d) / 5.0; }
    }
    f += thr * fut;
    if (w.pot != 0) {
        double acc = 0;
        for (int i = 0; i < N; i++) {
            double Pm = 0, Po = 0;
            if (s.tol[me][i] > 0) { Pm = 5.0 * s.tol[me][i]; if (!canReach(g, s, me, i)) Pm *= 0.4; }
            if (s.tol[op][i] > 0) { Po = 5.0 * s.tol[op][i]; if (!canReach(g, s, op, i)) Po *= 0.4; }
            double cap = 5.0 * rem; if (Pm > cap) Pm = cap; if (Po > cap) Po = cap;
            double x = ((s.u[me][i] - s.u[op][i]) + w.k * (Pm - Po)) / w.c;
            acc += x / (1.0 + fabs(x));
        }
        f += w.pot * acc;
    }
    if (w.press != 0) {
        double pr = 0;
        for (int i = 0; i < N; i++) {
            if (s.u[me][i] == 0 && s.u[op][i] == 0) continue;
            int later = 0;
            for (int nb : g.adj[i]) { int d = s.u[me][nb] - s.u[op][nb]; later += (d > 0) - (d < 0); }
            if (s.u[me][i] > 0 && later < 0) pr -= 1;
            if (s.u[op][i] > 0 && later > 0) pr += 1;
        }
        f += w.press * pr * fut;
    }
    int tsm = 0, tso = 0;
    for (int i = 0; i < N; i++) { if (s.u[me][i] > 0) tsm += s.tol[me][i]; if (s.u[op][i] > 0) tso += s.tol[op][i]; }
    f += w.tolw * (tsm - tso) * fut;
    return f;
}

// ---------------------------------------------------------------------------------
// Search bot (mine)
// ---------------------------------------------------------------------------------
static inline double nowMs() {
    return chrono::duration<double, milli>(chrono::steady_clock::now().time_since_epoch()).count();
}

struct Cfg {
    W w;
    int iters = 1500;
    int rounds = 2;
    double timeMs = 0; // if >0, use time
    int robust = 0;
};

struct Searcher {
    const Graph& g; const State& s; int me, op; const W& w; Rng& rng;
    Searcher(const Graph& g_, const State& s_, int me_, const W& w_, Rng& r_) : g(g_), s(s_), me(me_), op(1 - me_), w(w_), rng(r_) {}

    double evalAct(const Act& a, const Act& oa) {
        State t = s;
        if (me == 0) stepFast(g, t, a, oa); else stepFast(g, t, oa, a);
        double v = evalState(g, t, me, w);
        int dist = 0; int seenp[5];
        for (int i = 0; i < 5; i++) {
            bool sn = false;
            for (int j = 0; j < dist; j++) if (seenp[j] == a.p[i]) { sn = true; break; }
            if (!sn) {
                seenp[dist++] = a.p[i];
                v -= w.distinct;
                if (s.tol[me][a.p[i]] <= 2) v -= w.lowtol * (3 - s.tol[me][a.p[i]]) / 2.0;
            }
        }
        return v;
    }

    Act search(const Act& oa, const Act* seed, int iters, double deadline) {
        int cand[MAXN], nc = 0, sc[MAXN], ns = 0;
        for (int i = 0; i < g.n; i++) if (canReach(g, s, me, i)) cand[nc++] = i;
        for (int i = 0; i < g.n; i++) if (s.u[me][i] >= 5 && g.adj[i].size() >= 1) sc[ns++] = i;
        Act best;
        if (nc == 0) { for (int i = 0; i < 5; i++) best.p[i] = 0; return best; }
        double bs = -1e18;
        for (int k = 0; k < nc; k++) {
            Act a; for (int i = 0; i < 5; i++) a.p[i] = cand[k];
            double v = evalAct(a, oa);
            if (v > bs) { bs = v; best = a; }
        }
        if (seed) {
            Act a = *seed; bool ok = true;
            for (int i = 0; i < 5; i++) if (a.p[i] < 0 || !canReach(g, s, me, a.p[i])) ok = false;
            if (a.sp >= 0 && s.u[me][a.sp] < 5) a.sp = -1;
            if (ok) { double v = evalAct(a, oa); if (v > bs) { bs = v; best = a; } }
        }
        {
            Act base = best;
            for (int k = 0; k < ns; k++) {
                Act a = base; a.sp = sc[k];
                double v = evalAct(a, oa);
                if (v > bs) { bs = v; best = a; }
            }
        }
        for (int it = 0; it < iters; it++) {
            if (deadline > 0 && (it & 15) == 0 && nowMs() > deadline) break;
            Act a = best;
            int muts = 1 + (rng.r(3) == 0);
            for (int mm = 0; mm < muts; mm++) {
                int t = rng.r(10);
                if (t < 4) a.p[rng.r(5)] = cand[rng.r(nc)];
                else if (t < 8) a.p[rng.r(5)] = a.p[rng.r(5)];
                else if (t < 9) { if (ns > 0 && rng.r(3)) a.sp = sc[rng.r(ns)]; else a.sp = -1; }
                else { int x = cand[rng.r(nc)]; for (int i = 0; i < 5; i++) a.p[i] = x; }
            }
            double v = evalAct(a, oa);
            if (v >= bs) { bs = v; best = a; }
        }
        return best;
    }
};

static Act mineBot(const Graph& g, const State& s, int me, Rng& rng, const Cfg& c) {
    int op = 1 - me;
    double start = nowMs();
    double deadline = c.timeMs > 0 ? start + c.timeMs : 0;
    Searcher sm(g, s, me, c.w, rng), so(g, s, op, c.w, rng);
    Act nullAct;
    int itm = c.iters;
    Act m = sm.search(nullAct, nullptr, itm / 4, deadline ? start + c.timeMs * 0.2 : 0);
    for (int r = 0; r < c.rounds; r++) {
        double frac = (double)(r + 1) / c.rounds;
        Act o = so.search(m, nullptr, itm / 2, deadline ? start + c.timeMs * (0.2 + 0.8 * frac - 0.4 / c.rounds) : 0);
        m = sm.search(o, &m, itm, deadline ? start + c.timeMs * (0.2 + 0.8 * frac) : 0);
    }
    return m;
}

// ---------------------------------------------------------------------------------
// Simple baselines
// ---------------------------------------------------------------------------------
static Act randomBot(const Graph& g, const State& s, int me, Rng& rng) {
    Act a; int cand[MAXN], nc = 0;
    for (int i = 0; i < g.n; i++) if (canReach(g, s, me, i)) cand[nc++] = i;
    if (!nc) { for (int i = 0; i < 5; i++) a.p[i] = 0; return a; }
    for (int i = 0; i < 5; i++) a.p[i] = cand[rng.r(nc)];
    return a;
}

// greedy: put everything on the reachable planet where we are not winning, nearest to the enemy, lowest deficit
static Act greedyBot(const Graph& g, const State& s, int me, Rng& rng) {
    int op = 1 - me; Act a; int bestI = -1; double bs = -1e18;
    for (int i = 0; i < g.n; i++) {
        if (!canReach(g, s, me, i)) continue;
        int d = s.u[me][i] - s.u[op][i];
        double v;
        if (d > 0) v = -50 - d; else v = 100 + d;  // prefer contested planets we can flip
        v += rng.f();
        if (-d > 5) v -= 200;
        if (v > bs) { bs = v; bestI = i; }
    }
    if (bestI < 0) bestI = 0;
    // spread enough units on it: if deficit <5 put all 5; fine
    for (int i = 0; i < 5; i++) a.p[i] = bestI;
    return a;
}

// ---------------------------------------------------------------------------------
// Port of the known "Euler" bot core (no articulation logic)
// ---------------------------------------------------------------------------------
struct EV {
    const Graph* g; int N;
    int mu[MAXN], eu[MAXN], mt[MAXN], et[MAXN]; bool can[MAXN];
    int dom[MAXN];
    int myd[MAXN], end_[MAXN];
    inline bool mine(int i) const { return mu[i] > eu[i]; }
    inline bool enemy(int i) const { return mu[i] < eu[i]; }
    int score(int i) const { int r = 0; for (int n : g->adj[i]) { if (mine(n)) r++; if (enemy(n)) r--; } return r; }
    void computeDom() {
        for (int i = 0; i < N; i++) {
            dom[i] = eu[i] + 1 - mu[i];
            bool ec = false;
            if (et[i] > 0) { if (eu[i] > 0) ec = true; else for (int n : g->adj[i]) if (enemy(n)) { ec = true; break; } }
            if (ec) dom[i] += 5;
        }
    }
};

static double eulerEval(EV& v, const vector<int>& place, const vector<int>& toScore) {
    const Graph& g = *v.g; int N = v.N;
    for (int n : place) v.mu[n]++;
    double score = 0;
    for (int n : toScore) {
        int diff = v.mu[n] - v.eu[n];
        int later = v.score(n);
        if (diff > 1 || (diff == 1 && later >= 0)) score += 100;
        if (diff < -1 || (diff == -1 && later <= 0)) score -= 100;
        int sg = (later > 0) - (later < 0), sd = (diff > 0) - (diff < 0);
        if (v.mu[n] > 0 && sg > sd) score += 80;
        if (v.eu[n] > 0 && sg < sd) score -= 80;
        if (diff > 0 && later > 0 && v.mu[n] < v.dom[n]) score -= 5;
    }
    int q[MAXN], qh = 0, qt = 0;
    for (int i = 0; i < N; i++) { v.myd[i] = 1000; v.end_[i] = 1000; }
    for (int i = 0; i < N; i++) if (v.mu[i] > v.eu[i]) { v.myd[i] = 0; q[qt++] = i; }
    while (qh < qt) { int x = q[qh++]; for (int y : g.adj[x]) if (v.myd[y] > v.myd[x] + 1) { v.myd[y] = v.myd[x] + 1; q[qt++] = y; } }
    qh = qt = 0;
    for (int i = 0; i < N; i++) if (v.mu[i] < v.eu[i]) { v.end_[i] = 0; q[qt++] = i; }
    while (qh < qt) { int x = q[qh++]; for (int y : g.adj[x]) if (v.end_[y] > v.end_[x] + 1) { v.end_[y] = v.end_[x] + 1; q[qt++] = y; } }
    for (int i = 0; i < N; i++) { if (v.myd[i] < v.end_[i]) score += 8; if (v.myd[i] > v.end_[i]) score -= 8; }
    set<int> dd(place.begin(), place.end());
    score -= 60.0 * dd.size();
    for (int n : place) v.mu[n]--;
    return score;
}

static vector<int> eulerMove(const Graph& g, EV& v, int turn, int iters, Rng& rng, const vector<int>& oppMoves) {
    int N = g.n;
    vector<int> cands;
    for (int i = 0; i < N; i++) {
        if (!v.can[i]) continue;
        bool ok = v.mu[i] <= v.eu[i];
        if (!ok) for (int n : g.adj[i]) if (v.mu[n] < v.eu[n]) { ok = true; break; }
        if (ok) cands.push_back(i);
    }
    if (cands.empty()) for (int i = 0; i < N; i++) if (v.can[i]) cands.push_back(i);
    if (cands.empty()) for (int i = 0; i < N; i++) cands.push_back(i);
    vector<int> enemy;
    for (int i = 0; i < N; i++) if (v.eu[i] > 0) enemy.push_back(i);
    for (int n : oppMoves) v.eu[n]++;
    if (!enemy.empty() && turn + 5 < N) {
        int ed = 1000000;
        for (int c : cands) for (int e : enemy) ed = min(ed, g.dist[e][c]);
        vector<int> f;
        for (int c : cands) { int md = 1000000; for (int e : enemy) md = min(md, g.dist[e][c]); if (md <= ed + 1) f.push_back(c); }
        if (!f.empty()) cands = f;
    }
    vector<int> rel;
    {
        vector<char> in(N, 0);
        for (int c : cands) { in[c] = 1; for (int n : g.adj[c]) in[n] = 1; }
        for (int i = 0; i < N; i++) if (in[i]) rel.push_back(i);
    }
    double best = -1e18; vector<int> bp(5, cands[0]);
    for (int it = 0; it < iters; it++) {
        vector<int> place; place.push_back(cands[rng.r(cands.size())]);
        while (place.size() < 5) {
            if (rng.r(2) == 0) place.push_back(cands[rng.r(cands.size())]);
            else place.push_back(place[rng.r(place.size())]);
        }
        double sc = eulerEval(v, place, rel);
        if (sc > best) { best = sc; bp = place; }
    }
    for (int n : oppMoves) v.eu[n]--;
    return bp;
}

static Act eulerBot(const Graph& g, const State& s, int me, Rng& rng, int iters) {
    int op = 1 - me, N = g.n;
    EV vm, vo; vm.g = vo.g = &g; vm.N = vo.N = N;
    for (int i = 0; i < N; i++) {
        vm.mu[i] = s.u[me][i]; vm.eu[i] = s.u[op][i]; vm.mt[i] = s.tol[me][i]; vm.et[i] = s.tol[op][i]; vm.can[i] = canReach(g, s, me, i);
        vo.mu[i] = s.u[op][i]; vo.eu[i] = s.u[me][i]; vo.mt[i] = s.tol[op][i]; vo.et[i] = s.tol[me][i]; vo.can[i] = canReach(g, s, op, i);
    }
    vm.computeDom(); vo.computeDom();
    vector<int> opm = eulerMove(g, vo, s.turn, max(1, iters / 4), rng, vector<int>());
    vector<int> mine = eulerMove(g, vm, s.turn, iters, rng, opm);
    Act a; for (int i = 0; i < 5; i++) a.p[i] = mine[i];
    int bestI = -1, bn = -1;
    for (int i = 0; i < N; i++) {
        if (s.u[me][i] > 5 && s.u[op][i] == 0 && g.adj[i].size() > 4) {
            // enemy distance from enemy-owned planets
            int ed = 1000000;
            for (int j = 0; j < N; j++) if (s.u[me][j] < s.u[op][j]) ed = min(ed, g.dist[i][j]);
            if (ed > 2 && (int)g.adj[i].size() > bn) { bn = g.adj[i].size(); bestI = i; }
        }
    }
    a.sp = bestI;
    return a;
}

static Cfg makeCfg() {
    Cfg C;
    C.w.own = 20.0000;
    C.w.margin = 1.5056;
    C.w.cap = 4.9593;
    C.w.danger = 30.5921;
    C.w.opp = 0.0000;
    C.w.vor = 33.4873;
    C.w.tolw = 7.0388;
    C.w.distinct = 39.6583;
    C.w.lowtol = 0.0000;
    C.w.pot = 38.8953;
    C.w.k = 0.4095;
    C.w.c = 8.0306;
    C.w.units = 30.6510;
    C.w.press = 0.0000;
    return C;
}

// ---------------- CodinGame I/O ----------------
int main() {
    int n, m;
    if (scanf("%d %d", &n, &m) != 2) return 0;
    static Graph g;
    g.n = n;
    for (int i = 0; i < m; i++) { int a, b; scanf("%d %d", &a, &b); g.addEdge(a, b); }
    g.finalize();
    Cfg cfg = makeCfg();
    cfg.timeMs = 36;
    cfg.iters = 100000;
    Rng rng(20240607ULL);
    int turn = 0;
    while (true) {
        double t0 = nowMs();
        State s;
        memset(&s, 0, sizeof(s));
        s.turn = turn;
        for (int i = 0; i < n; i++) {
            int mu, mt, eu, et, can;
            if (scanf("%d %d %d %d %d", &mu, &mt, &eu, &et, &can) != 5) return 0;
            s.u[0][i] = mu; s.tol[0][i] = mt; s.u[1][i] = eu; s.tol[1][i] = et;
        }
        t0 = nowMs();
        Act a = mineBot(g, s, 0, rng, cfg);
        sanitize(g, s, 0, a);
        // never print -1: fall back to any planet id (ignored by the referee if out of reach)
        int fallback = 0;
        for (int i = 0; i < n; i++) if (canReach(g, s, 0, i)) { fallback = i; break; }
        for (int i = 0; i < 5; i++) printf("%d\n", a.p[i] < 0 ? fallback : a.p[i]);
        if (a.sp >= 0) printf("%d\n", a.sp); else printf("NONE\n");
        fflush(stdout);
        turn++;
    }
}
