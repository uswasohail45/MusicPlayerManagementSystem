#ifndef REQUEST_H
#define REQUEST_H

#include <string>

// Represents a single song request submitted by a listener.
// Kept pure standard C++ (no Qt headers) so it can be studied independently.
struct Request {
    int requestId;             // Unique positive ID for this request (1, 2, 3, ...)
    int songId;                // ID of the requested song in the main Doubly Linked List
    std::string songTitle;     // Title of the requested song
    std::string requesterName; // Name of the person who requested the song

    // Default constructor: initializes all fields with assignments inside the body
    Request() {
        requestId = 0;
        songId = 0;
        songTitle = "";
        requesterName = "";
    }

    // Parameterized constructor: assigns values inside the body
    Request(int reqId, int sId, std::string sTitle, std::string requester) {
        requestId = reqId;
        songId = sId;
        songTitle = sTitle;
        requesterName = requester;
    }
};

#endif // REQUEST_H
