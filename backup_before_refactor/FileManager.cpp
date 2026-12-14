#include "FileManager.h"

#include <fstream>

using namespace std;

// ============================================================================
// Constructor & Simple Helper Functions
// ============================================================================

FileManager::FileManager() {
}

// Removes carriage returns or newlines so every field stays safely on one line.
// Spaces, commas, pipes, quotes, brackets, and Windows paths are preserved untouched.
string FileManager::sanitizeSingleLine(const string& text) const {
    string clean = text;
    int length = (int)clean.length();

    for (int i = 0; i < length; i++) {
        if (clean[i] == '\r' || clean[i] == '\n') {
            clean[i] = ' ';
        }
    }

    return clean;
}

// Parses a strictly positive integer (> 0) using a simple digit-by-digit loop.
bool FileManager::parsePositiveInt(const string& text, int& valueOut) const {
    if (text.empty()) {
        return false;
    }

    long long result = 0;
    int length = (int)text.length();

    for (int i = 0; i < length; i++) {
        if (text[i] < '0' || text[i] > '9') {
            return false; // Non-digit character found
        }
        int digit = text[i] - '0';
        result = result * 10 + digit;

        // Guard against 32-bit int overflow
        if (result > 2147483647LL) {
            return false;
        }
    }

    if (result <= 0) {
        return false;
    }

    valueOut = (int)result;
    return true;
}

// Parses a non-negative 64-bit integer (>= 0) for song durations in milliseconds.
bool FileManager::parseNonNegativeLongLong(const string& text, long long& valueOut) const {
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
            return false; // Guard against overflow
        }
        result = result * 10 + digit;
    }

    valueOut = result;
    return true;
}

// Checks whether a line starts with the given prefix string.
bool FileManager::startsWith(const string& line, const string& prefix) const {
    if (line.length() < prefix.length()) {
        return false;
    }

    string beginning = line.substr(0, prefix.length());
    if (beginning == prefix) {
        return true;
    } else {
        return false;
    }
}

// Strips trailing '\r' in case a file was saved with Windows CRLF line endings.
static string stripTrailingCR(const string& line) {
    if (!line.empty() && line[line.length() - 1] == '\r') {
        return line.substr(0, line.length() - 1);
    }
    return line;
}

// ============================================================================
// 1. Playlist Save & Load (Doubly Linked List)
//    Format: Line-based BEGIN_SONG ... END_SONG blocks so commas, spaces,
//            quotes, and special characters in titles/paths never break parsing.
// ============================================================================

// Traverses DoublyLinkedList from head to tail and writes every song to disk.
bool FileManager::savePlaylist(const string& filePath,
                               const DoublyLinkedList& playlist,
                               string& errorMessage) const {
    ofstream outFile;
    outFile.open(filePath);

    if (!outFile.is_open()) {
        errorMessage = "Unable to open file for writing.";
        return false;
    }

    // Write file format header
    outFile << "MUSICFLOW_PLAYLIST_V1" << endl;

    // Traverse the Doubly Linked List directly from head to tail
    Node* temp = playlist.getHead();
    while (temp != nullptr) {
        outFile << "BEGIN_SONG" << endl;
        outFile << "ID=" << temp->data.id << endl;
        outFile << "TITLE=" << sanitizeSingleLine(temp->data.title) << endl;
        outFile << "ARTIST=" << sanitizeSingleLine(temp->data.artist) << endl;
        outFile << "PATH=" << sanitizeSingleLine(temp->data.filePath) << endl;
        outFile << "DURATION=" << temp->data.durationMs << endl;
        outFile << "END_SONG" << endl;

        temp = temp->next;
    }

    // Write footer marker so loadPlaylist can verify the file was not truncated
    outFile << "END_PLAYLIST" << endl;

    if (outFile.fail()) {
        outFile.close();
        errorMessage = "An error occurred while writing to the playlist file.";
        return false;
    }

    outFile.close();
    errorMessage = "";
    return true;
}

// Validates the ENTIRE playlist file into a temporary DoublyLinkedList BEFORE
// modifying targetPlaylist. A corrupted file will never destroy existing data.
bool FileManager::loadPlaylist(const string& filePath,
                               DoublyLinkedList& targetPlaylist,
                               string& errorMessage) const {
    ifstream inFile;
    inFile.open(filePath);

    if (!inFile.is_open()) {
        errorMessage = "Unable to open file.";
        return false;
    }

    string line = "";
    if (!getline(inFile, line)) {
        inFile.close();
        errorMessage = "The selected playlist file is empty.";
        return false;
    }

    line = stripTrailingCR(line);
    if (line != "MUSICFLOW_PLAYLIST_V1") {
        inFile.close();
        errorMessage = "Invalid or unsupported playlist file format (missing MUSICFLOW_PLAYLIST_V1 header).";
        return false;
    }

    // Stage loaded songs in a temporary DoublyLinkedList (no built-in containers used)
    DoublyLinkedList tempPlaylist;
    bool foundFooter = false;

    while (getline(inFile, line)) {
        line = stripTrailingCR(line);

        if (line.empty()) {
            continue;
        }

        if (line == "END_PLAYLIST") {
            foundFooter = true;
            break;
        }

        if (line != "BEGIN_SONG") {
            inFile.close();
            errorMessage = "Corrupted playlist file: unexpected line outside song block.";
            return false;
        }

        // Read all 5 fields of one song block plus END_SONG
        bool hasId = false;
        bool hasTitle = false;
        bool hasArtist = false;
        bool hasPath = false;
        bool hasDuration = false;
        bool foundEndSong = false;

        Song loadedSong;

        while (getline(inFile, line)) {
            line = stripTrailingCR(line);

            if (line == "END_SONG") {
                foundEndSong = true;
                break;
            } else if (startsWith(line, "ID=")) {
                int parsedId = 0;
                if (!parsePositiveInt(line.substr(3), parsedId)) {
                    inFile.close();
                    errorMessage = "Corrupted playlist file: invalid song ID.";
                    return false;
                }
                loadedSong.id = parsedId;
                hasId = true;
            } else if (startsWith(line, "TITLE=")) {
                loadedSong.title = line.substr(6);
                hasTitle = true;
            } else if (startsWith(line, "ARTIST=")) {
                loadedSong.artist = line.substr(7);
                hasArtist = true;
            } else if (startsWith(line, "PATH=")) {
                loadedSong.filePath = line.substr(5);
                hasPath = true;
            } else if (startsWith(line, "DURATION=")) {
                long long parsedDur = 0;
                if (!parseNonNegativeLongLong(line.substr(9), parsedDur)) {
                    inFile.close();
                    errorMessage = "Corrupted playlist file: invalid song duration.";
                    return false;
                }
                loadedSong.durationMs = parsedDur;
                hasDuration = true;
            } else {
                inFile.close();
                errorMessage = "Corrupted playlist file: unrecognized song property.";
                return false;
            }
        }

        // Validate completeness of this song record
        if (!foundEndSong || !hasId || !hasTitle || !hasArtist || !hasPath || !hasDuration) {
            inFile.close();
            errorMessage = "Corrupted playlist file: incomplete song record.";
            return false;
        }

        if (loadedSong.title.empty()) {
            inFile.close();
            errorMessage = "Corrupted playlist file: song title cannot be empty.";
            return false;
        }

        if (loadedSong.artist.empty()) {
            loadedSong.artist = "Unknown Artist";
        }

        // insertAtEnd automatically rejects duplicate song IDs
        if (!tempPlaylist.insertAtEnd(loadedSong)) {
            inFile.close();
            errorMessage = "Corrupted playlist file: duplicate song ID detected.";
            return false;
        }
    }

    inFile.close();

    if (!foundFooter) {
        errorMessage = "Corrupted playlist file: unexpected end of file (missing END_PLAYLIST).";
        return false;
    }

    // Validation succeeded! Now safely clear and reconstruct targetPlaylist in order
    targetPlaylist.clear();
    Node* temp = tempPlaylist.getHead();
    while (temp != nullptr) {
        targetPlaylist.insertAtEnd(temp->data);
        temp = temp->next;
    }

    errorMessage = "";
    return true;
}

// ============================================================================
// 2. Song Requests Session Save & Load (Singly Linked List — FIFO Order)
// ============================================================================

bool FileManager::saveRequests(const string& filePath,
                               const SinglyLinkedList& requestQueue,
                               string& errorMessage) const {
    ofstream outFile;
    outFile.open(filePath);

    if (!outFile.is_open()) {
        errorMessage = "Unable to open requests session file for writing.";
        return false;
    }

    outFile << "MUSICFLOW_REQUESTS_V1" << endl;

    // Traverse from head to tail so arrival (FIFO) order is preserved
    RequestNode* temp = requestQueue.getHead();
    while (temp != nullptr) {
        outFile << "BEGIN_REQUEST" << endl;
        outFile << "REQ_ID=" << temp->data.requestId << endl;
        outFile << "SONG_ID=" << temp->data.songId << endl;
        outFile << "TITLE=" << sanitizeSingleLine(temp->data.songTitle) << endl;
        outFile << "REQUESTER=" << sanitizeSingleLine(temp->data.requesterName) << endl;
        outFile << "END_REQUEST" << endl;

        temp = temp->next;
    }

    outFile << "END_REQUESTS" << endl;
    outFile.close();
    errorMessage = "";
    return true;
}

bool FileManager::loadRequests(const string& filePath,
                               SinglyLinkedList& targetQueue,
                               string& errorMessage) const {
    ifstream inFile;
    inFile.open(filePath);

    if (!inFile.is_open()) {
        errorMessage = "Unable to open requests session file.";
        return false;
    }

    string line = "";
    if (!getline(inFile, line)) {
        inFile.close();
        errorMessage = "Requests session file is empty.";
        return false;
    }

    line = stripTrailingCR(line);
    if (line != "MUSICFLOW_REQUESTS_V1") {
        inFile.close();
        errorMessage = "Invalid requests session file format.";
        return false;
    }

    // Validate into a temporary SinglyLinkedList before touching targetQueue
    SinglyLinkedList tempQueue;
    bool foundFooter = false;

    while (getline(inFile, line)) {
        line = stripTrailingCR(line);

        if (line.empty()) {
            continue;
        }
        if (line == "END_REQUESTS") {
            foundFooter = true;
            break;
        }
        if (line != "BEGIN_REQUEST") {
            inFile.close();
            errorMessage = "Corrupted requests session file.";
            return false;
        }

        Request req;
        bool hasReqId = false;
        bool hasSongId = false;
        bool hasTitle = false;
        bool hasRequester = false;
        bool foundEnd = false;

        while (getline(inFile, line)) {
            line = stripTrailingCR(line);

            if (line == "END_REQUEST") {
                foundEnd = true;
                break;
            } else if (startsWith(line, "REQ_ID=")) {
                int id = 0;
                if (!parsePositiveInt(line.substr(7), id)) {
                    inFile.close();
                    errorMessage = "Invalid request ID in session file.";
                    return false;
                }
                req.requestId = id;
                hasReqId = true;
            } else if (startsWith(line, "SONG_ID=")) {
                int sId = 0;
                if (!parsePositiveInt(line.substr(8), sId)) {
                    inFile.close();
                    errorMessage = "Invalid song ID in requests session file.";
                    return false;
                }
                req.songId = sId;
                hasSongId = true;
            } else if (startsWith(line, "TITLE=")) {
                req.songTitle = line.substr(6);
                hasTitle = true;
            } else if (startsWith(line, "REQUESTER=")) {
                req.requesterName = line.substr(10);
                hasRequester = true;
            } else {
                inFile.close();
                errorMessage = "Unrecognized field in requests session file.";
                return false;
            }
        }

        if (!foundEnd || !hasReqId || !hasSongId || !hasTitle || !hasRequester) {
            inFile.close();
            errorMessage = "Incomplete request record in session file.";
            return false;
        }

        if (!tempQueue.addRequest(req)) {
            inFile.close();
            errorMessage = "Duplicate request ID in session file.";
            return false;
        }
    }

    inFile.close();

    if (!foundFooter) {
        errorMessage = "Truncated requests session file.";
        return false;
    }

    // Reconstruct targetQueue in original FIFO order using addRequest()
    targetQueue.clear();
    RequestNode* temp = tempQueue.getHead();
    while (temp != nullptr) {
        targetQueue.addRequest(temp->data);
        temp = temp->next;
    }

    errorMessage = "";
    return true;
}

// ============================================================================
// 3. Playback History Session Save & Load (HistoryStack — Preserves LIFO Order)
// ============================================================================

bool FileManager::saveHistory(const string& filePath,
                              const HistoryStack& historyStack,
                              string& errorMessage) const {
    ofstream outFile;
    outFile.open(filePath);

    if (!outFile.is_open()) {
        errorMessage = "Unable to open history session file for writing.";
        return false;
    }

    outFile << "MUSICFLOW_HISTORY_V1" << endl;

    // Traverse from top (most recent) to bottom without popping the stack
    HistoryNode* temp = historyStack.getTop();
    while (temp != nullptr) {
        outFile << "BEGIN_HISTORY" << endl;
        outFile << "SONG_ID=" << temp->data.songId << endl;
        outFile << "TITLE=" << sanitizeSingleLine(temp->data.songTitle) << endl;
        outFile << "ARTIST=" << sanitizeSingleLine(temp->data.artistName) << endl;
        outFile << "DURATION=" << temp->data.durationMs << endl;
        outFile << "DATE=" << sanitizeSingleLine(temp->data.playedDate) << endl;
        outFile << "TIME=" << sanitizeSingleLine(temp->data.playedTime) << endl;
        outFile << "END_HISTORY" << endl;

        temp = temp->next;
    }

    outFile << "END_HISTORY_LIST" << endl;
    outFile.close();
    errorMessage = "";
    return true;
}

// Restores Playback History in the EXACT original LIFO order using a temporary
// reverseStack: pushing top->bottom into reverseStack flips them, and popping
// reverseStack into targetHistory restores newest-at-top without any STL containers!
bool FileManager::loadHistory(const string& filePath,
                              HistoryStack& targetHistory,
                              string& errorMessage) const {
    ifstream inFile;
    inFile.open(filePath);

    if (!inFile.is_open()) {
        errorMessage = "Unable to open history session file.";
        return false;
    }

    string line = "";
    if (!getline(inFile, line)) {
        inFile.close();
        errorMessage = "History session file is empty.";
        return false;
    }

    line = stripTrailingCR(line);
    if (line != "MUSICFLOW_HISTORY_V1") {
        inFile.close();
        errorMessage = "Invalid history session file format.";
        return false;
    }

    HistoryStack reverseStack;
    bool foundFooter = false;

    while (getline(inFile, line)) {
        line = stripTrailingCR(line);

        if (line.empty()) {
            continue;
        }
        if (line == "END_HISTORY_LIST") {
            foundFooter = true;
            break;
        }
        if (line != "BEGIN_HISTORY") {
            inFile.close();
            errorMessage = "Corrupted history session file.";
            return false;
        }

        HistoryRecord rec;
        bool hasId = false;
        bool hasTitle = false;
        bool hasArtist = false;
        bool hasDuration = false;
        bool hasDate = false;
        bool hasTime = false;
        bool foundEnd = false;

        while (getline(inFile, line)) {
            line = stripTrailingCR(line);

            if (line == "END_HISTORY") {
                foundEnd = true;
                break;
            } else if (startsWith(line, "SONG_ID=")) {
                int sId = 0;
                if (!parsePositiveInt(line.substr(8), sId)) {
                    inFile.close();
                    errorMessage = "Invalid song ID in history session file.";
                    return false;
                }
                rec.songId = sId;
                hasId = true;
            } else if (startsWith(line, "TITLE=")) {
                rec.songTitle = line.substr(6);
                hasTitle = true;
            } else if (startsWith(line, "ARTIST=")) {
                rec.artistName = line.substr(7);
                hasArtist = true;
            } else if (startsWith(line, "DURATION=")) {
                long long dur = 0;
                if (!parseNonNegativeLongLong(line.substr(9), dur)) {
                    inFile.close();
                    errorMessage = "Invalid duration in history session file.";
                    return false;
                }
                rec.durationMs = dur;
                hasDuration = true;
            } else if (startsWith(line, "DATE=")) {
                rec.playedDate = line.substr(5);
                hasDate = true;
            } else if (startsWith(line, "TIME=")) {
                rec.playedTime = line.substr(5);
                hasTime = true;
            } else {
                inFile.close();
                errorMessage = "Unrecognized field in history session file.";
                return false;
            }
        }

        if (!foundEnd || !hasId || !hasTitle || !hasArtist || !hasDuration || !hasDate || !hasTime) {
            inFile.close();
            errorMessage = "Incomplete history record in session file.";
            return false;
        }

        // Push into reverseStack so the oldest entry ends up at reverseStack's top
        reverseStack.push(rec);
    }

    inFile.close();

    if (!foundFooter) {
        errorMessage = "Truncated history session file.";
        return false;
    }

    // Pop from reverseStack and push onto targetHistory -> restores exact LIFO order!
    targetHistory.clear();
    while (!reverseStack.isEmpty()) {
        HistoryRecord item;
        reverseStack.peek(item);
        reverseStack.pop();
        targetHistory.push(item);
    }

    errorMessage = "";
    return true;
}

// ============================================================================
// 4. App Preferences Session Save & Load (Volume & Repeat-All)
// ============================================================================

bool FileManager::saveSettings(const string& filePath,
                               const AppSettings& settings,
                               string& errorMessage) const {
    ofstream outFile;
    outFile.open(filePath);

    if (!outFile.is_open()) {
        errorMessage = "Unable to open settings file for writing.";
        return false;
    }

    outFile << "MUSICFLOW_SETTINGS_V1" << endl;
    outFile << "VOLUME=" << settings.volumePercent << endl;
    if (settings.repeatAllEnabled) {
        outFile << "REPEAT_ALL=1" << endl;
    } else {
        outFile << "REPEAT_ALL=0" << endl;
    }
    outFile << "END_SETTINGS" << endl;

    outFile.close();
    errorMessage = "";
    return true;
}

bool FileManager::loadSettings(const string& filePath,
                               AppSettings& settingsOut,
                               string& errorMessage) const {
    ifstream inFile;
    inFile.open(filePath);

    if (!inFile.is_open()) {
        errorMessage = "Unable to open settings file.";
        return false;
    }

    string line = "";
    if (!getline(inFile, line)) {
        inFile.close();
        errorMessage = "Settings file is empty.";
        return false;
    }

    line = stripTrailingCR(line);
    if (line != "MUSICFLOW_SETTINGS_V1") {
        inFile.close();
        errorMessage = "Invalid settings file format.";
        return false;
    }

    AppSettings tempSettings;
    bool foundFooter = false;

    while (getline(inFile, line)) {
        line = stripTrailingCR(line);

        if (line == "END_SETTINGS") {
            foundFooter = true;
            break;
        } else if (startsWith(line, "VOLUME=")) {
            long long vol = 75;
            if (!parseNonNegativeLongLong(line.substr(7), vol) || vol > 100) {
                inFile.close();
                errorMessage = "Invalid volume value in settings file.";
                return false;
            }
            tempSettings.volumePercent = (int)vol;
        } else if (startsWith(line, "REPEAT_ALL=")) {
            string val = line.substr(11);
            if (val == "1") {
                tempSettings.repeatAllEnabled = true;
            } else if (val == "0") {
                tempSettings.repeatAllEnabled = false;
            } else {
                inFile.close();
                errorMessage = "Invalid Repeat-All value in settings file.";
                return false;
            }
        }
    }

    inFile.close();

    if (!foundFooter) {
        errorMessage = "Truncated settings file.";
        return false;
    }

    settingsOut = tempSettings;
    errorMessage = "";
    return true;
}
