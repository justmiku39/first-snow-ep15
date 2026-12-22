# Training First Snow

[English project guide](../README.en.md) · [中文训练记录](v3/README.md) · [Interactive report](https://justmiku39.github.io/first-snow-ep15/?lang=en#method)

To run the bot, compile the published [player.cpp](../players/v3/player.cpp) with the original arena. Its weights are already embedded. The instructions below are for training new weights on your own referee logs.

## Two prediction tasks

| Network | Inputs | Hidden layers | Outputs | What it estimates |
|---|---:|---:|---:|---|
| Policy | 240 | 160, 112 | 56 | Enemy actions, timing, movement and state during the six unseen frames |
| Value | 144 | 96, 64 | 16 | HP loss and damage probabilities for both sides over 8, 21 and 38 frames |

Training labels use the saved match history. At play time the bot receives only the observations allowed by the game. It updates the likelihood of each predicted action as it sees movement, hits, damage and energy use. The game engine simulates possible continuations. Tactical rules and the value estimates help choose a move.

The 21-player tuned build trained on 6,248 local matches and used 521 more for validation. The 31-player challenge build retained that policy network and used the value network from a second set of 5,580 training matches and 466 validation matches. Its best value checkpoint was at epoch 31, with an average absolute error of about 8.53 HP for the 21-frame prediction. These are offline metrics, separate from match outcomes.

## Train on your own data

We used Windows x64, Python 3.12, NumPy, PyTorch 2.8 with CUDA 12.8, a C++17 compiler and an RTX 4060 Laptop GPU. The training script expects CUDA. CPU-only play is supported by the exported bot.

1. Make a scratch copy of [v2](v2/). Copy `fight.hpp` from the [pinned arena workspace](https://github.com/chen-006/meow-ai-arena/tree/8368186ced430649a8d615022792804e96727209/fight/workspace) into that copy.
2. Create a UTF-8 file named `games.tsv`. Each line contains a zero-based seat number, a tab character, then the replay path relative to the list. Use trusted referee TXT files for two-player duels or four-player free-for-alls. Include at least 26 unique games and enough duels for both splits.
3. Run these commands inside the scratch copy. The preparation script shuffles whole games with a fixed seed and allocates every thirteenth match to validation. Both splits can contain the same opponent.

```powershell
g++ -std=c++17 -O3 -static extract.cpp -o extract.exe
python -X utf8 prepare.py games.tsv
python -X utf8 learn.py r3
```

Both scripts use the `r3` tag in this example. The trained files are `r3/policy.pt` and `r3/value.pt`. For an independent second round, repeat in a separate scratch copy with a different match list. Keep each set together. The published match summaries omit frame-level training inputs, so they cannot reconstruct the original checkpoints.

We tested the example on 78 local referee replays. The split produced 23,935 training positions and 2,462 validation positions across 72 and 6 games, respectively. Both models trained on an RTX 4060 Laptop GPU, and the resulting test bot passed the upstream match check. This small example only checks that the pipeline works. The rated builds use the larger data sets described above.

## Export the networks

Suppose the two working copies are `scratch/round1` and `scratch/round2` under the repository root. From the root, run the following commands with fresh output filenames.

```powershell
python -X utf8 training/v3/combine.py scratch/round1/r3 scratch/round2/r3 scratch/blended.inl
python -X utf8 scripts/rebuild_weights.py players/v3/player.cpp scratch/blended.inl scratch/candidate.cpp
```

The first directory supplies the policy and the second supplies the value network. To export both from one round, use its directory twice. The packer checks layer shapes and finite values, then quantizes each output channel to signed 8-bit weights with a floating-point scale and bias. The rebuild script checks the array sizes and source length.

Copy the candidate into the arena workspace, run `python -X utf8 match.py check candidate.cpp`, and test both seats on seeds held out of development. The [verification scripts](../scripts/) can check the published runs without retraining.

If you use community-derived materials, retain the [upstream MITNC-1.0 notice and its Section 2 restrictions](../COMMUNITY-NOTICE.txt). The [project notices](../NOTICE.md) identify both sources.
