#include "SinglyLinkedList.h"

#include <iostream>

using namespace std;

// ============================================================================
// Constructor & Destructor
// ============================================================================

SinglyLinkedList::SinglyLinkedList() {
    head = nullptr;
    tail = nullptr;
    size = 0;
    nextRequestId = 1;
}

SinglyLinkedList::~SinglyLinkedList() {
    clear();
}

// ============================================================================
// FIFO Insertion & Processing
// ============================================================================

// Adds a new song request at the end (tail) of the Singly Linked List.
bool SinglyLinkedList::addRequest(Request req) {
    if (req.requestId <= 0) {
        return false;
    }
    if (searchRequestById(req.requestId) != nullptr) {
        return false; // Reject duplicate request ID
    }

    RequestNode* newNode = new RequestNode(req);

    // Case 1: Empty list
    if (head == nullptr) {
        head = newNode;
        tail = newNode;
    }
    // Case 2: Non-empty list — attach after tail and move tail forward
    else {
        tail->next = newNode;
        tail = newNode;
    }

    size++;
    if (req.requestId >= nextRequestId) {
        nextRequestId = req.requestId + 1;
    }
    return true;
}

// Retrieves the first request (head) into processedOut and removes it (FIFO).
bool SinglyLinkedList::processFirstRequest(Request& processedOut) {
    if (head == nullptr) {
        return false;
    }

    processedOut = head->data;

    RequestNode* deleteNode = head;
    if (head == tail) {
        head = nullptr;
        tail = nullptr;
    } else {
        head = head->next;
    }

    delete deleteNode;
    size--;
    return true;
}

// ============================================================================
// Deletion, Search & Update
// ============================================================================

// Deletes the request matching requestId (handles empty, single-node, head, middle, tail).
bool SinglyLinkedList::deleteRequestById(int requestId) {
    if (head == nullptr) {
        return false;
    }

    // Case 1: Target is the head node
    if (head->data.requestId == requestId) {
        RequestNode* deleteNode = head;
        if (head == tail) {
            head = nullptr;
            tail = nullptr;
        } else {
            head = head->next;
        }
        delete deleteNode;
        size--;
        return true;
    }

    // Case 2: Search remaining nodes with prev and temp pointers
    RequestNode* prev = head;
    RequestNode* temp = head->next;

    while (temp != nullptr) {
        if (temp->data.requestId == requestId) {
            RequestNode* deleteNode = temp;
            prev->next = temp->next; // Bypass deleteNode

            if (deleteNode == tail) {
                tail = prev; // Update tail if the last node was removed
            }

            delete deleteNode;
            size--;
            return true;
        }
        prev = temp;
        temp = temp->next;
    }

    return false;
}

RequestNode* SinglyLinkedList::searchRequestById(int requestId) const {
    RequestNode* temp = head;

    while (temp != nullptr) {
        if (temp->data.requestId == requestId) {
            return temp;
        }
        temp = temp->next;
    }

    return nullptr;
}

RequestNode* SinglyLinkedList::searchRequestByTitle(const string& title) const {
    if (title.empty()) {
        return nullptr;
    }

    string queryLower = title;
    int qLen = (int)queryLower.length();
    for (int i = 0; i < qLen; i++) {
        if (queryLower[i] >= 'A' && queryLower[i] <= 'Z') {
            queryLower[i] = queryLower[i] + 32;
        }
    }

    RequestNode* temp = head;
    while (temp != nullptr) {
        string songLower = temp->data.songTitle;
        int sLen = (int)songLower.length();
        for (int i = 0; i < sLen; i++) {
            if (songLower[i] >= 'A' && songLower[i] <= 'Z') {
                songLower[i] = songLower[i] + 32;
            }
        }

        if (songLower.find(queryLower) != string::npos) {
            return temp;
        }
        temp = temp->next;
    }

    return nullptr;
}

bool SinglyLinkedList::updateRequest(int requestId, int newSongId,
                                     const string& newSongTitle,
                                     const string& newRequesterName) {
    RequestNode* temp = searchRequestById(requestId);
    if (temp == nullptr) {
        return false;
    }

    temp->data.songId = newSongId;
    temp->data.songTitle = newSongTitle;
    temp->data.requesterName = newRequesterName;
    return true;
}

// ============================================================================
// Display, Utility & Playlist Sync Helpers
// ============================================================================

void SinglyLinkedList::displayRequests() const {
    if (head == nullptr) {
        cout << "No pending song requests." << endl;
        return;
    }

    RequestNode* temp = head;
    int pos = 1;
    while (temp != nullptr) {
        cout << "#" << pos << " [Req ID: " << temp->data.requestId << "] "
             << temp->data.songTitle << " (by " << temp->data.requesterName << ")" << endl;
        temp = temp->next;
        pos++;
    }
}

bool SinglyLinkedList::isEmpty() const {
    if (head == nullptr) {
        return true;
    } else {
        return false;
    }
}

int SinglyLinkedList::getSize() const {
    return size;
}

void SinglyLinkedList::clear() {
    RequestNode* temp = head;

    while (temp != nullptr) {
        RequestNode* deleteNode = temp;
        temp = temp->next;
        delete deleteNode;
    }

    head = nullptr;
    tail = nullptr;
    size = 0;
    nextRequestId = 1;
}

RequestNode* SinglyLinkedList::getHead() const {
    return head;
}

int SinglyLinkedList::getNextAvailableRequestId() const {
    return nextRequestId;
}

// Keeps stored request titles in sync when a playlist song is renamed.
void SinglyLinkedList::syncSongTitleBySongId(int songId, const string& newTitle) {
    RequestNode* temp = head;

    while (temp != nullptr) {
        if (temp->data.songId == songId) {
            temp->data.songTitle = newTitle;
        }
        temp = temp->next;
    }
}

// Removes all pending requests referencing a deleted playlist song.
int SinglyLinkedList::deleteRequestsBySongId(int songId) {
    int removedCount = 0;

    // Remove matching nodes from the front first
    while (head != nullptr && head->data.songId == songId) {
        RequestNode* deleteNode = head;
        if (head == tail) {
            head = nullptr;
            tail = nullptr;
        } else {
            head = head->next;
        }
        delete deleteNode;
        size--;
        removedCount++;
    }

    if (head == nullptr) {
        return removedCount;
    }

    // Remove matching nodes from the rest of the list
    RequestNode* prev = head;
    RequestNode* temp = head->next;

    while (temp != nullptr) {
        if (temp->data.songId == songId) {
            RequestNode* deleteNode = temp;
            prev->next = temp->next;
            temp = temp->next;

            if (deleteNode == tail) {
                tail = prev;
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
