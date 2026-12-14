#ifndef DOUBLYLINKEDLIST_H
#define DOUBLYLINKEDLIST_H

#include "Song.h"
#include <string>

// A single node in the Doubly Linked List.
// Stores one Song plus pointers to the next and previous nodes.
struct Node {
    Song data;
    Node* next;
    Node* prev;

    // Simple constructor initializes pointers to nullptr
    Node(Song song) {
        data = song;
        next = nullptr;
        prev = nullptr;
    }
};

// Manually implemented Doubly Linked List for Playlist Management.
// Uses one main insertAtPosition() and one main deleteById() to stay simple.
class DoublyLinkedList {
private:
    Node* head;    // Points to the first song in the playlist
    Node* tail;    // Points to the last song in the playlist
    Node* current; // Points to the currently selected/playing song
    int size;      // Total number of songs in the playlist

public:
    // Constructor and Destructor
    DoublyLinkedList();
    ~DoublyLinkedList();

    // Main insertion (handles empty list, front = 1, end = size + 1, and middle)
    bool insertAtPosition(Song song, int position);

    // Main deletion (handles empty, single-node, head, tail, and middle nodes)
    bool deleteById(int id);

    // Search and update operations
    Node* searchById(int id) const;
    Node* searchByTitle(const std::string& title) const;
    bool updateSong(int id, const std::string& newTitle,
                    const std::string& newArtist,
                    const std::string& newFilePath,
                    long long newDurationMs);

    // Traversal and bidirectional navigation
    void traverseForward() const;
    void traverseBackward() const;
    Node* getNextSong();
    Node* getPreviousSong();

    // Utility and simple state accessors
    int getSize() const;
    bool isEmpty() const;
    void clear();
    Node* getHead() const;
    Node* getCurrent() const;
    bool setCurrentById(int id);
    int getPositionById(int id) const;
    int getNextAvailableId() const;
};

#endif // DOUBLYLINKEDLIST_H
