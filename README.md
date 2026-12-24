# PvZ-assessment
# PvZQt：植物大战僵尸 Qt 学习项目

使用 Qt 6 Widgets 和 C++17 制作的单关卡植物大战僵尸项目。项目采用素材包中的背景、卡片、植物和僵尸 GIF、阳光、铲子、结算图片及 PCM 音频，通过 `QPainter`、`QMovie` 和 `QSoundEffect` 实现完整游戏流程。

## 当前功能

- 等待界面、开始按钮和“好…… → 准备…… → 开始!”开场字幕
- 960×720 窗口、真实草坪背景和 5×9 隐形点击网格
- 植物商店、三张卡片、费用、冷却和选中状态
- 向日葵、豌豆射手、坚果墙及独立 GIF 动画
- 坚果墙完整、受损、严重受损三种状态
- 天降阳光、点击收集、向日葵定时产出
- 普通僵尸与路障僵尸的多波进攻
- 僵尸行走、受击、啃食、死亡四种状态
- 豌豆索敌、飞行、碰撞、扣血、命中特效和死亡
- 右上角关卡进度和波次提示
- 胜负判定、结算画面和“再来一局”
- 空格或 `P` 暂停，暂停时冻结全部逻辑和 GIF
- 铲子移除植物，不返还阳光
- 背景音乐及种植、收集、命中山音效
- 不显示血条，状态通过动画表现

## 操作

| 操作 | 效果 |
| --- | --- |
| 左键点击按钮、卡片、阳光或格子 | 开始、选卡、收集或种植 |
| 选卡后点击空格 | 种植植物 |
| 左键点击铲子槽，再点击植物 | 移除植物 |
| 右键 | 取消选卡和铲子 |
| 空格 / `P` | 暂停或继续 |
| 暂停时左键点击任意位置 | 继续游戏 |
| 结算时点击“再来一局” | 直接重新开始 |

## 工程结构

```text
PvZQt
├─ CMakeLists.txt
├─ main.cpp
├─ mainwindow.h
├─ mainwindow.cpp
├─ mainwindow.ui
├─ gamewidget.h
├─ gamewidget.cpp       游戏状态、输入、帧循环和绘制
├─ soundmanager.h
├─ soundmanager.cpp     背景音乐和短音效
├─ resources.qrc        图片、GIF、WAV 资源表
├─ assets/              图片、GIF 和 PCM WAV 素材
└─ README.md
```


## 核心实现

- GameWidget：继承 QWidget，负责事件、游戏更新和全部绘制
- GameState：Waiting / Starting / Playing / Won / Lost
- ZombieMode：Walking / Hit / Eating / Dying
- onFrame()：通过 QElapsedTimer 获取 dt，统一更新植物、阳光、豌豆、僵尸和波次
- paintEvent()：按背景、格子反馈、植物、豌豆、僵尸、特效、阳光、顶栏、覆盖层的顺序绘制
- QMovie：每株植物和每只僵尸独立播放 GIF
- QSoundEffect：背景音乐及种植、收集、命中音效
- resources.qrc：所有素材嵌入可执行文件
- CMAKE_AUTORCC ON：确保 qrc 资源参与编译
