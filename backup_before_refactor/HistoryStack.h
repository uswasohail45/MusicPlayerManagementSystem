#ifndef HISTORYSTACK_H
#define HISTORYSTACK_H

#include <string>

// Stores one playback history entry by value (never a pointer to a playlist node).
// Keeping data by value ensures history remains valid even if a song is later deleted.
struct HistoryRecord {
    int songId;             // ID of the song that was played
    std::string songTitle;  // Song title at the time of playback
    std::string artistName; // Artist name at the time of playback
    long long durationMs;   // Song duration in milliseconds
    std::string playedDate; // Playback date (e.g., "2026-11-26")
    std::string playedTime; // Playback time (e.g., "10:35:12 PM")

    // Default constructor assigns all fields inside the constructor body
    HistoryRecord() {
        songId = 0;
        songTitle = "";
        artistName = "";
        durationMs = 0;
        playedDate = "";
        playedTime = "";
    }

    // Parameterized constructor assigns all fields inside the constructor body
    HistoryRecord(int id, std::string title, std::string artist,
                  long long duration, std::string dateStr, std::string timeStr) {
        songId = id;
        songTitle = title;
        artistName = artist;
        durationMs = duration;
        playedDate = dateStr;
        playedTime = timeStr;
    }
};

// A single node in the Playback History Linked Stack.
struct HistoryNode {
    HistoryRecord data;
    HistoryNode* next;

    // Simple constructor initializes next pointer to nullptr
    HistoryNode(HistoryRecord record) {
        data = record;
        next = nullptr;
    }
};

// Manually implemented Linked Stack (LIFO) for Playback History.
// The most recently played song is always pushed onto the top of the stack.
class HistoryStack {
private:
    HistoryNode* top; // Points to the most recently played record
    int size;         // Total number of history entries stored

public:
    // Constructor and Destructor
    HistoryStack();
    ~HistoryStack();

    // Standard LIFO Stack operations
    void push(HistoryRecord record);
    bool pop();
    bool peek(HistoryRecord& recordOut) const;
    bool isEmpty() const;
    void display() const;
    int getSize() const;
    void clear();

    // Read-only top pointer for non-destructive GUI table traversal
    HistoryNode* getTop() const;
};

#endif // HISTORYSTACK_H
