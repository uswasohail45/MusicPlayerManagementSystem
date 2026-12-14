#include "../CircularLinkedList.h"
#include "../DoublyLinkedList.h"
#include "../HistoryStack.h"
#include "../UndoStack.h"

#include <cassert>
#include <iostream>

using namespace std;

// Helper performing the same peek -> reverse -> pop-on-success undo logic used by MainWindow.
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
        if (playlist.searchById(action.songId) != nullptr) {
            if (playlist.deleteById(action.songId)) {
                circle.deleteById(action.songId);
                reversed = true;
            }
        }
    } else if (action.operationType == UNDO_DELETE) {
        // Guard against duplicate ID conflicts without popping the record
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
        if (playlist.searchById(action.songId) != nullptr) {
            if (playlist.updateSong(action.songId,
                                    action.previousSong.title,
                                    action.previousSong.artist,
                                    action.previousSong.filePath,
                                    action.previousSong.durationMs)) {
                circle.updateSong(action.songId, action.songId);
                reversed = true;
            }
        }
    }

    if (reversed) {
        undoStack.pop();
    }
    return reversed;
}

// Standalone pure-C++ test suite for HistoryStack and UndoStack (no Qt dependencies).
int main() {
    cout << "=== 1. Testing Empty & Single-Node HistoryStack ===" << endl;
    HistoryStack history;
    HistoryRecord topRecord;
    assert(history.isEmpty() == true);
    assert(history.getSize() == 0);
    assert(history.peek(topRecord) == false);
    assert(history.pop() == false);
    history.display();

    history.push(HistoryRecord(1, "Song A", "Artist 1", 180000, "2026-11-26", "10:00:00 PM"));
    assert(history.isEmpty() == false);
    assert(history.getSize() == 1);
    assert(history.peek(topRecord) == true);
    assert(topRecord.songId == 1);
    assert(history.pop() == true);
    assert(history.isEmpty() == true);

    cout << endl << "=== 2. Testing LIFO Playback History Order & Non-Destructive Display ===" << endl;
    history.push(HistoryRecord(1, "Track One", "Aurora", 180000, "2026-11-26", "10:01:00 PM"));
    history.push(HistoryRecord(2, "Track Two", "Orion", 200000, "2026-11-26", "10:04:00 PM"));
    history.push(HistoryRecord(1, "Track One", "Aurora", 180000, "2026-11-26", "10:07:30 PM")); // Replayed
    assert(history.getSize() == 3);

    // Non-destructive display must leave all 3 records intact in LIFO order
    history.display();
    assert(history.getSize() == 3);
    assert(history.getTop()->data.songId == 1);
    assert(history.getTop()->data.playedTime == "10:07:30 PM");
    assert(history.getTop()->next->data.songId == 2);
    assert(history.getTop()->next->next->data.songId == 1);

    history.clear();
    assert(history.isEmpty() == true);
    assert(history.getSize() == 0);

    cout << endl << "=== 3. Testing Empty & Single-Node UndoStack ===" << endl;
    UndoStack undoStack;
    UndoAction peeked;
    assert(undoStack.isEmpty() == true);
    assert(undoStack.getSize() == 0);
    assert(undoStack.peek(peeked) == false);
    assert(undoStack.pop() == false);
    undoStack.display();

    cout << endl << "=== 4. Testing Undo for Insert, Edit, Delete (First/Middle/Last) & Consecutive Undos ===" << endl;
    DoublyLinkedList playlist;
    CircularLinkedList circle;

    // Step A: Insert Song 1 at end
    Song s1(1, "First Song", "Artist A", "a.mp3", 120000);
    assert(playlist.insertAtEnd(s1) == true);
    assert(circle.insertAtEnd(s1.id) == true);
    undoStack.push(UndoAction(UNDO_INSERT, s1.id, 1, s1, Song(), "Insert at End"));

    // Step B: Insert Song 2 at end
    Song s2(2, "Second Song", "Artist B", "b.mp3", 150000);
    assert(playlist.insertAtEnd(s2) == true);
    assert(circle.insertAtEnd(s2.id) == true);
    undoStack.push(UndoAction(UNDO_INSERT, s2.id, 2, s2, Song(), "Insert at End"));

    // Step C: Insert Song 3 at front -> order is now [3, 1, 2]
    Song s3(3, "Front Song", "Artist C", "c.mp3", 140000);
    assert(playlist.insertAtFront(s3) == true);
    assert(circle.insertAtFront(s3.id) == true);
    undoStack.push(UndoAction(UNDO_INSERT, s3.id, 1, s3, Song(), "Insert at Front"));

    // Step D: Edit Song 1
    Song beforeEdit = playlist.searchById(1)->data;
    Song afterEdit(1, "First Song (Edited)", "Artist A+", "a2.mp3", 125000);
    assert(playlist.updateSong(1, afterEdit.title, afterEdit.artist, afterEdit.filePath, afterEdit.durationMs) == true);
    undoStack.push(UndoAction(UNDO_EDIT, 1, playlist.getPositionById(1), afterEdit, beforeEdit, "Edit Song"));

    // Step E: Delete middle song (Song 1 at pos 2) -> order is now [3, 2]
    int posOf1 = playlist.getPositionById(1);
    assert(posOf1 == 2);
    Song deletedMiddle = playlist.searchById(1)->data;
    assert(playlist.deleteById(1) == true);
    assert(circle.deleteById(1) == true);
    undoStack.push(UndoAction(UNDO_DELETE, 1, posOf1, deletedMiddle, Song(), "Delete Song"));

    // Step F: Delete first song (Song 3 at pos 1) -> order is now [2]
    int posOf3 = playlist.getPositionById(3);
    assert(posOf3 == 1);
    Song deletedFirst = playlist.searchById(3)->data;
    assert(playlist.deleteById(3) == true);
    assert(circle.deleteById(3) == true);
    undoStack.push(UndoAction(UNDO_DELETE, 3, posOf3, deletedFirst, Song(), "Delete Song"));

    // Step G: Delete last remaining song (Song 2 at pos 1) -> list is empty
    int posOf2 = playlist.getPositionById(2);
    assert(posOf2 == 1);
    Song deletedLast = playlist.searchById(2)->data;
    assert(playlist.deleteById(2) == true);
    assert(circle.deleteById(2) == true);
    undoStack.push(UndoAction(UNDO_DELETE, 2, posOf2, deletedLast, Song(), "Delete Song"));
    assert(playlist.isEmpty() == true);
    assert(circle.isEmpty() == true);
    assert(undoStack.getSize() == 7);

    undoStack.display();

    // Now perform 7 CONSECUTIVE undo operations and verify exact restoration at every step!
    // Undo G: restore Song 2 -> [2]
    assert(applyUndo(playlist, circle, undoStack) == true);
    assert(playlist.getSize() == 1 && playlist.getHead()->data.id == 2);
    assert(circle.getSize() == 1 && circle.getTail()->next == circle.getHead());

    // Undo F: restore Song 3 at pos 1 -> [3, 2]
    assert(applyUndo(playlist, circle, undoStack) == true);
    assert(playlist.getSize() == 2);
    assert(playlist.getHead()->data.id == 3 && playlist.getTail()->data.id == 2);

    // Undo E: restore Song 1 at original middle position 2 -> [3, 1, 2]
    assert(applyUndo(playlist, circle, undoStack) == true);
    assert(playlist.getSize() == 3);
    assert(playlist.getPositionById(3) == 1);
    assert(playlist.getPositionById(1) == 2);
    assert(playlist.getPositionById(2) == 3);
    assert(playlist.searchById(1)->data.title == "First Song (Edited)");
    assert(circle.getTail()->next == circle.getHead());

    // Undo D: revert edit on Song 1 -> title back to "First Song"
    assert(applyUndo(playlist, circle, undoStack) == true);
    assert(playlist.searchById(1)->data.title == "First Song");
    assert(playlist.searchById(1)->data.artist == "Artist A");

    // Undo C: remove front-inserted Song 3 -> [1, 2]
    assert(applyUndo(playlist, circle, undoStack) == true);
    assert(playlist.getSize() == 2 && playlist.getHead()->data.id == 1);

    // Undo B: remove Song 2 -> [1]
    assert(applyUndo(playlist, circle, undoStack) == true);
    assert(playlist.getSize() == 1 && playlist.getHead()->data.id == 1);

    // Undo A: remove Song 1 -> []
    assert(applyUndo(playlist, circle, undoStack) == true);
    assert(playlist.isEmpty() == true && circle.isEmpty() == true);
    assert(undoStack.isEmpty() == true);

    cout << endl << "=== 5. Testing Duplicate ID Conflict Safety (Record Not Discarded) ===" << endl;
    assert(playlist.insertAtEnd(Song(50, "Existing 50", "Artist", "", 1000)) == true);
    undoStack.push(UndoAction(UNDO_DELETE, 50, 1, Song(50, "Conflict 50", "Artist", "", 1000), Song(), "Delete Song"));
    assert(applyUndo(playlist, circle, undoStack) == false);
    assert(undoStack.getSize() == 1); // Record safely preserved!

    undoStack.clear();
    assert(undoStack.isEmpty() == true);

    cout << endl << "ALL HISTORY STACK & UNDO STACK TESTS PASSED SUCCESSFULLY!" << endl;
    return 0;
}
