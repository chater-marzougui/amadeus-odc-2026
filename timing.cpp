#define main sim_main
#include "sim.cpp"
#undef main
int main() {
    Rng mr(5); double mx = 0, sum = 0; long cnt = 0;
    for (int gi = 0; gi < 12; gi++) {
        Graph g = genMap(mr, 90);
        State s; initState(g, s); Rng rng(gi + 1);
        MMCfg c; c.w = W(); c.K = 12; c.timeMs = 24; c.maxPairs = 1LL << 40;
        c.w.own = 60; c.w.pot = 97; c.w.k = 0.7; c.w.c = 10; c.w.units = 43; c.w.press = 27; c.w.danger = 90; c.w.opp = 60; c.w.vor = 60; c.w.margin = 20; c.w.distinct = 70;
        while (s.turn < g.n) {
            Act a[2];
            double t0 = nowMs(); a[0] = mmBot(g, s, 0, rng, c); double dt = nowMs() - t0;
            mx = max(mx, dt); sum += dt; cnt++;
            a[1] = eulerBot(g, s, 1, rng, 2000);
            for (int p = 0; p < 2; p++) sanitize(g, s, p, a[p]);
            stepFast(g, s, a[0], a[1]);
        }
    }
    printf("moves=%ld avg=%.2fms max=%.2fms\n", cnt, sum / cnt, mx);
}
