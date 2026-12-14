#include "UndoStack.h"

#include <iostream>

using namespace std;

// ============================================================================
// Constructor & Destructor
// ============================================================================

// Initializes an empty Undo Stack with top set to nullptr.
UndoStack::UndoStack() {
    top = nullptr;
    size = 0;
}

// Frees all dynamically allocated undo nodes when the stack is destroyed.
UndoStack::~UndoStack() {
    clear();
}

// ============================================================================
// LIFO Stack Operations
// ============================================================================

// Pushes a new undoable playlist action onto the top of the stack (LIFO).
void UndoStack::push(UndoAction action) {
    UndoNode* newNode = new UndoNode(action);

    // Link newNode to the previous top node, then move top to newNode
    newNode->next = top;
    top = newNode;
    size++;
}

// Removes the top undo action from the stack after it has been reversed.
// Returns false if the stack is empty.
bool UndoStack::pop() {
    // Case 1: Empty stack — nothing to pop
    if (top == nullptr) {
        return false;
    }

    // Save top node, move top to next node, then free memory
    UndoNode* deleteNode = top;
    top = top->next;
    delete deleteNode;
    size--;
    return true;
}

// Copies the most recent undo action into actionOut without removing it.
// Returns false if the stack is empty.
bool UndoStack::peek(UndoAction& actionOut) const {
    if (top == nullptr) {
        return false;
    }

    actionOut = top->data;
    return true;
}

// Returns true if the Undo Stack is empty, false otherwise.
bool UndoStack::isEmpty() const {
    if (top == nullptr) {
        return true;
    } else {
        return false;
    }
}

// Traverses from top to bottom without popping or modifying stack contents.
void UndoStack::display() const {
    if (top == nullptr) {
        cout << "Undo stack is empty." << endl;
        return;
    }

    UndoNode* temp = top;
    int step = 1;

    while (temp != nullptr) {
        cout << "#" << step << " [" << temp->data.actionDescription
             << "] Song ID: " << temp->data.songId
             << " (\"" << temp->data.affectedSong.title << "\")"
             << " at position " << temp->data.originalPosition << endl;
        temp = temp->next;
        step++;
    }
}

// Returns the number of undoable actions currently on the stack.
int UndoStack::getSize() const {
    return size;
}

// Deletes every node in the Undo Stack and resets top and size.
void UndoStack::clear() {
    UndoNode* temp = top;

    while (temp != nullptr) {
        UndoNode* deleteNode = temp;
        temp = temp->next;
        delete deleteNode;
    }

    top = nullptr;
    size = 0;
}

// Returns the top node pointer.
UndoNode* UndoStack::getTop() const {
    return top;
}
