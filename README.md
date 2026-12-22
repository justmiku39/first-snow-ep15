<div align="center">

<img src="docs/art/ridge.svg" width="100%" alt="初雪，雪夜山脊上迎风而立的剑客">

# 初雪 · First Snow

[English README](README.en.md)　·　[English match report](https://justmiku39.github.io/first-snow-ep15/?lang=en)

单文件 C++17 格斗 Bot，挑战《AI 算法对抗大赛》第 15 集武林大会。

[**打开互动战报**](https://justmiku39.github.io/first-snow-ep15/?lang=zh)　·　[查看新版源码](players/v4/player.cpp)　·　[完整榜单](results/v4/ranking.csv)　·　[上游项目](https://github.com/chen-006/meow-ai-arena/tree/8368186ced430649a8d615022792804e96727209/fight)

</div>

## 从 21 席到 31 席

### 改进版 v4

初雪在 31 席独立扩展榜上排名第一，综合分 +567.24，领先第二名两小时版 GPT-6.3（+544.59）22.65 分。按地图重抽样 1,000 次，综合名次的 95% 区间为第 1 至 3 名，两者分差的 95% 区间为 [-33.63, +107.98]。分差区间跨过零，换一批地图可能改变两者的次序。

[**查看改进版战报**](https://justmiku39.github.io/first-snow-ep15/?lang=zh&v=v4) · [逐局对照和复测记录](players/v4/) · [逐组对照 CSV](results/v4/paired.csv) · [两版同步看最后五秒](https://justmiku39.github.io/first-snow-ep15/?lang=zh&v=v4&case=b001%2F30&tick=1733#compare)

这次保留两张网络的权重，调整同血残局的出招时机、对锁链的跳台路线和混战追击。查看首轮结果后重新调试，封存新程序，再从第一局开始完整重打。两版使用完全相同的地图、种子和座位。相对首轮，单挑得分率提高 0.60 个百分点，四人战两两比较得分率提高 0.20 个百分点。

- 7,200 局单挑为 6,725 胜、218 平、257 负。对两小时版 GPT 为 182 胜、45 平、13 负。672 局四人战中 582 场独占第一，场均击杀 1.32 次。
- 新增计分赛有 18 局发生故障，其中初雪有 1 局。逐帧核验 12,572,898 个模拟步，主榜保留全部原判。
- 另打 1,640 场验证赛，单挑得分率 92.18%，四人战 260 场独占第一。三对一上山 68 胜，守擂 5 胜。这组验证赛使用与首轮验证不同的种子，不参加排名。

用新种子固定两版的对手、地图与座位，另外配对 1,440 场。单挑得分率由 92.82% 变为 92.18%，四人战两两得分率由 85.65% 变为 86.53%。[新种子对照表](results/v4/paired-fresh.csv)。

页面默认打开改进版。下方同时保留了从检查点续跑完成的首轮成绩。

### 首轮挑战版 v3

首轮初雪也排第一，综合分 +554.80，领先两小时版 GPT-6.3 共 3.95 分。按地图重抽样 1,000 次，综合名次的 95% 区间为第 1 至 3 名，两者分差的 95% 区间为 [-51.53, +84.32]。分差区间跨过零，换一批地图可能改变两者的次序。

一记轻拳第 5 帧就能打中，程序看到的对手却比实际晚 6 帧。初雪从历史重建局面，让一张网络预测对手动作，再用原版物理引擎试走，用另一张网络估计短期损血。两张网络的权重都以 8 位整数装进同一个 C++17 文件，实战只用 CPU。

| 版本 | 综合排名 | 综合分 | 单挑得分率 | 四人战独占第一 | 对两小时版 GPT 的单挑 |
|---|---:|---:|---:|---:|---:|
| [改进版 · 31 席](players/v4/) | **1 / 31** | +567.2 | 94.92% | 582 / 672 | 182 胜、45 平、13 负 |
| [挑战版 · 31 席](players/v3/) | **1 / 31** | +554.8 | 94.32% | 590 / 672 | 147 胜、61 平、32 负 |
| [优化版 · 21 席](players/v2/) | **1 / 21** | +641.7 | 95.13% | 607 / 672 | 178 胜、27 平、35 负 |
| [初版 · 21 席](players/v1/) | **4 / 21** | +398.8 | 79.15% | 547 / 672 | 122 胜、7 平、111 负 |

这是由 Codex 协助开发的个人独立补测，开发不限时。初版在与节目选手交手前封存，后续版本使用已公开的对手训练和调试。成绩不计入原视频或官方排位。每一版都单独加入历史榜，初雪的不同版本不互相占位。参赛阵容会改变实力分，跨榜比较时宜看相同对局的变化。

### 31 席的对手和赛程（以下示例取 v3）

在 [社区 30 席基准](https://github.com/darios-horse/meow-arena-ep15/tree/69344948464a551f821345c075b4e0b38e40c250/full30) 的 174,192 局历史成绩上，加入初雪的 7,200 局单挑和 672 局混战，使用[原版计分器](https://github.com/chen-006/meow-ai-arena/tree/8368186ced430649a8d615022792804e96727209/fight/tournament)对 182,064 局一起重算。没有替换历史成绩。

- 30 位对手各打 240 局，6 张地图、20 个种子、双方换边。首轮挑战版总计 6,687 胜、208 平、305 负。其中节目原有 20 位对手的得分率为 95.18%，补测新增 10 位为 92.60%。胜得 1 分，平得半分。
- 按 30 席补测的方法，在新增的 672 场四人局里用初雪替换补测对手 nova，复用其余选手、种子、地图和座次。补测选手之间的直接交锋来自单挑。混战第 1 至 4 名分别计 3、2、1、0 分，并列平分，每次击杀加 1 分，再按总分两两比较。初雪场均 1.25 次击杀，两两得分率为 91.29%。
- 单挑和混战分别拟合 Bradley–Terry 模型，各占综合分的一半。展示的综合排名使用裁判原判，包括计时故障局。
- 另打 [1,640 局不同种子的验证赛](results/v3/validation.json)，其中 1,080 局单挑得分率为 94.63%。360 局四人战重新分组，让新老对手都有机会同场。初雪独占第一 278 场。其余 200 局三对一，全部验证赛单列。

[两小时版 GPT 的换边成绩](https://justmiku39.github.io/first-snow-ep15/?v=v3&op=gptfull#standings) · [Astra Low 的六图表现](https://justmiku39.github.io/first-snow-ep15/?v=v3&op=nova#standings) · [逐局记录](https://justmiku39.github.io/first-snow-ep15/?v=v3#logbook)

[逐张去掉一幅地图后重算](results/v3/map-check.csv)，初雪在九次复算中有六次第一、两次第二、一次第三。去掉古寺时降至第三。历史场次和新增场次同时去掉这幅图，完整主榜始终使用九张地图。

### 21 席的口径

保留节目公布的 108,672 局历史成绩，各加入 4,800 场单挑与 672 场四人战，四人赛程替入两小时版 GPT 的座位。每版另有 480 局加赛单列。开放优化版的单挑得分率由初版的 79.15% 提高到 95.13%。对一小时版 GPT 的锁链，胜场从 17 增至 152。

## 自己打一场

Windows 11 x64，Python 3.10+，编译器用 [w64devkit GCC 16.2.0](https://github.com/skeeto/w64devkit/releases/tag/v2.12.1)。在当前终端让 `g++` 可用。先取得上游 [第 15 集选手包](https://github.com/chen-006/meow-ai-arena/blob/8368186ced430649a8d615022792804e96727209/fight/README.md) 和本项目，假设两个目录并排放置。在上游 `meow-ai-arena` 根目录执行以下 PowerShell 命令。

```powershell
Copy-Item -LiteralPath ..\first-snow-ep15\players\v4\player.cpp -Destination .\fight\workspace\snow-v4.cpp
Set-Location fight
python -X utf8 build_engine.py
Set-Location workspace
python -X utf8 match.py check snow-v4.cpp
python -X utf8 match.py duel snow-v4.cpp strong --games 40
```

在 [战报](https://justmiku39.github.io/first-snow-ep15/) 中按对手、地图、座位或结果筛选，也能直接播放精选回放。重跑比赛时，部分程序的搜索深度会受机器负载影响。用已保存的 [逐局数据](results/v3/matches.jsonl.gz) 重算可避免这种变化。

## 核对成绩

先按上面的说明取得原版比赛目录。复算 31 席还需要 [固定版本的历史记录](https://github.com/darios-horse/meow-arena-ep15/tree/69344948464a551f821345c075b4e0b38e40c250/full30/matches.jsonl.gz)，将社区仓库放在本项目旁边，名为 `meow-arena-ep15`。在本仓库根目录运行。核对记录和重算分数都无需执行对手程序。

```powershell
$base = "../meow-arena-ep15/full30/matches.jsonl.gz"
python -X utf8 scripts/check_records.py v4 --history $base
python -X utf8 scripts/score_run.py ../meow-ai-arena/fight v4 --base $base --bootstrap 1000
python -X utf8 scripts/check_extra.py v4
python -X utf8 scripts/paired_field.py v3 v4
python -X utf8 scripts/paired_field.py v3 v4 --validation
python -X utf8 scripts/map_check.py ../meow-ai-arena/fight v4 --base $base
python -X utf8 scripts/score_run.py ../meow-ai-arena/fight v4 --base $base --retest
python -X utf8 scripts/check_records.py v3 --history $base
python -X utf8 scripts/score_run.py ../meow-ai-arena/fight v3 --base $base
python -X utf8 scripts/map_check.py ../meow-ai-arena/fight v3 --base $base
python -X utf8 scripts/compare_runs.py v2 v3
python -X utf8 scripts/check_extra.py v3
python -X utf8 scripts/score_run.py ../meow-ai-arena/fight v3 --base $base --retest

python -X utf8 scripts/score_run.py ../meow-ai-arena/fight v1
python -X utf8 scripts/score_run.py ../meow-ai-arena/fight v2
```

`score_run.py` 可加 `--bootstrap 1000` 重算地图抽样区间。若该版有计时复测，`--retest` 单独替入对应复测场次，原表不变。`compare_runs.py` 只比较两个版本对阵同一对手、同一地图、同一种子、同一座位的单挑。

[初版训练](training/v1/) · [开放优化版训练](training/v2/) · [31 席版网络与量化](training/v3/)

## 来源与限制

比赛项目来自 [chen-006/meow-ai-arena](https://github.com/chen-006/meow-ai-arena)，原视频由 [喵了个猫了个咪了个猫](https://www.bilibili.com/video/BV1xESczXENK/) 发布。来自 [darios-horse/meow-arena-ep15](https://github.com/darios-horse/meow-arena-ep15/tree/69344948464a551f821345c075b4e0b38e40c250) 的补测材料及衍生权重、基准等保留 [MITNC-1.0 附加限制](COMMUNITY-NOTICE.txt)。详见 [来源说明](NOTICE.md)。
