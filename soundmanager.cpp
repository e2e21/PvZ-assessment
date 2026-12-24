#include "soundmanager.h"

#ifdef HAS_QT_MULTIMEDIA

#include <QSoundEffect>
#include <QUrl>

namespace {

QUrl assetUrl(const char *name)
{
    return QUrl(QStringLiteral("qrc:/assets/") +
                QString::fromLatin1(name));
}

QSoundEffect *createEffect(QObject *parent,
                           const char *fileName,
                           qreal volume,
                           int loops = 1)
{
    QSoundEffect *effect = new QSoundEffect(parent);
    effect->setSource(assetUrl(fileName));
    effect->setLoopCount(loops);
    effect->setVolume(volume);
    return effect;
}

} // namespace

#endif

SoundManager::SoundManager(QObject *parent)
    : QObject(parent)
{
#ifdef HAS_QT_MULTIMEDIA
    // 背景音乐：PCM WAV，使用 QSoundEffect 无限循环。
    m_music = createEffect(
        this,
        "bgm_game.wav",
        0.50,
        QSoundEffect::Infinite);

    // 短音效。
    m_plantEffect = createEffect(this, "sfx_plant.wav", 0.20);
    m_collectEffect = createEffect(this, "sfx_collect.wav", 0.10);
    m_hitEffect = createEffect(this, "sfx_hit.wav", 0.23);
#endif
}

void SoundManager::startGameMusic()
{
#ifdef HAS_QT_MULTIMEDIA
    if (!m_music || m_music->isPlaying())
        return;

    m_music->play();
#endif
}

void SoundManager::stopGameMusic()
{
#ifdef HAS_QT_MULTIMEDIA
    if (m_music)
        m_music->stop();
#endif
}

void SoundManager::setPaused(bool paused)
{
#ifdef HAS_QT_MULTIMEDIA
    if (!m_music)
        return;

    if (paused) {
        m_music->stop();
    } else {
        m_music->play();
    }
#else
    Q_UNUSED(paused);
#endif
}

void SoundManager::playPlant()
{
#ifdef HAS_QT_MULTIMEDIA
    if (m_plantEffect)
        m_plantEffect->play();
#endif
}

void SoundManager::playCollect()
{
#ifdef HAS_QT_MULTIMEDIA
    if (m_collectEffect)
        m_collectEffect->play();
#endif
}

void SoundManager::playHit()
{
#ifdef HAS_QT_MULTIMEDIA
    if (m_hitEffect)
        m_hitEffect->play();
#endif
}