#ifndef GAMEWIDGET_H
#define GAMEWIDGET_H

#include <QPointF>
#include <QPixmap>
#include <QWidget>

class QEvent;
class QMouseEvent;
class QPaintEvent;
class QPainter;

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
};


#endif // GAMEWIDGET_H