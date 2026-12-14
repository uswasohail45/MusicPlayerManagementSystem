#include "../AudioPlayer.h"
#include "../CircularLinkedList.h"
#include "../DoublyLinkedList.h"

#include <QCoreApplication>
#include <QEventLoop>
#include <QTimer>

#include <cassert>
#include <cmath>
#include <fstream>
#include <iostream>
#include <string>

using namespace std;

// Helper: generates a real uncompressed PCM WAV file for genuine Qt 6 Multimedia testing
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
        short sample = static_cast<short>(4500.0 * sin(twoPi * frequencyHz * t));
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

// Integration test verifying real Repeat-All continuous audio playback with
// 0 songs, 1 song (self-loop), and multiple songs (last-to-first wrap-around)
// driven strictly by CircularLinkedList::advanceToNext().
int main(int argc, char *argv[]) {
    QCoreApplication app(argc, argv);

    string path1 = "build/repeat_track_1.wav";
    string path2 = "build/repeat_track_2.wav";
    assert(createTestWavFile(path1, 440.0, 0.7) == true);
    assert(createTestWavFile(path2, 587.33, 0.7) == true);

    DoublyLinkedList playlist;
    CircularLinkedList circularList;
    AudioPlayer player;
    player.setVolumePercent(10);

    bool finishedFlag = false;
    QObject::connect(&player, &AudioPlayer::trackFinished, [&]() {
        finishedFlag = true;
    });

    cout << "=== 1. Testing Repeat-All with 0 Songs ===" << endl;
    assert(circularList.isEmpty() == true);
    assert(circularList.advanceToNext() == nullptr);

    cout << "=== 2. Testing Repeat-All with 1 Song (Continuous Self-Loop) ===" << endl;
    assert(playlist.insertAtEnd(Song(1, "Solo Loop Track", "Artist 1", path1, 700)) == true);
    assert(circularList.insertAtEnd(1) == true);

    finishedFlag = false;
    Node* song1 = playlist.searchById(circularList.getCurrent()->songId);
    assert(player.loadAndPlay(QString::fromStdString(song1->data.filePath)) == true);

    // Wait for Track 1 to finish naturally (EndOfMedia)
    for (int i = 0; i < 30; i++) {
        processEventsForMs(100);
        if (finishedFlag) {
            break;
        }
    }
    assert(finishedFlag == true);

    // Advance circular list -> with 1 song, tail->next == head returns Song 1 again!
    CircularNode* wrappedSolo = circularList.advanceToNext();
    assert(wrappedSolo != nullptr && wrappedSolo->songId == 1);
    assert(player.loadAndPlay(QString::fromStdString(playlist.searchById(wrappedSolo->songId)->data.filePath)) == true);
    processEventsForMs(200);
    assert(player.isPlaying() == true);
    player.stop();

    cout << "=== 3. Testing Repeat-All with Multiple Songs (Track 1 -> Track 2 -> Track 1) ===" << endl;
    assert(playlist.insertAtEnd(Song(2, "Second Loop Track", "Artist 2", path2, 700)) == true);
    assert(circularList.insertAtEnd(2) == true);
    assert(circularList.getSize() == 2);
    assert(circularList.getTail()->next == circularList.getHead());

    // Start at Track 2 (tail), play until EndOfMedia, verify wrap back to Track 1 (head)
    assert(circularList.setCurrentById(2) == true);
    finishedFlag = false;
    Node* song2 = playlist.searchById(2);
    assert(player.loadAndPlay(QString::fromStdString(song2->data.filePath)) == true);

    for (int i = 0; i < 30; i++) {
        processEventsForMs(100);
        if (finishedFlag) {
            break;
        }
    }
    assert(finishedFlag == true);

    CircularNode* wrappedToFirst = circularList.advanceToNext();
    assert(wrappedToFirst != nullptr && wrappedToFirst->songId == 1);
    Node* firstAgain = playlist.searchById(wrappedToFirst->songId);
    assert(player.loadAndPlay(QString::fromStdString(firstAgain->data.filePath)) == true);
    processEventsForMs(200);
    assert(player.isPlaying() == true);

    player.stop();
    cout << endl << "ALL REAL REPEAT-ALL CIRCULAR AUDIO PLAYBACK TESTS PASSED!" << endl;
    return 0;
}
