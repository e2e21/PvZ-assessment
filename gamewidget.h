#ifndef GAMEWIDGET_H
#define GAMEWIDGET_H

#include <QElapsedTimer>
#include <QPointF>
#include <QPixmap>
#include <QVector>
#include <QWidget>

#include "soundmanager.h"


class QEvent;
class QKeyEvent;
class QMouseEvent;
class QMovie;
class QPaintEvent;
class QPainter;
class QTimer;

enum class GameState {
    Waiting,   // 等待界面
    Starting,  // 播放开场字幕
    Playing,    // 正式游戏
    Won,       // 胜利结算
    Lost       // 失败结算
};

// 植物种类编号与卡片槽位一一对应：0 / 1 / 2
enum class PlantKind {
    Sunflower = 0,
    Peashooter = 1,
    Wallnut = 2
};

enum class ZombieMode {
    Walking,  // 行走
    Eating,   //啃食植物
    Hit,      // 被打中
    Dying     // 被打死
};

enum class ZombieKind {
    Normal = 0,  // 普通僵尸
    Cone = 1     // 路障僵尸
};

struct SunToken {
    QPointF pos;      // 当前中心点
    QPointF target;   // 下落终点
    double life = 12.0;
};

struct ZombieState {
    ZombieKind kind = ZombieKind::Normal;

    int row = 0;
    double x = 0.0;
    double hp = 120.0;
    double maxHp = 120.0;
    double speed = 22.0;

    ZombieMode mode = ZombieMode::Walking;
    double stateTimer = 0.0;
    int targetCol = -1;

    QMovie *movie = nullptr;
};

struct HitEffect {
    QPointF pos;
    double life = 0.16;
};

struct SpawnEvent {
    double time = 0.0;
    ZombieKind kind = ZombieKind::Normal;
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

    double hp = 100.0;
    double maxHp = 100.0;
    double actionTimer = 0.0;

    int damageStage = 0;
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
    void keyPressEvent(QKeyEvent *event) override;

private slots:
    // 帧循环：推进卡牌冷却等时间状态
    void onFrame();

private:

    SoundManager m_sound;

    // 坐标、矩形与命中判断
    bool cellAt(const QPointF &position, int &row, int &col) const;
    QPointF cellCenter(int row, int col) const;
    QRectF cardRect(int index) const;
    int cardAt(const QPointF &position) const;
    bool hasPlantAt(int row, int col) const;
    int sunAt(const QPointF &position) const;
    QRectF startButtonRect() const;
    QRectF shovelRect() const;

    // 绘制
    void drawWaitingScreen(QPainter &painter);
    void drawIntroCaption(QPainter &painter);
    void drawTopBar(QPainter &painter);
    void drawPlants(QPainter &painter);
    void drawSuns(QPainter &painter);
    void drawPeas(QPainter &painter);
    void drawZombies(QPainter &painter);
    void drawHitEffects(QPainter &painter);
    void drawShovelSlot(QPainter &painter);

    // 每帧更新
    void updatePlants(double dt);
    void updateSuns(double dt);
    void updatePeas(double dt);
    bool updateZombies(double dt);
    void updateHitEffects(double dt);

    void togglePause();
    void setAnimationsPaused(bool paused);
    void drawPauseOverlay(QPainter &painter);

    // 阳光与植物动作
    void spawnSkySun();
    void spawnSunFromPlant(const PlantState &plant);
    void collectSun(int index);
    QMovie *createPlantMovie(PlantKind kind, int stage = 0);
    void spawnPea(const PlantState &plant);
    bool hasZombieAhead(const PlantState &plant) const;
    void removeDeadPlants();
    int plantIndexAt(int row, int col) const;
    void updateWallnutStage(PlantState &plant);
    bool removePlantAt(int row, int col);

    // 僵尸动作
    QString zombieWalkPath(ZombieKind kind) const;
    QString zombieEatPath(ZombieKind kind) const;

    void spawnZombie(ZombieKind kind);
    QMovie *createZombieMovie(const QString &path, bool repeat);
    void setZombieMovie(ZombieState &zombie,
                        const QString &path,
                        bool repeat);
    void startZombieHit(ZombieState &zombie);
    void startZombieDeath(ZombieState &zombie);
    void damageZombie(int index, int damage, const QPointF &hitPos);
    void startZombieEating(ZombieState &zombie, int targetCol);
    int findPlantInFront(const ZombieState &zombie) const;

    //波次
    void prepareLevel();
    void drawWaveHud(QPainter &painter);

    // 基础图片资源
    QPixmap m_background;
    QPixmap m_shop;
    QPixmap m_cards[3];
    QPixmap m_plantSprites[3];
    QPixmap m_victoryImage;
    QPixmap m_defeatImage;
    QPixmap m_shovelBank;
    QPixmap m_shovel;

    // 棋盘、阳光和鼠标状态
    QVector<PlantState> m_plants;
    int m_sun = 150;

    int m_hoverRow = -1;
    int m_hoverCol = -1;

    int m_selectedRow = -1;
    int m_selectedCol = -1;

    int m_selectedCard = -1;

    // 帧循环与卡片冷却
    QTimer *m_frameTimer = nullptr;
    QElapsedTimer m_frameClock;
    double m_cardCooldown[3] = {0.0, 0.0, 0.0};

    // 阳光状态
    QVector<SunToken> m_suns;
    double m_skySunTimer = 3.0;
    QMovie *m_sunMovie = nullptr;

    // 僵尸系统
    QVector<ZombieState> m_zombies;
    QPixmap m_zombieWalkFallback;
    QVector<SpawnEvent> m_spawnEvents;
    int m_nextSpawnIndex = 0;

    double m_levelTime = 0.0;

    int m_nextWaveNoticeIndex = 0;
    int m_currentWave = 0;
    double m_waveBannerTimer = 0.0;

    QPixmap m_waveWarning;
    QPixmap m_zombieConeWalkFallback;

    // 豌豆与命中特效
    QPixmap m_peaSprite;
    QPixmap m_peaHitSprite;
    QVector<PeaState> m_peas;
    QVector<HitEffect> m_hitEffects;

    // 开场界面与素材
    GameState m_gameState = GameState::Waiting;
    bool m_paused = false;
    double m_introTimer = 0.0;
    bool m_shovelSelected = false;

    QPixmap m_waitBackground;
    QPixmap m_startButton;
    QPixmap m_introCaptions[3];

    QRectF restartButtonRect() const;
    void drawResultOverlay(QPainter &painter);
    void restartGame();
    void cleanupDynamicObjects();

};

#endif // GAMEWIDGET_H