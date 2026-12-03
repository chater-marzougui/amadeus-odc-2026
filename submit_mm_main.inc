
// ---------------- CodinGame I/O ----------------
int main() {
    int n, m;
    if (scanf("%d %d", &n, &m) != 2) return 0;
    static Graph g;
    g.n = n;
    for (int i = 0; i < m; i++) { int a, b; if (scanf("%d %d", &a, &b) != 2) return 0; g.addEdge(a, b); }
    g.finalize();
    MMCfg cfg = makeCfg();
    cfg.timeMs = 24;
    cfg.maxPairs = 100000000LL;
    Rng rng(20240607ULL);
    int turn = 0;
    while (true) {
        State s;
        memset(&s, 0, sizeof(s));
        s.turn = turn;
        for (int i = 0; i < n; i++) {
            int mu, mt, eu, et, can;
            if (scanf("%d %d %d %d %d", &mu, &mt, &eu, &et, &can) != 5) return 0;
            s.u[0][i] = mu; s.tol[0][i] = mt; s.u[1][i] = eu; s.tol[1][i] = et;
        }
        if (turn == 0) {
            for (int i = 0; i < n; i++) { if (s.u[0][i] > 0) g.st[0] = i; if (s.u[1][i] > 0) g.st[1] = i; }
            computeChoke(g);
        }
        Act a = mmBot(g, s, 0, rng, cfg);
        sanitize(g, s, 0, a);
        int fallback = 0;
        for (int i = 0; i < n; i++) if (canReach(g, s, 0, i)) { fallback = i; break; }
        for (int i = 0; i < 5; i++) printf("%d\n", a.p[i] < 0 ? fallback : a.p[i]);
        if (a.sp >= 0) printf("%d\n", a.sp); else printf("NONE\n");
        fflush(stdout);
        turn++;
    }
}
