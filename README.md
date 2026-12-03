# Amadeus (ODC Champions 2026 qualification) — minimax bot and findings

C++ bot for the CodinGame "Amadeus" planets game (5 units per turn, tolerance, spread, attrition).

## What to submit
`submission_v11.cpp` — single file, paste into CodinGame as is (C++).

## Results (real-engine test games, 4 games vs each of the top 10)
| Bot | Score vs top 10 | Ladder |
|---|---|---|
| submission_v11.cpp | 9.5/40 = 23.8% | (run interrupted by a resubmit) |
| submission_v10.cpp | 8.5/40 = 21.2% | — |
| submission_v4r.cpp (= v4) | 7.0/40 = 17.5% | 28.98, rank ~166/559 |
| submission_v12.cpp (imitation-learned weights) | 5.5/40 = 13.8% | — |
| teammates' c5 (rollout bot) | 1.5/40 = 3.8% | ~29 average over 4 runs |

Differences under ~10 points on 40 games are within noise.

## How the bot works (`core.hpp`, `mmBot`)
- Ranks every reachable planet by "5 units there" and "5 units there + spread from it" against a passive opponent; keeps the top K (14).
- Moves: 5/0, 4/1, 3/2 over the top-K, each with and without a spread (including spreading from the planet just reinforced).
- Depth-1 simultaneous minimax (my move vs opponent reply), alpha-beta with killer replies, time-capped at 24 ms.
- Evaluation `evalState`: planets owned, margin (capped), danger/opportunity, Voronoi territory, tolerance, potential (units + 5×tolerance), units, attrition pressure, wasted units, end-game ownership.

## Key rules findings
- **Spread right after placing:** placing 5 on X and spreading X in the same turn is legal (spread checks units after placement). X ends at 0, all neighbours +1, costs only 1 tolerance. Top bots spread ~47% of turns; their opening is 5 on the start neighbour closest to the enemy, then spread.
- Tolerance costs 1 per planet assigned per turn, regardless of how many units.
- Attrition: a unit-holding planet loses 1 unit when it has more enemy-controlled than own-controlled neighbours. Top bots put most units where they dominate the neighbourhood.
- Simulator in `core.hpp` reproduces 2139/2148 logged transitions.

## Lessons
- Local self-play / tuning against a ported bot did **not** predict the leaderboard (tuned weights scored worse live). Trust real-engine test games and ladder runs.
- One ladder run swings about ±3 points; 40 test games swing about ±7%.
- Imitation learning of top-bot moves (`imit.cpp`, `build_ds.py`, `dataset.txt`) matched their moves 30–50% (vs 12–20% for our weights) but played worse.
- Widening K from 14 to 20/24: no change in 600 local games.
- Research for next time: Decoupled UCT (SM-MCTS) is the strongest practical search in simultaneous-move games (Lanctot/Lisý/Winands papers).

## Files
- `core.hpp` engine, evaluation, bots. `gen_submit.py <spec> <out.cpp> <K>` builds a submission from a weight spec (`v4.txt`…`v12.txt`) + `submit_mm_main.inc`.
- `sim.cpp` local tournaments and tuner (`./sim A B games seed`).
- `cgbatch.py files gamesPerOpp nOpp` real-engine test batches through the CodinGame API (token in `~/.config/codingame/token`, never committed). Results in `batch_*.log`, `cgbatch_results.jsonl`.
- `logs/`, `logs3/` debug game logs vs top players; `analyze*.py`, `a*.py`, `timeline.py` analysis.
- `Amadeus.cs`, `Referee.cs` original 2018 bot/referee by eulerscheZahl (gist).

## Research attempt: Nash / regret matching at the root
`MMCfg.J < 0` builds a payoff matrix over my top |J| moves x the opponent's top `nashC` replies and solves it with regret matching (RM+), then plays the most likely move of the average strategy. Local result vs v11 (maximin): R=30 48.6%, R=60 46.0% over 400 games, so no gain over plain maximin. Next idea worth real time: Decoupled UCT (SM-MCTS) with rollouts.

## Ladder battle analysis of v11 (59 ranked games, final 27.55, rank 180/567)
`ladder.py` downloads the ranked battles, `lad2.py` summarises them.
- 38 wins / 59; losses are mostly blowouts (0-48, 1-39, 6-43): once behind, we collapse.
- Opponents spread about twice as often as we do late in the game (55% vs 27% of turns in blowouts, 44% vs 12% in other losses, 44% vs 16% even in our wins).
- A flat spread bonus (`spbias`, v13) did NOT fix it: 3.5/30 = 11.7% vs top 10 (v11: 23.8%). The depth-1 search cannot see the multi-turn value of spreading; this needs a deeper search (SM-MCTS / decoupled UCT with rollouts).

## Decoupled UCT at the root (`MMCfg.mcR > 0`)
Top mcR of my moves x top mcC opponent replies, UCB1 per side, rollouts of mcH turns with a greedy+spread policy, leaf = tanh((evalState - rootEval)/mcScale). Local vs v11 (120 games each): 35-42% for H=0..4, 400-4000 iterations, exploration 0.1-0.5. Worse than maximin; the rollout policy is too weak. A stronger rollout policy and deeper tree are needed before this pays off.
