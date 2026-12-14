#include "../CircularLinkedList.h"

#include <cassert>
#include <iostream>

using namespace std;

// Standalone pure-C++ test program for the simplified CircularLinkedList.
int main() {
    CircularLinkedList circle;

    cout << "=== 1. Empty & Single-Node Circular Wrap-Around ===" << endl;
    assert(circle.isEmpty() == true);
    assert(circle.deleteById(1) == false);
    assert(circle.advanceToNext() == nullptr);

    assert(circle.insertAtPosition(10, 1) == true);
    assert(circle.getSize() == 1);
    assert(circle.advanceToNext()->songId == 10); // Wraps to itself
    assert(circle.advanceToNext()->songId == 10);
    assert(circle.deleteById(10) == true);
    assert(circle.isEmpty() == true);

    cout << "=== 2. Front, End, Middle Insertions & Wrap-Around ===" << endl;
    // Build circular order: 1 -> 2 -> 3 -> 4 -> (back to 1)
    assert(circle.insertAtPosition(2, 1) == true);
    assert(circle.insertAtPosition(1, 1) == true);
    assert(circle.insertAtPosition(4, 3) == true);
    assert(circle.insertAtPosition(3, 3) == true);
    assert(circle.insertAtPosition(2, 1) == false); // Duplicate rejected
    assert(circle.getSize() == 4);
    circle.traverse();

    assert(circle.setCurrentById(1) == true);
    int expected[8] = {2, 3, 4, 1, 2, 3, 4, 1};
    for (int i = 0; i < 8; i++) {
        assert(circle.advanceToNext()->songId == expected[i]);
    }

    cout << "=== 3. Update & Head/Middle/Tail Deletions ===" << endl;
    assert(circle.updateSong(3, 30) == true);
    assert(circle.searchById(30) != nullptr);
    assert(circle.updateSong(30, 3) == true);

    // Delete current middle (3) -> current advances to 4
    assert(circle.setCurrentById(3) == true);
    assert(circle.deleteById(3) == true);
    assert(circle.getCurrent()->songId == 4);

    // Delete head (1) while current == head -> current moves to 2
    assert(circle.setCurrentById(1) == true);
    assert(circle.deleteById(1) == true);
    assert(circle.getCurrent()->songId == 2);

    // Delete tail (4) while current == tail -> current wraps to head (2)
    assert(circle.setCurrentById(4) == true);
    assert(circle.deleteById(4) == true);
    assert(circle.getCurrent()->songId == 2);
    assert(circle.getSize() == 1);

    circle.clear();
    assert(circle.isEmpty() == true);

    cout << "ALL CIRCULAR SINGLY LINKED LIST TESTS PASSED SUCCESSFULLY!" << endl;
    return 0;
}
