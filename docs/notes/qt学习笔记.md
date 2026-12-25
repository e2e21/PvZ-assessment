
# qt学习笔记

主要分为qt使用方法和植物大战僵尸制作思路两块。

## 1. Qt 使用方法

### 1.1 Qt 环境与项目创建

常用组成：

- Qt：提供界面、绘图、动画、定时器、音频、网络等能力
- Qt Creator：编写、构建、调试和运行 Qt 项目
- CMake：管理源文件、依赖库、资源文件和安装部署
- 编译器：如 MinGW 64-bit 或 MSVC

在 Qt Creator 中创建项目时，可选择：

- Application (Qt) → Qt Widgets Application
- 构建系统选择 CMake
- 类名通常使用 `MainWindow`
- 基类选择 `QMainWindow` 或 `QWidget`

项目常见文件：

```text
CMakeLists.txt  构建配置
main.cpp        程序入口
mainwindow.h    主窗口声明
mainwindow.cpp  主窗口实现
mainwindow.ui   默认界面描述
```

Qt Creator 中常用操作：

- 构建：只编译项目
- 运行：启动程序
- Debug：单步调试、查看变量和调用栈
- Release：优化构建，用于最终发布
- 执行 CMake：修改 `CMakeLists.txt` 或 qrc 后重新生成工程

---

### 1.2 CMakeLists.txt

最小 Qt Widgets 项目：

```cmake
cmake_minimum_required(VERSION 3.19)
project(PvZQt LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets)

qt_standard_project_setup()

qt_add_executable(PvZQt
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    gamewidget.cpp
    gamewidget.h
    resources.qrc
)

target_link_libraries(PvZQt
    PRIVATE
        Qt::Core
        Qt::Widgets
)
```

关键内容：

- `find_package(Qt6 ...)`：查找 Qt 模块
- `Qt::Core`、`Qt::Widgets`：Qt 的 versionless target，在当前找到的 Qt 版本中指向对应模块
- `qt_standard_project_setup()`：启用 Qt 推荐的 CMake 配置
- `qt_add_executable()`：创建 Qt 可执行目标
- `WIN32`：Windows 下不显示额外控制台
- `MACOSX_BUNDLE`：macOS 应用包格式

如果使用 `.qrc` 资源文件，必须显式开启自动资源编译：

```cmake
set(CMAKE_AUTORCC ON)
```

可选 Qt Multimedia：

```cmake
find_package(Qt6 6.5 QUIET COMPONENTS Multimedia)

if(TARGET Qt6::Multimedia)
    target_link_libraries(PvZQt PRIVATE Qt6::Multimedia)
    target_compile_definitions(PvZQt PRIVATE HAS_QT_MULTIMEDIA=1)
endif()
```

这样在安装 Multimedia 时启用音频，未安装时仍可静音编译。（我的制作中有选用）

---

### 1.3 QMainWindow 与 QWidget

`QMainWindow` 是主窗口框架，可带菜单栏、工具栏和状态栏。

`QWidget` 是最基础的界面控件，可作为：

- 普通容器
- 自定义按钮
- 自绘画布
- 游戏主控件

主窗口接入自定义画布：

```cpp
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    menuBar()->hide();
    statusBar()->hide();

    setWindowTitle(QStringLiteral("植物大战僵尸"));
    setCentralWidget(new GameWidget(this));
    setFixedSize(960, 720);
}
```


- `.ui` 文件只负责布局和控件属性
- `.ui` 不会自动生成 `paintEvent()`、`mouseMoveEvent()` 等业务代码
- 自定义绘制、鼠标逻辑要写在 C++ 文件中
- `setCentralWidget()` 会接管 `GameWidget` 的生命周期（把 `MainWindow` 设成 `GameWidget` 的父对象,Qt中父对象被销毁时子对象自动销毁）

---

### 1.4 信号与槽、QTimer 和 QElapsedTimer

信号与槽用于对象之间通信：

```cpp
connect(m_timer, &QTimer::timeout,
        this, &GameWidget::onFrame);
```

使用现代连接方式时有编译期检查：

- 接收者必须是 `QObject` 派生对象
- 使用 `Q_OBJECT` 宏的类需要 `AUTOMOC`
- 槽函数可以是普通成员函数，也可以使用 lambda

定时器的常见写法：

```cpp
m_frameTimer = new QTimer(this);
m_frameTimer->setTimerType(Qt::PreciseTimer);
m_frameTimer->setInterval(16);
connect(m_frameTimer, &QTimer::timeout, this, &GameWidget::onFrame);
m_frameTimer->start();
```

不假设每次固定经过 16 毫秒。使用 `QElapsedTimer` 计算真实时间差：

```cpp
const double dt = qBound(
    0.0,
    static_cast<double>(m_frameClock.restart()) / 1000.0,
    0.05);
```

`dt` 的作用：

- 移动使用“速度 × dt”
- 冷却使用“剩余时间 - dt”
- 动画计时使用“计时器 ± dt”
- 限制最大 `dt`，避免窗口拖动或卡顿后实体瞬移

---

### 1.5 Qt 事件系统

常见事件函数：

```cpp
void paintEvent(QPaintEvent *event) override;
void mouseMoveEvent(QMouseEvent *event) override;
void mousePressEvent(QMouseEvent *event) override;
void mouseReleaseEvent(QMouseEvent *event) override;
void leaveEvent(QEvent *event) override;
void keyPressEvent(QKeyEvent *event) override;
```

鼠标移动：

- 构造函数调用 `setMouseTracking(true)` 后，即使不按住鼠标也会触发 `mouseMoveEvent()`
- `event->position()` 返回 `QPointF`
- 状态改变后调用 `update()` 请求重绘

键盘输入：

```cpp
setFocusPolicy(Qt::StrongFocus);
```

让控件能获得键盘焦点。点击后可以调用：

```cpp
setFocus(Qt::MouseFocusReason);
```

`update()` 不会立即执行 `paintEvent()`，它只是把重绘请求放进事件循环。事件处理应尽快返回，不要在事件函数中写无限循环。

---

### 1.6 QPainter 绘制

`paintEvent()` 是控件 **重绘入口**：

```cpp
void GameWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
}
```

**常用能力**：

- `setPen()`：边框和线条
- `setBrush()`：填充颜色或渐变
- `setFont()`：文字字体
- `drawLine()`、`drawRect()`、`drawEllipse()`、`drawRoundedRect()`
- `drawPixmap()`：绘制图片
- `drawText()`：绘制文本
- `setOpacity()`：透明度和淡入淡出
- `setClipPath()`：限制绘制区域

状态必须成对保存和恢复：

```cpp
painter.save();
painter.setOpacity(0.5);
// 绘制内容
painter.restore();
```

否则笔、画刷、字体、透明度或形变会影响后续绘制。

**/*图层顺序非常重要*/**：

```text
背景
→ 地图反馈
→ 植物
→ 豌豆
→ 僵尸
→ 特效
→ 阳光
→ 顶部界面
→ 弹窗或结算层
```

后绘制的内容会覆盖先绘制的内容。

---

### 1.7 Qt 资源系统 resources.qrc

将图片、GIF 和音频复制到 `assets` 后，在 `resources.qrc` 中登记：

```xml
<RCC>
    <qresource prefix="/assets">
        <file alias="game_background.png">assets/game_background.png</file>
        <file alias="plant_sunflower.gif">assets/plant_sunflower.gif</file>
        <file alias="bgm_game.wav">assets/bgm_game.wav</file>
    </qresource>
</RCC>
```

访问路径：

- 图片和 GIF：`:/assets/xxx.png`
- 音频 URL：`qrc:/assets/xxx.wav`

命名建议：

- 使用小写英文、数字和下划线
- 不建议在代码资源名中使用空格和中文

**`CMAKE_AUTORCC ON` 必须开启，否则 qrc 没有编译进程序。**

检查资源是否成功加载：

```cpp
if (image.isNull()) {
    qWarning() << "图片加载失败";
}
```

---

### 1.8 QPixmap 与 QMovie

**静态图片**：

```cpp
QPixmap pixmap;
pixmap.load(QStringLiteral(":/assets/pea.png"));
```

绘制并缩放：

```cpp
const QRectF target(x, y, width, height);
painter.drawPixmap(target, pixmap, QRectF(pixmap.rect()));
```

动画 GIF 有两种常见加载方式：

- `QPixmap`：读入 GIF 时只保留第一帧（刚开始布置植物图像时用过）
- `QMovie`：可以按 GIF 帧顺序持续播放（补充更新之后改用）

创建动画：

```cpp
QMovie *movie = new QMovie(path, QByteArray(), this);
movie->setCacheMode(QMovie::CacheAll);
movie->start();
```

绘制当前帧：

```cpp
const QPixmap frame = movie->currentPixmap();
painter.drawPixmap(target, frame, QRectF(frame.rect()));
```

多实体动画中注意：

- 每株植物、每只僵尸需要独立的 `QMovie`
- 共用一个 `QMovie` 会让不同实体完全同步
- `QMovie` 没有 `setLoopCount()`，循环次数由 GIF 决定
- 如果受击或死亡动画只需要播放一次，可以监听 `frameChanged()`，到达最后一帧时调用 `stop()`
- 切换动画前应停止旧动画并安全释放

```cpp
connect(movie, &QMovie::frameChanged, movie,
        [movie](int frame) {
            if (movie->frameCount() > 0
                && frame >= movie->frameCount() - 1) {
                movie->stop();
            }
        });
```

---

### 1.9 Qt Multimedia 与音频

短音效和背景音乐都可以使用 `QSoundEffect` 播放 PCM WAV：

```cpp
QSoundEffect *effect = new QSoundEffect(this);
effect->setSource(QUrl(QStringLiteral("qrc:/assets/sfx_plant.wav")));
effect->setVolume(0.40);
effect->setLoopCount(1);
effect->play();
```

背景音乐循环：

```cpp
music->setLoopCount(QSoundEffect::Infinite);
```

注意：

- `QSoundEffect` 适合未压缩的 PCM WAV
- ADPCM WAV 可能无法由 `QSoundEffect` 正确解码
- `QMediaPlayer` 适合长音频，但更依赖后端和 FFmpeg
- `QMediaPlayer` 从 `qrc:` 读取音频时，在部分环境可能加载失败
- `QSoundEffect` 没有 `setPaused()`
- 如果需要暂停，只能 `stop()`，恢复时重新 `play()`
- 如果需要精确记忆播放位置，应使用从本地文件播放的 `QMediaPlayer`

条件编译下保持接口一致：

```cpp
void SoundManager::playPlant()
{
#ifdef HAS_QT_MULTIMEDIA
    if (m_plantEffect)
        m_plantEffect->play();
#endif
}
```

---

### 1.10 坐标、矩形与命中检测

固定逻辑画布简化布局：（直接用的素材图片大小）

```cpp
constexpr int kWindowWidth = 960;
constexpr int kWindowHeight = 720;
```

棋盘坐标：

```cpp
constexpr int kBoardX = 50;
constexpr int kBoardY = 80;
constexpr int kRows = 5;
constexpr int kCols = 9;
constexpr int kCellWidth = 88;
constexpr int kCellHeight = 126;
```

鼠标坐标转格子：

```cpp
col = static_cast<int>((position.x() - kBoardX) / kCellWidth);
row = static_cast<int>((position.y() - kBoardY) / kCellHeight);
```

矩形命中：

```cpp
if (rect.contains(event->position())) {
    // 命中
}
```

原则：

- 绘制和点击必须使用同一个 `xxxRect()` 函数
- 定义一次，后续直接引用

---

### 1.11 常见编译与运行问题

#### `No member named 'setLoopCount' in 'QMovie'`

`QMovie` 没有 `setLoopCount()`。应通过 `frameChanged()` 在最后一帧停止。

#### `No member named 'setPaused' in 'QSoundEffect'`

`QSoundEffect` 只有 `play()`、`stop()`、`setPaused` 不存在的相关 API。暂停时调用 `stop()`。

#### `Redefinition of ...`

同一个函数定义出现两次，通常是粘贴时没有删除旧实现。

#### `character <U+FF1B> not allowed`

代码中混入中文全角分号 `；`。应改为英文半角 `;`。

#### `Target links to Qt::Core but target not found`

当前 `find_package(Qt6 ...)` 已找到时 `Qt::Core` 是 versionless target；如果仍报错，检查是否禁用 versionless targets，或改用 `Qt6::Core`。

#### 图片或 GIF 不显示

检查：

- 文件真实存在于 `assets`
- `resources.qrc` 已登记 alias
- `CMAKE_AUTORCC ON`
- `QPixmap::isNull()` 或 `QMovie::isValid()`
- 路径是 `:/assets/...` 或 `qrc:/assets/...`

#### 直接运行 exe 缺少 `Qt6Gui.dll`

使用 `windeployqt` 部署运行库，不能只复制 exe。

#### `Permission denied` 链接失败

旧的 `PvZQt.exe` 正在运行。先关闭程序，再重新构建。

#### 修改代码后仍运行旧界面

检查：

- 文件是否保存
- 是否构建成功
- 启动的是不是最新生成的 exe
- 是否存在多个构建目录

---

### 1.12 Release 构建与 windeployqt

Release 构建用于发布，体积更小、速度快于 Debug。

部署命令：

```powershell
windeployqt --release --compiler-runtime --no-translations --force ".\PvZQt.exe"
```

部署后通常包含：

```text
Qt6Core.dll
Qt6Gui.dll
Qt6Widgets.dll
Qt6Multimedia.dll
platforms/qwindows.dll
imageformats/qgif.dll
multimedia/ffmpegmediaplugin.dll
libgcc_s_seh-1.dll
libstdc++-6.dll
libwinpthread-1.dll
```

发布压缩包时：

- 只压缩发布目录中的 exe、DLL、插件目录和说明文件
- 不压缩 `build/`、`CMakeCache.txt`、`CMakeFiles/`、`.cmake/`、`.qtcreator/`
- 不压缩 `.pdb`、`.obj`、`.o`
- 解压后根目录应直接看到 `PvZQt.exe`

独立环境验收：

- 复制到工程外的新路径
- 不经过 Qt Creator
- 不把 Qt `bin` 加入 PATH
- 直接双击 exe
- 完整测试图形、音频、胜负、重开和退出

---

### 1.13 Git 与 GitHub 工作流

`.gitignore` 常见内容：

```gitignore
.qtcreator/
CMakeLists.txt.user*
build/
build-*/
cmake-build-*/
*.exe
*.dll
*.o
*.obj
*.pdb
.obsidian/
```

我的常用提交顺序：

```text
先运行，再检查 git status
→ 只暂存源码、qrc、素材和文档
→ Commit
→ Push origin
```

提交信息推荐使用 Conventional Commits 与中文正文：

```text
feat: 添加卡牌选择与植物种植功能

- 添加卡片选中和取消
- 添加种植和占用判断
- 添加阳光费用与冷却
```

常见类型：

- `feat`：新功能
- `fix`：修复问题
- `refactor`：不改变行为的重构
- `docs`：仅文档
- `chore`：发布、配置、维护

**Git 提交与 GitHub Release 的区别**：

- Commit + Push：上传源码和提交历史
- Tag：给某个提交打版本号，如 `v1.0.0`
- GitHub Release：带发布说明和可下载附件的正式发布页面
- `windeployqt` 生成的 ZIP 需要作为 Release Asset 手动上传

---

## 2. 植物大战僵尸设计逻辑

### 2.1 先拆游戏对象

植物大战僵尸的最小对象：

| 对象 | 核心数据 |
| --- | --- |
| 植物 | 种类、行、列、生命、动作计时、动画 |
| 豌豆 | 位置、行、速度、伤害 |
| 僵尸 | 种类、行、横向位置、生命、速度、状态、动画 |
| 阳光 | 位置、目标位置、存活时间 |
| 卡片 | 费用、冷却、当前是否选中 |
| 波次事件 | 出现时间、僵尸种类 |
| 命中特效 | 位置、剩余时间 |

设计原则：

- 能由行、列推导的位置不重复保存
- 每个动态实体保存自己的状态
- 每株植物、每只僵尸拥有独立动画对象
- 临时视觉效果单独存放，不混入实体状态（例如命中特效 ``HitEffect`` ）

---

### 2.2 顶层游戏状态机

```text
Waiting 等待界面
   ↓ 点击开始按钮
Starting 草地上的开场字幕
   ↓ 字幕结束
Playing 正式游戏
   ├─ 胜利 → Won
   └─ 失败 → Lost

Playing 内还有独立的 m_paused
```

状态职责：

- `Waiting`：只显示等待背景和开始按钮
- `Starting`：显示草地、商店和字幕，冻结游戏逻辑
- `Playing`：运行完整帧循环
- `Won / Lost`：冻结场景，显示结算层
- `m_paused`：只允许在 `Playing` 中生效

所有输入入口根据状态分流：

```text
Waiting：只响应开始按钮
Starting：忽略全部输入
Playing + paused：只响应继续
Playing：正常操作
Won / Lost：只响应“再来一局”
```

---

### 2.3 画布、网格与素材标定

逻辑画布可以固定为素材原始尺寸：

```text
窗口：960 × 720
草坪：5 行 × 9 列
```

草坪只负责逻辑命中，显示使用真实背景：

```text
背景贴图：game_background.png
隐形网格：用于悬停、点击、种植判断
```

网格公式：

```text
格子左上角 x = kBoardX + col × kCellWidth
格子左上角 y = kBoardY + row × kCellHeight
格子中心 x = kBoardX + col × kCellWidth + kCellWidth / 2
格子中心 y = kBoardY + row × kCellHeight + kCellHeight / 2
```

鼠标转行列：

```text
col = (mouseX - kBoardX) / kCellWidth
row = (mouseY - kBoardY) / kCellHeight
```

绘制和点击共用同一套矩形计算函数，避免错位。

---

### 2.4 素材规划

素材先复制到工程目录并用稳定英文名登记到 qrc：

```text
素材原文件 → assets 英文文件名 → resources.qrc alias → C++ 资源路径
```

示例：

| 素材 | 工程文件名 | 用途 |
| --- | --- | --- |
| 游戏背景.png | game_background.png | 草坪背景 |
| 植物商店.png | plant_shop.png | 顶栏 |
| 向日葵卡片.png | card_sunflower.png | 卡片 |
| 向日葵.gif | plant_sunflower.gif | 植物 |
| 普通僵尸.gif | zombie_normal_walk.gif | 行走 |
| 僵尸被打中.gif | zombie_normal_hit.gif | 受击 |
| 僵尸被打死.gif | zombie_normal_die.gif | 死亡 |
| 僵尸吃东西.gif | zombie_normal_eat.gif | 啃食 |
| 阳光.gif | sun.gif | 阳光 |
| Pea.png | pea.png | 豌豆 |
| Button.png | start_button.png | 按钮底图 |

素材命名中注意：

- 部分中英文素材内容完全重复，可以按用途只保留一个名字
- 连接习惯用__

---

### 2.5 帧循环设计

所有动态状态都在 `onFrame()` 中统一推进：

```text
onFrame()
├─ 计算 dt
├─ 处理等待、字幕、暂停、结算
├─ 推进卡片冷却
├─ 更新植物
│  ├─ 向日葵产出
│  └─ 豌豆射手索敌与发射
├─ 更新阳光
├─ 更新豌豆
│  ├─ 移动
│  ├─ 离开边界删除
│  └─ 碰撞和伤害
├─ 更新命中特效
├─ 更新僵尸
│  ├─ 波次生成
│  ├─ 状态机
│  ├─ 啃食植物
│  └─ 死亡移除
└─ 需要时 update()
```

时间驱动公式：

```text
位置 += 速度 × dt
剩余冷却 = max(0, 剩余冷却 - dt)
计时器 -= dt
```

状态只在变化时触发重绘；存在动画实体、移动实体或波次进度变化时持续 `update()`。

---

### 2.6 阳光经济循环

完整循环：

```text
天降阳光 / 向日葵产出
→ 点击收集
→ m_sun 增加
→ 卡片从不可用变为可用
→ 选卡种植
→ 扣除阳光
→ 卡片进入冷却
→ 继续产出
```

阳光移动：

```text
delta = target - pos
distance = |delta|
step = speed × dt

距离小于 step：
    pos = target
否则：
    pos += delta / distance × step
```

阳光设计：

- 天降阳光从上方斜向落到随机目标
- 向日葵产物围绕植物短距离弹出
- 存活 12 秒
- 最后 1.5 秒逐渐变淡
- 点击半径大于视觉半径，增加了容错距离
- **收集后立即 `return`，避免误选卡片**

---

### 2.7 植物卡片与种植

卡片状态：

- 费用
- 冷却剩余秒数
- 是否选中
- 是否买得起
- 是否正在冷却

卡片可用条件：

```text
阳光 >= 费用 且 冷却 <= 0
```

选中逻辑：

```text
点击可用卡片：
    已选中同一张 → 取消
    否则 → 切换为当前卡片
    同时取消铲子
```

种植逻辑：

```text
点击草坪格
→ 有选卡
→ 格子为空
→ 卡片未冷却
→ 阳光足够
→ 创建植物
→ 扣除阳光
→ 设置冷却
→ 取消选卡
```

规则：

- 同一格只能有一株植物
- 阳光不足和冷却中不能选卡
- 真实执行种植前再次检查费用与冷却
- 卡片选中状态与铲子状态互斥

---

### 2.8 植物行为

#### 向日葵

```text
种下后等待约 3 秒
→ 生成第一枚阳光
→ 计时器设置为 8.5 秒
→ 循环产出
```

#### 豌豆射手

```text
每帧检查同行前方是否有僵尸
→ 检测间隔约 0.08 秒
→ 有目标则生成豌豆
→ 射击后进入 1.35 秒间隔
```

“前方”判断：

```text
同一行
且僵尸横坐标大于植物横坐标附近
且僵尸仍在有效战场范围内
```

#### 坚果墙

- 高生命值
- 按生命比例改变 GIF：

```text
hp / maxHp > 2/3   完整
1/3 < hp / maxHp <= 2/3   受损
hp / maxHp <= 1/3   严重受损
```

- 阶段变化时更换 `QMovie`
- 不显示血条
- 生命归零后统一清理

---

### 2.9 僵尸状态机

```text
Walking 行走
→ Hit 被打中
→ Walking

Walking
→ Eating 啃食
→ Walking

Walking / Hit / Eating
→ Dying 被打死
→ 移除
```

#### Walking

- 每帧向左移动
- 检查同行前方植物
- 找到植物后切换为 `Eating`

#### Hit

- 暂停移动
- 播放受击 GIF
- 约 0.45 秒后回到 `Walking`
- 路障僵尸恢复后必须重新播放路障行走 GIF

#### Eating

- 锁定目标列 `targetCol`
- 每 0.85 秒扣除植物 24 生命
- 目标被其他僵尸或铲子移除后恢复行走
- 受击后短暂中断，恢复后重新寻找目标

#### Dying

- 停止移动
- 不再接受伤害
- 豌豆可以穿过死亡僵尸
- 死亡动画约 0.8 秒后删除
- 动画结束后停止并释放 `QMovie`

---

### 2.10 豌豆与碰撞

碰撞条件：

```text
豌豆与僵尸同一行
且豌豆水平范围与僵尸命中盒重叠
```

不用僵尸图片宽度：GIF周围有一些空白（或者帽子手臂等）比身体宽得多，而且不同帧的僵尸图片变化导致命中范围变化。

范围重叠：

```text
peaRight >= zombieLeft
且
peaLeft <= zombieRight
```

只比较中心点容易在高速或低帧率下穿透，因此应使用范围重叠。

同一行多只僵尸：

- 豌豆从左向右飞
- 优先命中横坐标最小、最靠左的僵尸

命中流程：

```text
僵尸扣血
→ 添加命中特效
→ 如果生命归零：Dying
→ 否则：Hit
→ 删除这颗豌豆
```

---

### 2.11 波次系统

波次配置表：

```text
波次开始时间
普通僵尸数量
路障僵尸数量
同波生成间隔
```

运行时展开为单个生成事件：

```text
WaveDef
  → 多个 SpawnEvent(time, kind)
  → 按 time 排序
  → m_nextSpawnIndex 推进
```

生成逻辑：

```text
关卡时间 += dt
当关卡时间 >= 下一事件时间：
    生成对应僵尸
    推进事件下标
```

波次提示：

- 到达波次开始时间时显示 `wave_warning.png`
- 约 1.8 秒后淡出
- 当前波次数量单独记录

进度条：

```text
progress = clamp(levelTime / levelDuration, 0, 1)
```

---

### 2.12 胜负判定

#### 失败

```text
任意行走僵尸横坐标 < 左侧失败线
→ Lost
```

进入失败后：

- 停止常规更新
- 停止背景音乐
- 显示失败遮罩和失败图片
- 只允许点击“再来一局”

#### 胜利

必须同时满足：

```text
关卡时间 >= 目标时长
所有 SpawnEvent 已生成
场上的僵尸数组为空
```

- 只看时间：最终波可能还没出完
- 必须时间到、事件出完、僵尸清空

---

### 2.13 暂停设计

暂停不仅是“不更新位置”，还要暂停：

- 卡片冷却
- 波次时间和进度条
- 阳光生成、移动、存活时间
- 植物、僵尸、豌豆和特效
- 所有实体的 `QMovie`
- 背景音乐

暂停时输入只允许继续：

```text
Space / P → 切换暂停
暂停时左键任意位置 → 继续
暂停时其他操作全部屏蔽
```

`onFrame()` 在暂停时直接返回，避免状态变化；`m_frameClock` 每帧仍重置，停期间调用 `restart()` 并限制 `dt` ，防止恢复后出现巨大 `dt`。
**用 ``isAutoRepeat()``防止暂停这种开关操作被连续触发。**

---

### 2.14 铲子设计

```text
点击铲子槽
→ 进入铲子模式
→ 自动取消卡片选择

点击已有植物：
→ 停止并释放植物 QMovie
→ 从 m_plants 移除
→ 不返还阳光
→ 不重置冷却
→ 退出铲子模式

点击空格：
→ 不移除，保持铲子选中
```

右键或点击卡片会自动退出铲子模式。

如果僵尸正在啃被铲除的植物：

```text
下一帧目标列查找失败
→ Eating 切回 Walking
→ 继续向左
```

---

### 2.15 重新开始与资源清理

重新开始必须清理：

- 植物数组和植物独立 `QMovie`
- 僵尸数组和僵尸独立 `QMovie`
- 豌豆
- 阳光
- 命中特效
- 生成事件
- 卡片冷却
- 选卡、悬停、选中格、铲子
- 关卡时间、波次游标、波次提示
- 暂停状态
- 阳光计时器
- 帧时钟

重开后：

- 阳光恢复 150
- 卡片全部可用
- 波次从第 1 波重新开始
- 背景音乐重新播放
- 不出现旧实体残留或两份音乐叠加

---

### 2.16 绘制分层

```text
1. 游戏背景
2. 悬停格与选中格
3. 植物
4. 豌豆
5. 僵尸
6. 命中特效
7. 阳光
8. 顶部商店栏、卡片、阳光数字、铲子
9. 波次进度和提示
10. 暂停 / 开场字幕 / 胜利失败覆盖层
```

分层原则：

- 背景在最底层
- 反馈框在实体下方，避免给实体染色过重
- 特效在目标对象上方
- HUD 在场景上方
- 弹窗和遮罩在最上层
- 暂停时冻结画面仍应可见

---

### 2.17 音频状态映射

| 事件 | 音频行为 |
| --- | --- |
| 字幕结束进入游戏 | 播放背景音乐 |
| 点击开始按钮前 | 不播放正式背景音乐 |
| 种植成功 | 播放种植音 |
| 收集阳光 | 播放收集音 |
| 豌豆命中 | 播放击中音 |
| 暂停 | 停止背景音乐 |
| 继续 | 重新播放背景音乐 |
| 胜利 / 失败 | 停止背景音乐 |
| 再来一局 | 重新播放背景音乐 |

注意：

- 短音效可以在背景音乐上叠加
- 应避免重复创建第二个音乐对象
- 暂停恢复后从头播放是 `QSoundEffect` 的已知限制

---

### 2.18 测试思路

按完整链路测试，不只测试单个功能：

```text
等待界面
→ 点击开始
→ 草地字幕
→ 背景音乐
→ 选卡与阳光
→ 种植与冷却
→ 僵尸行走
→ 豌豆命中
→ 受击 / 死亡
→ 僵尸啃食植物
→ 坚果墙三阶段
→ 多波和路障僵尸
→ 暂停与继续
→ 铲子
→ 胜利 / 失败
→ 再来一局
→ 连续重开
```

边界测试：

- 点击卡片和第一行草坪重叠处
- 连续点击开始和重开
- 多个僵尸同时啃同一株植物
- 死亡状态被豌豆再次命中
- 阳光不足和冷却最后一秒
- 暂停时点击卡片、阳光、铲子和草坪
- 结算界面点击空白处
- 独立目录运行

**只个人进行了少量重复测试。**

---

### 2.19 可扩展方向

- 铁桶僵尸：复用路障僵尸框架，只替换动画、生命和速度
- 寒冰射手：豌豆命中后给僵尸增加减速状态
- 双发射手：一次发射两颗豌豆
- 土豆雷：增加等待、激活、爆炸状态
- 食人花：增加咀嚼和冷却状态
- 樱桃炸弹：增加延时范围伤害
- 多关卡：把波次和数值迁移到 JSON
- 设置界面：音量滑条、静音开关、分辨率
- 自动化测试：把波次展开、碰撞和状态转换抽取为纯逻辑层

