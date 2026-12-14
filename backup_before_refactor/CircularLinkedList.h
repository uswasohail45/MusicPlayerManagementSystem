#ifndef CIRCULARLINKEDLIST_H
#define CIRCULARLINKEDLIST_H

// A single node in the Circular Singly Linked List.
// Stores a stable song ID (referencing the main Doubly Linked List) and a next pointer.
// When the list is non-empty, tail->next ALWAYS points back to head.
struct CircularNode {
    int songId;         // Unique song ID stored in the main playlist
    CircularNode* next; // Pointer to the next node in the circular loop

    // Simple constructor initializes members inside the constructor body
    CircularNode(int id) {
        songId = id;
        next = nullptr;
    }
};

// Manually implemented Circular Singly Linked List for Repeat-All Playback.
// Connects the last song back to the first song (tail->next = head) so playback
// wraps around continuously without using modulo arithmetic or Qt looping.
class CircularLinkedList {
private:
    CircularNode* head;    // Points to the first song node in the circular loop
    CircularNode* tail;    // Points to the last song node (tail->next == head)
    CircularNode* current; // Points to the currently playing/active circular node
    int size;              // Total number of song IDs in the circular loop

public:
    // Constructor and Destructor
    CircularLinkedList();
    ~CircularLinkedList();

    // Insertion operations (maintain tail->next = head and reject duplicate IDs)
    bool insertAtFront(int songId);
    bool insertAtEnd(int songId);
    bool insertAfter(int targetSongId, int newSongId);
    bool insertAtPosition(int songId, int position); // 1-based position (1 to size + 1)

    // Deletion operations (safely maintain circular link and current pointer)
    bool deleteAtFront();
    bool deleteAtEnd();
    bool deleteById(int songId);

    // Search, update, traversal, and circular advancement
    CircularNode* searchById(int songId) const;
    bool updateSong(int oldSongId, int newSongId);
    void traverse() const;
    CircularNode* advanceToNext();

    // Basic list utility operations
    bool isEmpty() const;
    int getSize() const;
    void clear();

    // Simple getters & synchronization helper for the GUI
    CircularNode* getHead() const;
    CircularNode* getTail() const;
    CircularNode* getCurrent() const;
    bool setCurrentById(int songId);
};

#endif // CIRCULARLINKEDLIST_H
