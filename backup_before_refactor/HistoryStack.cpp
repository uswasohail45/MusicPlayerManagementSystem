#include "HistoryStack.h"

#include <iostream>

using namespace std;

// ============================================================================
// Constructor & Destructor
// ============================================================================

// Initializes an empty History Stack with top set to nullptr.
HistoryStack::HistoryStack() {
    top = nullptr;
    size = 0;
}

// Frees all dynamically allocated history nodes when the stack is destroyed.
HistoryStack::~HistoryStack() {
    clear();
}

// ============================================================================
// LIFO Stack Operations
// ============================================================================

// Pushes a new playback history record onto the top of the stack (LIFO).
void HistoryStack::push(HistoryRecord record) {
    HistoryNode* newNode = new HistoryNode(record);

    // Link newNode to the previous top node, then move top to newNode
    newNode->next = top;
    top = newNode;
    size++;
}

// Removes the top (most recent) history record from the stack.
// Returns false if the stack is empty.
bool HistoryStack::pop() {
    // Case 1: Empty stack — nothing to pop
    if (top == nullptr) {
        return false;
    }

    // Save current top node, advance top to the next node, then free memory
    HistoryNode* deleteNode = top;
    top = top->next;
    delete deleteNode;
    size--;
    return true;
}

// Copies the top history record into recordOut without removing it.
// Returns false if the stack is empty.
bool HistoryStack::peek(HistoryRecord& recordOut) const {
    if (top == nullptr) {
        return false;
    }

    recordOut = top->data;
    return true;
}

// Returns true if the History Stack has no records, false otherwise.
bool HistoryStack::isEmpty() const {
    if (top == nullptr) {
        return true;
    } else {
        return false;
    }
}

// Traverses from top to bottom without popping or modifying stack contents.
void HistoryStack::display() const {
    if (top == nullptr) {
        cout << "Playback history is empty." << endl;
        return;
    }

    HistoryNode* temp = top;
    int entryNumber = 1;

    while (temp != nullptr) {
        cout << "#" << entryNumber << " [Song ID: " << temp->data.songId << "] "
             << temp->data.songTitle << " - " << temp->data.artistName
             << " (" << temp->data.playedDate << " " << temp->data.playedTime << ")"
             << endl;
        temp = temp->next;
        entryNumber++;
    }
}

// Returns the total number of records currently in the History Stack.
int HistoryStack::getSize() const {
    return size;
}

// Deletes every node in the History Stack and resets top and size.
void HistoryStack::clear() {
    HistoryNode* temp = top;

    while (temp != nullptr) {
        HistoryNode* deleteNode = temp;
        temp = temp->next;
        delete deleteNode;
    }

    top = nullptr;
    size = 0;
}

// Returns the top node pointer so the GUI can traverse history without popping.
HistoryNode* HistoryStack::getTop() const {
    return top;
}
