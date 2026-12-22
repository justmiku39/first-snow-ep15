<div align="center">

<img src="docs/art/ridge.svg" width="100%" alt="初雪，雪夜山脊上迎风而立的剑客">

# 初雪 · First Snow

单文件 C++17 格斗 Bot，挑战《AI 算法对抗大赛》第 15 集武林大会。

[**打开互动战报**](https://justmiku39.github.io/first-snow-ep15/)　·　[查看新版源码](players/v2/player.cpp)　·　[完整榜单](results/v2/ranking.csv)　·　[上游项目](https://github.com/chen-006/meow-ai-arena/tree/8368186ced430649a8d615022792804e96727209/fight)

</div>

## 怎么看这组成绩

一记轻拳第 5 帧就能命中，程序看到的对手却比实际晚 6 帧。初雪从已知历史重建局面，预测对手可能使用的招式，再用原版物理引擎比较走位、格挡、替身和攻击。两张量化神经网络随源码一起编译，比赛只使用 CPU。

本项目由 Codex 协助编写和测试。开发没有限时。初版封存后才开始挑战节目选手。优化版在上一轮比赛记录上训练，再锁定程序完整复测。以下是本地独立复测结果，不计入原视频排名或官方排位。

| 版本 | 综合 | 单挑 | 四人混战 | 对两小时版 GPT |
|---|---:|---:|---:|---:|
| [开放优化版](players/v2/) | **第 1 / 21** | **4,495 胜、142 平、163 负** | 607 / 672 独占第一 | 178 胜、27 平、35 负 |
| [初版](players/v1/) | 第 4 / 21 | 3,791 胜、16 平、993 负 | 547 / 672 独占第一 | 122 胜、7 平、111 负 |

原榜 108,672 局保留，另加入 4,800 局单挑与 672 局四人战，再调用上游计分脚本重算。四人战复用两小时版 GPT 的赛程，只在新增场次替换其席位。其余 480 局守擂、上山和强手同场单列。

优化版的单挑得分率由 79.15% 提升到 **95.13%**。面对一小时版 GPT 的锁链，胜场从 17 增加到 152。两组均为 240 局，双方互换座位。

初版最有意思的一组数据来自和两小时版 GPT 的对局。240 局中有 188 局同时在最后 11 帧使用瞬身大招，当时双方同血。0 号位在这 188 局里全部抢先命中，换边看结果很重要。

## 自己打一场

Windows 11 x64，Python 3.10+，编译器用 [w64devkit GCC 16.2.0](https://github.com/skeeto/w64devkit/releases/tag/v2.12.1)。在当前终端让 `g++` 可用。先取得上游 [第 15 集选手包](https://github.com/chen-006/meow-ai-arena/blob/8368186ced430649a8d615022792804e96727209/fight/README.md) 和本项目，假设两个目录并排放置。在上游 `meow-ai-arena` 根目录执行以下 PowerShell 命令。

```powershell
Copy-Item -LiteralPath ..\first-snow-ep15\players\v2\player.cpp -Destination .\fight\workspace\snow-v2.cpp
Set-Location fight
python -X utf8 build_engine.py
Set-Location workspace
python -X utf8 match.py check snow-v2.cpp
python -X utf8 match.py duel snow-v2.cpp strong --games 40
```

在 [战报](https://justmiku39.github.io/first-snow-ep15/) 中按对手、地图、座位或结果筛选，也能直接播放精选回放。重跑比赛时，部分程序的搜索深度会受机器负载影响。用已保存的 [逐局数据](results/v2/matches.jsonl.gz) 重算可避免这种变化。

## 核对成绩

在本仓库根目录运行下面的命令。使用上游原版计分器和已经保存的逐局数据，不需要运行任何选手程序。可选 `--bootstrap 1000` 重新计算地图重抽样区间。

```powershell
python -X utf8 scripts/score_run.py ../meow-ai-arena/fight v1
python -X utf8 scripts/score_run.py ../meow-ai-arena/fight v2
```

[初版训练](training/v1/) · [开放优化版训练](training/v2/) · [查看优化前后的对战记录](https://justmiku39.github.io/first-snow-ep15/?v=v2#logbook)

## 来源

比赛项目来自 [chen-006/meow-ai-arena](https://github.com/chen-006/meow-ai-arena)，原视频由 [喵了个猫了个咪了个猫](https://www.bilibili.com/video/BV1xESczXENK/) 发布。查看 [来源说明](NOTICE.md)。
