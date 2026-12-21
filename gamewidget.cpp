#include "gamewidget.h"

#include <QColor>
#include <QEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPaintEvent>
#include <QPen>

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

} // namespace

GameWidget::GameWidget(QWidget *parent)
    : QWidget(parent)
{
    setFixedSize(kWindowWidth, kWindowHeight);
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);

    m_background.load(QStringLiteral(":/assets/game_background.png"));
    m_shop.load(QStringLiteral(":/assets/plant_shop.png"));
    m_cards[0].load(QStringLiteral(":/assets/card_sunflower.png"));
    m_cards[1].load(QStringLiteral(":/assets/card_peashooter.png"));
    m_cards[2].load(QStringLiteral(":/assets/card_wallnut.png"));
}

void GameWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    if (!m_background.isNull()) {
        painter.drawPixmap(rect(), m_background);
    } else {
        // 资源加载失败时的兜底，正常运行时不会显示。
        painter.fillRect(rect(), QColor(35, 91, 65));
        for (int row = 0; row < kRows; ++row) {
            painter.fillRect(QRect(kBoardX,
                                   kBoardY + row * kCellHeight,
                                   kBoardWidth,
                                   kCellHeight),
                             row % 2 == 0 ? QColor(118, 184, 76)
                                          : QColor(102, 168, 66));
        }
    }

    // 鼠标悬停格：只叠加半透明提示，不遮挡真实草坪贴图。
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
    if (event->button() == Qt::LeftButton) {
        int row = -1;
        int col = -1;

        if (cellAt(event->position(), row, col)) {
            m_selectedRow = row;
            m_selectedCol = col;
        } else {
            m_selectedRow = -1;
            m_selectedCol = -1;
        }

        update();
    }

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

    // 商店栏原始尺寸：446×87
    painter.drawPixmap(QPointF(8.0, 4.0), m_shop);

    // 卡片缩放到适合商店栏的高度
    const double cardWidth = 60;
    const double cardHeight = 84;
    const double cardGap = 3;
    const double firstCardX = 140;
    const double cardY = 5.0;

    for (int i = 0; i < 3; ++i) {
        const QRectF target(firstCardX + i * (cardWidth + cardGap),
                            cardY,
                            cardWidth,
                            cardHeight);

        painter.drawPixmap(target, m_cards[i], QRectF(m_cards[i].rect()));
    }

    // 商店栏左侧阳光数字
    QFont numberFont(QStringLiteral("Microsoft YaHei UI"));
    numberFont.setPixelSize(17);
    numberFont.setBold(true);

    painter.setFont(numberFont);
    painter.setPen(QColor(76, 52, 27));

    painter.drawText(QRectF(72.0, 63.0, 56.0, 24.0),
                     Qt::AlignCenter,
                     QString::number(m_sun));

    painter.restore();
}