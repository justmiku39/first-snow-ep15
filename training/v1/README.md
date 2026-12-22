# 初版训练

`dataset.cpp` 从比赛裁判生成的 TXT 回放里提取决策样本，`train.py` 在 CUDA 上分别训练动作和局面价值网络，`pack.py` 将权重量化并编码为 C++ 常量。最终的权重已经嵌入 [初版单文件](../../players/v1/player.cpp)。

这里发布的是训练方法和脚本。训练数据来自本地陪练与自行编写的变体，未打包到公开仓库。用自己的回放可以复现实验流程。样本来自不同比赛时，得到的模型也会不同。

使用 Python 3.12、NumPy 和带 CUDA 支持的 PyTorch 2.8。把官方版本的 `fight.hpp` 放在本目录，准备两个互不重叠的清单 `train.txt`、`test.txt`，每行一个本地回放的路径，建议使用纯英文路径。在本目录执行以下命令。

```powershell
g++ -O3 -std=c++17 -static dataset.cpp -o dataset.exe
Get-Content train.txt | .\dataset.exe train.bin
Get-Content test.txt | .\dataset.exe test.bin
python train.py
python pack.py
```

留出的样本用于挑选训练轮次，不能视作对新对手的独立测试。重新训练后，可用生成的 `weights.inl` 替换源码中 `valueBits`、`policyBits` 的两组定义，然后重新编译和测量决策用时。
