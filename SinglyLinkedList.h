#ifndef SINGLYLINKEDLIST_H
#define SINGLYLINKEDLIST_H

#include "Request.h"
#include <string>

// A single node in the Singly Linked List.
struct RequestNode {
    Request data;
    RequestNode* next;

    // Simple constructor initializes next pointer to nullptr
    RequestNode(Request req) {
        data = req;
        next = nullptr;
    }
};

// Manually implemented Singly Linked List for FIFO Song Request Management.
// New requests join at tail (end) and are processed from head (front).
class SinglyLinkedList {
private:
    RequestNode* head; // First pending request (processed next)
    RequestNode* tail; // Last pending request
    int size;          // Number of pending requests
    int nextRequestId; // Next unique request ID to issue

public:
    // Constructor and Destructor
    SinglyLinkedList();
    ~SinglyLinkedList();

    // Core FIFO & CRUD operations
    bool addRequest(Request req);
    bool deleteRequestById(int requestId);
    RequestNode* searchRequestById(int requestId) const;
    RequestNode* searchRequestByTitle(const std::string& title) const;
    bool updateRequest(int requestId, int newSongId,
                       const std::string& newSongTitle,
                       const std::string& newRequesterName);
    bool processFirstRequest(Request& processedOut);
    void displayRequests() const;

    // Utility and playlist synchronization helpers
    bool isEmpty() const;
    int getSize() const;
    void clear();
    RequestNode* getHead() const;
    int getNextAvailableRequestId() const;
    void syncSongTitleBySongId(int songId, const std::string& newTitle);
    int deleteRequestsBySongId(int songId);
};

#endif // SINGLYLINKEDLIST_H
