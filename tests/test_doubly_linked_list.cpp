#include "../DoublyLinkedList.h"

#include <cassert>
#include <iostream>

using namespace std;

// Standalone pure-C++ test program for the simplified DoublyLinkedList.
int main() {
    DoublyLinkedList list;

    cout << "=== 1. Empty List Cases ===" << endl;
    assert(list.isEmpty() == true);
    assert(list.getSize() == 0);
    assert(list.getHead() == nullptr);
    assert(list.getCurrent() == nullptr);
    assert(list.deleteById(1) == false);
    assert(list.searchById(1) == nullptr);
    assert(list.searchByTitle("Anything") == nullptr);
    assert(list.updateSong(1, "A", "B", "", 1000) == false);
    assert(list.getNextSong() == nullptr);
    assert(list.getPreviousSong() == nullptr);
    assert(list.insertAtPosition(Song(1, "Invalid", "Artist", "", 1000), 0) == false);
    assert(list.insertAtPosition(Song(1, "Invalid", "Artist", "", 1000), 2) == false);

    cout << "=== 2. Single-Node Cases ===" << endl;
    assert(list.insertAtPosition(Song(1, "Solo", "Artist A", "solo.mp3", 180000), 1) == true);
    assert(list.getSize() == 1);
    assert(list.getCurrent() == list.getHead());
    assert(list.getNextSong() == nullptr);
    assert(list.getPreviousSong() == nullptr);
    assert(list.deleteById(1) == true);
    assert(list.isEmpty() == true);
    assert(list.getCurrent() == nullptr);

    cout << "=== 3. Insert at Front, End, Middle & Duplicate ID Check ===" << endl;
    // Build order: [10] -> [20] -> [30] -> [40]
    assert(list.insertAtPosition(Song(20, "Midnight Echo", "Luna", "m.mp3", 200000), 1) == true);
    assert(list.insertAtPosition(Song(10, "Neon Sunrise", "Aurora", "n.mp3", 185000), 1) == true);
    assert(list.insertAtPosition(Song(40, "Starlight Fade", "Vega", "s.mp3", 240000), 3) == true);
    assert(list.insertAtPosition(Song(30, "Velvet Wave", "Orion", "v.mp3", 210000), 3) == true);

    assert(list.insertAtPosition(Song(10, "Dup", "Dup", "", 1000), 1) == false);
    assert(list.getSize() == 4);
    assert(list.getNextAvailableId() == 41);
    assert(list.getPositionById(30) == 3);

    cout << "=== 4. Forward/Backward Traversal, Search & Update ===" << endl;
    list.traverseForward();
    list.traverseBackward();

    assert(list.searchByTitle("velvet")->data.id == 30);
    assert(list.updateSong(30, "Velvet Wave (Remix)", "Orion", "v2.mp3", 220000) == true);
    assert(list.searchById(30)->data.title == "Velvet Wave (Remix)");

    cout << "=== 5. Next/Previous Navigation & Deleting Head, Middle, Tail ===" << endl;
    assert(list.setCurrentById(10) == true);
    assert(list.getPreviousSong() == nullptr);
    assert(list.getNextSong()->data.id == 20);
    assert(list.getNextSong()->data.id == 30);
    assert(list.getPreviousSong()->data.id == 20);

    // Delete current middle node (20) -> current moves safely to 30
    assert(list.deleteById(20) == true);
    assert(list.getCurrent()->data.id == 30);

    // Delete head (10) while current == head
    assert(list.setCurrentById(10) == true);
    assert(list.deleteById(10) == true);
    assert(list.getHead()->data.id == 30);
    assert(list.getCurrent()->data.id == 30);

    // Delete tail (40) while current == tail
    assert(list.setCurrentById(40) == true);
    assert(list.deleteById(40) == true);
    assert(list.getCurrent()->data.id == 30);
    assert(list.getSize() == 1);

    list.clear();
    assert(list.isEmpty() == true);

    cout << "ALL DOUBLY LINKED LIST TESTS PASSED SUCCESSFULLY!" << endl;
    return 0;
}
