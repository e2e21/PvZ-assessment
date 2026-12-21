#ifndef GAMEWIDGET_H
#define GAMEWIDGET_H

#include <QElapsedTimer>
#include <QPointF>
#include <QPixmap>
#include <QVector>
#include <QWidget>

class QEvent;
class QMouseEvent;
class QPaintEvent;
class QPainter;
class QTimer;

// 植物种类编号与卡片槽位一一对应：0 / 1 / 2
enum class PlantKind {
    Sunflower = 0,
    Peashooter = 1,
    Wallnut = 2
};

// 棋盘上一株已种下植物所需的全部状态
struct PlantState {
    PlantKind kind = PlantKind::Sunflower;
    int row;
    int col;
};

class GameWidget : public QWidget
{
    Q_OBJECT

public:
    explicit GameWidget(QWidget *parent = nullptr);

protected:
    // Qt 事件入口
    void paintEvent(QPaintEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;

private slots:
    // 帧循环：推进卡牌冷却等时间状态
    void onFrame();

private:
    // 坐标与命中判断
    bool cellAt(const QPointF &position, int &row, int &col) const;
    QPointF cellCenter(int row, int col) const;
    QRectF cardRect(int index) const;
    int cardAt(const QPointF &position) const;
    bool hasPlantAt(int row, int col) const;

    // 绘制辅助函数
    void drawTopBar(QPainter &painter);
    void drawPlants(QPainter &painter);

    // 图像资源
    QPixmap m_background;
    QPixmap m_shop;
    QPixmap m_cards[3];
    QPixmap m_plantSprites[3];

    // 棋盘与交互状态
    QVector<PlantState> m_plants;
    int m_sun = 150;

    int m_hoverRow = -1;
    int m_hoverCol = -1;

    int m_selectedRow = -1;
    int m_selectedCol = -1;

    int m_selectedCard = -1;

    // 帧循环与卡片冷却。
    QTimer *m_frameTimer = nullptr;
    QElapsedTimer m_frameClock;
    double m_cardCooldown[3] = { 0.0, 0.0, 0.0 };
};

#endif // GAMEWIDGET_H