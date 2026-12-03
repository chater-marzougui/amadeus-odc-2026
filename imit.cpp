#include "core.hpp"
const int NF = 16;
static const char* FN[NF] = {"own","ownEnd","margin","units","vor","danger","opp","pot","press","waste","tolw","distinct","lowtol","spbias","selfsp","stack5"};
struct Sample { int g; State s; Act O, M; };
static vector<Graph*> graphs;

static void feats(const Graph& g, const State& s, const Act& a, const Act& m, int me, double* F) {
    for (int i = 0; i < NF; i++) F[i] = 0;
    int op = 1 - me; State t = s;
    if (me == 0) stepFast(g, t, a, m); else stepFast(g, t, m, a);
    int N = g.n, myP = 0, opP = 0, tm = 0, to = 0;
    for (int i = 0; i < N; i++) { int d = t.u[me][i] - t.u[op][i]; if (d > 0) myP++; else if (d < 0) opP++; tm += t.u[me][i]; to += t.u[op][i]; }
    int rem = N - t.turn;
    double fut = rem >= 6 ? 1.0 : (rem < 0 ? 0 : rem / 6.0);
    if (rem <= 2) F[1] = myP - opP; else F[0] = myP - opP;
    F[3] = tm - to;
    int dm[MAXN], dopp[MAXN], q[MAXN], qh = 0, qt = 0;
    for (int i = 0; i < N; i++) { dm[i] = dopp[i] = 1000; }
    double m4 = 0;
    for (int i = 0; i < N; i++) { int d = t.u[me][i] - t.u[op][i]; m4 += d > 4 ? 4 : (d < -4 ? -4 : d); if (d > 0) { dm[i] = 0; q[qt++] = i; } }
    F[2] = m4;
    while (qh < qt) { int x = q[qh++]; for (int y : g.adj[x]) if (dm[y] > dm[x] + 1) { dm[y] = dm[x] + 1; q[qt++] = y; } }
    qh = qt = 0;
    for (int i = 0; i < N; i++) if (t.u[me][i] - t.u[op][i] < 0) { dopp[i] = 0; q[qt++] = i; }
    while (qh < qt) { int x = q[qh++]; for (int y : g.adj[x]) if (dopp[y] > dopp[x] + 1) { dopp[y] = dopp[x] + 1; q[qt++] = y; } }
    int vor = 0; for (int i = 0; i < N; i++) { if (dm[i] < dopp[i]) vor++; else if (dm[i] > dopp[i]) vor--; }
    F[4] = vor * fut;
    double dg = 0, oo = 0;
    for (int i = 0; i < N; i++) {
        int d = t.u[me][i] - t.u[op][i];
        if (d > 0 && d <= 5) { if (canReach(g, t, op, i)) dg -= (6 - d) / 5.0; }
        else if (d <= 0 && d >= -5) { if (canReach(g, t, me, i)) oo += (6 + d) / 5.0; }
    }
    F[5] = dg * fut; F[6] = oo * fut;
    double acc = 0;
    for (int i = 0; i < N; i++) {
        double Pm = 0, Po = 0;
        if (t.tol[me][i] > 0) { Pm = 5.0 * t.tol[me][i]; if (!canReach(g, t, me, i)) Pm *= 0.4; }
        if (t.tol[op][i] > 0) { Po = 5.0 * t.tol[op][i]; if (!canReach(g, t, op, i)) Po *= 0.4; }
        double cap = 5.0 * rem; if (Pm > cap) Pm = cap; if (Po > cap) Po = cap;
        double x = ((t.u[me][i] - t.u[op][i]) + 0.4 * (Pm - Po)) / 8.0;
        acc += x / (1.0 + fabs(x));
    }
    F[7] = acc;
    double pr = 0;
    for (int i = 0; i < N; i++) {
        if (t.u[me][i] == 0 && t.u[op][i] == 0) continue;
        int later = 0; for (int nb : g.adj[i]) { int d = t.u[me][nb] - t.u[op][nb]; later += (d > 0) - (d < 0); }
        if (t.u[me][i] > 0 && later < 0) pr -= 1;
        if (t.u[op][i] > 0 && later > 0) pr += 1;
    }
    F[8] = pr * fut;
    double wm = 0, wo = 0;
    for (int i = 0; i < N; i++) { int d = t.u[me][i] - t.u[op][i]; if (d <= 0) wm += t.u[me][i]; if (d >= 0) wo += t.u[op][i]; }
    F[9] = -(wm - wo);
    int tsm = 0, tso = 0;
    for (int i = 0; i < N; i++) { if (t.u[me][i] > 0) tsm += t.tol[me][i]; if (t.u[op][i] > 0) tso += t.tol[op][i]; }
    F[10] = (tsm - tso) * fut;
    int dist = 0, seenp[5]; double lt = 0;
    for (int i = 0; i < 5; i++) {
        if (a.p[i] < 0) continue;
        bool sn = false; for (int j = 0; j < dist; j++) if (seenp[j] == a.p[i]) sn = true;
        if (!sn) { seenp[dist++] = a.p[i]; if (s.tol[me][a.p[i]] <= 2) lt += (3 - s.tol[me][a.p[i]]) / 2.0; }
    }
    F[11] = -dist; F[12] = -lt;
    if (a.sp >= 0) { F[13] = 1; for (int i = 0; i < 5; i++) if (a.p[i] == a.sp) { F[14] = 1; break; } }
    bool st = true; for (int i = 1; i < 5; i++) if (a.p[i] != a.p[0]) st = false;
    F[15] = st ? 1 : 0;
}

int main(int argc, char** argv) {
    FILE* f = fopen("dataset.txt", "r"); if (!f) return 1;
    vector<Sample> S; char tag[8];
    while (fscanf(f, "%s", tag) == 1) {
        if (tag[0] != 'G') break;
        int n, m, k; fscanf(f, "%d %d %d", &n, &m, &k);
        Graph* g = new Graph(); g->n = n;
        for (int i = 0; i < m; i++) { int a, b; fscanf(f, "%d %d", &a, &b); g->addEdge(a, b); }
        g->finalize(); graphs.push_back(g);
        for (int i = 0; i < k; i++) {
            Sample sm; sm.g = graphs.size() - 1; int t;
            fscanf(f, "%s %d", tag, &t);
            fscanf(f, "%s", tag); for (int j = 0; j < 5; j++) fscanf(f, "%d", &sm.O.p[j]); fscanf(f, "%d", &sm.O.sp);
            fscanf(f, "%s", tag); for (int j = 0; j < 5; j++) fscanf(f, "%d", &sm.M.p[j]); fscanf(f, "%d", &sm.M.sp);
            memset(&sm.s, 0, sizeof(State)); sm.s.turn = t;
            for (int j = 0; j < n; j++) { int a, b, c, d; fscanf(f, "%d %d %d %d", &a, &b, &c, &d); sm.s.u[0][j] = a; sm.s.tol[0][j] = b; sm.s.u[1][j] = c; sm.s.tol[1][j] = d; }
            S.push_back(sm);
        }
    }
    fclose(f);
    // build candidate feature sets for acting player 1
    struct Item { vector<array<double, NF>> F; int act; int g; };
    vector<Item> items; Rng rng(7);
    W w0;
    for (auto& sm : S) {
        const Graph& g = *graphs[sm.g];
        Act M = sm.M, O = sm.O;
        sanitize(g, sm.s, 0, M);
        int badO = sanitize(g, sm.s, 1, O); if (badO > 0) continue;
        { set<int> ds; for (int k = 0; k < 5; k++) if (O.p[k] >= 0) ds.insert(O.p[k]); if (ds.size() > 2) continue; }
        // top-K reachable planets for player 1 by one-step eval vs M
        vector<pair<double,int>> r;
        for (int i = 0; i < g.n; i++) if (canReach(g, sm.s, 1, i)) {
            Act a; for (int k = 0; k < 5; k++) a.p[k] = i; State t = sm.s; stepFast(g, t, M, a);
            double v = evalState(g, t, 1, w0); r.push_back({v, i});
        }
        if (r.empty()) continue;
        sort(r.rbegin(), r.rend());
        vector<int> top; for (int i = 0; i < (int)r.size() && i < 10; i++) top.push_back(r[i].second);
        // always include the planets the opponent actually used
        for (int k = 0; k < 5; k++) if (O.p[k] >= 0 && find(top.begin(), top.end(), O.p[k]) == top.end()) top.push_back(O.p[k]);
        vector<Act> cands; genMoves(g, sm.s, 1, top, cands, 3, true);
        // extra: all-5 with spread on every self for top
        cands.push_back(O);
        Item it; it.act = cands.size() - 1; it.g = sm.g;
        for (auto& a : cands) { array<double, NF> F; feats(g, sm.s, a, M, 1, F.data()); it.F.push_back(F); }
        items.push_back(move(it));
    }
    printf("samples %zu\n", items.size());
    // standardize
    vector<double> mu(NF, 0), sd(NF, 1); long cnt = 0;
    for (auto& it : items) for (auto& F : it.F) { for (int i = 0; i < NF; i++) mu[i] += F[i]; cnt++; }
    for (int i = 0; i < NF; i++) mu[i] /= cnt;
    for (auto& it : items) for (auto& F : it.F) for (int i = 0; i < NF; i++) sd[i] += (F[i] - mu[i]) * (F[i] - mu[i]);
    for (int i = 0; i < NF; i++) sd[i] = max(1e-6, sqrt(sd[i] / cnt)) ;
    // note sd started at 1 -> remove bias
    for (int i = 0; i < NF; i++) { double v = 0; for (auto& it : items) for (auto& F : it.F) v += (F[i] - mu[i]) * (F[i] - mu[i]); sd[i] = max(1e-6, sqrt(v / cnt)); }
    for (auto& it : items) for (auto& F : it.F) for (int i = 0; i < NF; i++) F[i] = (F[i] - mu[i]) / sd[i];
    vector<Item> test, train;
    int mod = argc > 1 ? atoi(argv[1]) : 5;
    for (auto& it : items) { if (mod > 0 && it.g % mod == 0) test.push_back(it); else train.push_back(it); }
    if (mod > 0) items = train;
    printf("train %zu test %zu\n", items.size(), test.size());
    vector<double> wt(NF, 0), m1(NF, 0), m2(NF, 0);
    auto evalSet = [&](const vector<Item>& V, const vector<double>& w, double& ll, double& acc, double& mrank) {
        ll = 0; acc = 0; mrank = 0;
        for (auto& it : V) {
            int n = it.F.size(); vector<double> sc(n); double mx = -1e18;
            for (int j = 0; j < n; j++) { double s = 0; for (int i = 0; i < NF; i++) s += w[i] * it.F[j][i]; sc[j] = s; mx = max(mx, s); }
            double Z = 0; for (int j = 0; j < n; j++) Z += exp(sc[j] - mx);
            ll += sc[it.act] - mx - log(Z);
            int rank = 0; for (int j = 0; j < n; j++) if (sc[j] > sc[it.act] + 1e-12) rank++;
            if (rank == 0) acc++; mrank += rank;
        }
        ll /= V.size(); acc /= V.size(); mrank /= V.size();
    };
    auto evalAll = [&](const vector<double>& w, double& ll, double& acc, double& mrank) { evalSet(items, w, ll, acc, mrank); };
    double ll, acc, mr; evalAll(wt, ll, acc, mr); printf("untrained: ll %.3f top1 %.3f meanrank %.1f\n", ll, acc, mr);
    // Adam gradient ascent
    int epochs = 400; double lr = 0.05, l2 = 0.002;
    for (int ep = 1; ep <= epochs; ep++) {
        vector<double> grad(NF, 0);
        for (auto& it : items) {
            int n = it.F.size(); vector<double> sc(n); double mx = -1e18;
            for (int j = 0; j < n; j++) { double s = 0; for (int i = 0; i < NF; i++) s += wt[i] * it.F[j][i]; sc[j] = s; mx = max(mx, s); }
            double Z = 0; vector<double> p(n); for (int j = 0; j < n; j++) { p[j] = exp(sc[j] - mx); Z += p[j]; }
            for (int j = 0; j < n; j++) p[j] /= Z;
            for (int i = 0; i < NF; i++) { double e = 0; for (int j = 0; j < n; j++) e += p[j] * it.F[j][i]; grad[i] += it.F[it.act][i] - e; }
        }
        for (int i = 0; i < NF; i++) {
            double gr = grad[i] / items.size() - l2 * wt[i];
            m1[i] = 0.9 * m1[i] + 0.1 * gr; m2[i] = 0.999 * m2[i] + 0.001 * gr * gr;
            wt[i] += lr * (m1[i] / (1 - pow(0.9, ep))) / (sqrt(m2[i] / (1 - pow(0.999, ep))) + 1e-8);
        }
        if (ep % 100 == 0) { evalAll(wt, ll, acc, mr); printf("ep %d: ll %.3f top1 %.3f meanrank %.1f\n", ep, ll, acc, mr); }
    }
    if (!test.empty()) { double l2_, a2, r2; evalSet(test, wt, l2_, a2, r2); printf("LEARNED on TEST: ll %.3f top1 %.3f meanrank %.1f\n", l2_, a2, r2); }
    // my current weights (v4) for comparison, expressed in standardized space
    vector<double> cur(NF, 0); // v4: own 20 margin 1.5 danger 30.6 opp 0 vor 33.5 tolw 7 distinct 39.7 lowtol 0 pot 38.9 units 30.7 press 0 endown 200
    double v4[NF] = {20, 200, 1.5, 30.65, 33.49, 30.59, 0, 38.9, 0, 0, 7.04, 39.66, 0, 0, 0, 0};
    for (int i = 0; i < NF; i++) cur[i] = v4[i] * sd[i];
    if (!test.empty()) { double l2_, a2, r2; evalSet(test, cur, l2_, a2, r2); printf("v4 weights on TEST: top1 %.3f meanrank %.1f\n", a2, r2); }
    evalAll(cur, ll, acc, mr); printf("v4 weights: ll %.3f top1 %.3f meanrank %.1f\n", ll, acc, mr);
    printf("learned (raw units, scaled so that own=20):\n");
    double sc = 20.0 / (wt[0] / sd[0]);
    for (int i = 0; i < NF; i++) printf("%s=%.3f ", FN[i], wt[i] / sd[i] * fabs(sc));
    printf("\n");
}
