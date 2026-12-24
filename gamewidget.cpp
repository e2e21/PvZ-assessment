#include "gamewidget.h"

#include <QColor>
#include <QEvent>
#include <QFont>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QMovie>
#include <QPainter>
#include <QPaintEvent>
#include <QPen>
#include <QRandomGenerator>
#include <QTimer>
#include <QtMath>

#include <algorithm>
#include <cmath>
#include <utility>

namespace {

constexpr int kWindowWidth = 960;
constexpr int kWindowHeight = 720;

/* ---------------- 开场界面 ---------------- */

constexpr double kIntroCaptionDuration = 0.65;
constexpr int kIntroCaptionCount = 3;

constexpr double kStartButtonX = 380.0;
constexpr double kStartButtonY = 632.0;
constexpr double kStartButtonWidth = 200.0;
constexpr double kStartButtonHeight = 64.0;

constexpr double kCaptionMaxWidth = 360.0;
constexpr double kCaptionMaxHeight = 180.0;

// 与 assets/game_background.png 中 5×9 草坪对应的隐形命中区域。
constexpr int kBoardX = 50;
constexpr int kBoardY = 80;
constexpr int kRows = 5;
constexpr int kCols = 9;
constexpr int kCellWidth = 88;
constexpr int kCellHeight = 126;
constexpr int kBoardWidth = kCols * kCellWidth;
constexpr int kBoardHeight = kRows * kCellHeight;

/* ---------------- 铲子槽 ---------------- */

constexpr double kShovelX = 456.0;
constexpr double kShovelY = 8.0;
constexpr double kShovelWidth = 70.0;
constexpr double kShovelHeight = 72.0;

constexpr double kShovelIconX = 460.0;
constexpr double kShovelIconY = 10.0;
constexpr double kShovelIconWidth = 62.0;
constexpr double kShovelIconHeight = 67.0;

// 植物卡片的共同布局参数
constexpr double kCardFirstX = 141.0;
constexpr double kCardY = 10.0;
constexpr double kCardWidth = 52.0;
constexpr double kCardHeight = 73.0;
constexpr double kCardGap = 3.0;

// 数组下标与 PlantKind / 卡片槽位一一对应：
// 0 = 向日葵，1 = 豌豆射手，2 = 坚果墙。
constexpr int kCardCosts[3] = {
    50,
    100,
    50
};

constexpr double kCardCooldownSeconds[3] = {
    5.0,
    5.0,
    12.0
};

/* ---------------- 阳光系统 ---------------- */

constexpr int kSunValue = 25;
constexpr double kSkySunInterval = 8.5;
constexpr double kSunLifetime = 12.0;
constexpr double kSunFallSpeed = 145.0;
constexpr double kSunDrawSize = 54.0;
constexpr double kSunClickRadius = 38.0;

constexpr double kSunflowerFirstDelay = 3.0;
constexpr double kSunflowerProduceInterval = 8.5;

double plantMaxHp(PlantKind kind)
{
    switch (kind) {
    case PlantKind::Sunflower:
        return 140.0;
    case PlantKind::Peashooter:
        return 140.0;
    case PlantKind::Wallnut:
        return 820.0;
    }

    return 140.0;
}

/* ---------------- 豌豆射手系统 ---------------- */

constexpr double kPeashooterFireInterval = 1.35;
constexpr double kPeaSpeed = 360.0;
constexpr int kPeaDamage = 20;
constexpr double kPeaDrawSize = 28.0;
constexpr double kPeaRemoveMargin = 80.0;

/* ---------------- 僵尸与命中 ---------------- */

constexpr int kNormalZombieHp = 120;
constexpr int kConeZombieHp = 240;

constexpr double kNormalZombieSpeed = 22.0;
constexpr double kConeZombieSpeed = 19.0;
constexpr double kZombieScale = 1.0;

constexpr double kZombieHitHalfWidth = 22.0;
constexpr double kPeaHitRadius = 8.0;

constexpr double kZombieHitDuration = 0.45;
constexpr double kZombieDeathDuration = 0.80;

constexpr double kPeaHitEffectLife = 0.16;
constexpr double kPeaHitEffectSize = 42.0;

constexpr double kZombieEatReach = 48.0;
constexpr double kZombieBiteInterval = 0.85;
constexpr double kZombieBiteDamage = 24.0;

/* ---------------- 关卡波次 ---------------- */

struct WaveDef {
    double startTime;
    int normalCount;
    int coneCount;
    double spawnGap;
};

constexpr WaveDef kWaves[] = {
    {  5.0, 1, 0, 1.2 },
    { 17.0, 2, 0, 1.4 },
    { 30.0, 2, 1, 1.3 },
    { 44.0, 3, 1, 1.2 },
    { 59.0, 3, 2, 1.1 },
    { 74.0, 4, 3, 0.9 }
};

constexpr int kWaveCount =
    static_cast<int>(sizeof(kWaves) / sizeof(kWaves[0]));

constexpr double kLevelDuration = 92.0;
constexpr double kWaveBannerDuration = 1.8;

/* ---------------- 胜负与结算 ---------------- */

constexpr double kLoseLineX = 30.0;

constexpr double kRestartButtonX = 380.0;
constexpr double kRestartButtonY = 632.0;
constexpr double kRestartButtonWidth = 200.0;
constexpr double kRestartButtonHeight = 64.0;

} // namespace

GameWidget::GameWidget(QWidget *parent)
    : QWidget(parent)
{
    // 1. 固定画布尺寸，并启用鼠标跟踪和键盘焦点
    setFixedSize(kWindowWidth, kWindowHeight);
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);

    // 加载开场界面素材。
    m_waitBackground.load(
        QStringLiteral(":/assets/waiting_background.png"));
    m_startButton.load(
        QStringLiteral(":/assets/start_button.png"));

    m_introCaptions[0].load(
        QStringLiteral(":/assets/intro_hao.png"));
    m_introCaptions[1].load(
        QStringLiteral(":/assets/intro_ready.png"));
    m_introCaptions[2].load(
        QStringLiteral(":/assets/intro_go.png"));

    // 2. 加载场景与界面素材
    m_background.load(QStringLiteral(":/assets/game_background.png"));
    m_shop.load(QStringLiteral(":/assets/plant_shop.png"));
    m_shovelBank.load(
        QStringLiteral(":/assets/shovel_bank.png"));
    m_shovel.load(
        QStringLiteral(":/assets/shovel.png"));

    m_cards[0].load(QStringLiteral(":/assets/card_sunflower.png"));
    m_cards[1].load(QStringLiteral(":/assets/card_peashooter.png"));
    m_cards[2].load(QStringLiteral(":/assets/card_wallnut.png"));

    // 3. 加载植物图像
    // 目前只会显示 GIF 的第一帧，使用 QPixmap
    m_plantSprites[0].load(QStringLiteral(":/assets/plant_sunflower.gif"));
    m_plantSprites[1].load(QStringLiteral(":/assets/plant_peashooter.gif"));
    m_plantSprites[2].load(QStringLiteral(":/assets/plant_wallnut.gif"));

    // 豌豆子弹图像
    m_peaSprite.load(QStringLiteral(":/assets/pea.png"));

    // 4. 启动约 60 FPS 的帧循环，用于推进卡片冷却
    m_frameTimer = new QTimer(this);
    m_frameTimer->setTimerType(Qt::PreciseTimer);
    m_frameTimer->setInterval(16);

    connect(m_frameTimer, &QTimer::timeout,
            this, &GameWidget::onFrame);

    m_frameClock.start();
    m_frameTimer->start();

    // 5. 加载并启动阳光 GIF 动画
    m_sunMovie = new QMovie(QStringLiteral(":/assets/sun.gif"),
                            QByteArray(),
                            this);
    m_sunMovie->setCacheMode(QMovie::CacheAll);
    m_sunMovie->start();

    // 僵尸 GIF 的静态兜底帧，正常动画由每只僵尸自己的 QMovie 播放。
    m_zombieWalkFallback.load(
        QStringLiteral(":/assets/zombie_normal_walk.gif"));
    m_zombieConeWalkFallback.load(
        QStringLiteral(":/assets/zombie_cone_walk.gif"));
    m_peaHitSprite.load(
        QStringLiteral(":/assets/pea_hit.gif"));
    m_waveWarning.load(
        QStringLiteral(":/assets/wave_warning.png"));

    m_victoryImage.load(
        QStringLiteral(":/assets/victory_trophy.png"));
    m_defeatImage.load(
        QStringLiteral(":/assets/defeat_brain.png"));
}

void GameWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    // 等待和字幕播放期间，只绘制开场界面。
    if (m_gameState == GameState::Waiting) {
        drawWaitingScreen(painter);
        return;
    }

    // 背景 → 悬停格 → 选中格 → 植物 → 阳光 → 顶部栏。

    // 1. 绘制草坪背景；资源缺失时使用纯色网格兜底。
    if (!m_background.isNull()) {
        painter.drawPixmap(rect(), m_background);
    } else {
        painter.fillRect(rect(), QColor(35, 91, 65));

        for (int row = 0; row < kRows; ++row) {
            const QColor rowColor = (row % 2 == 0)
            ? QColor(118, 184, 76)
            : QColor(102, 168, 66);

            const QRect rowRect(kBoardX,
                                kBoardY + row * kCellHeight,
                                kBoardWidth,
                                kCellHeight);

            painter.fillRect(rowRect, rowColor);
        }
    }

    // 2. 鼠标悬停格：叠加半透明提示，不遮挡真实草坪。
    if (m_hoverRow >= 0 && m_hoverCol >= 0) {
        const QRectF hoverCell(kBoardX + m_hoverCol * kCellWidth + 3.0,
                               kBoardY + m_hoverRow * kCellHeight + 3.0,
                               kCellWidth - 6.0,
                               kCellHeight - 6.0);

        painter.setPen(QPen(QColor(255, 241, 140), 3.0));
        painter.setBrush(QColor(255, 255, 255, 42));
        painter.drawRoundedRect(hoverCell, 10.0, 10.0);
    }

    // 3. 左键点击后保留的选中格。
    if (m_selectedRow >= 0 && m_selectedCol >= 0) {
        const QRectF selectedCell(kBoardX + m_selectedCol * kCellWidth + 5.0,
                                  kBoardY + m_selectedRow * kCellHeight + 5.0,
                                  kCellWidth - 10.0,
                                  kCellHeight - 10.0);

        painter.setPen(QPen(QColor(245, 150, 45), 4.0));
        painter.setBrush(QColor(255, 190, 70, 58));
        painter.drawRoundedRect(selectedCell, 10.0, 10.0);
    }

    drawPlants(painter);
    drawPeas(painter);
    drawZombies(painter);
    drawHitEffects(painter);
    drawSuns(painter);
    drawTopBar(painter);

    if (m_gameState == GameState::Playing){
        drawWaveHud(painter);
        if (m_paused)
            drawPauseOverlay(painter);
    }


    // 4. Starting 阶段在草地背景和商店栏上叠加字幕。
    if (m_gameState == GameState::Starting)
        drawIntroCaption(painter);

    if (m_gameState == GameState::Won
        || m_gameState == GameState::Lost) {
        drawResultOverlay(painter);
    }
}

void GameWidget::mouseMoveEvent(QMouseEvent *event)
{
    if (m_gameState != GameState::Playing || m_paused) {
        if (m_hoverRow != -1 || m_hoverCol != -1) {
            m_hoverRow = -1;
            m_hoverCol = -1;
            update();
        }
        return;
    }

    int row = -1;
    int col = -1;
    cellAt(event->position(), row, col);

    if (row != m_hoverRow || col != m_hoverCol) {
        m_hoverRow = row;
        m_hoverCol = col;
        update();
    }

    QWidget::mouseMoveEvent(event);
}

QMovie *GameWidget::createPlantMovie(PlantKind kind, int stage)
{
    QString path;

    switch (kind) {
    case PlantKind::Sunflower:
        path = QStringLiteral(":/assets/plant_sunflower.gif");
        break;

    case PlantKind::Peashooter:
        path = QStringLiteral(":/assets/plant_peashooter.gif");
        break;

    case PlantKind::Wallnut:
        if (stage == 1) {
            path = QStringLiteral(
                ":/assets/plant_wallnut_damaged.gif");
        } else if (stage == 2) {
            path = QStringLiteral(
                ":/assets/plant_wallnut_cracked.gif");
        } else {
            path = QStringLiteral(":/assets/plant_wallnut.gif");
        }
        break;
    }

    QMovie *movie = new QMovie(path, QByteArray(), this);
    movie->setCacheMode(QMovie::CacheAll);
    movie->start();

    return movie;
}


void GameWidget::leaveEvent(QEvent *event)
{
    m_hoverRow = -1;
    m_hoverCol = -1;
    update();

    QWidget::leaveEvent(event);
}

void GameWidget::mousePressEvent(QMouseEvent *event)
{
    setFocus(Qt::MouseFocusReason);

    // 暂停中：左键点击任意位置继续，右键不处理。
    if (m_gameState == GameState::Playing && m_paused) {
        if (event->button() == Qt::LeftButton)
            togglePause();
        return;
    }

    // 1. 等待界面：只响应开始按钮。
    if (m_gameState == GameState::Waiting) {
        if (event->button() == Qt::LeftButton
            && startButtonRect().contains(event->position())) {
            m_gameState = GameState::Starting;
            m_introTimer = 0.0;
            update();
        }
        return;
    }

    // 2. 开场字幕：忽略所有点击。
    if (m_gameState == GameState::Starting)
        return;

    // 3. 结算界面：只响应“再来一局”。
    if (m_gameState == GameState::Won
        || m_gameState == GameState::Lost) {
        if (event->button() == Qt::LeftButton
            && restartButtonRect().contains(event->position())) {
            restartGame();
        }
        return;
    }

    // 4. Playing
    //1.右键同时取消卡片和铲子选择
    if (event->button() == Qt::RightButton) {
        m_selectedCard = -1;
        m_shovelSelected = false;
        update();
        return;
    }

    // 2. 只处理左键，其他按键交给基类
    if (event->button() != Qt::LeftButton) {
        QWidget::mousePressEvent(event);
        return;
    }

    // 3. 点击阳光：立即收集并增加阳光值。
    const int clickedSun = sunAt(event->position());

    if (clickedSun >= 0) {
        collectSun(clickedSun);
        update();
        return;
    }

    //4. 先判断卡片，因为第一行草坪顶部与顶栏有重叠
    const int clickedCard = cardAt(event->position());

    if (clickedCard >= 0) {
        const bool cooling = m_cardCooldown[clickedCard] > 0.0;
        const bool affordable = m_sun >= kCardCosts[clickedCard];

        if (!cooling && affordable) {
            // 再次点击同一张卡取消选择/选中新卡
            m_selectedCard = (m_selectedCard == clickedCard)
                                 ? -1
                                 : clickedCard;
            //退出铲子模式
            m_shovelSelected = false;

            update();
        }

        return;
    }

    // 5. 点击铲子槽：切换铲子模式。
    if (shovelRect().contains(event->position())) {
        m_shovelSelected = !m_shovelSelected;

        if (m_shovelSelected)
            m_selectedCard = -1;

        update();
        return;
    }

    // 6. 没点中卡片，再处理草坪格子
    int row = -1;
    int col = -1;

    if (cellAt(event->position(), row, col)) {

        // 6.1 铲子模式：尝试移除该格植物。
            if (m_shovelSelected) {
            if (removePlantAt(row, col)) {
                // 成功移除一株后退出铲子模式。
                m_shovelSelected = false;
                m_selectedRow = -1;
                m_selectedCol = -1;
            }

            update();
            return;
        }

        // 6.2 手里有卡片：尝试种植。
        if (m_selectedCard >= 0) {
            const int cardIndex = m_selectedCard;
            const bool cooling = m_cardCooldown[cardIndex] > 0.0;
            const bool affordable = m_sun >= kCardCosts[cardIndex];

            if (!hasPlantAt(row, col) && !cooling && affordable) {
                PlantState plant;
                plant.kind = static_cast<PlantKind>(cardIndex);
                plant.row = row;
                plant.col = col;
                plant.maxHp = plantMaxHp(plant.kind);
                plant.hp = plant.maxHp;

                if (plant.kind == PlantKind::Sunflower) {
                    plant.actionTimer = kSunflowerFirstDelay;
                } else if (plant.kind == PlantKind::Peashooter) {
                    plant.actionTimer = 0.2;
                }

                plant.movie = createPlantMovie(plant.kind);
                m_plants.push_back(plant);

                m_sun -= kCardCosts[cardIndex];
                m_cardCooldown[cardIndex] =
                    kCardCooldownSeconds[cardIndex];

                m_sound.playPlant();

                m_selectedCard = -1;
                m_selectedRow = -1;
                m_selectedCol = -1;
            }

            update();
            return;
        }

        // 6.3 没有工具时保留格子点击测试
        m_selectedRow = row;
        m_selectedCol = col;
    } else {
        m_selectedRow = -1;
        m_selectedCol = -1;
    }

    update();
    QWidget::mousePressEvent(event);
}

void GameWidget::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Space
        || event->key() == Qt::Key_P) {
        if (m_gameState == GameState::Playing) {
            togglePause();
            event->accept();
            return;
        }
    }

    QWidget::keyPressEvent(event);
}

bool GameWidget::cellAt(const QPointF &position, int &row, int &col) const
{
    const QRectF board(kBoardX, kBoardY, kBoardWidth, kBoardHeight);

    if (!board.contains(position)) {
        row = -1;
        col = -1;
        return false;
    }

    col = static_cast<int>((position.x() - kBoardX) / kCellWidth);
    row = static_cast<int>((position.y() - kBoardY) / kCellHeight);

    return row >= 0 && row < kRows && col >= 0 && col < kCols;
}

void GameWidget::drawTopBar(QPainter &painter)
{
    painter.save();
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);

    // 1. 植物商店栏，原始尺寸为 446×87。
    painter.drawPixmap(QPointF(8.0, 4.0), m_shop);

    // 卡片冷却数字和左侧阳光数字使用不同字号。
    QFont cooldownFont(QStringLiteral("Microsoft YaHei UI"));
    cooldownFont.setPixelSize(24);
    cooldownFont.setBold(true);

    QFont sunFont(QStringLiteral("Microsoft YaHei UI"));
    sunFont.setPixelSize(17);
    sunFont.setBold(true);

    // 2. 依次绘制三张卡片及其状态。
    for (int i = 0; i < 3; ++i) {
        const QRectF target = cardRect(i);

        // 2.1 卡片底图。
        painter.drawPixmap(target, m_cards[i], QRectF(m_cards[i].rect()));

        // 2.2 当前选中的卡片：亮黄色边框和半透明填充。
        if (i == m_selectedCard) {
            painter.setPen(QPen(QColor(255, 224, 73), 3.0));
            painter.setBrush(QColor(255, 244, 160, 55));
            painter.drawRoundedRect(target.adjusted(1.5, 1.5, -1.5, -1.5),
                                    6.0, 6.0);
        }

        const bool cooling = m_cardCooldown[i] > 0.0;
        const bool affordable = m_sun >= kCardCosts[i];

        // 2.3 冷却中：从上向下收缩的深色遮罩和剩余秒数。
        if (cooling) {
            const double ratio =
                qBound(0.0, m_cardCooldown[i] / kCardCooldownSeconds[i], 1.0);
            const double coverHeight = target.height() * ratio;

            painter.setPen(Qt::NoPen);
            painter.setBrush(QColor(18, 28, 25, 165));
            painter.drawRect(QRectF(target.x(),
                                    target.y(),
                                    target.width(),
                                    coverHeight));

            painter.setFont(cooldownFont);
            painter.setPen(QColor(255, 255, 255, 235));
            painter.drawText(target,
                             Qt::AlignCenter,
                             QString::number(qCeil(m_cardCooldown[i])));
        } else if (!affordable) {
            // 2.4 冷却结束但阳光不足：整张卡片压暗。
            painter.setPen(Qt::NoPen);
            painter.setBrush(QColor(20, 28, 26, 105));
            painter.drawRect(target);
        }
    }
    drawShovelSlot(painter);

    // 3. 商店栏左侧银色纸条上的阳光数字。
    painter.setFont(sunFont);
    painter.setPen(QColor(76, 52, 27));
    painter.drawText(QRectF(72.0, 63.0, 56.0, 24.0),
                     Qt::AlignCenter,
                     QString::number(m_sun));

    painter.restore();
}

// 计算第 index 张卡片的绘制和点击矩形。
// index：0 = 向日葵，1 = 豌豆射手，2 = 坚果墙。
QRectF GameWidget::cardRect(int index) const
{
    return QRectF(kCardFirstX + index * (kCardWidth + kCardGap),
                  kCardY,
                  kCardWidth,
                  kCardHeight);
}

// 判断鼠标位置落在哪张卡片上，未命中返回 -1。
int GameWidget::cardAt(const QPointF &position) const
{
    for (int i = 0; i < 3; ++i) {
        if (cardRect(i).contains(position))
            return i;
    }

    return -1;
}

// 返回第 row 行、第 col 列格子的中心点。
QPointF GameWidget::cellCenter(int row, int col) const
{
    return QPointF(kBoardX + col * kCellWidth + kCellWidth / 2.0,
                   kBoardY + row * kCellHeight + kCellHeight / 2.0);
}

// 检查棋盘上是否已经有植物占据目标格子。
bool GameWidget::hasPlantAt(int row, int col) const
{
    return plantIndexAt(row, col) >= 0;

    return false;
}

void GameWidget::drawPlants(QPainter &painter)
{
    for (const PlantState &plant : std::as_const(m_plants)) {
        const int index = static_cast<int>(plant.kind);

        // 优先使用正在播放的 GIF 当前帧，失败时退回静态第一帧。
        QPixmap image = m_plantSprites[index];

        if (plant.movie && plant.movie->isValid()) {
            const QPixmap current = plant.movie->currentPixmap();

            if (!current.isNull())
                image = current;
        }

        if (image.isNull())
            continue;

        QPointF center = cellCenter(plant.row, plant.col);
        center.ry() += 8.0;

        const QRectF target(center.x() - image.width() / 2.0,
                            center.y() - image.height() / 2.0,
                            image.width(),
                            image.height());

        painter.drawPixmap(target, image, QRectF(image.rect()));
    }
}

void GameWidget::onFrame()
{
    const double dt = qBound(
        0.0,
        static_cast<double>(m_frameClock.restart()) / 1000.0,
        0.05);

    // 1. 等待：游戏时间不走。
    if (m_gameState == GameState::Waiting)
        return;

    // 2. 开场字幕：只推进字幕计时。
    if (m_gameState == GameState::Starting) {
        m_introTimer += dt;

        if (m_introTimer >=
            kIntroCaptionDuration * kIntroCaptionCount) {
            m_introTimer = 0.0;
            m_gameState = GameState::Playing;
            prepareLevel();
            m_sound.startGameMusic();
        }

        update();
        return;
    }

    // 3. Won / Lost 状态冻结整个游戏。
    if (m_gameState != GameState::Playing)
        return;

    if (m_paused)
        return;//未暂停时才推进游戏

    bool changed = false;

    // Playing
    // 1. 卡片冷却。
    for (int i = 0; i < 3; ++i) {
        if (m_cardCooldown[i] > 0.0) {
            m_cardCooldown[i] = qMax(0.0, m_cardCooldown[i] - dt);
            changed = true;
        }
    }

    // 2. 植物行为：向日葵产出、豌豆射手开火。
    updatePlants(dt);

    // 3. 天降阳光与场上阳光。
    m_skySunTimer -= dt;

    if (m_skySunTimer <= 0.0) {
        spawnSkySun();

        const double variation =
            0.9 + QRandomGenerator::global()->generateDouble() * 0.2;
        m_skySunTimer = kSkySunInterval * variation;
        changed = true;
    }

    updateSuns(dt);

    // 4. 推进已经发射的豌豆。
    updatePeas(dt);
    updateHitEffects(dt);
    // 5. 推进僵尸生成与移动。
    if (updateZombies(dt))
        changed = true;

    // 6.游戏末尾
    if (m_gameState == GameState::Playing
        && m_levelTime >= kLevelDuration
        && m_nextSpawnIndex >= m_spawnEvents.size()
        && m_zombies.isEmpty()) {
        m_gameState = GameState::Won;
        m_waveBannerTimer = 0.0;
        changed = true;
        m_sound.stopGameMusic();
    }

    // 7. 有状态变化或场上存在活动对象时重绘一次。
    if (changed
        || !m_suns.isEmpty()
        || !m_plants.isEmpty()
        || !m_peas.isEmpty()
        || !m_zombies.isEmpty()
    || !m_hitEffects.isEmpty())    {
        update();
    }
}

void GameWidget::spawnSkySun()
{
    QRandomGenerator *rng = QRandomGenerator::global();

    const double minX = kBoardX + 48.0;
    const double maxX = kBoardX + kBoardWidth - 48.0;
    const double minY = kBoardY + 75.0;
    const double maxY = kBoardY + kBoardHeight - 55.0;

    const double targetX = minX + rng->generateDouble() * (maxX - minX);
    const double targetY = minY + rng->generateDouble() * (maxY - minY);

    SunToken sun;
    sun.target = QPointF(targetX, targetY);
    sun.pos = QPointF(targetX + (rng->generateDouble() - 0.5) * 120.0,
                      kBoardY + 40.0);
    sun.life = kSunLifetime;

    m_suns.push_back(sun);
}

void GameWidget::spawnSunFromPlant(const PlantState &plant)
{
    QRandomGenerator *rng = QRandomGenerator::global();

    const QPointF base = cellCenter(plant.row, plant.col);

    SunToken sun;
    sun.pos = base + QPointF(0.0, -20.0);
    sun.target = QPointF(
        qBound(kBoardX + 40.0,
               base.x() + (rng->generateDouble() - 0.5) * 70.0,
               kBoardX + kBoardWidth - 40.0),
        qBound(kBoardY + 55.0,
               base.y() + 28.0 + rng->generateDouble() * 12.0,
               kBoardY + kBoardHeight - 35.0));
    sun.life = kSunLifetime;

    m_suns.push_back(sun);
}

void GameWidget::updatePlants(double dt)
{
    for (int i = 0; i < m_plants.size(); ++i) {
        PlantState &plant = m_plants[i];

        if (plant.kind == PlantKind::Sunflower) {
            plant.actionTimer -= dt;

            if (plant.actionTimer <= 0.0) {
                spawnSunFromPlant(plant);
                plant.actionTimer = kSunflowerProduceInterval;
            }
        } else if (plant.kind == PlantKind::Peashooter) {
            plant.actionTimer -= dt;

            if (plant.actionTimer <= 0.0) {
                if (hasZombieAhead(plant)) {
                    spawnPea(plant);
                    plant.actionTimer = kPeashooterFireInterval;
                } else {
                    // 没目标时短暂等待，下一次很快再检查。
                    plant.actionTimer = 0.08;
                }
            }
        }
    }
}

void GameWidget::updateSuns(double dt)
{
    for (int i = m_suns.size() - 1; i >= 0; --i) {
        SunToken &sun = m_suns[i];

        sun.life -= dt;

        if (sun.life <= 0.0) {
            m_suns.removeAt(i);
            continue;
        }

        const QPointF delta = sun.target - sun.pos;
        const double distance = std::hypot(delta.x(), delta.y());
        const double step = kSunFallSpeed * dt;

        if (distance <= step || distance < 0.5) {
            sun.pos = sun.target;
        } else {
            sun.pos += delta * (step / distance);
        }
    }
}

int GameWidget::sunAt(const QPointF &position) const
{
    for (int i = m_suns.size() - 1; i >= 0; --i) {
        const QPointF delta = position - m_suns.at(i).pos;

        if (std::hypot(delta.x(), delta.y()) <= kSunClickRadius)
            return i;
    }

    return -1;
}

void GameWidget::collectSun(int index)
{
    if (index < 0 || index >= m_suns.size())
        return;

    m_sun += kSunValue;
    m_suns.removeAt(index);
    m_sound.playCollect();
}

void GameWidget::drawSuns(QPainter &painter)
{
    if (!m_sunMovie)
        return;

    const QPixmap frame = m_sunMovie->currentPixmap();

    for (const SunToken &sun : std::as_const(m_suns)) {
        // 最后 1.5 秒逐渐变淡，提示即将消失。
        const double opacity = qBound(0.0, sun.life / 1.5, 1.0);

        painter.save();
        painter.setOpacity(opacity);

        if (!frame.isNull()) {
            const QRectF target(sun.pos.x() - kSunDrawSize / 2.0,
                                sun.pos.y() - kSunDrawSize / 2.0,
                                kSunDrawSize,
                                kSunDrawSize);

            painter.drawPixmap(target, frame, QRectF(frame.rect()));
        } else {
            // GIF 加载失败时的简单圆形兜底。
            painter.setPen(QPen(QColor(196, 124, 20), 2.0));
            painter.setBrush(QColor(255, 215, 52));
            painter.drawEllipse(sun.pos, 24.0, 24.0);
        }

        painter.restore();
    }
}

QMovie *GameWidget::createZombieMovie(const QString &path, bool repeat)
{
    QMovie *movie = new QMovie(path, QByteArray(), this);
    movie->setCacheMode(QMovie::CacheAll);

    // 行走动画循环播放；受击和死亡动画播到最后一帧后停止。
    if (!repeat) {
        connect(movie, &QMovie::frameChanged, movie,
                [movie](int frame) {
                    if (movie->frameCount() > 0
                        && frame >= movie->frameCount() - 1) {
                        movie->stop();
                    }
                });
    }

    movie->start();
    return movie;
}

void GameWidget::setZombieMovie(ZombieState &zombie,
                                const QString &path,
                                bool repeat)
{
    if (zombie.movie) {
        zombie.movie->stop();
        zombie.movie->deleteLater();
    }

    zombie.movie = createZombieMovie(path, repeat);
}

void GameWidget::spawnZombie(ZombieKind kind)
{
    ZombieState zombie;

    zombie.kind = kind;
    zombie.row = static_cast<int>(
        QRandomGenerator::global()->bounded(kRows));
    zombie.x = kBoardX + kBoardWidth + 45.0;

    if (kind == ZombieKind::Cone) {
        zombie.hp = kConeZombieHp;
        zombie.speed = kConeZombieSpeed;
    } else {
        zombie.hp = kNormalZombieHp;
        zombie.speed = kNormalZombieSpeed;
    }

    zombie.maxHp = zombie.hp;

    zombie.mode = ZombieMode::Walking;
    zombie.stateTimer = 0.0;
    zombie.targetCol = -1;

    zombie.movie = createZombieMovie(
        zombieWalkPath(kind),
        true);

    m_zombies.push_back(zombie);
}

bool GameWidget::updateZombies(double dt)
{
    bool changed = false;

    // 1. 推进关卡时间。
    m_levelTime += dt;
    changed = true;

    // 2. 波次提示计时。
    m_waveBannerTimer = qMax(0.0, m_waveBannerTimer - dt);

    while (m_nextWaveNoticeIndex < kWaveCount
           && m_levelTime >= kWaves[m_nextWaveNoticeIndex].startTime) {
        ++m_currentWave;
        m_waveBannerTimer = kWaveBannerDuration;
        ++m_nextWaveNoticeIndex;
        changed = true;
    }

    // 3. 到时间就按事件表生成一只僵尸。
    while (m_nextSpawnIndex < m_spawnEvents.size()
           && m_levelTime >= m_spawnEvents[m_nextSpawnIndex].time) {
        const SpawnEvent &event =
            m_spawnEvents[m_nextSpawnIndex];

        spawnZombie(event.kind);
        ++m_nextSpawnIndex;
        changed = true;
    }
    // 4. 更新所有僵尸的状态。
    for (int i = m_zombies.size() - 1; i >= 0; --i) {
        ZombieState &zombie = m_zombies[i];

        // 4.1 Hit：受击暂停，计时结束后恢复行走。
        if (zombie.mode == ZombieMode::Hit) {
            zombie.stateTimer += dt;

            if (zombie.stateTimer >= kZombieHitDuration) {
                zombie.mode = ZombieMode::Walking;
                zombie.stateTimer = 0.0;
                zombie.targetCol = -1;

                setZombieMovie(zombie, zombieWalkPath(zombie.kind), true);
                changed = true;
            }
            continue;
        }

        // 4.2 Eating：寻找目标并定时咬植物。
        if (zombie.mode == ZombieMode::Eating) {
            const int plantIndex =
                plantIndexAt(zombie.row, zombie.targetCol);

            // 植物已经被其他僵尸吃掉，恢复行走。
            if (plantIndex < 0) {
                zombie.mode = ZombieMode::Walking;
                zombie.targetCol = -1;
                zombie.stateTimer = 0.0;

                setZombieMovie(zombie, zombieWalkPath(zombie.kind), true);
                changed = true;

                continue;
            }

            zombie.stateTimer -= dt;

            if (zombie.stateTimer <= 0.0) {
                PlantState &plant = m_plants[plantIndex];

                plant.hp = qMax(0.0, plant.hp - kZombieBiteDamage);

                if (plant.kind == PlantKind::Wallnut && plant.hp > 0.0)
                    updateWallnutStage(plant);

                zombie.stateTimer += kZombieBiteInterval;
                changed = true;
            }

            continue;
        }

        // 4.3 Dying：死亡动画结束，移除僵尸。
        if (zombie.mode == ZombieMode::Dying) {
            zombie.stateTimer += dt;

            if (zombie.stateTimer >= kZombieDeathDuration) {
                if (zombie.movie) {
                    zombie.movie->stop();
                    zombie.movie->deleteLater();
                }

                m_zombies.removeAt(i);
                changed = true;
            }

            continue;
        }

        // 4.4 Walking：先移动一步，再检查是否遇到同行植物。
        zombie.x -= zombie.speed * dt;

        const int targetCol = findPlantInFront(zombie);

        if (targetCol >= 0) {
            startZombieEating(zombie, targetCol);
            changed = true;
            continue;
        }

        if (zombie.x < kLoseLineX) {
            m_gameState = GameState::Lost;
            m_waveBannerTimer = 0.0;
            m_sound.stopGameMusic();
            return true;
        }
    }

    // 5. 所有僵尸更新完后，统一清理被吃掉的植物。
    removeDeadPlants();

    return changed;
}

void GameWidget::drawZombies(QPainter &painter)
{
    for (const ZombieState &zombie : std::as_const(m_zombies)) {
        QPixmap image;

        if (zombie.movie && zombie.movie->isValid()) {
            const QPixmap current = zombie.movie->currentPixmap();

            if (!current.isNull())
                image = current;
        }

        // 非死亡状态取不到动画帧时，使用行走静态帧兜底。
        if (image.isNull() && zombie.mode != ZombieMode::Dying) {
            image = zombie.kind == ZombieKind::Cone
                        ? m_zombieConeWalkFallback
                        : m_zombieWalkFallback;
        }

        if (image.isNull())
            continue;

        const double drawWidth = image.width() * kZombieScale;
        const double drawHeight = image.height() * kZombieScale;

        const double baseline =
            kBoardY + zombie.row * kCellHeight + kCellHeight - 2.0;

        const QRectF target(zombie.x - drawWidth / 2.0,
                            baseline - drawHeight,
                            drawWidth,
                            drawHeight);

        painter.drawPixmap(target, image, QRectF(image.rect()));
    }
}

bool GameWidget::hasZombieAhead(const PlantState &plant) const
{
    const double plantX = cellCenter(plant.row, plant.col).x();

    for (const ZombieState &zombie : std::as_const(m_zombies)) {
        if (zombie.row != plant.row)
            continue;

        if (zombie.x > plantX - 12.0
            && zombie.x < kBoardX + kBoardWidth + 100.0) {
            return true;
        }
    }

    return false;
}

void GameWidget::spawnPea(const PlantState &plant)
{
    QPointF origin = cellCenter(plant.row, plant.col);
    origin.ry() += 2.0;

    PeaState pea;
    pea.pos = QPointF(origin.x() + 34.0, origin.ry());
    pea.row = plant.row;
    pea.speed = kPeaSpeed;
    pea.damage = kPeaDamage;

    m_peas.push_back(pea);
}

void GameWidget::updatePeas(double dt)
{
    for (int i = m_peas.size() - 1; i >= 0; --i) {
        PeaState &pea = m_peas[i];

        pea.pos.rx() += pea.speed * dt;

        if (pea.pos.x() > kBoardX + kBoardWidth + kPeaRemoveMargin) {
            m_peas.removeAt(i);
            continue;
        }

        int hitIndex = -1;
        double nearestX = 1.0e9;

        for (int j = 0; j < m_zombies.size(); ++j) {
            const ZombieState &zombie = m_zombies[j];

            if (zombie.mode == ZombieMode::Dying)
                continue;
            if (zombie.row != pea.row)
                continue;

            const bool overlaps =
                pea.pos.x() + kPeaHitRadius
                    >= zombie.x - kZombieHitHalfWidth
                && pea.pos.x() - kPeaHitRadius
                       <= zombie.x + kZombieHitHalfWidth;

            if (overlaps && zombie.x < nearestX) {
                nearestX = zombie.x;
                hitIndex = j;
            }
        }

        if (hitIndex < 0)
            continue;

        damageZombie(hitIndex, pea.damage, pea.pos);
        m_peas.removeAt(i);
    }
}

void GameWidget::drawPeas(QPainter &painter)
{
    for (const PeaState &pea : std::as_const(m_peas)) {
        if (!m_peaSprite.isNull()) {
            const QRectF target(pea.pos.x() - kPeaDrawSize / 2.0,
                                pea.pos.y() - kPeaDrawSize / 2.0,
                                kPeaDrawSize,
                                kPeaDrawSize);

            painter.drawPixmap(target,
                               m_peaSprite,
                               QRectF(m_peaSprite.rect()));
        } else {
            // 图片缺失时的兜底。
            painter.setPen(QPen(QColor(34, 112, 39), 2.0));
            painter.setBrush(QColor(125, 220, 80));
            painter.drawEllipse(pea.pos, 10.0, 10.0);
        }
    }
}

QRectF GameWidget::startButtonRect() const
{
    return QRectF(kStartButtonX,
                  kStartButtonY,
                  kStartButtonWidth,
                  kStartButtonHeight);
}

void GameWidget::drawWaitingScreen(QPainter &painter)
{
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);

    if (!m_waitBackground.isNull()) {
        painter.drawPixmap(rect(), m_waitBackground);
    } else {
        painter.fillRect(rect(), QColor(25, 48, 45));
    }

    const QRectF button = startButtonRect();

    if (!m_startButton.isNull()) {
        painter.drawPixmap(button,
                           m_startButton,
                           QRectF(m_startButton.rect()));
    } else {
        painter.setPen(QPen(QColor(46, 54, 73), 2.0));
        painter.setBrush(QColor(93, 103, 130));
        painter.drawRoundedRect(button, 10.0, 10.0);
    }

    QFont font(QStringLiteral("Microsoft YaHei UI"));
    font.setPixelSize(21);
    font.setBold(true);
    painter.setFont(font);

    painter.setPen(QColor(35, 28, 24, 210));
    painter.drawText(button.translated(1.5, 2.0),
                     Qt::AlignCenter,
                     QStringLiteral("开始游戏"));

    painter.setPen(QColor(255, 244, 216));
    painter.drawText(button,
                     Qt::AlignCenter,
                     QStringLiteral("开始游戏"));
}

void GameWidget::drawIntroCaption(QPainter &painter)
{
    const int captionIndex = qBound(
        0,
        static_cast<int>(m_introTimer / kIntroCaptionDuration),
        kIntroCaptionCount - 1);

    const QPixmap &caption = m_introCaptions[captionIndex];

    if (caption.isNull())
        return;

    painter.save();
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);

    const double scale = qMin(
        kCaptionMaxWidth / caption.width(),
        kCaptionMaxHeight / caption.height());

    const double captionWidth = caption.width() * scale;
    const double captionHeight = caption.height() * scale;

    // 居中显示在草地和商店界面之上。
    const QRectF target((this->width() - captionWidth) / 2.0,
                        (this->height() - captionHeight) / 2.0,
                        captionWidth,
                        captionHeight);

    painter.drawPixmap(target, caption, QRectF(caption.rect()));

    painter.restore();
}

void GameWidget::startZombieHit(ZombieState &zombie)
{
    zombie.mode = ZombieMode::Hit;
    zombie.stateTimer = 0.0;

    setZombieMovie(zombie,
                   QStringLiteral(":/assets/zombie_normal_hit.gif"),
                   false);
}

void GameWidget::startZombieDeath(ZombieState &zombie)
{
    zombie.mode = ZombieMode::Dying;
    zombie.stateTimer = 0.0;

    setZombieMovie(zombie,
                   QStringLiteral(":/assets/zombie_normal_die.gif"),
                   false);
}

void GameWidget::damageZombie(int index,
                              int damage,
                              const QPointF &hitPos)
{
    if (index < 0 || index >= m_zombies.size())
        return;

    ZombieState &zombie = m_zombies[index];

    if (zombie.mode == ZombieMode::Dying)
        return;

    zombie.hp = qMax(0.0, zombie.hp - damage);

    HitEffect effect;
    effect.pos = hitPos;
    effect.life = kPeaHitEffectLife;
    m_hitEffects.push_back(effect);

    m_sound.playHit();

    if (zombie.hp <= 0.0) {
        startZombieDeath(zombie);
    } else {
        startZombieHit(zombie);
    }
}

void GameWidget::updateHitEffects(double dt)
{
    for (int i = m_hitEffects.size() - 1; i >= 0; --i) {
        m_hitEffects[i].life -= dt;

        if (m_hitEffects[i].life <= 0.0)
            m_hitEffects.removeAt(i);
    }
}

void GameWidget::drawHitEffects(QPainter &painter)
{
    for (const HitEffect &effect : std::as_const(m_hitEffects)) {
        const double opacity =
            qBound(0.0, effect.life / kPeaHitEffectLife, 1.0);

        painter.save();
        painter.setOpacity(opacity);

        if (!m_peaHitSprite.isNull()) {
            const QRectF target(
                effect.pos.x() - kPeaHitEffectSize / 2.0,
                effect.pos.y() - kPeaHitEffectSize / 2.0,
                kPeaHitEffectSize,
                kPeaHitEffectSize);

            painter.drawPixmap(target,
                               m_peaHitSprite,
                               QRectF(m_peaHitSprite.rect()));
        } else {
            painter.setPen(Qt::NoPen);
            painter.setBrush(QColor(185, 245, 110));
            painter.drawEllipse(effect.pos, 10.0, 10.0);
        }

        painter.restore();
    }
}

int GameWidget::plantIndexAt(int row, int col) const
{
    for (int i = 0; i < m_plants.size(); ++i) {
        const PlantState &plant = m_plants.at(i);

        if (plant.row == row && plant.col == col)
            return i;
    }

    return -1;
}

int GameWidget::findPlantInFront(const ZombieState &zombie) const
{
    int bestCol = -1;
    double bestX = -1.0e9;

    for (const PlantState &plant : std::as_const(m_plants)) {
        if (plant.row != zombie.row || plant.hp <= 0.0)
            continue;

        const double plantX = cellCenter(plant.row, plant.col).x();
        const double distance = zombie.x - plantX;

        // 僵尸中心在植物右侧 EatReach 范围内，允许少量重叠误差。
        if (distance >= -12.0 && distance <= kZombieEatReach) {
            // 多个植物同时在范围内时，先啃最靠右、先遇到的那株。
            if (plantX > bestX) {
                bestX = plantX;
                bestCol = plant.col;
            }
        }
    }

    return bestCol;
}

void GameWidget::startZombieEating(ZombieState &zombie, int targetCol)
{
    zombie.mode = ZombieMode::Eating;
    zombie.targetCol = targetCol;
    zombie.stateTimer = 0.0;

    setZombieMovie(
        zombie,
        zombieEatPath(zombie.kind),
        true);
}

void GameWidget::removeDeadPlants()
{
    for (int i = m_plants.size() - 1; i >= 0; --i) {
        PlantState &plant = m_plants[i];

        if (plant.hp > 0.0)
            continue;

        if (plant.movie) {
            plant.movie->stop();
            plant.movie->deleteLater();
        }

        m_plants.removeAt(i);
    }
}

void GameWidget::updateWallnutStage(PlantState &plant)
{
    if (plant.kind != PlantKind::Wallnut)
        return;

    if (plant.maxHp <= 0.0)
        return;

    const double ratio = plant.hp / plant.maxHp;

    int newStage = 0;

    if (ratio <= 1.0 / 3.0) {
        newStage = 2;
    } else if (ratio <= 2.0 / 3.0) {
        newStage = 1;
    }

    // 阶段没有变化时不要重启动画。
    if (newStage == plant.damageStage)
        return;

    plant.damageStage = newStage;

    if (plant.movie) {
        plant.movie->stop();
        plant.movie->deleteLater();
    }

    plant.movie = createPlantMovie(PlantKind::Wallnut, newStage);
}

QString GameWidget::zombieWalkPath(ZombieKind kind) const
{
    if (kind == ZombieKind::Cone) {
        return QStringLiteral(
            ":/assets/zombie_cone_walk.gif");
    }

    return QStringLiteral(
        ":/assets/zombie_normal_walk.gif");
}

QString GameWidget::zombieEatPath(ZombieKind kind) const
{
    if (kind == ZombieKind::Cone) {
        return QStringLiteral(
            ":/assets/zombie_cone_eat.gif");
    }

    return QStringLiteral(
        ":/assets/zombie_normal_eat.gif");
}

void GameWidget::prepareLevel()
{
    m_spawnEvents.clear();

    m_nextSpawnIndex = 0;
    m_nextWaveNoticeIndex = 0;
    m_currentWave = 0;
    m_levelTime = 0.0;
    m_waveBannerTimer = 0.0;

    for (int waveIndex = 0; waveIndex < kWaveCount; ++waveIndex) {
        const WaveDef &wave = kWaves[waveIndex];

        int normalLeft = wave.normalCount;
        int coneLeft = wave.coneCount;
        const int total = normalLeft + coneLeft;

        for (int i = 0; i < total; ++i) {
            // 普通和路障交替生成；某一种用完后就生成剩下的种类。
            const bool spawnCone =
                coneLeft > 0
                && (i % 2 == 1 || normalLeft == 0);

            SpawnEvent event;
            event.time = wave.startTime + i * wave.spawnGap;

            if (spawnCone) {
                event.kind = ZombieKind::Cone;
                --coneLeft;
            } else {
                event.kind = ZombieKind::Normal;
                --normalLeft;
            }

            m_spawnEvents.push_back(event);
        }
    }

    // 按实际生成时间排序。
    std::sort(m_spawnEvents.begin(), m_spawnEvents.end(),
              [](const SpawnEvent &a, const SpawnEvent &b) {
                  return a.time < b.time;
              });
}
void GameWidget::drawWaveHud(QPainter &painter)
{
    painter.save();

    // 1. 右上角进度面板。
    const QRectF panel(632.0, 8.0, 318.0, 62.0);

    painter.setPen(QPen(QColor(255, 255, 255, 42), 1.0));
    painter.setBrush(QColor(20, 47, 36, 215));
    painter.drawRoundedRect(panel, 12.0, 12.0);

    const double progress = qBound(
        0.0,
        m_levelTime / kLevelDuration,
        1.0);

    QFont titleFont(QStringLiteral("Microsoft YaHei UI"));
    titleFont.setPixelSize(13);
    titleFont.setBold(true);
    painter.setFont(titleFont);

    painter.setPen(QColor(239, 248, 230));
    painter.drawText(QRectF(panel.x() + 14.0,
                            panel.y() + 7.0,
                            180.0,
                            20.0),
                     Qt::AlignLeft | Qt::AlignVCenter,
                     QStringLiteral("僵尸进度 %1%")
                         .arg(qRound(progress * 100.0)));

    painter.setPen(QColor(199, 224, 196));
    painter.drawText(QRectF(panel.x() + 188.0,
                            panel.y() + 7.0,
                            panel.width() - 202.0,
                            20.0),
                     Qt::AlignRight | Qt::AlignVCenter,
                     QStringLiteral("第 %1 / %2 波")
                         .arg(m_currentWave)
                         .arg(kWaveCount));

    const QRectF track(panel.x() + 14.0,
                       panel.y() + 34.0,
                       panel.width() - 28.0,
                       12.0);

    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(7, 29, 21, 175));
    painter.drawRoundedRect(track, 6.0, 6.0);

    if (progress > 0.005) {
        QLinearGradient fill(track.topLeft(), track.topRight());
        fill.setColorAt(0.0, QColor(247, 170, 60));
        fill.setColorAt(1.0, QColor(161, 219, 86));

        painter.setBrush(fill);
        painter.drawRoundedRect(
            QRectF(track.x(),
                   track.y(),
                   track.width() * progress,
                   track.height()),
            6.0, 6.0);
    }

    // 2. 新波次提示图片。
    if (m_waveBannerTimer > 0.0 && !m_waveWarning.isNull()) {
        const double opacity =
            qBound(0.0, m_waveBannerTimer / 0.35, 1.0);

        const double bannerWidth = 420.0;
        const double bannerHeight =
            bannerWidth * m_waveWarning.height()
            / m_waveWarning.width();

        const QRectF target((this->width() - bannerWidth) / 2.0,
                            116.0,
                            bannerWidth,
                            bannerHeight);

        painter.setOpacity(opacity);
        painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
        painter.drawPixmap(target,
                           m_waveWarning,
                           QRectF(m_waveWarning.rect()));
    }

    painter.restore();
}

void GameWidget::cleanupDynamicObjects()
{
    for (PlantState &plant : m_plants) {
        if (plant.movie) {
            plant.movie->stop();
            plant.movie->deleteLater();
        }
    }

    for (ZombieState &zombie : m_zombies) {
        if (zombie.movie) {
            zombie.movie->stop();
            zombie.movie->deleteLater();
        }
    }

    m_plants.clear();
    m_zombies.clear();
    m_peas.clear();
    m_suns.clear();
    m_hitEffects.clear();
}

void GameWidget::restartGame()
{
    cleanupDynamicObjects();

    m_spawnEvents.clear();

    m_sun = 150;
    m_selectedCard = -1;
    m_hoverRow = -1;
    m_hoverCol = -1;
    m_selectedRow = -1;
    m_selectedCol = -1;

    for (int i = 0; i < 3; ++i)
        m_cardCooldown[i] = 0.0;

    m_skySunTimer = 3.0;
    m_introTimer = 0.0;

    m_gameState = GameState::Playing;
    prepareLevel();
    m_sound.startGameMusic();

    m_frameClock.restart();
    update();

    m_paused = false;
    m_shovelSelected = false;
}

QRectF GameWidget::restartButtonRect() const
{
    return QRectF(kRestartButtonX,
                  kRestartButtonY,
                  kRestartButtonWidth,
                  kRestartButtonHeight);
}

void GameWidget::drawResultOverlay(QPainter &painter)
{
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);

    // 1. 半透明遮罩。
    painter.fillRect(rect(), QColor(7, 23, 17, 170));

    // 2. 结算面板。
    const QRectF panel(230.0, 84.0, 500.0, 616.0);

    painter.setPen(QPen(QColor(255, 224, 132, 150), 2.0));
    painter.setBrush(QColor(22, 57, 43, 248));
    painter.drawRoundedRect(panel, 24.0, 24.0);

    QFont titleFont(QStringLiteral("Microsoft YaHei UI"));
    titleFont.setPixelSize(34);
    titleFont.setBold(true);

    QFont infoFont(QStringLiteral("Microsoft YaHei UI"));
    infoFont.setPixelSize(16);

    const bool won = (m_gameState == GameState::Won);

    if (won) {
        // 胜利图片按比例放大，并居中显示在结算面板中。
        if (!m_victoryImage.isNull()) {
            const double maxWidth = 440.0;
            const double maxHeight = 380.0;

            const double scale = qMin(
                maxWidth / m_victoryImage.width(),
                maxHeight / m_victoryImage.height());

            const double imageWidth =
                m_victoryImage.width() * scale;
            const double imageHeight =
                m_victoryImage.height() * scale;

            const double centerY = 350.0;

            const QRectF imageTarget(
                (this->width() - imageWidth) / 2.0,
                centerY - imageHeight / 2.0,
                imageWidth,
                imageHeight);

            painter.drawPixmap(imageTarget,
                               m_victoryImage,
                               QRectF(m_victoryImage.rect()));
        } else {
            // 图片缺失时的最小兜底。
            painter.setFont(titleFont);
            painter.setPen(QColor(242, 255, 195));
            painter.drawText(QRectF(panel.x() + 30.0,
                                    300.0,
                                    panel.width() - 60.0,
                                    60.0),
                             Qt::AlignCenter,
                             QStringLiteral("胜利"));
        }
    } else {
        // 4. 失败字幕图。
        if (!m_defeatImage.isNull()) {
            const double imageWidth = 360.0;
            const double imageHeight =
                imageWidth * m_defeatImage.height()
                / m_defeatImage.width();

            const QRectF imageTarget(
                (this->width() - imageWidth) / 2.0,
                128.0,
                imageWidth,
                imageHeight);

            painter.drawPixmap(imageTarget,
                               m_defeatImage,
                               QRectF(m_defeatImage.rect()));
        } else {
            painter.setFont(titleFont);
            painter.setPen(QColor(255, 171, 148));
            painter.drawText(QRectF(panel.x() + 30.0,
                                    210.0,
                                    panel.width() - 60.0,
                                    60.0),
                             Qt::AlignCenter,
                             QStringLiteral("防线失守"));
        }

        painter.setFont(infoFont);
        painter.setPen(QColor(224, 236, 214));
        painter.drawText(QRectF(panel.x() + 40.0,
                                455.0,
                                panel.width() - 80.0,
                                68.0),
                         Qt::AlignCenter | Qt::TextWordWrap,
                         QStringLiteral("僵尸已经突破草坪左侧。\n"
                                        "点击下方按钮重新挑战。"));
    }

    // 5. “再来一局”石头按钮。
    const QRectF button = restartButtonRect();

    if (!m_startButton.isNull()) {
        painter.drawPixmap(button,
                           m_startButton,
                           QRectF(m_startButton.rect()));
    } else {
        painter.setPen(QPen(QColor(40, 48, 67), 2.0));
        painter.setBrush(QColor(91, 101, 128));
        painter.drawRoundedRect(button, 10.0, 10.0);
    }

    QFont buttonFont(QStringLiteral("Microsoft YaHei UI"));
    buttonFont.setPixelSize(21);
    buttonFont.setBold(true);
    painter.setFont(buttonFont);

    painter.setPen(QColor(35, 28, 24, 210));
    painter.drawText(button.translated(1.5, 2.0),
                     Qt::AlignCenter,
                     QStringLiteral("再来一局"));

    painter.setPen(QColor(255, 244, 216));
    painter.drawText(button,
                     Qt::AlignCenter,
                     QStringLiteral("再来一局"));

    painter.restore();
}

void GameWidget::togglePause()
{
    if (m_gameState != GameState::Playing)
        return;

    m_paused = !m_paused;

    setAnimationsPaused(m_paused);
    m_sound.setPaused(m_paused);

    m_frameClock.restart();
    update();
}

void GameWidget::setAnimationsPaused(bool paused)
{
    // 天降和向日葵阳光共用 m_sunMovie。
    if (m_sunMovie)
        m_sunMovie->setPaused(paused);

    // 每株植物有自己的 QMovie。
    for (PlantState &plant : m_plants) {
        if (plant.movie)
            plant.movie->setPaused(paused);
    }

    // 每只僵尸有不同的行走/受击/啃食/死亡动画。
    for (ZombieState &zombie : m_zombies) {
        if (zombie.movie)
            zombie.movie->setPaused(paused);
    }
}

void GameWidget::drawPauseOverlay(QPainter &painter)
{
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);

    // 1. 半透明遮罩，冻结画面仍然可见。
    painter.fillRect(rect(), QColor(7, 23, 17, 145));

    // 2. 居中提示面板。
    const QRectF panel(310.0, 250.0, 340.0, 200.0);

    painter.setPen(QPen(QColor(255, 224, 132, 150), 2.0));
    painter.setBrush(QColor(22, 57, 43, 245));
    painter.drawRoundedRect(panel, 22.0, 22.0);

    QFont titleFont(QStringLiteral("Microsoft YaHei UI"));
    titleFont.setPixelSize(30);
    titleFont.setBold(true);

    painter.setFont(titleFont);
    painter.setPen(QColor(244, 252, 214));
    painter.drawText(QRectF(panel.x() + 20.0,
                            panel.y() + 38.0,
                            panel.width() - 40.0,
                            48.0),
                     Qt::AlignCenter,
                     QStringLiteral("游戏已暂停"));

    QFont infoFont(QStringLiteral("Microsoft YaHei UI"));
    infoFont.setPixelSize(15);
    painter.setFont(infoFont);
    painter.setPen(QColor(204, 229, 205));

    painter.drawText(QRectF(panel.x() + 24.0,
                            panel.y() + 106.0,
                            panel.width() - 48.0,
                            52.0),
                     Qt::AlignCenter | Qt::TextWordWrap,
                     QStringLiteral("按空格键或 P 继续\n"
                                    "也可以左键点击任意位置"));
    painter.restore();
}

QRectF GameWidget::shovelRect() const
{
    return QRectF(kShovelX,
                  kShovelY,
                  kShovelWidth,
                  kShovelHeight);
}

void GameWidget::drawShovelSlot(QPainter &painter)
{
    const QRectF slot = shovelRect();

    // 1. 铲子槽底图。
    if (!m_shovelBank.isNull()) {
        painter.drawPixmap(slot.topLeft(), m_shovelBank);
    } else {
        painter.setPen(QPen(QColor(78, 55, 34), 2.0));
        painter.setBrush(QColor(112, 77, 45));
        painter.drawRoundedRect(slot, 10.0, 10.0);
    }

    // 2. 铲子图标。
    if (!m_shovel.isNull()) {
        const QRectF icon(kShovelIconX,
                          kShovelIconY,
                          kShovelIconWidth,
                          kShovelIconHeight);

        painter.drawPixmap(icon,
                           m_shovel,
                           QRectF(m_shovel.rect()));
    }

    // 3. 铲子选中高亮。
    if (m_shovelSelected) {
        painter.setPen(QPen(QColor(255, 224, 73), 3.0));
        painter.setBrush(QColor(255, 244, 160, 48));
        painter.drawRoundedRect(slot.adjusted(1.5, 1.5, -1.5, -1.5),
                                10.0, 10.0);
    }
}

bool GameWidget::removePlantAt(int row, int col)
{
    const int plantIndex = plantIndexAt(row, col);

    if (plantIndex < 0)
        return false;

    PlantState &plant = m_plants[plantIndex];

    if (plant.movie) {
        plant.movie->stop();
        plant.movie->deleteLater();
    }

    m_plants.removeAt(plantIndex);
    return true;
}