#ifndef GAMEWIDGET_H
#define GAMEWIDGET_H

#include <QPointF>
#include <QPixmap>
#include <QWidget>
#include <QVector>

class QEvent;
class QMouseEvent;
class QPaintEvent;
class QPainter;

enum class PlantKind {
    Sunflower = 0,
    Peashooter = 1,
    Wallnut = 2
};

struct PlantState {
    PlantKind kind;
    int row;
    int col;
};

class GameWidget : public QWidget
{
    Q_OBJECT

public:
    explicit GameWidget(QWidget *parent = nullptr);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;

private:
    bool cellAt(const QPointF &position, int &row, int &col) const;

    QPixmap m_background;
    int m_hoverRow = -1;
    int m_hoverCol = -1;
    int m_selectedRow = -1;
    int m_selectedCol = -1;
    void drawTopBar(QPainter &painter);

    QPixmap m_shop;
    QPixmap m_cards[3];
    int m_sun = 150;

    QRectF cardRect(int index) const;
    int cardAt(const QPointF &position) const;

    int m_selectedCard = -1;

    void drawPlants(QPainter &painter);
    QPointF cellCenter(int row, int col) const;
    bool hasPlantAt(int row, int col) const;

    QPixmap m_plantSprites[3];
    QVector<PlantState> m_plants;
};


#endif // GAMEWIDGET_H