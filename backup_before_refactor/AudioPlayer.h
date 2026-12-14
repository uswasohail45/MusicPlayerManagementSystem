#ifndef AUDIOPLAYER_H
#define AUDIOPLAYER_H

#include <QAudioOutput>
#include <QImage>
#include <QMediaPlayer>
#include <QObject>
#include <QString>

/**
 * @brief Handles real audio playback using Qt 6 Multimedia (QMediaPlayer & QAudioOutput).
 *
 * This class is kept separate from DoublyLinkedList so the Data Structures
 * backend stays pure C++ while Qt handles audio decoding, output, and metadata.
 */
class AudioPlayer : public QObject
{
    Q_OBJECT

public:
    explicit AudioPlayer(QObject *parent = nullptr);
    ~AudioPlayer() override;

    // Core playback controls
    bool loadAndPlay(const QString &filePath);
    void play();
    void pause();
    void stop();
    void seek(qint64 positionMs);

    // Volume and mute controls
    void setVolumePercent(int volumePercent);
    int getVolumePercent() const;
    void setMuted(bool muted);
    bool isMuted() const;

    // Playback state helpers
    bool isPlaying() const;
    bool isPaused() const;
    bool hasLoadedSource() const;
    QString getCurrentFilePath() const;
    qint64 getDurationMs() const;
    qint64 getPositionMs() const;

signals:
    void positionUpdated(qint64 positionMs);
    void durationUpdated(qint64 durationMs);
    void playbackStateUpdated(bool playing, bool paused);
    void trackFinished();
    void metadataUpdated(const QString &title, const QString &artist, const QImage &artwork);
    void errorMessageOccurred(const QString &message);

private slots:
    void handlePositionChanged(qint64 positionMs);
    void handleDurationChanged(qint64 durationMs);
    void handlePlaybackStateChanged(QMediaPlayer::PlaybackState state);
    void handleMediaStatusChanged(QMediaPlayer::MediaStatus status);
    void handleMetaDataChanged();
    void handleErrorOccurred(QMediaPlayer::Error error, const QString &errorString);

private:
    QMediaPlayer *mediaPlayer;
    QAudioOutput *audioOutput;
    QString loadedFilePath;
    int currentVolumePercent;
};

#endif // AUDIOPLAYER_H
