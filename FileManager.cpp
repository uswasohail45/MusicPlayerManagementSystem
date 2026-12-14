#include "FileManager.h"

#include <fstream>

using namespace std;

// ============================================================================
// Constructor & Simple Helpers
// ============================================================================

FileManager::FileManager() {
}

// Strips trailing '\r' and replaces embedded newlines with spaces so each field
// stays safely on one line while preserving spaces, commas, and special characters.
string FileManager::cleanLine(const string& text) const {
    string result = text;
    if (!result.empty() && result[result.length() - 1] == '\r') {
        result = result.substr(0, result.length() - 1);
    }

    int length = (int)result.length();
    for (int i = 0; i < length; i++) {
        if (result[i] == '\r' || result[i] == '\n') {
            result[i] = ' ';
        }
    }

    return result;
}

// Parses a non-negative whole number digit-by-digit without exceptions.
bool FileManager::parseNumber(const string& text, long long& valueOut) const {
    if (text.empty()) {
        return false;
    }

    long long result = 0;
    int length = (int)text.length();

    for (int i = 0; i < length; i++) {
        if (text[i] < '0' || text[i] > '9') {
            return false;
        }
        int digit = text[i] - '0';
        if (result > 900000000000000000LL) {
            return false;
        }
        result = result * 10 + digit;
    }

    valueOut = result;
    return true;
}

// ============================================================================
// Playlist Save & Load (Traditional C++ fstream / ifstream / ofstream)
// ============================================================================

// Traverses DoublyLinkedList from head to tail and writes every song to disk.
bool FileManager::savePlaylist(const string& filePath,
                               const DoublyLinkedList& playlist) const {
    ofstream outFile;
    outFile.open(filePath);

    if (!outFile.is_open()) {
        return false;
    }

    outFile << "MUSICFLOW_PLAYLIST_V1" << endl;

    Node* temp = playlist.getHead();
    while (temp != nullptr) {
        outFile << "BEGIN_SONG" << endl;
        outFile << "ID=" << temp->data.id << endl;
        outFile << "TITLE=" << cleanLine(temp->data.title) << endl;
        outFile << "ARTIST=" << cleanLine(temp->data.artist) << endl;
        outFile << "PATH=" << cleanLine(temp->data.filePath) << endl;
        outFile << "DURATION=" << temp->data.durationMs << endl;
        outFile << "END_SONG" << endl;

        temp = temp->next;
    }

    outFile << "END_PLAYLIST" << endl;

    bool writeOk = !outFile.fail();
    outFile.close();
    return writeOk;
}

// Reads and validates the entire file into a temporary DoublyLinkedList first.
// Only replaces targetPlaylist if the entire file is valid and complete.
bool FileManager::loadPlaylist(const string& filePath,
                               DoublyLinkedList& targetPlaylist) const {
    ifstream inFile;
    inFile.open(filePath);

    if (!inFile.is_open()) {
        return false;
    }

    string line = "";
    if (!getline(inFile, line)) {
        inFile.close();
        return false;
    }

    line = cleanLine(line);
    if (line != "MUSICFLOW_PLAYLIST_V1") {
        inFile.close();
        return false;
    }

    // Validate into a temporary DoublyLinkedList (no built-in containers used)
    DoublyLinkedList tempPlaylist;
    bool foundFooter = false;

    while (getline(inFile, line)) {
        line = cleanLine(line);

        if (line.empty()) {
            continue;
        }
        if (line == "END_PLAYLIST") {
            foundFooter = true;
            break;
        }
        if (line != "BEGIN_SONG") {
            inFile.close();
            return false;
        }

        Song loadedSong;
        bool hasId = false;
        bool hasTitle = false;
        bool hasArtist = false;
        bool hasPath = false;
        bool hasDuration = false;
        bool foundEndSong = false;

        while (getline(inFile, line)) {
            line = cleanLine(line);

            if (line == "END_SONG") {
                foundEndSong = true;
                break;
            } else if (line.length() >= 3 && line.substr(0, 3) == "ID=") {
                long long parsedId = 0;
                if (!parseNumber(line.substr(3), parsedId) || parsedId <= 0 || parsedId > 2147483647LL) {
                    inFile.close();
                    return false;
                }
                loadedSong.id = (int)parsedId;
                hasId = true;
            } else if (line.length() >= 6 && line.substr(0, 6) == "TITLE=") {
                loadedSong.title = line.substr(6);
                hasTitle = true;
            } else if (line.length() >= 7 && line.substr(0, 7) == "ARTIST=") {
                loadedSong.artist = line.substr(7);
                hasArtist = true;
            } else if (line.length() >= 5 && line.substr(0, 5) == "PATH=") {
                loadedSong.filePath = line.substr(5);
                hasPath = true;
            } else if (line.length() >= 9 && line.substr(0, 9) == "DURATION=") {
                long long parsedDur = 0;
                if (!parseNumber(line.substr(9), parsedDur)) {
                    inFile.close();
                    return false;
                }
                loadedSong.durationMs = parsedDur;
                hasDuration = true;
            } else {
                inFile.close();
                return false;
            }
        }

        if (!foundEndSong || !hasId || !hasTitle || !hasArtist || !hasPath || !hasDuration) {
            inFile.close();
            return false;
        }
        if (loadedSong.title.empty()) {
            inFile.close();
            return false;
        }
        if (loadedSong.artist.empty()) {
            loadedSong.artist = "Unknown Artist";
        }

        // Reject duplicate IDs automatically via insertAtPosition at end
        if (!tempPlaylist.insertAtPosition(loadedSong, tempPlaylist.getSize() + 1)) {
            inFile.close();
            return false;
        }
    }

    inFile.close();

    if (!foundFooter) {
        return false;
    }

    // Reconstruct targetPlaylist in exact saved order
    targetPlaylist.clear();
    Node* temp = tempPlaylist.getHead();
    while (temp != nullptr) {
        targetPlaylist.insertAtPosition(temp->data, targetPlaylist.getSize() + 1);
        temp = temp->next;
    }

    return true;
}
