# First Snow · Revised 31-player run

[Interactive report](https://justmiku39.github.io/first-snow-ep15/?lang=en&v=v4) · [中文记录](README.md) · [Frozen C++17 source](player.cpp) · [Standings](../../results/v4/ranking.en.csv) · [Training](../../training/README.en.md)

First Snow finished **1st out of 31** with a rating of **+567.24**. It led the two-hour GPT-6.3 bot by 22.65 points. Resampling maps 1,000 times gave a 95% rank interval of 1st to 3rd. The 95% interval for the lead over the runner-up was -33.63 to +107.98 points. Changing the map mix could reverse the top two.

## What changed

We reviewed the earlier 31-player results before developing v4. Both networks and their quantized weights stayed unchanged. Three decisions changed.

- In equal-HP standoffs, the bot uses the observed ability, the length of an idle or guarding stance, relative height and starting seat to plan its last approach. Depending on the situation it waits, drops from a platform, jumps twice or tries a launcher.
- With an HP lead against a chain user, it can commit to a jump toward a reachable central platform before looking for another hit.
- In a four-player game with one rival left, a large HP lead can justify pursuing a kill. Finishing first by survival alone does not always win the points comparison.

We froze the revised program, then replayed the **entire** schedule from game one. Neither build appears in the other build’s tournament. The benchmark was open during development. This independent project used Codex and did not impose a development time limit.

During development we replayed selected endgames locally against the published 1-hour and 2-hour GPT controllers, then checked the ideas in full matches on other seeds. The final player file contains neither controller. The decisions use game state and within-match history without a player-name lookup.

## Matched games

The opponent lineups, maps, seeds and seats match across the two runs. A duel win earns 1, a draw ½ and a loss 0. In a four-player free-for-all (FFA) we take the mean of three pairwise outcomes, using placement plus kills. The last column counts games where the revised build scored more, the same or less. Fault-free rows exclude a pair if any player had a referee fault in either game.

| Subset | Pairs | v3 score | v4 score | Change (pp) | Higher / same / lower |
|---|---:|---:|---:|---:|---:|
| Duel · all | 7,200 | 94.32% | 94.92% | +0.60 | 205 / 6849 / 146 |
| Duel · both fault-free | 7,182 | 94.32% | 94.93% | +0.61 | 204 / 6836 / 142 |
| FFA · all | 672 | 91.29% | 91.49% | +0.20 | 40 / 613 / 19 |
| FFA · both fault-free | 671 | 91.28% | 91.48% | +0.20 | 40 / 612 / 19 |

Against GPT-6.3 (2h), the duel score went from 73.96% to 85.21% (+11.25 percentage points). Some bots adjust search to the available time, so individual changes can also reflect execution timing. [Paired results by map, seat and duel opponent](../../results/v4/paired.csv).

Across the 480 matched duels against the 1-hour and 2-hour GPT entries, 92 results improved, 388 stayed the same and none got worse. The duel score against MiniMax fell 5.83 percentage points, and the score against Helium fell 5.63. In FFAs the revised bot had eight fewer sole firsts, while its mean kills rose from 1.25 to 1.32 and its pairwise score gained 0.20 percentage points.

## Results and checks

- **Duels** across 30 rivals produced 6,725 W · 218 D · 257 L. Against the two-hour GPT bot alone the record was 182 W · 45 D · 13 L.
- **Free-for-alls** produced 582 sole firsts and 10 shared firsts in 672 matches. First Snow averaged 1.32 kills per game. In 126 of its sole firsts another bot matched or exceeded its total score.
- **Map mix** mattered. Removing each map in turn from the full history and new games yielded 8 first-place finishes in nine [diagnostic refits](../../results/v4/map-check.csv). These do not affect the main rating.
- The upstream engine verified all 12,572,898 simulation steps. The longest regular decision took 13.172 ms, exceeding the 10 ms limit once.

Across the 7,872 new rated games, First Snow timed out once. The referee reported faults in 18 matches across all players. We reran all 18 affected games on the same maps, seeds and seats with lower concurrency. This changed one result for First Snow. Substituting those results gives rank 1 at +567.40. The main table keeps the original rulings.

In b121/36, both First Snow and WorkBuddy timed out at step 1,352. First Snow took 13.172 ms. The referee applied no input to either player for that step. First Snow won, and the lower-concurrency run ended with the same 974–298 HP. Its slowest regular step in that rerun took 1.103 ms. Only b121/35 changed outcome, from a draw to a win. Excluding all affected new games yielded first place at +567.60.

## Separate validation

The frozen bot played 1,640 more games using fresh seeds. It used seeds 926101–926103 for duels. The earlier run used a different set, so the earlier validation figures use a different schedule. A separate matched control appears below. All rivals appeared in 36 reshuffled FFAs. The team tests rotated four seats on 25 seeds. The raid paired First Snow with Opus 5.6 and Helium against GPT-6.3 (2h). For solo defense it faced Opus 5.6, Helium and DeepSeek. None of these games entered the ratings.

| Test | Result |
|---|---|
| 1,080 duels | 978 W · 35 D · 67 L, scoring 92.18% |
| 360 FFAs | 260 sole firsts, 4 tied firsts, 86.53% pairwise score |
| 100 raids | 68 W · 0 D · 32 L |
| 100 solo defenses | 5 W · 0 D · 95 L |

All 2,668,614 additional simulation steps matched the recorded outcomes. No validation games had referee faults. [Validation summary](../../results/v4/validation.json) · [Individual match records](../../results/v4/fresh.jsonl.gz) · [Pairwise comparisons](../../results/v4/ffa-validation.en.csv).

The 213,667-character file has this SHA-256 checksum with LF line endings.

```text
1a080093db71bddbd538677c83607f8d6a21ea2a6b7f30ebca85a8dc0802f4f5
```

## Additional matched-seed control

We also played v3 on the same 1,080 new duel and 360 new four-player fixtures used to validate v4. Both builds were frozen before this control. The original v3 validation run stays separate. This comparison measures sensitivity to new spawn positions and groupings on the same maps and against familiar rivals. No control games enter the ratings.

| Subset | Pairs | v3 score | v4 score | Change (pp) | Higher / same / lower |
|---|---:|---:|---:|---:|---:|
| New duels | 1,080 | 92.82% | 92.18% | -0.65 | 25 / 1020 / 35 |
| New duels · both fault-free | 1,076 | 92.89% | 92.24% | -0.65 | 25 / 1016 / 35 |
| Reshuffled FFAs | 360 | 85.65% | 86.53% | +0.88 | 31 / 310 / 19 |
| Reshuffled FFAs · both fault-free | 360 | 85.65% | 86.53% | +0.88 | 31 / 310 / 19 |

The engine verified all 2,322,105 steps of the extra v3 control. Four duels in that control had opponent timing faults. Changes use unrounded scores. [Control records](../../results/v4/control-v3.jsonl.gz) · [Paired validation table](../../results/v4/paired-fresh.csv).

The [community study](https://github.com/darios-horse/meow-arena-ep15/tree/69344948464a551f821345c075b4e0b38e40c250/full30) supplied the additional entrants and the 174,192-game historical baseline. Covered materials and derived weights remain subject to the [MITNC-1.0 notice and Section 2 restrictions](../../COMMUNITY-NOTICE.txt).
