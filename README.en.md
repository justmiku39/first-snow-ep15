<div align="center">

<img src="docs/art/ridge.svg" width="100%" alt="The First Snow fighter on a moonlit mountain ridge">

# First Snow · 初雪

A single-file C++17 fighting bot built for Episode 15 of Meow AI Arena.

[**Open the English match report**](https://justmiku39.github.io/first-snow-ep15/?lang=en) · [中文说明](README.md) · [C++ source](players/v3/player.cpp) · [Full standings](results/v3/ranking.en.csv)

</div>

## The 31-player result

First Snow placed **1st of 31** in an independent expansion of the community tournament. Its overall rating was **+554.80**, ahead of the two-hour GPT-6.3 bot at **+550.85**. The lead was narrow. Resampling whole maps 1,000 times gave a 95% rank interval of 1st to 3rd and a gap interval of −51.53 to +84.32 points.

| Run | Overall rank | Rating | Duel score | Sole first in four-player games | Duels vs. GPT-6.3 (2h) |
|---|---:|---:|---:|---:|---:|
| [Challenge · 31](https://justmiku39.github.io/first-snow-ep15/?lang=en&v=v3) | **1 / 31** | +554.80 | 94.32% | 590 / 672 | 147 W · 61 D · 32 L |
| [Tuned · 21](https://justmiku39.github.io/first-snow-ep15/?lang=en&v=v2) | **1 / 21** | +641.74 | 95.13% | 607 / 672 | 178 W · 27 D · 35 L |
| [Original · 21](https://justmiku39.github.io/first-snow-ep15/?lang=en&v=v1) | 4 / 21 | +398.84 | 79.15% | 547 / 672 | 122 W · 7 D · 111 L |

We used Codex to develop, train and test First Snow without a development time limit. Each run added one frozen build to a historical field. The builds never occupied multiple seats in one ranking. The original bot was frozen before it faced the published entries. Later builds used public opponents and maps during development. These are independent measurements, separate from the video and official standings.

[Watch the final five seconds](https://justmiku39.github.io/first-snow-ep15/?lang=en&v=v3&clip=b002%2F0&frame=1650#replays) · [Compare the two starting seats](https://justmiku39.github.io/first-snow-ep15/?lang=en&v=v3&op=gptfull#standings) · [Inspect the match log](https://justmiku39.github.io/first-snow-ep15/?lang=en&v=v3#logbook)

## How it fights

A jab can land on the fifth frame. Each bot sees opponents six frames late. First Snow combines the delayed observation with its own recent actions to reconstruct the current state. A policy network predicts plausible enemy actions. The official physics engine simulates short sequences, then a value network estimates further HP loss. The bot weighs attacks, evasion and position before returning its next move.

- The two networks are embedded as 8-bit weights in [one C++ file](players/v3/player.cpp). The bot runs on the CPU. Training used an RTX 4060 Laptop GPU.
- The 31-player build keeps the earlier policy network. Its value network was trained on a mix of local matches against original and community entries. We split 6,046 games by match, using 5,580 for training and 466 for validation. The network predicts HP loss over 21 frames.
- Decision inputs include position, ability, timing, seat and the map. The bot does not choose a tactic by display name. The published code includes the weights. Raw training replays and other entrants’ programs stay out of this repository.

See the [training pipeline](training/v2/), [mixed-network notes](training/v3/) and [quantization script](training/v3/combine.py). For a short English walkthrough, read the [training guide](training/README.en.md).

## What counts toward the rating

We retained all **174,192 historical matches** from [the community study](https://github.com/darios-horse/meow-arena-ep15/tree/69344948464a551f821345c075b4e0b38e40c250/full30) and added **7,872 matches** involving First Snow. The [upstream scorer](https://github.com/chen-006/meow-ai-arena/tree/8368186ced430649a8d615022792804e96727209/fight/tournament) refit the entire 182,064-match field.

| Duel opponents | Matches | Wins | Draws | Losses | Score |
|---|---:|---:|---:|---:|---:|
| Original 20 bots | 4,800 | 4,504 | 129 | 167 | 95.18% |
| 10 community additions | 2,400 | 2,183 | 79 | 138 | 92.60% |
| All 30 | 7,200 | 6,687 | 208 | 305 | 94.32% |

**Duels.** A win scores 1, a draw ½ and a loss 0. Each rival played 240 matches across six maps, 20 seeds and both seats. The score column is the fraction of possible points earned.

**Free-for-alls (FFAs).** For the 672 new four-player games we took the schedule of Astra Low (`nova`) and replaced only its seat with First Snow. The original games remain in the historical data. This schedule pits First Snow against the original field in ranked FFAs. The ten additions also face First Snow in the separate reshuffled validation games.

The top four places award 3, 2, 1 and 0 points, sharing the points for tied places. Each kill adds one point. The scorer compares each pair’s total. First Snow placed first alone 590 times. In 147 of those games, another player tied or beat its score on kills. First Snow averaged 1.25 kills per match and earned 91.29% of its available pairwise points.

**Overall rating.** The scorer fits one Bradley–Terry model for duels and another for FFAs, then averages their ratings. A field change affects the fitted values. Compare shared fixtures to measure progress between builds. On the 4,800 matched duels from the original field, the challenge build improved 171 results, lost ground on 159 and matched 4,470.

For each 21-player run, we retained 108,672 historical games and added 4,800 duels and 672 FFAs using the two-hour GPT bot’s FFA schedule. A further 480 exhibitions per run are listed separately.

## Checks and limitations

Removing each map in turn from both the history and the new games gave [six firsts, two seconds and one third](results/v3/map-check.csv). Without Temple, First Snow dropped to third. The main table uses the complete schedule.

The original engine reproduced all **12,605,206 simulation steps** of the 31-player run. First Snow had no reported faults. Its slowest regular step took 3.116 ms against the 10 ms limit. The original table retains a loss in a game where Helium timed out. Rerunning that fixture at lower concurrency turned it into a win. Using that result instead would give +555.09, still first.

A separate [1,640-game validation set](results/v3/validation.json) used different seeds with the same frozen source. None of these matches changed the ratings.

| Validation test | Result |
|---|---|
| 1,080 duels | 1,006 W · 32 D · 42 L, scoring 94.63% |
| 360 reshuffled FFAs | 278 sole firsts, 2 tied firsts, 88.24% pairwise score |
| Raid against GPT-6.3 (2h) with Opus 5.6 and Helium | 71 wins in 100 games |
| Defending alone against Opus 5.6, Helium and DeepSeek | 6 wins in 100 games |

Each opponent appeared in 36 validation FFAs. Against GPT-6.3 (2h), First Snow scored higher in 9, tied in 11 and scored lower in 16. [Compare all 30 rivals](results/v3/ffa-validation.en.csv). All 1,640 replays were checked. Four games had opponent timing faults. The single-worker reruns had no faults and one result changed. The table keeps the original outcomes.

## Play a match locally

Use Windows x64, Python 3.10+ and a C++17 compiler. We used [w64devkit GCC 16.2.0](https://github.com/skeeto/w64devkit/releases/tag/v2.12.1). Put `g++` on the current terminal’s search path and place this repository next to [the pinned arena checkout](https://github.com/chen-006/meow-ai-arena/tree/8368186ced430649a8d615022792804e96727209/fight). Open PowerShell in the `meow-ai-arena` root.

```powershell
Copy-Item -LiteralPath ..\first-snow-ep15\players\v3\player.cpp -Destination .\fight\workspace\snow-v3.cpp
Set-Location fight
python -X utf8 build_engine.py
Set-Location workspace
python -X utf8 match.py check snow-v3.cpp
python -X utf8 match.py duel snow-v3.cpp strong --games 40
```

Some entries adjust search depth to the available CPU time. A live rerun can differ from a stored match.

## Reproduce the numbers

Use the [pinned community checkout](https://github.com/darios-horse/meow-arena-ep15/tree/69344948464a551f821345c075b4e0b38e40c250) alongside the two directories above. Run these commands from `first-snow-ep15`. They read saved data without executing any player binaries.

```powershell
$base = "../meow-arena-ep15/full30/matches.jsonl.gz"
python -X utf8 scripts/check_records.py v3 --history $base
python -X utf8 scripts/score_run.py ../meow-ai-arena/fight v3 --base $base --bootstrap 1000
python -X utf8 scripts/check_extra.py v3
python -X utf8 scripts/score_run.py ../meow-ai-arena/fight v3 --base $base --retest
python -X utf8 scripts/map_check.py ../meow-ai-arena/fight v3 --base $base
python -X utf8 scripts/compare_runs.py v2 v3
python -X utf8 scripts/score_run.py ../meow-ai-arena/fight v1
python -X utf8 scripts/score_run.py ../meow-ai-arena/fight v2
```

The source checksum in [summary.json](results/v3/summary.json) uses LF line endings and UTF-8. The results folder includes [redacted match records](results/v3/matches.jsonl.gz) and [unranked records](results/v3/fresh.jsonl.gz). The browser viewer draws selected states and events from the same runs. It does not include footage or 3D assets from the video.

## Credits and terms

[Original video](https://www.bilibili.com/video/BV1xESczXENK/) · [Meow AI Arena](https://github.com/chen-006/meow-ai-arena) · [Community tournament](https://github.com/darios-horse/meow-arena-ep15) · [Project notices](NOTICE.md)

The community materials, derived weights and associated benchmarks remain subject to the [MITNC-1.0 license and its Section 2 exclusion](COMMUNITY-NOTICE.txt). Retain that notice when redistributing covered materials. The original and tuned 21-player builds were frozen before the community programs entered this project.
