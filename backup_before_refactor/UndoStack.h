#ifndef UNDOSTACK_H
#define UNDOSTACK_H

#include "Song.h"
#include <string>

// Simple integer constants representing undoable playlist modification types
const int UNDO_INSERT = 1; // Undo an insertion (Add, Import, Insert Front/End/After/Position)
const int UNDO_DELETE = 2; // Undo a deletion (restore deleted song at its original position)
const int UNDO_EDIT = 3;   // Undo an edit (restore previous song details)

// Stores all information needed to reverse one playlist modification cleanly.
struct UndoAction {
    int operationType;             // UNDO_INSERT, UNDO_DELETE, or UNDO_EDIT
    int songId;                    // Stable unique song ID of the affected song
    int originalPosition;          // 1-based position in the Doubly Linked List
    Song affectedSong;             // Inserted, deleted, or newly edited song record
    Song previousSong;             // Previous song data before an edit (used by UNDO_EDIT)
    std::string actionDescription; // Friendly label (e.g., "Insert at Front", "Delete Song")

    // Default constructor assigns all fields inside the constructor body
    UndoAction() {
        operationType = 0;
        songId = 0;
        originalPosition = 1;
        actionDescription = "";
    }

    // Parameterized constructor assigns all fields inside the constructor body
    UndoAction(int opType, int id, int position, Song affected,
               Song previous, std::string description) {
        operationType = opType;
        songId = id;
        originalPosition = position;
        affectedSong = affected;
        previousSong = previous;
        actionDescription = description;
    }
};

// A single node in the Undo Operations Linked Stack.
struct UndoNode {
    UndoAction data;
    UndoNode* next;

    // Simple constructor initializes next pointer to nullptr
    UndoNode(UndoAction action) {
        data = action;
        next = nullptr;
    }
};

// Manually implemented Linked Stack (LIFO) for Playlist Undo Operations.
// The most recent playlist change sits at top and is reversed first.
class UndoStack {
private:
    UndoNode* top; // Points to the most recent undoable playlist action
    int size;      // Total number of undo actions stored

public:
    // Constructor and Destructor
    UndoStack();
    ~UndoStack();

    // Standard LIFO Stack operations
    void push(UndoAction action);
    bool pop();
    bool peek(UndoAction& actionOut) const;
    bool isEmpty() const;
    void display() const;
    int getSize() const;
    void clear();

    // Read-only top pointer
    UndoNode* getTop() const;
};

#endif // UNDOSTACK_H
