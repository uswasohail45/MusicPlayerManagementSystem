#include "CircularLinkedList.h"
#include <iostream>
using namespace std;
CircularLinkedList::CircularLinkedList() {
    head = nullptr;
    tail = nullptr;
    current = nullptr;
    size = 0;
}
CircularLinkedList::~CircularLinkedList() {
    clear();
}
// Inserts songId at a 1-based position (1 = front, size + 1 = end).
bool CircularLinkedList::insertAtPosition(int songId, int position) {
    if (position < 1 || position > size + 1) {
        return false;
    }
    if (songId <= 0) {
        return false;
    }
    if (searchById(songId) != nullptr) {
        return false; // Reject duplicate song ID
    }
    CircularNode* newNode = new CircularNode(songId);
    // Case 1: Empty list — single node points to itself
    if (head == nullptr) {
        head = newNode;
        tail = newNode;
        current = newNode;
        tail->next = head;
    }
    // Case 2: Insert at front (position 1)
    else if (position == 1) {
        newNode->next = head;
        head = newNode;
        tail->next = head; // Reconnect tail to the new head
    }
    // Case 3: Insert at end (position size + 1)
    else if (position == size + 1) {
        tail->next = newNode;
        tail = newNode;
        tail->next = head; // New tail points back to head
    }
    // Case 4: Insert in the middle
    else {
        CircularNode* temp = head;
        int currentPos = 1;
        while (currentPos < position - 1) {
            temp = temp->next;
            currentPos++;
        }
        newNode->next = temp->next;
        temp->next = newNode;
    }

    size++;
    return true;
}
// Deletes the node matching songId (handles empty, single-node, head, tail, middle).
bool CircularLinkedList::deleteById(int songId) {
    if (head == nullptr) {
        return false;
    }

    // Case 1: Single-node list
    if (head == tail) {
        if (head->songId != songId) {
            return false;
        }
        delete head;
        head = nullptr;
        tail = nullptr;
        current = nullptr;
        size = 0;
        return true;
    }

    // Case 2: Deleting head (first node)
    if (head->songId == songId) {
        CircularNode* deleteNode = head;
        head = head->next;
        tail->next = head; // Keep the circle closed

        if (current == deleteNode) {
            current = head;
        }

        delete deleteNode;
        size--;
        return true;
    }

    // Case 3: Search remaining nodes (middle or tail), stopping at head
    CircularNode* prev = head;
    CircularNode* temp = head->next;

    while (temp != head) {
        if (temp->songId == songId) {
            CircularNode* deleteNode = temp;

            if (deleteNode == tail) {
                tail = prev;
                tail->next = head; // New tail points back to head
                if (current == deleteNode) {
                    current = head;
                }
            } else {
                prev->next = deleteNode->next; // Bypass middle node
                if (current == deleteNode) {
                    current = deleteNode->next;
                }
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

// ============================================================================
// Search, Update, Traversal & Circular Advancement
// ============================================================================

// Uses a do-while loop so every node is checked once without an infinite loop.
CircularNode* CircularLinkedList::searchById(int songId) const {
    if (head == nullptr) {
        return nullptr;
    }

    CircularNode* temp = head;
    do {
        if (temp->songId == songId) {
            return temp;
        }
        temp = temp->next;
    } while (temp != head);

    return nullptr;
}

bool CircularLinkedList::updateSong(int oldSongId, int newSongId) {
    if (oldSongId <= 0 || newSongId <= 0) {
        return false;
    }

    CircularNode* temp = searchById(oldSongId);
    if (temp == nullptr) {
        return false;
    }

    if (oldSongId == newSongId) {
        return true;
    }

    if (searchById(newSongId) != nullptr) {
        return false;
    }

    temp->songId = newSongId;
    return true;
}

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

// Moves current to current->next. Because tail->next == head, advancing past
// the last song automatically wraps back to the first song (and 1 song loops to itself).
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
// Utility & Accessor Functions
// ============================================================================

bool CircularLinkedList::isEmpty() const {
    if (head == nullptr) {
        return true;
    } else {
        return false;
    }
}

int CircularLinkedList::getSize() const {
    return size;
}

// Breaks tail->next = nullptr first so deleting nodes cannot enter an infinite loop.
void CircularLinkedList::clear() {
    if (head == nullptr) {
        return;
    }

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

CircularNode* CircularLinkedList::getCurrent() const {
    return current;
}

bool CircularLinkedList::setCurrentById(int songId) {
    CircularNode* temp = searchById(songId);
    if (temp == nullptr) {
        return false;
    }

    current = temp;
    return true;
}
