#include "../CircularLinkedList.h"
#include "../DoublyLinkedList.h"
#include "../HistoryStack.h"
#include "../UndoStack.h"

#include <cassert>
#include <iostream>

using namespace std;

static bool applyUndo(DoublyLinkedList& playlist, CircularLinkedList& circle, UndoStack& undoStack) {
    if (undoStack.isEmpty()) {
        return false;
    }

    UndoAction action;
    if (!undoStack.peek(action)) {
        return false;
    }

    bool reversed = false;

    if (action.operationType == UNDO_INSERT) {
        if (playlist.deleteById(action.songId)) {
            circle.deleteById(action.songId);
            reversed = true;
        }
    } else if (action.operationType == UNDO_DELETE) {
        if (playlist.searchById(action.affectedSong.id) != nullptr) {
            return false;
        }
        int pos = action.originalPosition;
        if (pos < 1) {
            pos = 1;
        }
        if (pos > playlist.getSize() + 1) {
            pos = playlist.getSize() + 1;
        }
        if (playlist.insertAtPosition(action.affectedSong, pos)) {
            circle.insertAtPosition(action.affectedSong.id, pos);
            reversed = true;
        }
    } else if (action.operationType == UNDO_EDIT) {
        if (playlist.updateSong(action.songId,
                                action.previousSong.title,
                                action.previousSong.artist,
                                action.previousSong.filePath,
                                action.previousSong.durationMs)) {
            reversed = true;
        }
    }

    if (reversed) {
        undoStack.pop();
    }
    return reversed;
}

int main() {
    cout << "=== 1. HistoryStack LIFO Tests ===" << endl;
    HistoryStack history;
    HistoryRecord topRec;
    assert(history.isEmpty() == true);
    assert(history.peek(topRec) == false);
    assert(history.pop() == false);

    history.push(HistoryRecord(1, "Track One", "Aurora", 180000, "2026-11-26", "10:01:00 PM"));
    history.push(HistoryRecord(2, "Track Two", "Orion", 200000, "2026-11-26", "10:04:00 PM"));
    history.display();
    assert(history.getSize() == 2);
    assert(history.getTop()->data.songId == 2);
    history.clear();
    assert(history.isEmpty() == true);

    cout << "=== 2. UndoStack Consecutive Undo Tests ===" << endl;
    DoublyLinkedList playlist;
    CircularLinkedList circle;
    UndoStack undoStack;

    Song s1(1, "First", "A", "a.mp3", 120000);
    Song s2(2, "Second", "B", "b.mp3", 150000);
    Song s3(3, "Front", "C", "c.mp3", 140000);

    assert(playlist.insertAtPosition(s1, 1) && circle.insertAtPosition(1, 1));
    undoStack.push(UndoAction(UNDO_INSERT, 1, 1, s1, Song(), "Add Song"));

    assert(playlist.insertAtPosition(s2, 2) && circle.insertAtPosition(2, 2));
    undoStack.push(UndoAction(UNDO_INSERT, 2, 2, s2, Song(), "Add Song"));

    assert(playlist.insertAtPosition(s3, 1) && circle.insertAtPosition(3, 1));
    undoStack.push(UndoAction(UNDO_INSERT, 3, 1, s3, Song(), "Insert at Front"));

    Song edited(1, "First (Edited)", "A+", "a2.mp3", 125000);
    assert(playlist.updateSong(1, edited.title, edited.artist, edited.filePath, edited.durationMs));
    undoStack.push(UndoAction(UNDO_EDIT, 1, 2, edited, s1, "Edit Song"));

    int pos1 = playlist.getPositionById(1);
    assert(pos1 == 2);
    assert(playlist.deleteById(1) && circle.deleteById(1));
    undoStack.push(UndoAction(UNDO_DELETE, 1, pos1, edited, Song(), "Delete Song"));

    // Undo Delete -> restores ID 1 to exact position #2
    assert(applyUndo(playlist, circle, undoStack) == true);
    assert(playlist.getPositionById(1) == 2);
    assert(playlist.searchById(1)->data.title == "First (Edited)");

    // Undo Edit -> restores original title "First"
    assert(applyUndo(playlist, circle, undoStack) == true);
    assert(playlist.searchById(1)->data.title == "First");

    // Undo all 3 insertions
    assert(applyUndo(playlist, circle, undoStack) == true);
    assert(applyUndo(playlist, circle, undoStack) == true);
    assert(applyUndo(playlist, circle, undoStack) == true);
    assert(playlist.isEmpty() && circle.isEmpty() && undoStack.isEmpty());

    cout << "ALL HISTORY STACK & UNDO STACK TESTS PASSED SUCCESSFULLY!" << endl;
    return 0;
}
