#include "../DoublyLinkedList.h"

#include <cassert>
#include <iostream>

using namespace std;

// Standalone pure-C++ test program for DoublyLinkedList (no Qt dependencies).
// Tests empty-list, single-node, insertions, deletions, search, update,
// forward/backward traversal, duplicate IDs, and current-node deletion safety.
int main() {
    DoublyLinkedList list;

    cout << "=== 1. Testing Empty List Cases ===" << endl;
    assert(list.isEmpty() == true);
    assert(list.getSize() == 0);
    assert(list.getHead() == nullptr);
    assert(list.getTail() == nullptr);
    assert(list.getCurrent() == nullptr);
    assert(list.deleteAtFront() == false);
    assert(list.deleteAtEnd() == false);
    assert(list.deleteById(1) == false);
    assert(list.searchById(1) == nullptr);
    assert(list.searchByTitle("Anything") == nullptr);
    assert(list.updateSong(1, "A", "B", "", 1000) == false);
    assert(list.getNextSong() == nullptr);
    assert(list.getPreviousSong() == nullptr);
    assert(list.insertAfter(1, Song(2, "X", "Y", "", 1000)) == false);
    assert(list.insertAtPosition(Song(1, "Invalid", "Artist", "", 1000), 0) == false);
    assert(list.insertAtPosition(Song(1, "Invalid", "Artist", "", 1000), 2) == false);
    list.traverseForward();
    list.traverseBackward();

    cout << endl << "=== 2. Testing Single-Node Cases ===" << endl;
    assert(list.insertAtFront(Song(1, "Solo Track", "Artist A", "solo.mp3", 180000)) == true);
    assert(list.isEmpty() == false);
    assert(list.getSize() == 1);
    assert(list.getHead() == list.getTail());
    assert(list.getCurrent() == list.getHead());
    assert(list.getNextSong() == nullptr);     // Already at tail
    assert(list.getPreviousSong() == nullptr); // Already at head
    assert(list.deleteAtFront() == true);
    assert(list.isEmpty() == true);
    assert(list.getHead() == nullptr);
    assert(list.getTail() == nullptr);
    assert(list.getCurrent() == nullptr);

    assert(list.insertAtEnd(Song(1, "Solo End", "Artist A", "solo.mp3", 120000)) == true);
    assert(list.deleteAtEnd() == true);
    assert(list.isEmpty() == true);

    assert(list.insertAtPosition(Song(1, "Solo Pos", "Artist A", "solo.mp3", 90000), 1) == true);
    assert(list.deleteById(1) == true);
    assert(list.isEmpty() == true);

    cout << endl << "=== 3. Testing Insertions & Duplicate ID Rejection ===" << endl;
    // Build order: [10] -> [20] -> [30] -> [40] -> [50]
    assert(list.insertAtEnd(Song(20, "Midnight Echo", "Luna", "midnight.mp3", 200000)) == true);
    assert(list.insertAtFront(Song(10, "Neon Sunrise", "Aurora", "neon.mp3", 185000)) == true);
    assert(list.insertAtEnd(Song(50, "Starlight Fade", "Vega", "starlight.mp3", 240000)) == true);
    assert(list.insertAtPosition(Song(30, "Velvet Wave", "Orion", "velvet.mp3", 210000), 3) == true);
    assert(list.insertAfter(30, Song(40, "Purple Drift", "Nova", "purple.mp3", 195000)) == true);

    // Duplicate IDs must be rejected
    assert(list.insertAtFront(Song(10, "Dup", "Dup", "", 1000)) == false);
    assert(list.insertAtEnd(Song(30, "Dup", "Dup", "", 1000)) == false);
    assert(list.insertAtPosition(Song(40, "Dup", "Dup", "", 1000), 2) == false);
    assert(list.insertAfter(10, Song(50, "Dup", "Dup", "", 1000)) == false);
    assert(list.getSize() == 5);
    assert(list.getNextAvailableId() == 51);
    assert(list.getTotalDurationMs() == 1030000);

    cout << endl << "=== 4. Testing Forward & Backward Traversal ===" << endl;
    cout << "Forward (head -> tail):" << endl;
    list.traverseForward();
    cout << "Backward (tail -> head):" << endl;
    list.traverseBackward();

    // Verify exact forward and backward pointer chain integrity
    int expectedForward[5] = {10, 20, 30, 40, 50};
    Node* temp = list.getHead();
    for (int i = 0; i < 5; i++) {
        assert(temp != nullptr);
        assert(temp->data.id == expectedForward[i]);
        temp = temp->next;
    }
    assert(temp == nullptr);

    temp = list.getTail();
    for (int i = 4; i >= 0; i--) {
        assert(temp != nullptr);
        assert(temp->data.id == expectedForward[i]);
        temp = temp->prev;
    }
    assert(temp == nullptr);

    cout << endl << "=== 5. Testing Search & Update ===" << endl;
    Node* foundById = list.searchById(30);
    assert(foundById != nullptr);
    assert(foundById->data.title == "Velvet Wave");
    assert(list.searchById(999) == nullptr);

    Node* foundByTitle = list.searchByTitle("purple"); // Case-insensitive partial match
    assert(foundByTitle != nullptr);
    assert(foundByTitle->data.id == 40);
    assert(list.searchByTitle("NotInList") == nullptr);

    assert(list.updateSong(30, "Velvet Wave (Remix)", "Orion", "velvet_remix.mp3", 225000) == true);
    assert(list.searchById(30)->data.title == "Velvet Wave (Remix)");
    assert(list.searchById(30)->data.durationMs == 225000);
    assert(list.updateSong(999, "No", "No", "", 0) == false);

    cout << endl << "=== 6. Testing Bidirectional Navigation & Current-Node Deletion ===" << endl;
    assert(list.setCurrentById(10) == true);
    assert(list.getPreviousSong() == nullptr);     // At head
    assert(list.getNextSong()->data.id == 20);     // 10 -> 20
    assert(list.getNextSong()->data.id == 30);     // 20 -> 30
    assert(list.getPreviousSong()->data.id == 20); // 30 -> 20

    // Delete the current middle node (20): current should safely move to 30
    assert(list.deleteById(20) == true);
    assert(list.getCurrent() != nullptr);
    assert(list.getCurrent()->data.id == 30);
    assert(list.getSize() == 4);

    // Delete head while current == head (10): current should move to new head (30)
    assert(list.setCurrentById(10) == true);
    assert(list.deleteAtFront() == true);
    assert(list.getHead()->data.id == 30);
    assert(list.getCurrent()->data.id == 30);

    // Delete tail while current == tail (50): current should move to new tail (40)
    assert(list.setCurrentById(50) == true);
    assert(list.deleteAtEnd() == true);
    assert(list.getTail()->data.id == 40);
    assert(list.getCurrent()->data.id == 40);

    cout << endl << "=== 7. Testing Clear ===" << endl;
    list.clear();
    assert(list.isEmpty() == true);
    assert(list.getSize() == 0);
    assert(list.getHead() == nullptr);
    assert(list.getTail() == nullptr);
    assert(list.getCurrent() == nullptr);

    cout << endl << "ALL DOUBLY LINKED LIST TESTS PASSED SUCCESSFULLY!" << endl;
    return 0;
}
