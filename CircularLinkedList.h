#ifndef CIRCULARLINKEDLIST_H
#define CIRCULARLINKEDLIST_H

// A single node in the Circular Singly Linked List.
// Stores a stable song ID and a next pointer (tail->next always points to head).
struct CircularNode {
    int songId;
    CircularNode* next;

    // Simple constructor initializes members inside the body
    CircularNode(int id) {
        songId = id;
        next = nullptr;
    }
};

// Manually implemented Circular Singly Linked List for Repeat-All Playback.
// Uses one main insertAtPosition() and one main deleteById() while always
// maintaining the circular invariant: tail->next == head.
class CircularLinkedList {
private:
    CircularNode* head;    // First song node in the circular loop
    CircularNode* tail;    // Last song node (tail->next points back to head)
    CircularNode* current; // Currently active node in the loop
    int size;              // Number of nodes in the circular list

public:
    // Constructor and Destructor
    CircularLinkedList();
    ~CircularLinkedList();

    // Main insertion (handles empty, front = 1, end = size + 1, and middle)
    bool insertAtPosition(int songId, int position);

    // Main deletion (handles empty, single-node, head, tail, and middle)
    bool deleteById(int songId);

    // Search, update, traversal, and circular wrap-around
    CircularNode* searchById(int songId) const;
    bool updateSong(int oldSongId, int newSongId);
    void traverse() const;
    CircularNode* advanceToNext();

    // Utility and current-node synchronization
    bool isEmpty() const;
    int getSize() const;
    void clear();
    CircularNode* getCurrent() const;
    bool setCurrentById(int songId);
};

#endif // CIRCULARLINKEDLIST_H
