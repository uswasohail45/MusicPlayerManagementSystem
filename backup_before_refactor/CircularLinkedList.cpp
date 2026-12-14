#include "CircularLinkedList.h"

#include <iostream>

using namespace std;

// ============================================================================
// Constructor & Destructor
// ============================================================================

// Initializes an empty Circular Singly Linked List with all pointers set to nullptr.
CircularLinkedList::CircularLinkedList() {
    head = nullptr;
    tail = nullptr;
    current = nullptr;
    size = 0;
}

// Frees all dynamically allocated circular nodes without entering an infinite loop.
CircularLinkedList::~CircularLinkedList() {
    clear();
}

// ============================================================================
// Insertion Operations (Always Maintain tail->next = head)
// ============================================================================

// Inserts a new song ID at the beginning (head) of the Circular Linked List.
bool CircularLinkedList::insertAtFront(int songId) {
    // Reject invalid song IDs
    if (songId <= 0) {
        return false;
    }

    // Reject duplicate song IDs
    if (searchById(songId) != nullptr) {
        return false;
    }

    CircularNode* newNode = new CircularNode(songId);

    // Case 1: The circular list is currently empty
    if (head == nullptr) {
        head = newNode;
        tail = newNode;
        current = newNode;
        tail->next = head; // Single node points to itself to form a circle
    }
    // Case 2: The circular list already has at least one node
    else {
        newNode->next = head; // New node points forward to the old head
        head = newNode;       // Move head pointer to the new first node
        tail->next = head;    // Keep the circle closed: tail must point to new head
    }

    size++;
    return true;
}

// Inserts a new song ID at the end (tail) of the Circular Linked List.
bool CircularLinkedList::insertAtEnd(int songId) {
    // Reject invalid song IDs
    if (songId <= 0) {
        return false;
    }

    // Reject duplicate song IDs
    if (searchById(songId) != nullptr) {
        return false;
    }

    CircularNode* newNode = new CircularNode(songId);

    // Case 1: The circular list is currently empty
    if (head == nullptr) {
        head = newNode;
        tail = newNode;
        current = newNode;
        tail->next = head; // Single node points back to itself
    }
    // Case 2: The circular list already has at least one node
    else {
        tail->next = newNode; // Old tail points forward to the new node
        tail = newNode;       // Move tail pointer to the new last node
        tail->next = head;    // Keep the circle closed: new tail points back to head
    }

    size++;
    return true;
}

// Inserts a new song ID immediately after the node holding targetSongId.
bool CircularLinkedList::insertAfter(int targetSongId, int newSongId) {
    // Reject invalid song IDs
    if (newSongId <= 0) {
        return false;
    }

    // Reject duplicate song IDs
    if (searchById(newSongId) != nullptr) {
        return false;
    }

    // Locate the target node
    CircularNode* temp = searchById(targetSongId);
    if (temp == nullptr) {
        return false; // Target song ID not found
    }

    // If inserting after tail, insertAtEnd updates tail and tail->next = head
    if (temp == tail) {
        return insertAtEnd(newSongId);
    }

    // Otherwise insert between temp and temp->next
    CircularNode* newNode = new CircularNode(newSongId);
    newNode->next = temp->next; // New node points to what came after temp
    temp->next = newNode;       // temp now points to the new node

    size++;
    return true;
}

// Inserts a new song ID at a 1-based position (1 = front, size + 1 = end)
// so the circular list stays in exact sync with the main playlist order.
bool CircularLinkedList::insertAtPosition(int songId, int position) {
    // Validate position range [1, size + 1]
    if (position < 1 || position > size + 1) {
        return false;
    }

    if (songId <= 0) {
        return false;
    }

    if (searchById(songId) != nullptr) {
        return false;
    }

    // Case 1: Insert at front
    if (position == 1) {
        return insertAtFront(songId);
    }

    // Case 2: Insert at end
    if (position == size + 1) {
        return insertAtEnd(songId);
    }

    // Case 3: Insert in the middle — walk temp to (position - 1)
    CircularNode* temp = head;
    int currentPos = 1;
    while (currentPos < position - 1) {
        temp = temp->next;
        currentPos++;
    }

    CircularNode* newNode = new CircularNode(songId);
    newNode->next = temp->next;
    temp->next = newNode;

    size++;
    return true;
}

// ============================================================================
// Deletion Operations (Always Maintain tail->next = head)
// ============================================================================

// Deletes the first node (head) from the Circular Linked List.
bool CircularLinkedList::deleteAtFront() {
    // Case 1: Empty list
    if (head == nullptr) {
        return false;
    }

    CircularNode* deleteNode = head;

    // Case 2: Single-node circular list (head == tail)
    if (head == tail) {
        head = nullptr;
        tail = nullptr;
        current = nullptr;
    }
    // Case 3: More than one node exists
    else {
        head = head->next; // Advance head to the second node
        tail->next = head; // Reconnect tail to the new head

        // Safely move current if it pointed to the deleted head
        if (current == deleteNode) {
            current = head;
        }
    }

    delete deleteNode; // Free memory
    size--;
    return true;
}

// Deletes the last node (tail) from the Circular Linked List.
bool CircularLinkedList::deleteAtEnd() {
    // Case 1: Empty list
    if (head == nullptr) {
        return false;
    }

    // Case 2: Single-node circular list
    if (head == tail) {
        CircularNode* deleteNode = head;
        head = nullptr;
        tail = nullptr;
        current = nullptr;
        delete deleteNode;
        size--;
        return true;
    }

    // Case 3: More than one node — walk temp to the node right before tail
    CircularNode* temp = head;
    while (temp->next != tail) {
        temp = temp->next;
    }

    CircularNode* deleteNode = tail;
    tail = temp;       // Move tail backward to the second-to-last node
    tail->next = head; // Keep the circle closed: new tail points back to head

    // Safely move current if it pointed to the deleted tail
    if (current == deleteNode) {
        current = head;
    }

    delete deleteNode; // Free memory
    size--;
    return true;
}

// Deletes the node matching the given songId from the Circular Linked List.
bool CircularLinkedList::deleteById(int songId) {
    // Case 1: Empty list
    if (head == nullptr) {
        return false;
    }

    // Case 2: The target node is head
    if (head->songId == songId) {
        return deleteAtFront();
    }

    // Case 3: Single-node list and head did not match
    if (head == tail) {
        return false;
    }

    // Case 4: Search remaining nodes starting after head, stopping when back at head
    CircularNode* prev = head;
    CircularNode* temp = head->next;

    while (temp != head) {
        if (temp->songId == songId) {
            // If target is tail, use deleteAtEnd so tail and tail->next stay valid
            if (temp == tail) {
                return deleteAtEnd();
            }

            // Otherwise target is a middle node
            CircularNode* deleteNode = temp;

            // Safely advance current if it pointed to the deleted node
            if (current == deleteNode) {
                current = deleteNode->next;
            }

            prev->next = deleteNode->next; // Bypass deleteNode
            delete deleteNode;             // Free memory
            size--;
            return true;
        }

        prev = temp;
        temp = temp->next;
    }

    return false; // Song ID not found
}

// ============================================================================
// Search, Update, Traversal & Circular Advancement
// ============================================================================

// Searches the circular list using a do-while loop so it visits every node
// exactly once and stops cleanly when temp returns to head (no infinite loop).
CircularNode* CircularLinkedList::searchById(int songId) const {
    if (head == nullptr) {
        return nullptr;
    }

    CircularNode* temp = head;
    do {
        if (temp->songId == songId) {
            return temp; // Match found
        }
        temp = temp->next;
    } while (temp != head);

    return nullptr; // Completed full circle without finding songId
}

// Updates a stored song ID in the circular list (or confirms it exists if unchanged).
bool CircularLinkedList::updateSong(int oldSongId, int newSongId) {
    if (oldSongId <= 0 || newSongId <= 0) {
        return false;
    }

    CircularNode* temp = searchById(oldSongId);
    if (temp == nullptr) {
        return false; // Original song ID not found
    }

    // If the ID itself did not change (only title/artist changed in DoublyLinkedList)
    if (oldSongId == newSongId) {
        return true;
    }

    // Reject changing to an ID that already exists in another node
    if (searchById(newSongId) != nullptr) {
        return false;
    }

    temp->songId = newSongId;
    return true;
}

// Traverses the entire circular list once using a do-while loop and prints the loop.
void CircularLinkedList::traverse() const {
    if (head == nullptr) {
        cout << "Circular playlist is empty." << endl;
        return;
    }

    CircularNode* temp = head;
    do {
        cout << "[Song ID: " << temp->songId << "] -> ";
        temp = temp->next;
    } while (temp != head);

    cout << "(loops back to Song ID: " << head->songId << ")" << endl;
}

// Advances the current pointer to the next node in the circular list.
// Because tail->next == head, advancing past the last song automatically
// wraps around to the first song — and a single-node list wraps to itself!
CircularNode* CircularLinkedList::advanceToNext() {
    if (head == nullptr) {
        return nullptr;
    }

    if (current == nullptr) {
        current = head;
        return current;
    }

    current = current->next;
    return current;
}

// ============================================================================
// Utility & Getter Operations
// ============================================================================

// Returns true if the circular list has no nodes, false otherwise.
bool CircularLinkedList::isEmpty() const {
    if (head == nullptr) {
        return true;
    } else {
        return false;
    }
}

// Returns the number of nodes in the circular list.
int CircularLinkedList::getSize() const {
    return size;
}

// Safely deletes every node in the circular list without an infinite loop.
void CircularLinkedList::clear() {
    if (head == nullptr) {
        return;
    }

    // Break the circular link first so traversal terminates at nullptr
    tail->next = nullptr;

    CircularNode* temp = head;
    while (temp != nullptr) {
        CircularNode* deleteNode = temp;
        temp = temp->next;
        delete deleteNode;
    }

    head = nullptr;
    tail = nullptr;
    current = nullptr;
    size = 0;
}

// Returns the head node pointer.
CircularNode* CircularLinkedList::getHead() const {
    return head;
}

// Returns the tail node pointer.
CircularNode* CircularLinkedList::getTail() const {
    return tail;
}

// Returns the currently active circular node pointer.
CircularNode* CircularLinkedList::getCurrent() const {
    return current;
}

// Synchronizes the circular current pointer to match the given song ID.
bool CircularLinkedList::setCurrentById(int songId) {
    CircularNode* temp = searchById(songId);
    if (temp == nullptr) {
        return false;
    }

    current = temp;
    return true;
}
