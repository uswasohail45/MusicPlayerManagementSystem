#include "../SinglyLinkedList.h"

#include <cassert>
#include <iostream>

using namespace std;

// Standalone pure-C++ test program for the simplified SinglyLinkedList.
int main() {
    SinglyLinkedList queue;

    cout << "=== 1. Empty & Single-Node Cases ===" << endl;
    assert(queue.isEmpty() == true);
    assert(queue.getSize() == 0);
    assert(queue.deleteRequestById(1) == false);
    Request processed;
    assert(queue.processFirstRequest(processed) == false);

    assert(queue.addRequest(Request(1, 10, "Song A", "Sara")) == true);
    assert(queue.getSize() == 1);
    assert(queue.deleteRequestById(1) == true);
    assert(queue.isEmpty() == true);

    queue.clear();

    cout << "=== 2. FIFO Order, Same Song Multiple Requesters & Search/Update ===" << endl;
    assert(queue.addRequest(Request(queue.getNextAvailableRequestId(), 10, "Song A", "Ayesha")) == true);
    assert(queue.addRequest(Request(queue.getNextAvailableRequestId(), 20, "Song B", "Bilal")) == true);
    assert(queue.addRequest(Request(queue.getNextAvailableRequestId(), 30, "Song C", "Hina")) == true);
    assert(queue.addRequest(Request(queue.getNextAvailableRequestId(), 10, "Song A", "Usman")) == true);
    assert(queue.addRequest(Request(2, 20, "Dup", "Dup")) == false);
    assert(queue.getSize() == 4);

    queue.displayRequests();

    // Process first request -> Song A (reqId 1), leaving B(2), C(3), A(4)
    assert(queue.processFirstRequest(processed) == true);
    assert(processed.requestId == 1 && processed.songId == 10);
    assert(queue.getHead()->data.requestId == 2);
    assert(queue.getSize() == 3);

    assert(queue.searchRequestByTitle("song c")->data.requestId == 3);
    assert(queue.updateRequest(3, 30, "Song C", "Hina Khan") == true);
    assert(queue.deleteRequestById(3) == true);
    assert(queue.getSize() == 2);

    cout << "=== 3. Playlist Rename & Delete Sync ===" << endl;
    queue.syncSongTitleBySongId(10, "Song A (Edited)");
    assert(queue.searchRequestById(4)->data.songTitle == "Song A (Edited)");
    assert(queue.deleteRequestsBySongId(20) == 1);
    assert(queue.getSize() == 1 && queue.getHead()->data.requestId == 4);

    queue.clear();
    assert(queue.isEmpty() == true);

    cout << "ALL SINGLY LINKED LIST TESTS PASSED SUCCESSFULLY!" << endl;
    return 0;
}
