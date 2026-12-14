#include "../CircularLinkedList.h"

#include <cassert>
#include <iostream>

using namespace std;

// Standalone pure-C++ test program for CircularLinkedList (no Qt dependencies).
// Tests empty list, single-node circular wrap-around, insertions, deletions,
// search, update, tail->next == head invariant, current-node deletion safety,
// and safe clear() with zero infinite loops.
int main() {
    CircularLinkedList circle;

    cout << "=== 1. Testing Empty Circular List Cases ===" << endl;
    assert(circle.isEmpty() == true);
    assert(circle.getSize() == 0);
    assert(circle.getHead() == nullptr);
    assert(circle.getTail() == nullptr);
    assert(circle.getCurrent() == nullptr);
    assert(circle.deleteAtFront() == false);
    assert(circle.deleteAtEnd() == false);
    assert(circle.deleteById(1) == false);
    assert(circle.searchById(1) == nullptr);
    assert(circle.updateSong(1, 2) == false);
    assert(circle.advanceToNext() == nullptr);
    assert(circle.insertAfter(1, 2) == false);
    assert(circle.insertAtPosition(1, 0) == false);
    assert(circle.insertAtPosition(1, 2) == false);
    circle.traverse();

    cout << endl << "=== 2. Testing Single-Node Circular Wrap-Around ===" << endl;
    assert(circle.insertAtEnd(10) == true);
    assert(circle.isEmpty() == false);
    assert(circle.getSize() == 1);
    assert(circle.getHead() == circle.getTail());
    assert(circle.getTail()->next == circle.getHead()); // Points to itself!
    assert(circle.getCurrent()->songId == 10);

    // Advancing on a 1-song circular list must wrap back to song 10 every time
    assert(circle.advanceToNext()->songId == 10);
    assert(circle.advanceToNext()->songId == 10);

    // Single-node deletions
    assert(circle.deleteAtFront() == true);
    assert(circle.isEmpty() == true);
    assert(circle.getHead() == nullptr);
    assert(circle.getTail() == nullptr);
    assert(circle.getCurrent() == nullptr);

    assert(circle.insertAtFront(11) == true);
    assert(circle.deleteAtEnd() == true);
    assert(circle.isEmpty() == true);

    assert(circle.insertAtPosition(12, 1) == true);
    assert(circle.deleteById(999) == false); // Non-matching single node
    assert(circle.deleteById(12) == true);
    assert(circle.isEmpty() == true);

    cout << endl << "=== 3. Testing Insertions & Circular Invariant (tail->next == head) ===" << endl;
    // Build circular order: 1 -> 2 -> 3 -> 4 -> 5 -> (back to 1)
    assert(circle.insertAtEnd(2) == true);
    assert(circle.insertAtFront(1) == true);
    assert(circle.insertAtEnd(5) == true);
    assert(circle.insertAtPosition(3, 3) == true);
    assert(circle.insertAfter(3, 4) == true);

    // Duplicate & invalid IDs rejected
    assert(circle.insertAtFront(1) == false);
    assert(circle.insertAtEnd(5) == false);
    assert(circle.insertAfter(2, 3) == false);
    assert(circle.insertAtPosition(4, 2) == false);
    assert(circle.insertAtEnd(0) == false);

    assert(circle.getSize() == 5);
    assert(circle.getHead()->songId == 1);
    assert(circle.getTail()->songId == 5);
    assert(circle.getTail()->next == circle.getHead());
    circle.traverse();

    cout << endl << "=== 4. Testing Full Circular Wrap-Around Traversal ===" << endl;
    assert(circle.setCurrentById(1) == true);
    int expectedWrap[10] = {2, 3, 4, 5, 1, 2, 3, 4, 5, 1};
    for (int i = 0; i < 10; i++) {
        CircularNode* nextNode = circle.advanceToNext();
        assert(nextNode != nullptr);
        assert(nextNode->songId == expectedWrap[i]);
    }

    cout << endl << "=== 5. Testing Search & Update ===" << endl;
    assert(circle.searchById(3) != nullptr);
    assert(circle.searchById(999) == nullptr);
    assert(circle.updateSong(3, 3) == true);
    assert(circle.updateSong(3, 30) == true);
    assert(circle.searchById(30) != nullptr);
    assert(circle.searchById(3) == nullptr);
    assert(circle.updateSong(30, 1) == false); // Duplicate ID rejected
    assert(circle.updateSong(30, 3) == true);  // Restore to 3

    cout << endl << "=== 6. Testing Deletions (Head, Middle, Tail & Current Safety) ===" << endl;
    // Delete current middle node (3): current should safely advance to 4
    assert(circle.setCurrentById(3) == true);
    assert(circle.deleteById(3) == true);
    assert(circle.getCurrent() != nullptr);
    assert(circle.getCurrent()->songId == 4);
    assert(circle.getTail()->next == circle.getHead());
    assert(circle.getSize() == 4);

    // Delete head while current == head (1): current moves to new head (2)
    assert(circle.setCurrentById(1) == true);
    assert(circle.deleteAtFront() == true);
    assert(circle.getHead()->songId == 2);
    assert(circle.getCurrent()->songId == 2);
    assert(circle.getTail()->next == circle.getHead());

    // Delete tail while current == tail (5): current moves safely to head (2)
    assert(circle.setCurrentById(5) == true);
    assert(circle.deleteAtEnd() == true);
    assert(circle.getTail()->songId == 4);
    assert(circle.getCurrent()->songId == 2);
    assert(circle.getTail()->next == circle.getHead());

    cout << endl << "=== 7. Testing Safe Clear (No Infinite Loop) ===" << endl;
    circle.clear();
    assert(circle.isEmpty() == true);
    assert(circle.getSize() == 0);
    assert(circle.getHead() == nullptr);
    assert(circle.getTail() == nullptr);
    assert(circle.getCurrent() == nullptr);

    cout << endl << "ALL CIRCULAR SINGLY LINKED LIST TESTS PASSED SUCCESSFULLY!" << endl;
    return 0;
}
