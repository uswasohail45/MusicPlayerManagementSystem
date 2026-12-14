#ifndef SONG_H
#define SONG_H

#include <string>

// Represents a single song record in MusicFlow.
// Kept pure standard C++ (no Qt headers) so it can be studied independently.
struct Song {
    int id;               // Unique positive ID for the song (1, 2, 3, ...)
    std::string title;    // Title of the song
    std::string artist;   // Name of the artist or band
    std::string filePath; // Local audio file path (used for playback in Phase 4)
    long long durationMs; // Song duration in milliseconds (e.g., 180000 = 3:00)

    // Default constructor: initializes all fields to safe starting values
    Song() {
        id = 0;
        title = "";
        artist = "";
        filePath = "";
        durationMs = 0;
    }

    // Parameterized constructor: creates a Song with given values
    Song(int songId, std::string songTitle, std::string songArtist,
         std::string songFilePath, long long songDurationMs) {
        id = songId;
        title = songTitle;
        artist = songArtist;
        filePath = songFilePath;
        durationMs = songDurationMs;
    }
};

#endif // SONG_H
