#include "../FileManager.h"

#include <cassert>
#include <fstream>
#include <iostream>
#include <string>

using namespace std;

// Standalone pure-C++ test program for the simplified FileManager.
int main() {
    FileManager fm;

    cout << "=== 1. Save & Load Playlist with Special Characters ===" << endl;
    DoublyLinkedList original;
    assert(original.insertAtPosition(Song(5, "Midnight, Echo (Live | 2026)", "Luna & Friends",
                                          "C:/Music/Track 1, [Live].mp3", 205000), 1) == true);
    assert(original.insertAtPosition(Song(12, "Velvet Wave's \"Remix\"", "Orion",
                                          "D:/Audio/Velvet.wav", 183500), 2) == true);

    string path = "build/test_simplified_playlist.mfl";
    assert(fm.savePlaylist(path, original) == true);

    DoublyLinkedList loaded;
    assert(fm.loadPlaylist(path, loaded) == true);
    assert(loaded.getSize() == 2);
    assert(loaded.getHead()->data.id == 5);
    assert(loaded.getHead()->data.title == "Midnight, Echo (Live | 2026)");
    assert(loaded.getHead()->next->data.id == 12);
    assert(loaded.getHead()->next->data.durationMs == 183500);

    cout << "=== 2. Empty Playlist Save & Load ===" << endl;
    DoublyLinkedList emptyList;
    assert(fm.savePlaylist("build/test_empty.mfl", emptyList) == true);
    assert(fm.loadPlaylist("build/test_empty.mfl", emptyList) == true);
    assert(emptyList.isEmpty() == true);

    cout << "=== 3. Corrupted, Missing & Duplicate Files Preserve Existing Playlist ===" << endl;
    assert(fm.loadPlaylist("build/does_not_exist.mfl", loaded) == false);
    assert(loaded.getSize() == 2);

    ofstream bad("build/test_corrupt.mfl");
    bad << "CORRUPT_HEADER" << endl;
    bad.close();
    assert(fm.loadPlaylist("build/test_corrupt.mfl", loaded) == false);
    assert(loaded.getSize() == 2);

    cout << "ALL FILE MANAGER TESTS PASSED SUCCESSFULLY!" << endl;
    return 0;
}
