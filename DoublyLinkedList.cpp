#include "DoublyLinkedList.h"

#include <iostream>

using namespace std;

// ============================================================================
// Constructor & Destructor
// ============================================================================

// Initializes an empty Doubly Linked List with all pointers set to nullptr.
DoublyLinkedList::DoublyLinkedList() {
    head = nullptr;
    tail = nullptr;
    current = nullptr;
    size = 0;
}

// Frees all dynamically allocated nodes when the playlist is destroyed.
DoublyLinkedList::~DoublyLinkedList() {
    clear();
}

// ============================================================================
// Main Insertion (Empty, Front, End, and Middle)
// ============================================================================

// Inserts a song at a 1-based position (1 = front, size + 1 = end).
bool DoublyLinkedList::insertAtPosition(Song song, int position) {
    // Check valid position range [1, size + 1]
    if (position < 1 || position > size + 1) {
        return false;
    }

    // Reject invalid or duplicate song IDs
    if (song.id <= 0) {
        return false;
    }
    if (searchById(song.id) != nullptr) {
        return false;
    }

    Node* newNode = new Node(song);

    // Case 1: Empty list
    if (head == nullptr) {
        head = newNode;
        tail = newNode;
        current = newNode;
    }
    // Case 2: Insert at front (position 1)
    else if (position == 1) {
        newNode->next = head; // New node points forward to old head
        head->prev = newNode; // Old head points backward to new node
        head = newNode;       // Move head to new node
    }
    // Case 3: Insert at end (position size + 1)
    else if (position == size + 1) {
        tail->next = newNode; // Old tail points forward to new node
        newNode->prev = tail; // New node points backward to old tail
        tail = newNode;       // Move tail to new node
    }
    // Case 4: Insert in the middle
    else {
        // Walk temp to the node right before the target position
        Node* temp = head;
        int currentPos = 1;
        while (currentPos < position - 1) {
            temp = temp->next;
            currentPos++;
        }

        Node* nextNode = temp->next;
        newNode->next = nextNode; // Link newNode forward to nextNode
        newNode->prev = temp;     // Link newNode backward to temp
        temp->next = newNode;     // Link temp forward to newNode
        nextNode->prev = newNode; // Link nextNode backward to newNode
    }

    size++;
    return true;
}

// ============================================================================
// Main Deletion (Empty, Single-Node, Front, End, and Middle)
// ============================================================================

// Deletes the song node with the matching ID and keeps head, tail, and current safe.
bool DoublyLinkedList::deleteById(int id) {
    // Case 1: Empty list
    if (head == nullptr) {
        return false;
    }

    Node* deleteNode = searchById(id);
    if (deleteNode == nullptr) {
        return false; // Song ID not found
    }

    // Case 2: Single-node list
    if (head == tail) {
        head = nullptr;
        tail = nullptr;
        current = nullptr;
    }
    // Case 3: Deleting the first node (head)
    else if (deleteNode == head) {
        head = head->next;    // Move head forward to second node
        head->prev = nullptr; // New head has no previous node
        if (current == deleteNode) {
            current = head;
        }
    }
    // Case 4: Deleting the last node (tail)
    else if (deleteNode == tail) {
        tail = tail->prev;    // Move tail backward to second-to-last node
        tail->next = nullptr; // New tail has no next node
        if (current == deleteNode) {
            current = tail;
        }
    }
    // Case 5: Deleting a middle node
    else {
        if (current == deleteNode) {
            current = deleteNode->next;
        }
        Node* prevNode = deleteNode->prev;
        Node* nextNode = deleteNode->next;
        prevNode->next = nextNode; // Bypass deleteNode forward
        nextNode->prev = prevNode; // Bypass deleteNode backward
    }

    delete deleteNode; // Free memory
    size--;
    return true;
}

// ============================================================================
// Search & Update Operations
// ============================================================================

// Searches from head to tail for a song matching id.
Node* DoublyLinkedList::searchById(int id) const {
    Node* temp = head;

    while (temp != nullptr) {
        if (temp->data.id == id) {
            return temp;
        }
        temp = temp->next;
    }

    return nullptr;
}

// Searches from head to tail for a song whose title contains the given text (case-insensitive).
Node* DoublyLinkedList::searchByTitle(const string& title) const {
    if (title.empty()) {
        return nullptr;
    }

    // Convert search query to lowercase
    string queryLower = title;
    int qLen = (int)queryLower.length();
    for (int i = 0; i < qLen; i++) {
        if (queryLower[i] >= 'A' && queryLower[i] <= 'Z') {
            queryLower[i] = queryLower[i] + 32;
        }
    }

    Node* temp = head;
    while (temp != nullptr) {
        string songLower = temp->data.title;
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

// Updates an existing song's metadata in place.
bool DoublyLinkedList::updateSong(int id, const string& newTitle,
                                  const string& newArtist,
                                  const string& newFilePath,
                                  long long newDurationMs) {
    Node* temp = searchById(id);
    if (temp == nullptr) {
        return false;
    }

    temp->data.title = newTitle;
    temp->data.artist = newArtist;
    temp->data.filePath = newFilePath;
    temp->data.durationMs = newDurationMs;
    return true;
}

// ============================================================================
// Traversal & Bidirectional Navigation
// ============================================================================

// Traverses forward from head to tail using next pointers.
void DoublyLinkedList::traverseForward() const {
    if (head == nullptr) {
        cout << "Playlist is empty." << endl;
        return;
    }

    Node* temp = head;
    while (temp != nullptr) {
        cout << "[ID: " << temp->data.id << "] "
             << temp->data.title << " - " << temp->data.artist << endl;
        temp = temp->next;
    }
}

// Traverses backward from tail to head using prev pointers.
void DoublyLinkedList::traverseBackward() const {
    if (tail == nullptr) {
        cout << "Playlist is empty." << endl;
        return;
    }

    Node* temp = tail;
    while (temp != nullptr) {
        cout << "[ID: " << temp->data.id << "] "
             << temp->data.title << " - " << temp->data.artist << endl;
        temp = temp->prev;
    }
}

// Advances current to the next song, or returns nullptr if empty or at tail.
Node* DoublyLinkedList::getNextSong() {
    if (head == nullptr) {
        return nullptr;
    }

    if (current == nullptr) {
        current = head;
        return current;
    }

    if (current->next != nullptr) {
        current = current->next;
        return current;
    }

    return nullptr;
}

// Moves current to the previous song, or returns nullptr if empty or at head.
Node* DoublyLinkedList::getPreviousSong() {
    if (tail == nullptr) {
        return nullptr;
    }

    if (current == nullptr) {
        current = tail;
        return current;
    }

    if (current->prev != nullptr) {
        current = current->prev;
        return current;
    }

    return nullptr;
}

// ============================================================================
// Utility & Accessor Functions
// ============================================================================

int DoublyLinkedList::getSize() const {
    return size;
}

bool DoublyLinkedList::isEmpty() const {
    if (head == nullptr) {
        return true;
    } else {
        return false;
    }
}

// Frees every node in the list and resets pointers and size.
void DoublyLinkedList::clear() {
    Node* temp = head;

    while (temp != nullptr) {
        Node* deleteNode = temp;
        temp = temp->next;
        delete deleteNode;
    }

    head = nullptr;
    tail = nullptr;
    current = nullptr;
    size = 0;
}

Node* DoublyLinkedList::getHead() const {
    return head;
}

Node* DoublyLinkedList::getCurrent() const {
    return current;
}

bool DoublyLinkedList::setCurrentById(int id) {
    Node* temp = searchById(id);
    if (temp == nullptr) {
        return false;
    }

    current = temp;
    return true;
}

// Returns the 1-based position of a song ID (used to restore deleted songs via Undo).
int DoublyLinkedList::getPositionById(int id) const {
    Node* temp = head;
    int position = 1;

    while (temp != nullptr) {
        if (temp->data.id == id) {
            return position;
        }
        temp = temp->next;
        position++;
    }

    return -1;
}

// Returns the next unused positive song ID.
int DoublyLinkedList::getNextAvailableId() const {
    int maxId = 0;
    Node* temp = head;

    while (temp != nullptr) {
        if (temp->data.id > maxId) {
            maxId = temp->data.id;
        }
        temp = temp->next;
    }

    return maxId + 1;
}
