#ifndef GAMEWIDGET_H
#define GAMEWIDGET_H

#include <QElapsedTimer>
#include <QPointF>
#include <QPixmap>
#include <QVector>
#include <QWidget>

class QEvent;
class QMouseEvent;
class QMovie;
class QPaintEvent;
class QPainter;
class QTimer;

// 植物种类编号与卡片槽位一一对应：0 / 1 / 2
enum class PlantKind {
    Sunflower = 0,
    Peashooter = 1,
    Wallnut = 2
};

struct SunToken {
    QPointF pos;      // 当前中心点
    QPointF target;   // 下落终点
    double life = 12.0;
};

struct ZombieState {
    int row = 0;
    double x = 0.0;
    double hp = 120.0;
    double maxHp = 120.0;
    double speed = 22.0;
    QMovie *movie = nullptr;
};

struct PeaState {
    QPointF pos;
    int row = 0;
    double speed = 360.0;
    int damage = 20;
};

// 棋盘上一株已种下植物所需的全部状态
struct PlantState {
    PlantKind kind = PlantKind::Sunflower;
    int row = 0;
    int col = 0;
    double actionTimer = 0.0;
    QMovie *movie = nullptr;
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
    void drawSuns(QPainter &painter);
    void drawZombies(QPainter &painter);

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

    void updatePlants(double dt);
    void updateSuns(double dt);
    void spawnSkySun();
    void spawnSunFromPlant(const PlantState &plant);
    int sunAt(const QPointF &position) const;
    void collectSun(int index);
    QVector<SunToken> m_suns;
    double m_skySunTimer = 3.0;
    QMovie *m_sunMovie = nullptr;

    QMovie *createPlantMovie(PlantKind kind);

    bool updateZombies(double dt);
    void spawnZombie();
    QMovie *createZombieMovie();
    QVector<ZombieState> m_zombies;
    QPixmap m_zombieWalkFallback;
    double m_zombieSpawnTimer = 2.0;

    void drawPeas(QPainter &painter);
    void updatePeas(double dt);
    void spawnPea(const PlantState &plant);
    bool hasZombieAhead(const PlantState &plant) const;
    QPixmap m_peaSprite;
    QVector<PeaState> m_peas;
};

#endif // GAMEWIDGET_H