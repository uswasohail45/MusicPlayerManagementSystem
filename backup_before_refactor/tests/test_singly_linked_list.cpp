#include "../SinglyLinkedList.h"

#include <cassert>
#include <iostream>

using namespace std;

// Standalone pure-C++ test program for SinglyLinkedList (no Qt dependencies).
// Tests empty-list cases, single-node cases, FIFO insertion & processing,
// duplicate request IDs, same song requested by multiple users, search,
// update, deletion, and playlist rename/delete synchronization.
int main() {
    SinglyLinkedList queue;

    cout << "=== 1. Testing Empty List Cases ===" << endl;
    assert(queue.isEmpty() == true);
    assert(queue.getSize() == 0);
    assert(queue.getHead() == nullptr);
    assert(queue.getTail() == nullptr);
    assert(queue.deleteAtFront() == false);
    assert(queue.deleteAtEnd() == false);
    assert(queue.deleteRequestById(1) == false);
    assert(queue.searchRequestById(1) == nullptr);
    assert(queue.searchRequestByTitle("Test") == nullptr);
    assert(queue.updateRequest(1, 10, "Song", "Ali") == false);

    Request dummy;
    assert(queue.processFirstRequest(dummy) == false);
    queue.displayRequests();

    cout << endl << "=== 2. Testing Single-Node Cases ===" << endl;
    assert(queue.addRequest(Request(1, 101, "Song A", "Sara")) == true);
    assert(queue.isEmpty() == false);
    assert(queue.getSize() == 1);
    assert(queue.getHead() == queue.getTail());
    assert(queue.deleteAtFront() == true);
    assert(queue.isEmpty() == true);
    assert(queue.getHead() == nullptr);
    assert(queue.getTail() == nullptr);

    assert(queue.addRequest(Request(2, 102, "Song B", "Omar")) == true);
    assert(queue.deleteAtEnd() == true);
    assert(queue.isEmpty() == true);

    assert(queue.addRequest(Request(3, 103, "Song C", "Zain")) == true);
    assert(queue.deleteRequestById(3) == true);
    assert(queue.isEmpty() == true);

    assert(queue.addRequest(Request(4, 104, "Song D", "Amina")) == true);
    Request processed;
    assert(queue.processFirstRequest(processed) == true);
    assert(processed.requestId == 4);
    assert(processed.songTitle == "Song D");
    assert(queue.isEmpty() == true);

    queue.clear();

    cout << endl << "=== 3. Testing FIFO Order & Same Song Requested Multiple Times ===" << endl;
    // Queue A, B, C, and A again (by another requester with a different requestId)
    int id1 = queue.getNextAvailableRequestId();
    assert(queue.addRequest(Request(id1, 10, "Song A", "Ayesha")) == true);

    int id2 = queue.getNextAvailableRequestId();
    assert(queue.addRequest(Request(id2, 20, "Song B", "Bilal")) == true);

    int id3 = queue.getNextAvailableRequestId();
    assert(queue.addRequest(Request(id3, 30, "Song C", "Hina")) == true);

    int id4 = queue.getNextAvailableRequestId();
    assert(queue.addRequest(Request(id4, 10, "Song A", "Usman")) == true);

    // Duplicate requestId must be rejected
    assert(queue.addRequest(Request(id2, 20, "Song B", "Duplicate")) == false);
    assert(queue.getSize() == 4);

    queue.displayRequests();

    // Process first request -> must return Song A (id1), leaving B, C, A(id4)
    assert(queue.processFirstRequest(processed) == true);
    assert(processed.requestId == id1);
    assert(processed.songId == 10);
    assert(processed.requesterName == "Ayesha");
    assert(queue.getSize() == 3);
    assert(queue.getHead()->data.requestId == id2);

    cout << endl << "=== 4. Testing Search, Update & Delete By ID ===" << endl;
    RequestNode* foundId = queue.searchRequestById(id3);
    assert(foundId != nullptr);
    assert(foundId->data.songTitle == "Song C");
    assert(queue.searchRequestById(999) == nullptr);

    RequestNode* foundTitle = queue.searchRequestByTitle("song b"); // Case-insensitive
    assert(foundTitle != nullptr);
    assert(foundTitle->data.requestId == id2);

    assert(queue.updateRequest(id3, 30, "Song C", "Hina Khan") == true);
    assert(queue.searchRequestById(id3)->data.requesterName == "Hina Khan");

    // Delete middle node (id3)
    assert(queue.deleteRequestById(id3) == true);
    assert(queue.getSize() == 2);
    assert(queue.getHead()->data.requestId == id2);
    assert(queue.getTail()->data.requestId == id4);

    cout << endl << "=== 5. Testing Playlist Rename & Delete Synchronization ===" << endl;
    // Rename songId 10 -> request id4 should update its title automatically
    queue.syncSongTitleBySongId(10, "Song A (Remastered)");
    assert(queue.searchRequestById(id4)->data.songTitle == "Song A (Remastered)");

    // Add another request for songId 20 at tail, then delete all requests for songId 20
    int id5 = queue.getNextAvailableRequestId();
    assert(queue.addRequest(Request(id5, 20, "Song B", "Nadia")) == true);
    assert(queue.getSize() == 3); // Order: id2(song 20), id4(song 10), id5(song 20)

    int removed = queue.deleteRequestsBySongId(20);
    assert(removed == 2);
    assert(queue.getSize() == 1);
    assert(queue.getHead()->data.requestId == id4);
    assert(queue.getTail()->data.requestId == id4);

    cout << endl << "=== 6. Testing Clear ===" << endl;
    queue.clear();
    assert(queue.isEmpty() == true);
    assert(queue.getSize() == 0);
    assert(queue.getHead() == nullptr);
    assert(queue.getTail() == nullptr);

    cout << endl << "ALL SINGLY LINKED LIST TESTS PASSED SUCCESSFULLY!" << endl;
    return 0;
}
