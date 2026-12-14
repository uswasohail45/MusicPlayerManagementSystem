#ifndef FILEMANAGER_H
#define FILEMANAGER_H

#include "DoublyLinkedList.h"
#include <string>

// Handles automatic saving and restoring of the MusicFlow playlist using
// traditional C++ file streams (fstream, ifstream, ofstream, getline, open, close).
class FileManager {
private:
    // Simple helpers for single-line text safety and numeric validation
    std::string cleanLine(const std::string& text) const;
    bool parseNumber(const std::string& text, long long& valueOut) const;

public:
    FileManager();

    // Saves all songs from DoublyLinkedList (head -> tail) to a text file
    bool savePlaylist(const std::string& filePath,
                      const DoublyLinkedList& playlist) const;

    // Validates and restores songs from a text file into targetPlaylist
    bool loadPlaylist(const std::string& filePath,
                      DoublyLinkedList& targetPlaylist) const;
};

#endif // FILEMANAGER_H
