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

enum class GameState {
    Waiting,   // 等待界面
    Starting,  // 播放开场字幕
    Playing    // 正式游戏
};

// 植物种类编号与卡片槽位一一对应：0 / 1 / 2
enum class PlantKind {
    Sunflower = 0,
    Peashooter = 1,
    Wallnut = 2
};

enum class ZombieMode {
    Walking,  // 行走
    Hit,      // 被打中
    Dying     // 被打死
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

    ZombieMode mode = ZombieMode::Walking;
    double stateTimer = 0.0;

    QMovie *movie = nullptr;
};

struct HitEffect {
    QPointF pos;
    double life = 0.16;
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
    void drawHitEffects(QPainter &painter);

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

    // 僵尸系统
    bool updateZombies(double dt);
    void spawnZombie();

    QMovie *createZombieMovie(const QString &path, bool repeat);
    void setZombieMovie(ZombieState &zombie,
                        const QString &path,
                        bool repeat);

    void startZombieHit(ZombieState &zombie);
    void startZombieDeath(ZombieState &zombie);
    void damageZombie(int index, int damage, const QPointF &hitPos);

    QVector<ZombieState> m_zombies;
    QPixmap m_zombieWalkFallback;
    double m_zombieSpawnTimer = 2.0;

    // 豌豆与命中特效
    void drawPeas(QPainter &painter);
    void updatePeas(double dt);
    void spawnPea(const PlantState &plant);
    bool hasZombieAhead(const PlantState &plant) const;
    void updateHitEffects(double dt);

    QPixmap m_peaSprite;
    QPixmap m_peaHitSprite;
    QVector<PeaState> m_peas;
    QVector<HitEffect> m_hitEffects;

    QRectF startButtonRect() const;
    void drawWaitingScreen(QPainter &painter);
    void drawIntroCaption(QPainter &painter);

    // 开场界面状态与素材。
    GameState m_gameState = GameState::Waiting;
    double m_introTimer = 0.0;

    QPixmap m_waitBackground;
    QPixmap m_startButton;
    QPixmap m_introCaptions[3];
};

#endif // GAMEWIDGET_H