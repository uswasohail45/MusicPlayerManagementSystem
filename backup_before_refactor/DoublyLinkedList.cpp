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

// Frees all dynamically allocated nodes when the playlist object is destroyed.
DoublyLinkedList::~DoublyLinkedList() {
    clear();
}

// ============================================================================
// Private Helper
// ============================================================================

// Converts uppercase ASCII letters (A-Z) to lowercase (a-z) using a simple loop.
string DoublyLinkedList::toLowerText(const string& text) const {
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
// Insertion Operations
// ============================================================================

// Inserts a new song at the beginning (front) of the Doubly Linked List.
bool DoublyLinkedList::insertAtFront(Song song) {
    // Reject invalid song IDs
    if (song.id <= 0) {
        return false;
    }

    // Reject duplicate song IDs
    if (searchById(song.id) != nullptr) {
        return false;
    }

    // Allocate a new node dynamically
    Node* newNode = new Node(song);

    // Case 1: The list is currently empty
    if (head == nullptr) {
        head = newNode;
        tail = newNode;
        current = newNode; // First song automatically becomes the current song
    }
    // Case 2: The list already has at least one node
    else {
        newNode->next = head; // New node points forward to the old head
        head->prev = newNode; // Old head points backward to the new node
        head = newNode;       // Move head pointer to the new first node
    }

    size++;
    return true;
}

// Inserts a new song at the end (tail) of the Doubly Linked List.
bool DoublyLinkedList::insertAtEnd(Song song) {
    // Reject invalid song IDs
    if (song.id <= 0) {
        return false;
    }

    // Reject duplicate song IDs
    if (searchById(song.id) != nullptr) {
        return false;
    }

    // Allocate a new node dynamically
    Node* newNode = new Node(song);

    // Case 1: The list is currently empty
    if (head == nullptr) {
        head = newNode;
        tail = newNode;
        current = newNode;
    }
    // Case 2: The list already has at least one node
    else {
        tail->next = newNode; // Old tail points forward to the new node
        newNode->prev = tail; // New node points backward to the old tail
        tail = newNode;       // Move tail pointer to the new last node
    }

    size++;
    return true;
}

// Inserts a new song at a specific 1-based position (1 = front, size + 1 = end).
bool DoublyLinkedList::insertAtPosition(Song song, int position) {
    // Validate that position is within the allowed range [1, size + 1]
    if (position < 1 || position > size + 1) {
        return false;
    }

    // Reject invalid song IDs
    if (song.id <= 0) {
        return false;
    }

    // Reject duplicate song IDs
    if (searchById(song.id) != nullptr) {
        return false;
    }

    // Case 1: Insert at the very beginning
    if (position == 1) {
        return insertAtFront(song);
    }

    // Case 2: Insert at the very end
    if (position == size + 1) {
        return insertAtEnd(song);
    }

    // Case 3: Insert in the middle of the list
    // Walk temp to the node right before the target position (position - 1)
    Node* temp = head;
    int currentPos = 1;
    while (temp != nullptr && currentPos < position - 1) {
        temp = temp->next;
        currentPos++;
    }

    // Create the new node and link it between temp and nextNode
    Node* newNode = new Node(song);
    Node* nextNode = temp->next;

    newNode->next = nextNode; // New node points forward to nextNode
    newNode->prev = temp;     // New node points backward to temp
    temp->next = newNode;     // temp points forward to newNode
    nextNode->prev = newNode; // nextNode points backward to newNode

    size++;
    return true;
}

// Inserts a new song immediately after the node with the given targetId.
bool DoublyLinkedList::insertAfter(int targetId, Song song) {
    // Reject invalid song IDs
    if (song.id <= 0) {
        return false;
    }

    // Reject duplicate song IDs
    if (searchById(song.id) != nullptr) {
        return false;
    }

    // Find the node we want to insert after
    Node* temp = searchById(targetId);
    if (temp == nullptr) {
        return false; // Target song was not found
    }

    // If the target node is the last node, inserting after it is insertAtEnd
    if (temp == tail) {
        return insertAtEnd(song);
    }

    // Otherwise, link the new node between temp and nextNode
    Node* newNode = new Node(song);
    Node* nextNode = temp->next;

    newNode->next = nextNode; // New node points forward to nextNode
    newNode->prev = temp;     // New node points backward to temp
    temp->next = newNode;     // temp points forward to newNode
    nextNode->prev = newNode; // nextNode points backward to newNode

    size++;
    return true;
}

// ============================================================================
// Deletion Operations
// ============================================================================

// Deletes the first song node from the Doubly Linked List.
bool DoublyLinkedList::deleteAtFront() {
    // Case 1: Empty list — nothing to delete
    if (head == nullptr) {
        return false;
    }

    Node* deleteNode = head;

    // Case 2: Only one node exists in the list
    if (head == tail) {
        head = nullptr;
        tail = nullptr;
        current = nullptr;
    }
    // Case 3: More than one node exists
    else {
        head = head->next;    // Advance head to the second node
        head->prev = nullptr; // New head has no previous node

        // If current pointed to the deleted node, move it safely to the new head
        if (current == deleteNode) {
            current = head;
        }
    }

    delete deleteNode; // Free the removed node's memory
    size--;
    return true;
}

// Deletes the last song node from the Doubly Linked List.
bool DoublyLinkedList::deleteAtEnd() {
    // Case 1: Empty list — nothing to delete
    if (tail == nullptr) {
        return false;
    }

    Node* deleteNode = tail;

    // Case 2: Only one node exists in the list
    if (head == tail) {
        head = nullptr;
        tail = nullptr;
        current = nullptr;
    }
    // Case 3: More than one node exists
    else {
        tail = tail->prev;    // Move tail backward to the second-to-last node
        tail->next = nullptr; // New tail has no next node

        // If current pointed to the deleted node, move it safely to the new tail
        if (current == deleteNode) {
            current = tail;
        }
    }

    delete deleteNode; // Free the removed node's memory
    size--;
    return true;
}

// Deletes the song node matching the given ID.
bool DoublyLinkedList::deleteById(int id) {
    // Case 1: Empty list
    if (head == nullptr) {
        return false;
    }

    // Search for the node to delete
    Node* deleteNode = searchById(id);
    if (deleteNode == nullptr) {
        return false; // Song ID not found
    }

    // Case 2: The node to delete is the first node
    if (deleteNode == head) {
        return deleteAtFront();
    }

    // Case 3: The node to delete is the last node
    if (deleteNode == tail) {
        return deleteAtEnd();
    }

    // Case 4: The node to delete is in the middle of the list
    // Safely move current if it points to the node being deleted
    if (current == deleteNode) {
        current = deleteNode->next;
    }

    // Bypass deleteNode by connecting its previous node directly to its next node
    Node* prevNode = deleteNode->prev;
    Node* nextNode = deleteNode->next;
    prevNode->next = nextNode;
    nextNode->prev = prevNode;

    delete deleteNode; // Free memory
    size--;
    return true;
}

// ============================================================================
// Search & Update Operations
// ============================================================================

// Searches the list from head to tail for a song with the matching ID.
Node* DoublyLinkedList::searchById(int id) const {
    Node* temp = head;

    while (temp != nullptr) {
        if (temp->data.id == id) {
            return temp; // Match found
        }
        temp = temp->next; // Move to the next node
    }

    return nullptr; // Not found
}

// Searches the list from head to tail for a song whose title contains the query
// (case-insensitive). Returns the first matching node, or nullptr if not found.
Node* DoublyLinkedList::searchByTitle(const string& title) const {
    if (title.empty()) {
        return nullptr;
    }

    string targetLower = toLowerText(title);
    Node* temp = head;

    while (temp != nullptr) {
        string songTitleLower = toLowerText(temp->data.title);
        if (songTitleLower.find(targetLower) != string::npos) {
            return temp; // Match found
        }
        temp = temp->next;
    }

    return nullptr; // Not found
}

// Updates the details of an existing song found by its unique ID.
bool DoublyLinkedList::updateSong(int id, const string& newTitle,
                                  const string& newArtist,
                                  const string& newFilePath,
                                  long long newDurationMs) {
    Node* temp = searchById(id);
    if (temp == nullptr) {
        return false; // Song not found
    }

    temp->data.title = newTitle;
    temp->data.artist = newArtist;
    temp->data.filePath = newFilePath;
    temp->data.durationMs = newDurationMs;
    return true;
}

// ============================================================================
// Traversal & Navigation Operations
// ============================================================================

// Traverses from head to tail using next pointers and prints each song.
void DoublyLinkedList::traverseForward() const {
    if (head == nullptr) {
        cout << "Playlist is empty." << endl;
        return;
    }

    Node* temp = head;
    while (temp != nullptr) {
        cout << "[ID: " << temp->data.id << "] "
             << temp->data.title << " - " << temp->data.artist << endl;
        temp = temp->next; // Move forward
    }
}

// Traverses from tail to head using prev pointers and prints each song.
void DoublyLinkedList::traverseBackward() const {
    if (tail == nullptr) {
        cout << "Playlist is empty." << endl;
        return;
    }

    Node* temp = tail;
    while (temp != nullptr) {
        cout << "[ID: " << temp->data.id << "] "
             << temp->data.title << " - " << temp->data.artist << endl;
        temp = temp->prev; // Move backward
    }
}

// Moves the current pointer forward to the next song in the list.
// Returns nullptr if the list is empty or already at the last song.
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

    return nullptr; // Already at the last song
}

// Moves the current pointer backward to the previous song in the list.
// Returns nullptr if the list is empty or already at the first song.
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

    return nullptr; // Already at the first song
}

// ============================================================================
// Utility & Getter Operations
// ============================================================================

// Returns the total number of songs in the playlist.
int DoublyLinkedList::getSize() const {
    return size;
}

// Returns true if the playlist has no songs, false otherwise.
bool DoublyLinkedList::isEmpty() const {
    if (head == nullptr) {
        return true;
    } else {
        return false;
    }
}

// Deletes all nodes in the list and resets all pointers and size.
void DoublyLinkedList::clear() {
    Node* temp = head;

    while (temp != nullptr) {
        Node* deleteNode = temp; // Keep pointer to the node we are about to free
        temp = temp->next;       // Move temp forward before deleting
        delete deleteNode;       // Free memory
    }

    head = nullptr;
    tail = nullptr;
    current = nullptr;
    size = 0;
}

// Returns a pointer to the first node (used by GUI to traverse and display rows).
Node* DoublyLinkedList::getHead() const {
    return head;
}

// Returns a pointer to the last node.
Node* DoublyLinkedList::getTail() const {
    return tail;
}

// Returns a pointer to the currently active song node.
Node* DoublyLinkedList::getCurrent() const {
    return current;
}

// Sets the current pointer to the song matching the given ID.
bool DoublyLinkedList::setCurrentById(int id) {
    Node* temp = searchById(id);
    if (temp == nullptr) {
        return false;
    }

    current = temp;
    return true;
}

// Returns the 1-based position of the song matching id, or -1 if not found.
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

// Generates the next unique song ID by scanning the list for the highest ID.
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

// Calculates total playlist duration in milliseconds by traversing all nodes.
long long DoublyLinkedList::getTotalDurationMs() const {
    long long totalMs = 0;
    Node* temp = head;

    while (temp != nullptr) {
        totalMs = totalMs + temp->data.durationMs;
        temp = temp->next;
    }

    return totalMs;
}
