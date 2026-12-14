#include "AudioPlayer.h"

#include <QFileInfo>
#include <QMediaMetaData>
#include <QUrl>
#include <QVariant>

// Constructor: creates QMediaPlayer and QAudioOutput and connects Qt signals
AudioPlayer::AudioPlayer(QObject *parent)
    : QObject(parent)
{
    mediaPlayer = new QMediaPlayer(this);
    audioOutput = new QAudioOutput(this);
    loadedFilePath = "";
    currentVolumePercent = 75;

    // Connect the audio output device to the media player
    mediaPlayer->setAudioOutput(audioOutput);
    audioOutput->setVolume(0.75f);

    // Connect QMediaPlayer signals to simple named slot functions
    connect(mediaPlayer, &QMediaPlayer::positionChanged,
            this, &AudioPlayer::handlePositionChanged);
    connect(mediaPlayer, &QMediaPlayer::durationChanged,
            this, &AudioPlayer::handleDurationChanged);
    connect(mediaPlayer, &QMediaPlayer::playbackStateChanged,
            this, &AudioPlayer::handlePlaybackStateChanged);
    connect(mediaPlayer, &QMediaPlayer::mediaStatusChanged,
            this, &AudioPlayer::handleMediaStatusChanged);
    connect(mediaPlayer, &QMediaPlayer::metaDataChanged,
            this, &AudioPlayer::handleMetaDataChanged);
    connect(mediaPlayer, &QMediaPlayer::errorOccurred,
            this, &AudioPlayer::handleErrorOccurred);
}

// Destructor: stops playback cleanly before Qt destroys child objects
AudioPlayer::~AudioPlayer()
{
    if (mediaPlayer != nullptr) {
        mediaPlayer->stop();
    }
}

// Validates that the local audio file exists, loads it, and starts playback
bool AudioPlayer::loadAndPlay(const QString &filePath)
{
    if (filePath.trimmed().isEmpty()) {
        emit errorMessageOccurred("This song has no audio file path attached.");
        return false;
    }

    QFileInfo fileInfo(filePath);
    if (!fileInfo.exists() || !fileInfo.isFile()) {
        emit errorMessageOccurred(
            QString("Audio file not found (missing or deleted): %1").arg(filePath));
        return false;
    }

    // Stop any previous track before loading the new file
    mediaPlayer->stop();
    loadedFilePath = filePath;
    mediaPlayer->setSource(QUrl::fromLocalFile(filePath));
    mediaPlayer->play();
    return true;
}

// Resumes or starts playback of the currently loaded source
void AudioPlayer::play()
{
    if (!loadedFilePath.isEmpty()) {
        mediaPlayer->play();
    }
}

// Pauses the currently playing track at its current position
void AudioPlayer::pause()
{
    if (mediaPlayer->playbackState() == QMediaPlayer::PlayingState) {
        mediaPlayer->pause();
    }
}

// Stops playback and resets the position to the beginning
void AudioPlayer::stop()
{
    mediaPlayer->stop();
}

// Seeks playback to the given position in milliseconds
void AudioPlayer::seek(qint64 positionMs)
{
    if (positionMs < 0) {
        positionMs = 0;
    }

    qint64 totalDuration = mediaPlayer->duration();
    if (totalDuration > 0 && positionMs > totalDuration) {
        positionMs = totalDuration;
    }

    mediaPlayer->setPosition(positionMs);
}

// Sets audio output volume from 0% to 100%
void AudioPlayer::setVolumePercent(int volumePercent)
{
    if (volumePercent < 0) {
        volumePercent = 0;
    } else if (volumePercent > 100) {
        volumePercent = 100;
    }

    currentVolumePercent = volumePercent;
    float linearVolume = static_cast<float>(volumePercent) / 100.0f;
    audioOutput->setVolume(linearVolume);
}

// Returns the current volume percentage (0 to 100)
int AudioPlayer::getVolumePercent() const
{
    return currentVolumePercent;
}

// Mutes or unmutes the audio output
void AudioPlayer::setMuted(bool muted)
{
    audioOutput->setMuted(muted);
}

// Returns true if audio output is currently muted
bool AudioPlayer::isMuted() const
{
    return audioOutput->isMuted();
}

// Returns true if a track is actively playing
bool AudioPlayer::isPlaying() const
{
    if (mediaPlayer->playbackState() == QMediaPlayer::PlayingState) {
        return true;
    } else {
        return false;
    }
}

// Returns true if a track is currently paused
bool AudioPlayer::isPaused() const
{
    if (mediaPlayer->playbackState() == QMediaPlayer::PausedState) {
        return true;
    } else {
        return false;
    }
}

// Returns true if an audio source file has been loaded
bool AudioPlayer::hasLoadedSource() const
{
    if (!loadedFilePath.isEmpty()) {
        return true;
    } else {
        return false;
    }
}

// Returns the path of the currently loaded audio file
QString AudioPlayer::getCurrentFilePath() const
{
    return loadedFilePath;
}

// Returns the total duration of the loaded audio file in milliseconds
qint64 AudioPlayer::getDurationMs() const
{
    return mediaPlayer->duration();
}

// Returns the current playback position in milliseconds
qint64 AudioPlayer::getPositionMs() const
{
    return mediaPlayer->position();
}

// ============================================================================
// Private Qt Slots (responding to QMediaPlayer events)
// ============================================================================

void AudioPlayer::handlePositionChanged(qint64 positionMs)
{
    emit positionUpdated(positionMs);
}

void AudioPlayer::handleDurationChanged(qint64 durationMs)
{
    emit durationUpdated(durationMs);
}

void AudioPlayer::handlePlaybackStateChanged(QMediaPlayer::PlaybackState state)
{
    bool playing = false;
    bool paused = false;

    if (state == QMediaPlayer::PlayingState) {
        playing = true;
    } else if (state == QMediaPlayer::PausedState) {
        paused = true;
    }

    emit playbackStateUpdated(playing, paused);
}

// Detects when the current song reaches the end so MainWindow can advance
// using the Doubly Linked List (no built-in Qt looping is used).
void AudioPlayer::handleMediaStatusChanged(QMediaPlayer::MediaStatus status)
{
    if (status == QMediaPlayer::EndOfMedia) {
        emit trackFinished();
    } else if (status == QMediaPlayer::InvalidMedia) {
        emit errorMessageOccurred("Unsupported or unreadable audio file format.");
    }
}

// Extracts song title, artist, and embedded album artwork from file metadata
void AudioPlayer::handleMetaDataChanged()
{
    QMediaMetaData meta = mediaPlayer->metaData();

    QString title = meta.stringValue(QMediaMetaData::Title).trimmed();

    // Check common artist metadata tags in order
    QString artist = meta.stringValue(QMediaMetaData::ContributingArtist).trimmed();
    if (artist.isEmpty()) {
        artist = meta.stringValue(QMediaMetaData::AlbumArtist).trimmed();
    }
    if (artist.isEmpty()) {
        artist = meta.stringValue(QMediaMetaData::Author).trimmed();
    }

    // Check for embedded album artwork (cover art)
    QImage artwork;
    QVariant coverVar = meta.value(QMediaMetaData::CoverArtImage);
    if (coverVar.isValid() && coverVar.canConvert<QImage>()) {
        artwork = coverVar.value<QImage>();
    }

    emit metadataUpdated(title, artist, artwork);
}

// Reports playback or format errors safely to the GUI
void AudioPlayer::handleErrorOccurred(QMediaPlayer::Error error, const QString &errorString)
{
    if (error == QMediaPlayer::NoError) {
        return;
    }

    QString message = "Audio playback error";
    if (!errorString.trimmed().isEmpty()) {
        message = message + ": " + errorString;
    } else if (error == QMediaPlayer::FormatError) {
        message = "Unsupported audio format. Please select a valid MP3, WAV, OGG, FLAC, or M4A file.";
    } else if (error == QMediaPlayer::ResourceError) {
        message = "Could not open the audio file. It may be missing or corrupted.";
    }

    emit errorMessageOccurred(message);
}
