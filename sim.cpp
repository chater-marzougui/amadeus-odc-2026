#include "core.hpp"
#include <thread>
#include <atomic>
#include <mutex>

// ---------------- map generation ----------------
static Graph genChoke(Rng& r, int forceN) {
    for (;;) {
        Graph g;
        int h = forceN ? (forceN - 1) / 2 : 8 + r.r(38);
        if (h > 44) h = 44;
        int n = 2 * h + 1; g.n = n; int c = 2 * h;
        vector<double> x(n), y(n);
        for (int i = 0; i < h; i++) { x[i] = r.f() * 0.45; y[i] = r.f(); x[i + h] = 1 - x[i]; y[i + h] = 1 - y[i]; }
        x[c] = 0.5; y[c] = 0.5;
        int k = 2 + r.r(2); if (n > 70) k = 2;
        auto knn = [&](int lo, int hi) {
            for (int i = lo; i < hi; i++) {
                vector<pair<double, int>> d;
                for (int j = lo; j < hi; j++) if (j != i) d.push_back({(x[i] - x[j]) * (x[i] - x[j]) + (y[i] - y[j]) * (y[i] - y[j]), j});
                sort(d.begin(), d.end());
                for (int t = 0; t < k && t < (int)d.size(); t++) g.addEdge(i, d[t].second);
            }
        };
        knn(0, h); knn(h, 2 * h);
        // connect each half's components, then link to center
        for (int half = 0; half < 2; half++) {
            int lo = half * h, hi = lo + h;
            for (;;) {
                vector<int> comp(n, -1); int nc = 0;
                for (int i = lo; i < hi; i++) if (comp[i] < 0) {
                    vector<int> st{i}; comp[i] = nc;
                    while (!st.empty()) { int a = st.back(); st.pop_back(); for (int b : g.adj[a]) if (b < 2 * h && comp[b] < 0) { comp[b] = nc; st.push_back(b); } }
                    nc++;
                }
                if (nc == 1) break;
                double bd = 1e18; int ba = -1, bb = -1;
                for (int i = lo; i < hi; i++) for (int j = i + 1; j < hi; j++) if (comp[i] != comp[j]) {
                    double d = (x[i] - x[j]) * (x[i] - x[j]) + (y[i] - y[j]) * (y[i] - y[j]);
                    if (d < bd) { bd = d; ba = i; bb = j; }
                }
                g.addEdge(ba, bb);
            }
        }
        int links = 1 + r.r(3);
        vector<pair<double, int>> d;
        for (int j = 0; j < h; j++) d.push_back({(x[j] - 0.5) * (x[j] - 0.5) + (y[j] - 0.5) * (y[j] - 0.5), j});
        sort(d.begin(), d.end());
        for (int t = 0; t < links; t++) { g.addEdge(c, d[t].second); g.addEdge(c, d[t].second + h); }
        int e = g.edges();
        if (e > 200 || e < 10) continue;
        int s0 = 0; for (int i = 0; i < h; i++) if (x[i] < x[s0]) s0 = i;
        g.st[0] = s0; g.st[1] = s0 + h;
        g.finalize(); computeChoke(g);
        if (g.choke < 0) continue;
        return g;
    }
}

static Graph genMap(Rng& r, int forceN = 0) {
    if (r.r(2) == 0) return genChoke(r, forceN);
    for (;;) {
        Graph g;
        int h = forceN ? forceN / 2 : 8 + r.r(38);  // n in 16..90
        int n = 2 * h;
        g.n = n;
        vector<double> x(n), y(n);
        for (int i = 0; i < h; i++) { x[i] = r.f(); y[i] = r.f(); x[i + h] = 1 - x[i]; y[i + h] = 1 - y[i]; }
        int k = 2 + r.r(2);
        if (n > 70) k = 2;
        for (int i = 0; i < n; i++) {
            vector<pair<double, int>> d;
            for (int j = 0; j < n; j++) if (j != i) d.push_back({(x[i] - x[j]) * (x[i] - x[j]) + (y[i] - y[j]) * (y[i] - y[j]), j});
            sort(d.begin(), d.end());
            for (int t = 0; t < k; t++) g.addEdge(i, d[t].second);
        }
        // connect components
        for (;;) {
            vector<int> comp(n, -1); int nc = 0;
            for (int i = 0; i < n; i++) if (comp[i] < 0) {
                vector<int> st{i}; comp[i] = nc;
                while (!st.empty()) { int a = st.back(); st.pop_back(); for (int b : g.adj[a]) if (comp[b] < 0) { comp[b] = nc; st.push_back(b); } }
                nc++;
            }
            if (nc == 1) break;
            double bd = 1e18; int ba = -1, bb = -1;
            for (int i = 0; i < n; i++) for (int j = i + 1; j < n; j++) if (comp[i] != comp[j]) {
                double d = (x[i] - x[j]) * (x[i] - x[j]) + (y[i] - y[j]) * (y[i] - y[j]);
                if (d < bd) { bd = d; ba = i; bb = j; }
            }
            g.addEdge(ba, bb);
            g.addEdge((ba + h) % n, (bb + h) % n);
        }
        // hubs
        int hubs = r.r(3) == 0 ? 0 : r.r(4);
        for (int t = 0; t < hubs; t++) {
            int i = r.r(h);
            vector<pair<double, int>> d;
            for (int j = 0; j < n; j++) if (j != i && j != i + h) d.push_back({(x[i] - x[j]) * (x[i] - x[j]) + (y[i] - y[j]) * (y[i] - y[j]), j});
            sort(d.begin(), d.end());
            int extra = 3 + r.r(4);
            for (int q = 0; q < extra && q < (int)d.size(); q++) { g.addEdge(i, d[q].second); g.addEdge(i + h, (d[q].second + h) % n); }
        }
        int e = g.edges();
        if (e > 200 || e < 10) continue;
        int s0 = 0;
        for (int i = 0; i < h; i++) if (x[i] < x[s0]) s0 = i;
        g.st[0] = s0; g.st[1] = s0 + h;
        g.finalize(); computeChoke(g);
        return g;
    }
}

// ---------------- bots ----------------
typedef function<Act(const Graph&, const State&, int, Rng&)> BotFn;

static bool setParam(W& w, Cfg& c, const string& k, double v) {
    if (k[0] == 'm' && k[1] == 'c') return true;
    if (k == "J" || k == "NC" || k == "K" || k == "sp" || k == "pairs") return true;
    if (k == "own") w.own = v; else if (k == "margin") w.margin = v; else if (k == "cap") w.cap = v;
    else if (k == "danger") w.danger = v; else if (k == "opp") w.opp = v; else if (k == "vor") w.vor = v;
    else if (k == "tolw") w.tolw = v; else if (k == "distinct") w.distinct = v; else if (k == "lowtol") w.lowtol = v; else if (k == "pot") w.pot = v; else if (k == "units") w.units = v; else if (k == "press") w.press = v; else if (k == "waste") w.waste = v; else if (k == "spbias") w.spbias = v; else if (k == "selfsp") w.selfsp = v; else if (k == "choke") w.choke = v; else if (k == "endt") w.endt = v; else if (k == "endown") w.endown = v; else if (k == "k") w.k = v; else if (k == "c") w.c = v;
    else if (k == "K" || k == "sp" || k == "pairs") {} else if (k == "iters") c.iters = (int)v; else if (k == "rounds") c.rounds = (int)v;
    else return false;
    return true;
}

static BotFn makeBot(const string& spec) {
    string name = spec, params;
    size_t c = spec.find(':');
    if (c != string::npos) { name = spec.substr(0, c); params = spec.substr(c + 1); }
    Cfg cfg; int eiters = 9000;
    stringstream ss(params); string tok;
    while (getline(ss, tok, ',')) {
        size_t e = tok.find('='); if (e == string::npos) continue;
        string k = tok.substr(0, e); double v = atof(tok.c_str() + e + 1);
        if (name == "euler") { if (k == "iters") eiters = (int)v; }
        else if (!setParam(cfg.w, cfg, k, v)) { fprintf(stderr, "unknown param %s\n", k.c_str()); exit(1); }
    }
    if (name == "random") return [](const Graph& g, const State& s, int me, Rng& r) { return randomBot(g, s, me, r); };
    if (name == "greedy") return [](const Graph& g, const State& s, int me, Rng& r) { return greedyBot(g, s, me, r); };
    if (name == "euler") return [eiters](const Graph& g, const State& s, int me, Rng& r) { return eulerBot(g, s, me, r, eiters); };
    if (name == "mm") {
        MMCfg mc; mc.w = cfg.w; stringstream s2(params); string tk;
        while (getline(s2, tk, ',')) { size_t e = tk.find('='); if (e == string::npos) continue; string k = tk.substr(0, e); double v = atof(tk.c_str() + e + 1);
            if (k == "K") mc.K = (int)v; else if (k == "J") mc.J = (int)v; else if (k == "mcR") mc.mcR = (int)v; else if (k == "mcC") mc.mcC = (int)v; else if (k == "mcH") mc.mcH = (int)v; else if (k == "mcI") mc.mcIters = (int)v; else if (k == "mcE") mc.mcC0 = v; else if (k == "mcS") mc.mcScale = v; else if (k == "NC") mc.nashC = (int)v; else if (k == "sp") mc.maxSp = (int)v; else if (k == "pairs") mc.maxPairs = (long long)v; }
        return [mc](const Graph& g, const State& s, int me, Rng& r) { return mmBot(g, s, me, r, mc); };
    }
    if (name == "mine") return [cfg](const Graph& g, const State& s, int me, Rng& r) { return mineBot(g, s, me, r, cfg); };
    fprintf(stderr, "unknown bot %s\n", name.c_str()); exit(1);
}

// result for player 0: 1 win, 0.5 draw, 0 loss
static double playGame(const Graph& g, BotFn& b0, BotFn& b1, Rng& rng, long long* bad) {
    State s; initState(g, s);
    BotFn* bots[2] = {&b0, &b1};
    while (s.turn < g.n) {
        Act a[2];
        for (int p = 0; p < 2; p++) { a[p] = (*bots[p])(g, s, p, rng); *bad += sanitize(g, s, p, a[p]); }
        stepFast(g, s, a[0], a[1]);
        int t0 = 0, t1 = 0;
        for (int i = 0; i < g.n; i++) { t0 += s.u[0][i]; t1 += s.u[1][i]; }
        if (t0 == 0 && t1 == 0) return 0.5;
        if (t0 == 0) return 0;
        if (t1 == 0) return 1;
        int c0, c1; count(g, s, c0, c1);
        if (c0 == g.n) return 1;
        if (c1 == g.n) return 0;
    }
    int c0, c1; count(g, s, c0, c1);
    return c0 > c1 ? 1 : (c0 < c1 ? 0 : 0.5);
}


static double runMatch(const string& sa, const string& sb, int games, uint64_t seed, int forceN, bool print) {
    int T = 16;
    atomic<int> next(0);
    double total = 0; long long badA = 0, badB = 0; int wins = 0, losses = 0, draws = 0;
    mutex mu;
    vector<thread> th;
    for (int t = 0; t < T; t++) th.emplace_back([&]() {
        BotFn A = makeBot(sa), B = makeBot(sb);
        for (;;) {
            int id = next++;
            if (id >= games) break;
            Rng mr(seed * 1000003ULL + id * 7919ULL + 17);
            Graph g = genMap(mr, forceN);
            for (int side = 0; side < 2; side++) {
                Rng rng(seed * 31 + id * 2 + side + 99);
                long long bad = 0;
                double r0 = side == 0 ? playGame(g, A, B, rng, &bad) : playGame(g, B, A, rng, &bad);
                double ra = side == 0 ? r0 : 1 - r0;
                lock_guard<mutex> lk(mu);
                total += ra; if (ra == 1) wins++; else if (ra == 0) losses++; else draws++;
                if (side == 0) badA += bad; else badB += bad;
            }
        }
    });
    for (auto& x : th) x.join();
    int G = games * 2;
    if (print) printf("%s  vs  %s : A score %.1f%%  (W%d D%d L%d of %d)  invalid=%lld/%lld\n", sa.c_str(), sb.c_str(), 100.0 * total / G, wins, draws, losses, G, badA, badB);
    return total / G;
}

struct PDef { const char* name; double v, lo, hi; };

// (1+lambda)-style hill climbing with multiplicative/additive noise on the weights
static void tune(int argc, char** argv) {
    // usage: sim tune <opp1,opp2...> games gens [iters]
    string opps = argc > 2 ? argv[2] : "euler:iters=2000";
    int games = argc > 3 ? atoi(argv[3]) : 30;
    int gens = argc > 4 ? atoi(argv[4]) : 50;
    int iters = argc > 5 ? atoi(argv[5]) : 800;
    vector<string> ol; { stringstream ss(opps); string t; while (getline(ss, t, '|')) ol.push_back(t); }
    vector<PDef> P = {
        {"own", 100, 20, 400}, {"margin", 6, 0, 30}, {"cap", 4, 1, 10}, {"danger", 30, 0, 150}, {"opp", 20, 0, 150},
        {"vor", 8, 0, 60}, {"tolw", 2, 0, 20}, {"distinct", 12, 0, 80}, {"lowtol", 15, 0, 80}, {"pot", 0, 0, 100},
        {"k", 0.3, 0, 1.5}, {"c", 4, 1, 15}, {"units", 15, 0, 60}, {"press", 0, 0, 60}, {"choke", 0.3, 0, 3}, {"endown", 200, 50, 1000}
    };
    if (getenv("TSTART")) { // name=val,name=val
        stringstream ss(getenv("TSTART")); string t;
        while (getline(ss, t, ',')) { size_t e = t.find('='); for (auto& p : P) if (t.substr(0, e) == p.name) p.v = atof(t.c_str() + e + 1); }
    }
    Rng rng(12345);
    auto spec = [&](const vector<PDef>& Q) {
        char buf[1024]; string s = getenv("TBOT") ? string(getenv("TBOT")) : "mine:iters=" + to_string(iters);
        for (auto& p : Q) { snprintf(buf, sizeof buf, ",%s=%.4f", p.name, p.v); s += buf; }
        return s;
    };
    auto score = [&](const vector<PDef>& Q, uint64_t seed) {
        double t = 0; string sp = spec(Q);
        for (auto& o : ol) t += runMatch(sp, o, games, seed, 0, false);
        return t / ol.size();
    };
    vector<PDef> best = P;
    double bs = score(best, 1000);
    printf("start %.3f  %s\n", bs, spec(best).c_str()); fflush(stdout);
    for (int g = 0; g < gens; g++) {
        vector<PDef> c = best;
        int nm = 1 + rng.r(3);
        for (int m = 0; m < nm; m++) {
            PDef& p = c[rng.r(c.size())];
            double span = p.hi - p.lo;
            double nv = p.v + (rng.f() * 2 - 1) * span * 0.25;
            p.v = max(p.lo, min(p.hi, nv));
        }
        uint64_t seed = 2000 + g;  // fresh maps each generation; re-evaluate best on same maps for fairness
        double sc = score(c, seed), sb2 = score(best, seed);
        if (sc > sb2) { best = c; bs = sc; printf("gen %d improved %.3f (best-old %.3f): %s\n", g, sc, sb2, spec(best).c_str()); }
        else printf("gen %d no (%.3f vs %.3f)\n", g, sc, sb2);
        fflush(stdout);
    }
    printf("FINAL %s\n", spec(best).c_str());
}

int main(int argc, char** argv) {
    if (argc < 4) { fprintf(stderr, "usage: sim A B games [seed] [n]\n"); return 1; }
    string sa = argv[1], sb = argv[2];
    int games = atoi(argv[3]);
    uint64_t seed = argc > 4 ? atoll(argv[4]) : 1;
    int forceN = argc > 5 ? atoi(argv[5]) : 0;
    if (games < 0) {
        Rng mr(seed * 1000003ULL + 17); Graph g = genMap(mr, forceN);
        BotFn A = makeBot(sa), B = makeBot(sb); Rng rng(5);
        State s; initState(g, s);
        printf("n=%d edges=%d dist=%d st=%d,%d choke=%d\n", g.n, g.edges(), g.dist[g.st[0]][g.st[1]], g.st[0], g.st[1], g.choke);
        if (getenv("TV")) for (int i = 0; i < g.n; i++) { printf("%d:", i); for (int b : g.adj[i]) printf(" %d", b); puts(""); }
        while (s.turn < g.n) {
            Act a[2]; BotFn* bs[2] = {&A, &B};
            for (int p = 0; p < 2; p++) { a[p] = (*bs[p])(g, s, p, rng); sanitize(g, s, p, a[p]); }
            stepFast(g, s, a[0], a[1]);
            int c0, c1; count(g, s, c0, c1);
            int t0 = 0, t1 = 0; for (int i = 0; i < g.n; i++) { t0 += s.u[0][i]; t1 += s.u[1][i]; }
            if (getenv("TV")) { for (int i = 0; i < g.n; i++) printf("%d/%d(%d,%d) ", s.u[0][i], s.u[1][i], s.tol[0][i], s.tol[1][i]); puts(""); }
            printf("t%2d  A:%2d (u%3d) B:%2d (u%3d)  A:[%d %d %d %d %d | %d]  B:[%d %d %d %d %d | %d]\n", s.turn, c0, t0, c1, t1, a[0].p[0], a[0].p[1], a[0].p[2], a[0].p[3], a[0].p[4], a[0].sp, a[1].p[0], a[1].p[1], a[1].p[2], a[1].p[3], a[1].p[4], a[1].sp);
        }
        return 0;
    }
    if (sa == "tune") { tune(argc, argv); return 0; }
    double sc = runMatch(sa, sb, games, seed, forceN, true);
    (void)sc;
    return 0;
}
