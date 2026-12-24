#ifndef SOUNDMANAGER_H
#define SOUNDMANAGER_H

#include <QObject>

#ifdef HAS_QT_MULTIMEDIA
class QSoundEffect;
#endif

class SoundManager : public QObject
{
    Q_OBJECT

public:
    explicit SoundManager(QObject *parent = nullptr);

    void startGameMusic();
    void stopGameMusic();
    void setPaused(bool paused);

    void playPlant();
    void playCollect();
    void playHit();

private:
#ifdef HAS_QT_MULTIMEDIA
    QSoundEffect *m_music = nullptr;

    QSoundEffect *m_plantEffect = nullptr;
    QSoundEffect *m_collectEffect = nullptr;
    QSoundEffect *m_hitEffect = nullptr;
#endif
};

#endif // SOUNDMANAGER_H