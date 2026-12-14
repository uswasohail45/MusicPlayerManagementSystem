#ifndef FILEMANAGER_H
#define FILEMANAGER_H

#include "DoublyLinkedList.h"
#include "HistoryStack.h"
#include "SinglyLinkedList.h"

#include <string>

// Stores simple application preferences saved between sessions.
struct AppSettings {
    int volumePercent;     // Saved volume slider level (0 to 100)
    bool repeatAllEnabled; // Saved Repeat-All toggle state

    // Default constructor assigns values inside the body
    AppSettings() {
        volumePercent = 75;
        repeatAllEnabled = false;
    }
};

// Handles saving and loading MusicFlow data using traditional C++ file streams
// (fstream, ifstream, ofstream, getline, open, close, is_open).
// Kept pure standard C++ (no Qt headers, no external libraries or databases).
class FileManager {
private:
    // Simple parsing & text cleanup helpers (no complex STL algorithms)
    std::string sanitizeSingleLine(const std::string& text) const;
    bool parsePositiveInt(const std::string& text, int& valueOut) const;
    bool parseNonNegativeLongLong(const std::string& text, long long& valueOut) const;
    bool startsWith(const std::string& line, const std::string& prefix) const;

public:
    FileManager();

    // Manual & automatic Playlist file handling (DoublyLinkedList)
    bool savePlaylist(const std::string& filePath,
                      const DoublyLinkedList& playlist,
                      std::string& errorMessage) const;

    bool loadPlaylist(const std::string& filePath,
                      DoublyLinkedList& targetPlaylist,
                      std::string& errorMessage) const;

    // Session persistence for Pending Song Requests (SinglyLinkedList — FIFO)
    bool saveRequests(const std::string& filePath,
                      const SinglyLinkedList& requestQueue,
                      std::string& errorMessage) const;

    bool loadRequests(const std::string& filePath,
                      SinglyLinkedList& targetQueue,
                      std::string& errorMessage) const;

    // Session persistence for Playback History (HistoryStack — LIFO)
    bool saveHistory(const std::string& filePath,
                     const HistoryStack& historyStack,
                     std::string& errorMessage) const;

    bool loadHistory(const std::string& filePath,
                     HistoryStack& targetHistory,
                     std::string& errorMessage) const;

    // Session persistence for Volume & Repeat-All preferences
    bool saveSettings(const std::string& filePath,
                      const AppSettings& settings,
                      std::string& errorMessage) const;

    bool loadSettings(const std::string& filePath,
                      AppSettings& settingsOut,
                      std::string& errorMessage) const;
};

#endif // FILEMANAGER_H
