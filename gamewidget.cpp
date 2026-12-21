#include "gamewidget.h"

#include <QColor>
#include <QEvent>
#include <QFont>
#include <QMouseEvent>
#include <QPainter>
#include <QPaintEvent>
#include <QPen>
#include <QTimer>
#include <QtMath>

#include <utility>

namespace {

constexpr int kWindowWidth = 960;
constexpr int kWindowHeight = 720;

// 与 assets/game_background.png 中 5×9 草坪对应的隐形命中区域。
constexpr int kBoardX = 50;
constexpr int kBoardY = 80;
constexpr int kRows = 5;
constexpr int kCols = 9;
constexpr int kCellWidth = 88;
constexpr int kCellHeight = 126;
constexpr int kBoardWidth = kCols * kCellWidth;
constexpr int kBoardHeight = kRows * kCellHeight;

// 植物卡片的共同布局参数
constexpr double kCardFirstX = 140.0;
constexpr double kCardY = 5.0;
constexpr double kCardWidth = 60.0;
constexpr double kCardHeight = 84.0;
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

} // namespace

GameWidget::GameWidget(QWidget *parent)
    : QWidget(parent)
{
    // 1. 固定画布尺寸，并启用鼠标跟踪和键盘焦点
    setFixedSize(kWindowWidth, kWindowHeight);
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);

    // 2. 加载场景与界面素材
    m_background.load(QStringLiteral(":/assets/game_background.png"));
    m_shop.load(QStringLiteral(":/assets/plant_shop.png"));

    m_cards[0].load(QStringLiteral(":/assets/card_sunflower.png"));
    m_cards[1].load(QStringLiteral(":/assets/card_peashooter.png"));
    m_cards[2].load(QStringLiteral(":/assets/card_wallnut.png"));

    // 3. 加载植物图像。
    // 目前只会显示 GIF 的第一帧，使用 QPixmap
    m_plantSprites[0].load(QStringLiteral(":/assets/plant_sunflower.gif"));
    m_plantSprites[1].load(QStringLiteral(":/assets/plant_peashooter.gif"));
    m_plantSprites[2].load(QStringLiteral(":/assets/plant_wallnut.gif"));

    // 4. 启动约 60 FPS 的帧循环，用于推进卡片冷却
    m_frameTimer = new QTimer(this);
    m_frameTimer->setTimerType(Qt::PreciseTimer);
    m_frameTimer->setInterval(16);

    connect(m_frameTimer, &QTimer::timeout,
            this, &GameWidget::onFrame);

    m_frameClock.start();
    m_frameTimer->start();
}

void GameWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    if (!m_background.isNull()) {
        painter.drawPixmap(rect(), m_background);
    } else {
        //1. 绘制草坪背景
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

    //2.鼠标悬停格：只叠加半透明提示，不遮挡真实草坪贴图。
    if (m_hoverRow >= 0 && m_hoverCol >= 0) {
        const QRectF cell(kBoardX + m_hoverCol * kCellWidth + 3.0,
                          kBoardY + m_hoverRow * kCellHeight + 3.0,
                          kCellWidth - 6.0,
                          kCellHeight - 6.0);

        painter.setPen(QPen(QColor(255, 241, 140), 3.0));
        painter.setBrush(QColor(255, 255, 255, 42));
        painter.drawRoundedRect(cell, 10.0, 10.0);
    }

    // 左键点击后保持选中的格子。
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
    drawTopBar(painter);
}

void GameWidget::mouseMoveEvent(QMouseEvent *event)
{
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

void GameWidget::leaveEvent(QEvent *event)
{
    m_hoverRow = -1;
    m_hoverCol = -1;
    update();

    QWidget::leaveEvent(event);
}

void GameWidget::mousePressEvent(QMouseEvent *event)
{
    //1.右键取消卡片选择
    if (event->button() == Qt::RightButton) {
        m_selectedCard = -1;
        update();
        return;
    }

    // 2. 只处理左键，其他按键交给基类
    if (event->button() != Qt::LeftButton) {
        QWidget::mousePressEvent(event);
        return;
    }

    //3. 先判断卡片，因为第一行草坪顶部与顶栏有重叠
    const int clickedCard = cardAt(event->position());

    if (clickedCard >= 0) {
        const bool cooling = m_cardCooldown[clickedCard] > 0.0;
        const bool affordable = m_sun >= kCardCosts[clickedCard];

        if (!cooling && affordable) {
            // 再次点击同一张卡取消选择，否则切换到新卡片。
            m_selectedCard = (m_selectedCard == clickedCard)
                                 ? -1
                                 : clickedCard;
            update();
        }

        return;
    }

    // 没点中卡片，再按原来的逻辑处理草坪格子
    int row = -1;
    int col = -1;

    if (cellAt(event->position(), row, col)) {
        // 4.1 手里有卡片：尝试种植。
        if (m_selectedCard >= 0) {
            const int cardIndex = m_selectedCard;
            const bool cooling = m_cardCooldown[cardIndex] > 0.0;
            const bool affordable = m_sun >= kCardCosts[cardIndex];

            if (!hasPlantAt(row, col) && !cooling && affordable) {
                PlantState plant;
                plant.kind = static_cast<PlantKind>(cardIndex);
                plant.row = row;
                plant.col = col;
                m_plants.push_back(plant);

                m_sun -= kCardCosts[cardIndex];
                m_cardCooldown[cardIndex] =
                    kCardCooldownSeconds[cardIndex];

                m_selectedCard = -1;
                m_selectedRow = -1;
                m_selectedCol = -1;
            }

            update();
            return;
        }

        // 4.2 手里没卡片：保留原来的格子点击测试。
        m_selectedRow = row;
        m_selectedCol = col;
    } else {
        // 4.3 点击棋盘外：清除选中格。
        m_selectedRow = -1;
        m_selectedCol = -1;
    }

    update();
    QWidget::mousePressEvent(event);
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
    for (const PlantState &plant : std::as_const(m_plants)) {
        if (plant.row == row && plant.col == col)
            return true;
    }

    return false;
}

void GameWidget::drawPlants(QPainter &painter)
{
    for (const PlantState &plant : std::as_const(m_plants)) {
        const int index = static_cast<int>(plant.kind);
        const QPixmap &sprite = m_plantSprites[index];

        // 资源缺失时跳过该植物，避免绘制空图片。
        if (sprite.isNull())
            continue;

        // 以格子中心为基准，将植物视觉位置略微下移。
        QPointF center = cellCenter(plant.row, plant.col);
        center.ry() += 8.0;

        const QRectF target(center.x() - sprite.width() / 2.0,
                            center.y() - sprite.height() / 2.0,
                            sprite.width(),
                            sprite.height());

        painter.drawPixmap(target, sprite, QRectF(sprite.rect()));
    }
}

void GameWidget::onFrame()
{
    // 将本次帧间隔从毫秒转换为秒，并限制最大步长。
    double dt = static_cast<double>(m_frameClock.restart()) / 1000.0;
    dt = qBound(0.0, dt, 0.05);

    bool changed = false;

    // 推进三张卡片的冷却时间。
    for (int i = 0; i < 3; ++i) {
        if (m_cardCooldown[i] > 0.0) {
            m_cardCooldown[i] = qMax(0.0, m_cardCooldown[i] - dt);
            changed = true;
        }
    }

    // 只有冷却状态变化时才请求重绘。
    if (changed)
        update();
}