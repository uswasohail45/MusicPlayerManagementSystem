#include "../FileManager.h"

#include <cassert>
#include <fstream>
#include <iostream>
#include <string>

using namespace std;

// Standalone pure-C++ test program for FileManager (no Qt dependencies).
// Tests saving/loading playlists with special characters, empty playlists,
// corrupted/truncated/duplicate files, FIFO request restore, LIFO history restore,
// and volume/Repeat-All settings persistence.
int main() {
    FileManager fm;
    string err = "";

    cout << "=== 1. Testing Playlist Save & Load (Special Characters, Spaces, Commas) ===" << endl;
    DoublyLinkedList original;
    assert(original.insertAtEnd(Song(5, "Midnight, Echo (Live | 2026)", "Luna & Friends",
                                     "C:/Users/Test User/Music/Track 1, [Live].mp3", 205000)) == true);
    assert(original.insertAtEnd(Song(12, "Velvet Wave's \"Remix\"", "Orion",
                                     "D:/Audio Files/Velvet; Wave (2).wav", 183500)) == true);
    assert(original.insertAtEnd(Song(3, "Starlight Fade", "Vega", "", 0)) == true);

    string playlistFile = "build/test_saved_playlist.mfl";
    assert(fm.savePlaylist(playlistFile, original, err) == true);

    DoublyLinkedList loaded;
    assert(fm.loadPlaylist(playlistFile, loaded, err) == true);
    assert(loaded.getSize() == 3);
    assert(loaded.getNextAvailableId() == 13);

    // Verify exact order, IDs, titles, artists, paths, and durations
    Node* n1 = loaded.getHead();
    assert(n1 != nullptr && n1->data.id == 5);
    assert(n1->data.title == "Midnight, Echo (Live | 2026)");
    assert(n1->data.artist == "Luna & Friends");
    assert(n1->data.filePath == "C:/Users/Test User/Music/Track 1, [Live].mp3");
    assert(n1->data.durationMs == 205000);

    Node* n2 = n1->next;
    assert(n2 != nullptr && n2->data.id == 12);
    assert(n2->data.title == "Velvet Wave's \"Remix\"");
    assert(n2->data.durationMs == 183500);

    Node* n3 = n2->next;
    assert(n3 != nullptr && n3->data.id == 3);
    assert(n3->data.title == "Starlight Fade");
    assert(n3->data.filePath == "");
    assert(n3->data.durationMs == 0);
    assert(n3->next == nullptr);

    cout << "=== 2. Testing Empty Playlist Save & Load ===" << endl;
    DoublyLinkedList emptyList;
    string emptyFile = "build/test_empty_playlist.mfl";
    assert(fm.savePlaylist(emptyFile, emptyList, err) == true);

    DoublyLinkedList loadedEmpty;
    assert(loadedEmpty.insertAtEnd(Song(1, "Temp", "Artist", "", 1000)) == true);
    assert(fm.loadPlaylist(emptyFile, loadedEmpty, err) == true);
    assert(loadedEmpty.isEmpty() == true);

    cout << "=== 3. Testing Corrupted, Truncated, Duplicate-ID & Missing Files (Preserves Existing Playlist) ===" << endl;
    // Missing file
    assert(fm.loadPlaylist("build/nonexistent_file.mfl", loaded, err) == false);
    assert(loaded.getSize() == 3); // Existing playlist untouched!

    // Corrupted header
    ofstream badHeader("build/test_bad_header.mfl");
    badHeader << "GARBAGE_DATA" << endl;
    badHeader.close();
    assert(fm.loadPlaylist("build/test_bad_header.mfl", loaded, err) == false);
    assert(loaded.getSize() == 3); // Existing playlist untouched!

    // Duplicate song ID
    ofstream dupId("build/test_dup_id.mfl");
    dupId << "MUSICFLOW_PLAYLIST_V1" << endl;
    dupId << "BEGIN_SONG\nID=1\nTITLE=A\nARTIST=X\nPATH=\nDURATION=100\nEND_SONG" << endl;
    dupId << "BEGIN_SONG\nID=1\nTITLE=B\nARTIST=Y\nPATH=\nDURATION=200\nEND_SONG" << endl;
    dupId << "END_PLAYLIST" << endl;
    dupId.close();
    assert(fm.loadPlaylist("build/test_dup_id.mfl", loaded, err) == false);
    assert(loaded.getSize() == 3); // Existing playlist untouched!

    // Negative/invalid duration
    ofstream badDur("build/test_bad_dur.mfl");
    badDur << "MUSICFLOW_PLAYLIST_V1" << endl;
    badDur << "BEGIN_SONG\nID=1\nTITLE=A\nARTIST=X\nPATH=\nDURATION=-50\nEND_SONG" << endl;
    badDur << "END_PLAYLIST" << endl;
    badDur.close();
    assert(fm.loadPlaylist("build/test_bad_dur.mfl", loaded, err) == false);
    assert(loaded.getSize() == 3);

    // Truncated file (missing END_PLAYLIST)
    ofstream truncFile("build/test_truncated.mfl");
    truncFile << "MUSICFLOW_PLAYLIST_V1" << endl;
    truncFile << "BEGIN_SONG\nID=1\nTITLE=A\nARTIST=X\nPATH=\nDURATION=100\nEND_SONG" << endl;
    truncFile.close();
    assert(fm.loadPlaylist("build/test_truncated.mfl", loaded, err) == false);
    assert(loaded.getSize() == 3);

    cout << "=== 4. Testing Requests FIFO Session Persistence ===" << endl;
    SinglyLinkedList origReq;
    assert(origReq.addRequest(Request(1, 5, "Song 5", "Ayesha")) == true);
    assert(origReq.addRequest(Request(2, 12, "Song 12", "Bilal")) == true);
    assert(origReq.addRequest(Request(3, 5, "Song 5", "Hina")) == true);

    string reqFile = "build/test_session_requests.mfl";
    assert(fm.saveRequests(reqFile, origReq, err) == true);

    SinglyLinkedList loadedReq;
    assert(fm.loadRequests(reqFile, loadedReq, err) == true);
    assert(loadedReq.getSize() == 3);
    assert(loadedReq.getHead()->data.requestId == 1);
    assert(loadedReq.getHead()->next->data.requestId == 2);
    assert(loadedReq.getTail()->data.requestId == 3);
    assert(loadedReq.getTail()->data.requesterName == "Hina");

    cout << "=== 5. Testing History LIFO Session Persistence ===" << endl;
    HistoryStack origHist;
    origHist.push(HistoryRecord(1, "Oldest Played", "Artist 1", 100000, "2026-11-26", "09:00:00 PM"));
    origHist.push(HistoryRecord(2, "Middle Played", "Artist 2", 150000, "2026-11-26", "09:05:00 PM"));
    origHist.push(HistoryRecord(3, "Newest Played", "Artist 3", 200000, "2026-11-26", "09:10:00 PM"));

    string histFile = "build/test_session_history.mfl";
    assert(fm.saveHistory(histFile, origHist, err) == true);

    HistoryStack loadedHist;
    assert(fm.loadHistory(histFile, loadedHist, err) == true);
    assert(loadedHist.getSize() == 3);
    assert(loadedHist.getTop()->data.songTitle == "Newest Played");
    assert(loadedHist.getTop()->next->data.songTitle == "Middle Played");
    assert(loadedHist.getTop()->next->next->data.songTitle == "Oldest Played");

    cout << "=== 6. Testing Settings Session Persistence ===" << endl;
    AppSettings origSettings;
    origSettings.volumePercent = 42;
    origSettings.repeatAllEnabled = true;

    string settingsFile = "build/test_session_settings.mfl";
    assert(fm.saveSettings(settingsFile, origSettings, err) == true);

    AppSettings loadedSettings;
    assert(fm.loadSettings(settingsFile, loadedSettings, err) == true);
    assert(loadedSettings.volumePercent == 42);
    assert(loadedSettings.repeatAllEnabled == true);

    cout << endl << "ALL FILE MANAGER & PERSISTENCE TESTS PASSED SUCCESSFULLY!" << endl;
    return 0;
}
