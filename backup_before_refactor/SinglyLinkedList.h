#ifndef SINGLYLINKEDLIST_H
#define SINGLYLINKEDLIST_H

#include "Request.h"
#include <string>

// A single node in the Singly Linked List.
// Stores one Request record and one pointer to the next node in the queue.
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
// New requests are added at the tail (end) and processed from the head (front).
class SinglyLinkedList {
private:
    RequestNode* head; // Points to the first pending request (next to be processed)
    RequestNode* tail; // Points to the most recently added request at the end
    int size;          // Total number of pending requests in the list
    int nextRequestId; // Keeps track of the next unique request ID to issue

    // Simple helper to convert uppercase ASCII letters to lowercase for searching
    std::string toLowerText(const std::string& text) const;

public:
    // Constructor and Destructor
    SinglyLinkedList();
    ~SinglyLinkedList();

    // FIFO Insertion (adds new request at the end of the list)
    bool addRequest(Request req);

    // Deletion operations
    bool deleteAtFront();
    bool deleteAtEnd();
    bool deleteRequestById(int requestId);

    // Search and update operations
    RequestNode* searchRequestById(int requestId) const;
    RequestNode* searchRequestByTitle(const std::string& title) const;
    bool updateRequest(int requestId, int newSongId,
                       const std::string& newSongTitle,
                       const std::string& newRequesterName);

    // FIFO Processing (retrieves and removes the request at head)
    bool processFirstRequest(Request& processedOut);

    // Console traversal display
    void displayRequests() const;

    // Basic list utility operations
    bool isEmpty() const;
    int getSize() const;
    void clear();

    // Helper getters & playlist synchronization functions
    RequestNode* getHead() const;
    RequestNode* getTail() const;
    int getNextAvailableRequestId() const;
    void syncSongTitleBySongId(int songId, const std::string& newTitle);
    int deleteRequestsBySongId(int songId);
};

#endif // SINGLYLINKEDLIST_H
