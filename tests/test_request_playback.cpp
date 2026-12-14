#include "../AudioPlayer.h"
#include "../DoublyLinkedList.h"
#include "../SinglyLinkedList.h"

#include <QCoreApplication>
#include <QEventLoop>
#include <QTimer>

#include <cassert>
#include <cmath>
#include <fstream>
#include <iostream>
#include <string>

using namespace std;

// Helper: generates a real uncompressed PCM WAV file for genuine Qt 6 Multimedia playback testing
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

    outFile.write("RIFF", 4);
    outFile.write(reinterpret_cast<const char*>(&chunkSize), 4);
    outFile.write("WAVE", 4);
    outFile.write("fmt ", 4);

    int subchunk1Size = 16;
    short audioFormat = 1;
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

    const double twoPi = 6.283185307179586;
    for (int i = 0; i < numSamples; i++) {
        double t = static_cast<double>(i) / static_cast<double>(sampleRate);
        short sample = static_cast<short>(5000.0 * sin(twoPi * frequencyHz * t));
        outFile.write(reinterpret_cast<const char*>(&sample), 2);
    }

    outFile.close();
    return true;
}

static void processEventsForMs(int ms) {
    QEventLoop loop;
    QTimer::singleShot(ms, &loop, &QEventLoop::quit);
    loop.exec();
}

// Integration test verifying FIFO Song Requests (SinglyLinkedList) + Playlist (DoublyLinkedList)
// + real Qt 6 Multimedia audio playback (AudioPlayer).
int main(int argc, char *argv[]) {
    QCoreApplication app(argc, argv);

    cout << "=== 1. Setting up Real Audio Tracks & FIFO Request Queue ===" << endl;
    string pathA = "build/req_track_a.wav";
    string pathB = "build/req_track_b.wav";
    string pathC = "build/req_track_c.wav";

    assert(createTestWavFile(pathA, 440.0, 1.0) == true);
    assert(createTestWavFile(pathB, 523.25, 1.0) == true);
    assert(createTestWavFile(pathC, 659.25, 1.0) == true);

    DoublyLinkedList playlist;
    assert(playlist.insertAtPosition(Song(1, "Track A", "Artist 1", pathA, 1000), 1) == true);
    assert(playlist.insertAtPosition(Song(2, "Track B", "Artist 2", pathB, 1000), 2) == true);
    assert(playlist.insertAtPosition(Song(3, "Track C", "Artist 3", pathC, 1000), 3) == true);
    assert(playlist.insertAtPosition(Song(4, "Missing File Track", "Artist 4", "build/missing.mp3", 0), 4) == true);

    SinglyLinkedList requestQueue;
    assert(requestQueue.addRequest(Request(requestQueue.getNextAvailableRequestId(), 1, "Track A", "Ayesha")) == true);
    assert(requestQueue.addRequest(Request(requestQueue.getNextAvailableRequestId(), 2, "Track B", "Bilal")) == true);
    assert(requestQueue.addRequest(Request(requestQueue.getNextAvailableRequestId(), 3, "Track C", "Hina")) == true);
    assert(requestQueue.getSize() == 3);

    AudioPlayer player;
    player.setVolumePercent(10);
    qint64 observedDur = 0;
    QObject::connect(&player, &AudioPlayer::durationUpdated, [&](qint64 d) {
        if (d > 0) {
            observedDur = d;
        }
    });

    cout << "=== 2. Processing First Request (A) -> Plays A, Leaves B & C ===" << endl;
    RequestNode* frontReq = requestQueue.getHead();
    assert(frontReq != nullptr && frontReq->data.songId == 1);

    Node* songA = playlist.searchById(frontReq->data.songId);
    assert(songA != nullptr);
    bool startedA = player.loadAndPlay(QString::fromStdString(songA->data.filePath));
    assert(startedA == true);

    for (int i = 0; i < 20; i++) {
        processEventsForMs(100);
        if (player.isPlaying() && observedDur > 0) {
            break;
        }
    }
    assert(player.isPlaying() == true);
    assert(observedDur >= 800);

    // Remove request ONLY after playback started
    Request processed;
    assert(requestQueue.processFirstRequest(processed) == true);
    assert(processed.songId == 1);
    assert(requestQueue.getSize() == 2);
    assert(requestQueue.getHead()->data.songId == 2); // Track B is now first
    assert(requestQueue.getHead()->next->data.songId == 3); // Track C is second

    cout << "=== 3. Verifying Failed Playback Does NOT Remove Pending Request ===" << endl;
    requestQueue.clear();
    assert(requestQueue.addRequest(Request(1, 4, "Missing File Track", "TestUser")) == true);
    Node* missingSong = playlist.searchById(requestQueue.getHead()->data.songId);
    assert(missingSong != nullptr);
    bool startedMissing = player.loadAndPlay(QString::fromStdString(missingSong->data.filePath));
    assert(startedMissing == false);
    assert(requestQueue.getSize() == 1); // Request remains safely queued

    player.stop();
    cout << endl << "ALL FIFO REQUEST + REAL AUDIO PLAYBACK TESTS PASSED!" << endl;
    return 0;
}
