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
    int choke = -1;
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

// articulation point equidistant from both starts that cuts the graph (same idea as the known bots)
static void computeChoke(Graph& g) {
    g.choke = -1;
    int best = 4;
    for (int a = 0; a < g.n; a++) {
        if (a == g.st[0] || a == g.st[1]) continue;
        if (g.dist[g.st[0]][a] != g.dist[g.st[1]][a]) continue;
        bool vis[MAXN] = {false}; int q[MAXN], h = 0, t = 0;
        q[t++] = g.st[0]; vis[g.st[0]] = true;
        while (h < t) { int x = q[h++]; for (int y : g.adj[x]) if (y != a && !vis[y]) { vis[y] = true; q[t++] = y; } }
        if (vis[g.st[1]]) continue;
        int unreach = g.n - t;  // includes a itself
        if (unreach > best) { best = unreach; g.choke = a; }
    }
}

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
    if (A.sp >= 0) {
        int cnt = 0;
        if (A.sp < g.n) { cnt = s.u[p][A.sp]; for (int i = 0; i < 5; i++) if (A.p[i] == A.sp) cnt++; }
        if (A.sp >= g.n || cnt < 5) { A.sp = -1; bad++; }
    }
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
    double choke = 0.3;     // choke point reinforcement weight
    double endt = 2;        // last turns where ownership dominates
    double endown = 200;    // ownership weight in the endgame
    double spbias = 0, selfsp = 0, stack5 = 0;   // move-shape biases
    double waste = 0;       // penalty per unit sitting on a planet not controlled (mine) / bonus for enemy's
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
    double ownW = rem <= (int)w.endt ? w.endown : w.own;
    double f = ownW * (myP - opP) + w.units * (tm - to);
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
    if (g.choke >= 0 && w.choke != 0) {
        int a = g.choke;
        int da = s.u[me][a] - s.u[op][a];
        if (da > -6 && da < 6) {
            static const double wg[4] = {50, 100, 10, 1};
            double cs = 0;
            for (int i = 0; i < N; i++) {
                int dd = g.dist[a][i];
                if (dd <= 3) cs += wg[dd] * ((s.u[me][i] - s.u[op][i]) + 6.0 * (s.tol[me][i] - s.tol[op][i]));
            }
            f += w.choke * cs * 0.1;
        }
    }
    if (w.waste != 0) {
        double wm = 0, wo = 0;
        for (int i = 0; i < N; i++) {
            int d = s.u[me][i] - s.u[op][i];
            if (d <= 0) wm += s.u[me][i];
            if (d >= 0) wo += s.u[op][i];
        }
        f -= w.waste * (wm - wo);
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
// Depth-1 minimax over a restricted move set (5/0, 4/1, 3/2 + optional spread), alpha-beta + killer replies
// ---------------------------------------------------------------------------------
struct MMCfg { W w; int K = 7; int maxSp = 2; double timeMs = 0; long long maxPairs = 40000; int J = 0; int nashC = 16; int nashIt = 300; double lam = 0.3; double spb = 0; int spturns = 0; int mcR = 0, mcC = 6, mcH = 3, mcIters = 2000; double mcC0 = 0.5, mcScale = 300; };

static void genMoves(const Graph& g, const State& s, int p, const vector<int>& top, vector<Act>& out, int maxSp, bool withSpread) {
    out.clear();
    vector<int> sc;
    if (withSpread) {
        vector<pair<int,int>> c;
        for (int i = 0; i < g.n; i++) if (s.u[p][i] >= 5 && !g.adj[i].empty()) c.push_back({(int)g.adj[i].size() - 5 + (s.u[p][i] > 5 ? 1 : 0), i});
        sort(c.rbegin(), c.rend());
        for (int i = 0; i < (int)c.size() && i < maxSp; i++) sc.push_back(c[i].second);
    }
    int K = top.size();
    for (int a = 0; a < K; a++) {
        Act m; for (int i = 0; i < 5; i++) m.p[i] = top[a];
        out.push_back(m);
        for (int x : sc) { if (x == top[a]) continue; Act q = m; q.sp = x; out.push_back(q); }
        if (withSpread && !g.adj[top[a]].empty()) { Act q = m; q.sp = top[a]; out.push_back(q); }   // place 5 then spread from it
    }
    for (int a = 0; a < K; a++) for (int b = 0; b < K; b++) if (a != b) {
        Act m; for (int i = 0; i < 4; i++) m.p[i] = top[a]; m.p[4] = top[b]; out.push_back(m);
        Act m2; for (int i = 0; i < 3; i++) m2.p[i] = top[a]; m2.p[3] = m2.p[4] = top[b]; out.push_back(m2);
    }
}

static Act mmBot(const Graph& g, const State& s, int me, Rng& rng, const MMCfg& c) {
    int op = 1 - me;
    double start = nowMs();
    const W& w = c.w;
    auto evalPair = [&](const Act& a, const Act& o) {
        State t = s;
        if (me == 0) stepFast(g, t, a, o); else stepFast(g, t, o, a);
        double v = evalState(g, t, me, w);
        if (a.sp >= 0 && s.turn < c.spturns) v += c.spb;
        if (a.sp >= 0) { v += w.spbias; for (int q = 0; q < 5; q++) if (a.p[q] == a.sp) { v += w.selfsp; break; } }
        { bool st5 = true; for (int q = 1; q < 5; q++) if (a.p[q] != a.p[0]) st5 = false; if (st5) v += w.stack5; }
        int dist = 0, seenp[5];
        for (int i = 0; i < 5; i++) {
            bool sn = false;
            for (int j = 0; j < dist; j++) if (seenp[j] == a.p[i]) { sn = true; break; }
            if (!sn) { seenp[dist++] = a.p[i]; v -= w.distinct; if (s.tol[me][a.p[i]] <= 2) v -= w.lowtol * (3 - s.tol[me][a.p[i]]) / 2.0; }
        }
        return v;
    };
    Act nullA;
    auto rank = [&](int p, vector<int>& top) {
        vector<pair<double,int>> r;
        for (int i = 0; i < g.n; i++) if (canReach(g, s, p, i)) {
            Act m; for (int k = 0; k < 5; k++) m.p[k] = i;
            State t = s;
            if (p == 0) stepFast(g, t, m, nullA); else stepFast(g, t, nullA, m);
            double v = evalState(g, t, p, w);
            if (!g.adj[i].empty()) {   // place 5 then spread from it
                Act m2 = m; m2.sp = i; State t2 = s;
                if (p == 0) stepFast(g, t2, m2, nullA); else stepFast(g, t2, nullA, m2);
                double v2 = evalState(g, t2, p, w);
                if (v2 > v) v = v2;
            }
            r.push_back({v, i});
        }
        sort(r.rbegin(), r.rend());
        top.clear();
        for (int i = 0; i < (int)r.size() && i < c.K; i++) top.push_back(r[i].second);
    };
    vector<int> topMe, topOp;
    rank(me, topMe); rank(op, topOp);
    Act fallback; for (int i = 0; i < 5; i++) fallback.p[i] = topMe.empty() ? 0 : topMe[0];
    if (topMe.empty()) return fallback;
    vector<Act> mm, oo;
    genMoves(g, s, me, topMe, mm, c.maxSp, true);
    if (topOp.empty()) { Act best = mm[0]; double bs = -1e18; for (auto& a : mm) { double v = evalPair(a, nullA); if (v > bs) { bs = v; best = a; } } return best; }
    genMoves(g, s, op, topOp, oo, c.maxSp, true);
    auto timeUp = [&]() { return c.timeMs > 0 && nowMs() - start > c.timeMs; };
    // prior order for opp: value of its move vs my best single-planet move (lower is better for opp)
    Act mref; for (int i = 0; i < 5; i++) mref.p[i] = topMe[0];
    vector<pair<double,int>> oprior;
    for (int j = 0; j < (int)oo.size(); j++) {
        if ((j & 31) == 31 && c.timeMs > 0 && nowMs() - start > c.timeMs * 0.25) break;
        oprior.push_back({evalPair(mref, oo[j]), j});
    }
    sort(oprior.begin(), oprior.end());
    vector<int> oord; for (auto& x : oprior) oord.push_back(x.second);
    // my order: by value vs the opp's first reply
    vector<pair<double,int>> mprior;
    for (int i = 0; i < (int)mm.size(); i++) {
        if ((i & 31) == 31 && c.timeMs > 0 && nowMs() - start > c.timeMs * 0.5) break;
        mprior.push_back({evalPair(mm[i], oo[oord[0]]), i});
    }
    sort(mprior.rbegin(), mprior.rend());
    if (c.mcR > 0) {   // decoupled UCT at the root with short rollouts
        int R = min<int>(c.mcR, mprior.size()), Cc = min<int>(c.mcC, oord.size());
        vector<double> sA(R, 0), sB(Cc, 0); vector<int> nA(R, 0), nB(Cc, 0); int N = 0;
        // prior: maximin value seeds each arm with one virtual visit
        auto pol = [&](const State& t, int p) {
            int q = 1 - p; Act a; int bi = -1; double bs = -1e18;
            for (int i = 0; i < g.n; i++) {
                if (!canReach(g, t, p, i)) continue;
                int d = t.u[p][i] - t.u[q][i];
                double v = d > 0 ? -50 - d : 100 + d;
                if (-d > 4) v -= 200;
                int fl = 0; for (int nb : g.adj[i]) if (t.u[p][nb] <= t.u[q][nb] && t.u[p][nb] + 1 > t.u[q][nb]) fl++;
                v += 6 * fl + rng.f() * 8;
                if (v > bs) { bs = v; bi = i; }
            }
            if (bi < 0) { for (int k = 0; k < 5; k++) a.p[k] = 0; return a; }
            for (int k = 0; k < 5; k++) a.p[k] = bi;
            int fl = 0; for (int nb : g.adj[bi]) if (t.u[p][nb] <= t.u[q][nb] && t.u[p][nb] + 1 > t.u[q][nb]) fl++;
            if (fl >= 2) a.sp = bi;
            return a;
        };
        double scale = c.mcScale; double v0 = evalState(g, s, me, w);
        while (c.timeMs > 0 ? !timeUp() : N < c.mcIters) {
            int bi = 0, bj = 0; double bv = -1e18, bw = -1e18;
            for (int a = 0; a < R; a++) { double u = nA[a] == 0 ? 1e9 - a : sA[a] / nA[a] + c.mcC0 * sqrt(log(N + 1.0) / nA[a]); if (u > bv) { bv = u; bi = a; } }
            for (int b = 0; b < Cc; b++) { double u = nB[b] == 0 ? 1e9 - b : -sB[b] / nB[b] + c.mcC0 * sqrt(log(N + 1.0) / nB[b]); if (u > bw) { bw = u; bj = b; } }
            State t = s; const Act& A = mm[mprior[bi].second]; const Act& B = oo[oord[bj]];
            if (me == 0) stepFast(g, t, A, B); else stepFast(g, t, B, A);
            for (int h = 0; h < c.mcH && t.turn < g.n; h++) { Act x = pol(t, 0), y = pol(t, 1); sanitize(g, t, 0, x); sanitize(g, t, 1, y); stepFast(g, t, x, y); }
            double v = tanh((evalState(g, t, me, w) - v0) / scale);
            sA[bi] += v; nA[bi]++; sB[bj] += v; nB[bj]++; N++;
        }
        int best = 0; for (int a = 1; a < R; a++) if (nA[a] > nA[best]) best = a;
        return mm[mprior[best].second];
    }
    if (c.J < 0) {   // matrix game over top R x C, solved by regret matching (RM+), pick argmax of avg strategy
        int R = min<int>(-c.J, mprior.size()), Cc = min<int>(c.nashC, oord.size());
        vector<double> M(R * Cc, 0); int filled = R;
        for (int a = 0; a < R && filled == R; a++) for (int b = 0; b < Cc; b++) {
            M[a * Cc + b] = evalPair(mm[mprior[a].second], oo[oord[b]]);
            if ((b & 7) == 7 && timeUp()) { filled = a; break; }
        }
        R = max(1, filled);
        vector<double> rA(R, 0), rB(Cc, 0), sA(R, 0), pA(R), pB(Cc), uA(R), uB(Cc);
        for (int it = 0; it < c.nashIt; it++) {
            double tA = 0, tB = 0; for (double x : rA) tA += x; for (double x : rB) tB += x;
            for (int a = 0; a < R; a++) pA[a] = tA > 0 ? rA[a] / tA : 1.0 / R;
            for (int b = 0; b < Cc; b++) pB[b] = tB > 0 ? rB[b] / tB : 1.0 / Cc;
            double vA = 0, vB = 0;
            for (int a = 0; a < R; a++) { uA[a] = 0; for (int b = 0; b < Cc; b++) uA[a] += pB[b] * M[a * Cc + b]; vA += pA[a] * uA[a]; }
            for (int b = 0; b < Cc; b++) { uB[b] = 0; for (int a = 0; a < R; a++) uB[b] -= pA[a] * M[a * Cc + b]; vB += pB[b] * uB[b]; }
            for (int a = 0; a < R; a++) rA[a] = max(0.0, rA[a] + uA[a] - vA);
            for (int b = 0; b < Cc; b++) rB[b] = max(0.0, rB[b] + uB[b] - vB);
            for (int a = 0; a < R; a++) sA[a] += pA[a] * (it + 1);
        }
        int ba = 0; for (int a = 1; a < R; a++) if (sA[a] > sA[ba]) ba = a;
        return mm[mprior[ba].second];
    }
    if (c.J > 0) {   // blend of mean and worst case over the opponent's top J replies
        int J = min<int>(c.J, oord.size());
        double bestV = -1e18; int bestI = mprior[0].second; long long pr = 0;
        for (auto& mp : mprior) {
            int i = mp.second; double mn = 1e18, sum = 0;
            for (int jj = 0; jj < J; jj++) { double x = evalPair(mm[i], oo[oord[jj]]); sum += x; if (x < mn) mn = x; }
            double v = c.lam * mn + (1 - c.lam) * (sum / J);
            if (v > bestV) { bestV = v; bestI = i; }
            pr += J;
            if (timeUp()) break;
        }
        return mm[bestI];
    }
    double alpha = -1e18; int bi = mprior[0].second;
    long long pairs = 0; bool stop = false;
    for (auto& mp : mprior) {
        int i = mp.second;
        double v = 1e18; bool cut = false;
        for (int jj = 0; jj < (int)oord.size(); jj++) {
            double x = evalPair(mm[i], oo[oord[jj]]); pairs++;
            if (x < v) v = x;
            if (v <= alpha) { cut = true; if (jj > 0) swap(oord[jj], oord[jj / 2]); break; }
            if ((pairs & 15) == 0 && timeUp()) { stop = true; break; }
        }
        if (stop) break;
        if (!cut && v > alpha) { alpha = v; bi = i; }
        if (pairs > c.maxPairs) break;
        if (timeUp()) break;
    }
    return mm[bi];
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
    bool shall[MAXN];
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
        if (!v.can[i] || !v.shall[i]) continue;
        bool ok = v.mu[i] <= v.eu[i];
        if (!ok) for (int n : g.adj[i]) if (v.mu[n] < v.eu[n]) { ok = true; break; }
        if (ok) cands.push_back(i);
    }
    if (cands.empty()) for (int i = 0; i < N; i++) if (v.can[i] && v.shall[i]) cands.push_back(i);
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


// port of the articulation point attack of the known bot; returns true and fills a if it acts
static bool eulerAttack(const Graph& g, const State& s, int me, int art, Act& a) {
    if (art < 0) return false;
    int op = 1 - me, N = g.n;
    auto mine = [&](int i) { return s.u[me][i] > s.u[op][i]; };
    auto enemy = [&](int i) { return s.u[me][i] < s.u[op][i]; };
    auto can = [&](int i) { return canReach(g, s, me, i); };
    auto fill5 = [&](int t) { for (int i = 0; i < 5; i++) a.p[i] = t; };
    if (s.tol[me][art] == 0) {
        if (mine(art)) return false;
        for (int nb : g.adj[art]) {
            if (can(nb) || s.u[me][nb] > 5) {
                int target = nb;
                bool anyCan = false; for (int i = 0; i < N; i++) if (can(i)) { anyCan = true; break; }
                if (!can(nb) && anyCan) { int bd = -1; for (int i = 0; i < N; i++) if (can(i) && g.dist[i][art] > bd) { bd = g.dist[i][art]; target = i; } }
                fill5(target); a.sp = nb; return true;
            }
        }
        for (int nb : g.adj[art]) if (mine(nb)) for (int n2 : g.adj[nb]) if (can(n2)) { fill5(n2); a.sp = n2; return true; }
        return false;
    }
    int closest = -1, myDist = 1 << 30, enemyClosest = -1, enemyDist = 1 << 30;
    for (int i = 0; i < N; i++) {
        if (mine(i) && g.dist[i][art] < myDist) { myDist = g.dist[i][art]; closest = i; }
        if (enemy(i) && g.dist[i][art] < enemyDist) { enemyDist = g.dist[i][art]; enemyClosest = i; }
    }
    if (closest < 0 || enemyClosest < 0) return false;
    int next = -1; for (int nb : g.adj[closest]) if (g.dist[nb][art] < myDist) { next = nb; break; }
    if (myDist == 0 && enemyDist > 1) return false;
    if (s.u[me][art] > s.u[op][art] + 5) return false;
    if (myDist > 2) { if (next < 0) return false; fill5(next); a.sp = next; }
    else if (myDist == 2) { if (next < 0) return false; fill5(next); a.sp = closest; }
    else if (myDist == 1) { if (next < 0) return false; fill5(next); a.sp = s.u[me][closest] <= 5 ? -1 : closest; }
    else {
        for (int i = 0; i < 4; i++) a.p[i] = art;
        int cm = 0, ce = 0; for (int nb : g.adj[art]) { if (mine(nb)) cm++; if (enemy(nb)) ce++; }
        int pick = art;
        if (mine(art) && cm <= ce) for (int nb : g.adj[art]) if (s.u[me][nb] == 0 && s.tol[me][nb] > 0 && s.u[op][nb] == 0) { pick = nb; break; }
        a.p[4] = pick;
        a.sp = -1;
        for (int i = 0; i < N; i++) if (g.dist[i][art] == 2 && s.u[me][i] >= 5) {
            bool en = false; for (int nb : g.adj[i]) if (s.u[op][nb] > 0) en = true;
            if (!en) { a.sp = i; break; }
        }
    }
    return true;
}

static Act eulerBot(const Graph& g, const State& s, int me, Rng& rng, int iters) {
    { Act aa; if (eulerAttack(g, s, me, g.choke, aa)) return aa; }
    int op = 1 - me, N = g.n;
    EV vm, vo; vm.g = vo.g = &g; vm.N = vo.N = N;
    for (int i = 0; i < N; i++) {
        vm.mu[i] = s.u[me][i]; vm.eu[i] = s.u[op][i]; vm.mt[i] = s.tol[me][i]; vm.et[i] = s.tol[op][i]; vm.can[i] = canReach(g, s, me, i);
        vm.shall[i] = g.choke < 0 || g.dist[i][g.st[me]] <= g.dist[i][g.st[op]]; vo.shall[i] = g.choke < 0 || g.dist[i][g.st[op]] <= g.dist[i][g.st[me]];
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
