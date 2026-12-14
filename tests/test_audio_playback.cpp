#include "../AudioPlayer.h"
#include "../DoublyLinkedList.h"

#include <QCoreApplication>
#include <QEventLoop>
#include <QTimer>

#include <cassert>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <string>

using namespace std;

// Helper: generates a real, valid uncompressed PCM WAV audio file using pure C++ ofstream.
// Allows genuine Qt 6 Multimedia audio testing with real duration, playback, seeking, and EndOfMedia.
static bool createTestWavFile(const string& filePath, double frequencyHz, double durationSec) {
    const int sampleRate = 44100;
    const int numChannels = 1;
    const int bitsPerSample = 16;
    const int numSamples = static_cast<int>(sampleRate * durationSec);
    const int byteRate = sampleRate * numChannels * (bitsPerSample / 8);
    const int blockAlign = numChannels * (bitsPerSample / 8);
    const int dataSize = numSamples * blockAlign;
    const int chunkSize = 36 + dataSize;

    ofstream outFile(filePath, ios::binary);
    if (!outFile.is_open()) {
        return false;
    }

    // Write standard 44-byte RIFF/WAVE PCM header
    outFile.write("RIFF", 4);
    outFile.write(reinterpret_cast<const char*>(&chunkSize), 4);
    outFile.write("WAVE", 4);
    outFile.write("fmt ", 4);

    int subchunk1Size = 16;
    short audioFormat = 1; // PCM
    short channels = numChannels;
    short align = blockAlign;
    short bits = bitsPerSample;

    outFile.write(reinterpret_cast<const char*>(&subchunk1Size), 4);
    outFile.write(reinterpret_cast<const char*>(&audioFormat), 2);
    outFile.write(reinterpret_cast<const char*>(&channels), 2);
    outFile.write(reinterpret_cast<const char*>(&sampleRate), 4);
    outFile.write(reinterpret_cast<const char*>(&byteRate), 4);
    outFile.write(reinterpret_cast<const char*>(&align), 2);
    outFile.write(reinterpret_cast<const char*>(&bits), 2);

    outFile.write("data", 4);
    outFile.write(reinterpret_cast<const char*>(&dataSize), 4);

    // Write gentle sine wave samples
    const double twoPi = 6.283185307179586;
    for (int i = 0; i < numSamples; i++) {
        double t = static_cast<double>(i) / static_cast<double>(sampleRate);
        short sample = static_cast<short>(6000.0 * sin(twoPi * frequencyHz * t));
        outFile.write(reinterpret_cast<const char*>(&sample), 2);
    }

    outFile.close();
    return true;
}

// Helper: pumps Qt's event loop for a given number of milliseconds so real media signals arrive
static void processEventsForMs(int ms) {
    QEventLoop loop;
    QTimer::singleShot(ms, &loop, &QEventLoop::quit);
    loop.exec();
}

int main(int argc, char *argv[]) {
    QCoreApplication app(argc, argv);

    cout << "=== 1. Creating Real Test WAV Audio Files ===" << endl;
    string track1Path = "build/test_track_1.wav";
    string track2Path = "build/test_track_2.wav";
    string invalidPath = "build/test_invalid.mp3";

    assert(createTestWavFile(track1Path, 440.0, 1.5) == true); // 1.5s A4 tone
    assert(createTestWavFile(track2Path, 523.25, 1.0) == true); // 1.0s C5 tone

    // Create a deliberately invalid file to verify unsupported-format error handling
    ofstream badFile(invalidPath, ios::binary);
    badFile << "NOT A REAL AUDIO FILE";
    badFile.close();

    // Populate Doubly Linked List
    DoublyLinkedList playlist;
    assert(playlist.insertAtPosition(Song(1, "Test Tone A4", "MusicFlow Test", track1Path, 0), 1) == true);
    assert(playlist.insertAtPosition(Song(2, "Test Tone C5", "MusicFlow Test", track2Path, 0), 2) == true);

    AudioPlayer player;
    player.setVolumePercent(10); // Low volume during automated test

    qint64 observedDuration = 0;
    qint64 observedMaxPosition = 0;
    bool observedTrackFinished = false;
    QString lastError;

    QObject::connect(&player, &AudioPlayer::durationUpdated, [&](qint64 dur) {
        if (dur > 0) {
            observedDuration = dur;
        }
    });
    QObject::connect(&player, &AudioPlayer::positionUpdated, [&](qint64 pos) {
        if (pos > observedMaxPosition) {
            observedMaxPosition = pos;
        }
    });
    QObject::connect(&player, &AudioPlayer::trackFinished, [&]() {
        observedTrackFinished = true;
    });
    QObject::connect(&player, &AudioPlayer::errorMessageOccurred, [&](const QString &msg) {
        lastError = msg;
    });

    cout << "=== 2. Testing Real Playback, Duration, Progress, Pause, Resume & Seek ===" << endl;
    Node* firstSong = playlist.getHead();
    assert(player.loadAndPlay(QString::fromStdString(firstSong->data.filePath)) == true);

    // Wait up to 3 seconds for real duration & playback position to advance
    for (int i = 0; i < 30; i++) {
        processEventsForMs(100);
        if (observedDuration > 0 && observedMaxPosition > 100 && player.isPlaying()) {
            break;
        }
    }

    cout << "Track 1 Real Duration (ms): " << observedDuration << endl;
    cout << "Track 1 Observed Position (ms): " << observedMaxPosition << endl;
    assert(observedDuration >= 1000 && observedDuration <= 2000);
    assert(observedMaxPosition > 0);
    assert(player.isPlaying() == true);

    // Test Pause & Resume
    player.pause();
    processEventsForMs(150);
    assert(player.isPaused() == true);

    player.play();
    processEventsForMs(200);
    assert(player.isPlaying() == true);

    // Test Volume & Mute
    player.setVolumePercent(55);
    assert(player.getVolumePercent() == 55);
    player.setMuted(true);
    assert(player.isMuted() == true);
    player.setMuted(false);
    assert(player.isMuted() == false);

    // Test Seek near the end and verify real EndOfMedia -> DoublyLinkedList next track
    cout << "=== 3. Testing Seek & EndOfMedia Auto-Advance via DoublyLinkedList ===" << endl;
    player.seek(1100);
    for (int i = 0; i < 30; i++) {
        processEventsForMs(100);
        if (observedTrackFinished) {
            break;
        }
    }
    assert(observedTrackFinished == true);

    // Advance via DoublyLinkedList next pointer and play Track 2
    Node* secondSong = playlist.getNextSong();
    assert(secondSong != nullptr && secondSong->data.id == 2);

    observedDuration = 0;
    observedMaxPosition = 0;
    assert(player.loadAndPlay(QString::fromStdString(secondSong->data.filePath)) == true);
    for (int i = 0; i < 20; i++) {
        processEventsForMs(100);
        if (observedDuration > 0 && player.isPlaying()) {
            break;
        }
    }
    cout << "Track 2 Real Duration (ms): " << observedDuration << endl;
    assert(observedDuration >= 800 && observedDuration <= 1500);

    // Test Stop
    player.stop();
    processEventsForMs(150);
    assert(player.isPlaying() == false);
    assert(player.isPaused() == false);

    cout << "=== 4. Testing Missing File & Unsupported Format Error Handling ===" << endl;
    lastError.clear();
    assert(player.loadAndPlay("build/does_not_exist.mp3") == false);
    assert(!lastError.isEmpty());
    cout << "Missing file error caught: " << lastError.toStdString() << endl;

    lastError.clear();
    assert(player.loadAndPlay(QString::fromStdString(invalidPath)) == true);
    for (int i = 0; i < 20; i++) {
        processEventsForMs(100);
        if (!lastError.isEmpty()) {
            break;
        }
    }
    assert(!lastError.isEmpty());
    cout << "Invalid format error caught: " << lastError.toStdString() << endl;

    cout << endl << "ALL REAL QT 6 MULTIMEDIA AUDIO PLAYBACK TESTS PASSED!" << endl;
    return 0;
}
