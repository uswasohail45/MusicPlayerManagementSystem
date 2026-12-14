#include "SinglyLinkedList.h"

#include <iostream>

using namespace std;

// ============================================================================
// Constructor & Destructor
// ============================================================================

// Initializes an empty Singly Linked List with head and tail set to nullptr.
SinglyLinkedList::SinglyLinkedList() {
    head = nullptr;
    tail = nullptr;
    size = 0;
    nextRequestId = 1;
}

// Frees all dynamically allocated nodes when the request list is destroyed.
SinglyLinkedList::~SinglyLinkedList() {
    clear();
}

// ============================================================================
// Private Helper
// ============================================================================

// Converts uppercase ASCII letters (A-Z) to lowercase (a-z) using a simple loop.
string SinglyLinkedList::toLowerText(const string& text) const {
    string result = text;
    int length = (int)result.length();

    for (int i = 0; i < length; i++) {
        if (result[i] >= 'A' && result[i] <= 'Z') {
            result[i] = result[i] + 32;
        }
    }

    return result;
}

// ============================================================================
// FIFO Insertion (Insert at End / Tail)
// ============================================================================

// Adds a new song request at the end of the Singly Linked List (FIFO order).
// Rejects invalid or duplicate request IDs, while allowing multiple requests
// for the same song ID with different request IDs.
bool SinglyLinkedList::addRequest(Request req) {
    // Reject invalid request IDs
    if (req.requestId <= 0) {
        return false;
    }

    // Reject duplicate request IDs
    if (searchRequestById(req.requestId) != nullptr) {
        return false;
    }

    // Allocate a new singly linked node dynamically
    RequestNode* newNode = new RequestNode(req);

    // Case 1: The list is currently empty
    if (head == nullptr) {
        head = newNode;
        tail = newNode;
    }
    // Case 2: The list already has at least one node
    else {
        tail->next = newNode; // Old tail points forward to the new node
        tail = newNode;       // Move tail pointer to the new last node
    }

    size++;

    // Ensure future auto-generated IDs stay strictly unique
    if (req.requestId >= nextRequestId) {
        nextRequestId = req.requestId + 1;
    }

    return true;
}

// ============================================================================
// Deletion Operations
// ============================================================================

// Deletes the first request node from the front (head) of the list.
bool SinglyLinkedList::deleteAtFront() {
    // Case 1: Empty list — nothing to delete
    if (head == nullptr) {
        return false;
    }

    RequestNode* deleteNode = head;

    // Case 2: Single-node list (head and tail point to the same node)
    if (head == tail) {
        head = nullptr;
        tail = nullptr;
    }
    // Case 3: More than one node exists
    else {
        head = head->next; // Move head forward to the second node
    }

    delete deleteNode; // Free removed node's memory
    size--;
    return true;
}

// Deletes the last request node from the end (tail) of the list.
bool SinglyLinkedList::deleteAtEnd() {
    // Case 1: Empty list — nothing to delete
    if (head == nullptr) {
        return false;
    }

    // Case 2: Single-node list
    if (head == tail) {
        RequestNode* deleteNode = head;
        head = nullptr;
        tail = nullptr;
        delete deleteNode;
        size--;
        return true;
    }

    // Case 3: More than one node — walk temp to the second-to-last node
    RequestNode* temp = head;
    while (temp->next != tail) {
        temp = temp->next;
    }

    RequestNode* deleteNode = tail;
    temp->next = nullptr; // New tail has no next node
    tail = temp;          // Move tail pointer to the second-to-last node

    delete deleteNode; // Free removed node's memory
    size--;
    return true;
}

// Deletes the request node matching the given requestId.
bool SinglyLinkedList::deleteRequestById(int requestId) {
    // Case 1: Empty list
    if (head == nullptr) {
        return false;
    }

    // Case 2: The node to delete is the head (first node)
    if (head->data.requestId == requestId) {
        return deleteAtFront();
    }

    // Case 3: Search for the node while keeping track of the previous node
    RequestNode* prev = head;
    RequestNode* temp = head->next;

    while (temp != nullptr) {
        if (temp->data.requestId == requestId) {
            RequestNode* deleteNode = temp;
            prev->next = temp->next; // Bypass deleteNode

            // If we deleted the last node, update tail to prev
            if (deleteNode == tail) {
                tail = prev;
            }

            delete deleteNode; // Free memory
            size--;
            return true;
        }

        prev = temp;
        temp = temp->next;
    }

    return false; // Request ID not found
}

// ============================================================================
// Search & Update Operations
// ============================================================================

// Searches from head to tail for a request with the matching requestId.
RequestNode* SinglyLinkedList::searchRequestById(int requestId) const {
    RequestNode* temp = head;

    while (temp != nullptr) {
        if (temp->data.requestId == requestId) {
            return temp; // Match found
        }
        temp = temp->next;
    }

    return nullptr; // Not found
}

// Searches from head to tail for the first request whose song title contains
// the given query (case-insensitive).
RequestNode* SinglyLinkedList::searchRequestByTitle(const string& title) const {
    if (title.empty()) {
        return nullptr;
    }

    string targetLower = toLowerText(title);
    RequestNode* temp = head;

    while (temp != nullptr) {
        string songTitleLower = toLowerText(temp->data.songTitle);
        if (songTitleLower.find(targetLower) != string::npos) {
            return temp; // Match found
        }
        temp = temp->next;
    }

    return nullptr; // Not found
}

// Updates an existing request's song ID, song title, and requester name.
bool SinglyLinkedList::updateRequest(int requestId, int newSongId,
                                     const string& newSongTitle,
                                     const string& newRequesterName) {
    RequestNode* temp = searchRequestById(requestId);
    if (temp == nullptr) {
        return false; // Request not found
    }

    temp->data.songId = newSongId;
    temp->data.songTitle = newSongTitle;
    temp->data.requesterName = newRequesterName;
    return true;
}

// ============================================================================
// FIFO Request Processing
// ============================================================================

// Processes the first request in FIFO order: copies the head request into
// processedOut and removes the front node from the list.
bool SinglyLinkedList::processFirstRequest(Request& processedOut) {
    if (head == nullptr) {
        return false; // No pending requests
    }

    // Copy the front request before deleting the head node
    processedOut = head->data;
    return deleteAtFront();
}

// ============================================================================
// Display & Utility Operations
// ============================================================================

// Prints all pending requests in arrival (FIFO) order from head to tail.
void SinglyLinkedList::displayRequests() const {
    if (head == nullptr) {
        cout << "No pending song requests." << endl;
        return;
    }

    RequestNode* temp = head;
    int position = 1;

    while (temp != nullptr) {
        cout << "#" << position << " [Req ID: " << temp->data.requestId
             << ", Song ID: " << temp->data.songId << "] "
             << temp->data.songTitle << " (Requested by: "
             << temp->data.requesterName << ")" << endl;
        temp = temp->next;
        position++;
    }
}

// Returns true if there are no pending requests, false otherwise.
bool SinglyLinkedList::isEmpty() const {
    if (head == nullptr) {
        return true;
    } else {
        return false;
    }
}

// Returns the total number of pending requests.
int SinglyLinkedList::getSize() const {
    return size;
}

// Deletes all nodes in the Singly Linked List and resets pointers and size.
void SinglyLinkedList::clear() {
    RequestNode* temp = head;

    while (temp != nullptr) {
        RequestNode* deleteNode = temp; // Save pointer to current node
        temp = temp->next;              // Move forward before freeing
        delete deleteNode;              // Free memory
    }

    head = nullptr;
    tail = nullptr;
    size = 0;
    nextRequestId = 1;
}

// Returns a pointer to the first request node (head).
RequestNode* SinglyLinkedList::getHead() const {
    return head;
}

// Returns a pointer to the last request node (tail).
RequestNode* SinglyLinkedList::getTail() const {
    return tail;
}

// Returns the next unique request ID to assign to a newly submitted request.
int SinglyLinkedList::getNextAvailableRequestId() const {
    return nextRequestId;
}

// ============================================================================
// Playlist Synchronization Helpers
// ============================================================================

// Updates the stored songTitle for every pending request referencing songId.
// Called when a song is renamed in the main Doubly Linked List.
void SinglyLinkedList::syncSongTitleBySongId(int songId, const string& newTitle) {
    RequestNode* temp = head;

    while (temp != nullptr) {
        if (temp->data.songId == songId) {
            temp->data.songTitle = newTitle;
        }
        temp = temp->next;
    }
}

// Safely removes all pending requests referencing a deleted playlist song.
// Returns the number of requests removed so the GUI can inform the user.
int SinglyLinkedList::deleteRequestsBySongId(int songId) {
    int removedCount = 0;

    // First remove any matching nodes at the front (head)
    while (head != nullptr && head->data.songId == songId) {
        deleteAtFront();
        removedCount++;
    }

    // If list became empty, we are done
    if (head == nullptr) {
        return removedCount;
    }

    // Now scan the remaining nodes using prev and temp pointers
    RequestNode* prev = head;
    RequestNode* temp = head->next;

    while (temp != nullptr) {
        if (temp->data.songId == songId) {
            RequestNode* deleteNode = temp;
            prev->next = temp->next; // Link prev directly to node after deleteNode
            temp = temp->next;       // Move temp forward safely

            if (deleteNode == tail) {
                tail = prev; // Update tail if the last node was removed
            }

            delete deleteNode;
            size--;
            removedCount++;
        } else {
            prev = temp;
            temp = temp->next;
        }
    }

    return removedCount;
}
