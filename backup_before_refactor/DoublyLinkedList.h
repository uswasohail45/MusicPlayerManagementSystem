#ifndef DOUBLYLINKEDLIST_H
#define DOUBLYLINKEDLIST_H

#include "Song.h"
#include <string>

// A single node in the Doubly Linked List.
// Each node stores one Song plus pointers to the next and previous nodes.
struct Node {
    Song data;
    Node* next;
    Node* prev;

    // Constructor: stores the song and sets both pointers to nullptr
    Node(Song song) {
        data = song;
        next = nullptr;
        prev = nullptr;
    }
};

// Manually implemented Doubly Linked List for Playlist Management.
// Supports insertion, deletion, searching, updating, and bidirectional navigation.
class DoublyLinkedList {
private:
    Node* head;    // Points to the first song node in the playlist
    Node* tail;    // Points to the last song node in the playlist
    Node* current; // Points to the currently selected/active song node
    int size;      // Total number of songs currently stored in the list

    // Simple helper to convert text to lowercase for case-insensitive search
    std::string toLowerText(const std::string& text) const;

public:
    // Constructor and Destructor
    DoublyLinkedList();
    ~DoublyLinkedList();

    // Insertion operations (reject duplicate song IDs)
    bool insertAtFront(Song song);
    bool insertAtEnd(Song song);
    bool insertAtPosition(Song song, int position); // 1-based position (1 to size + 1)
    bool insertAfter(int targetId, Song song);

    // Deletion operations (safely update head, tail, and current pointers)
    bool deleteAtFront();
    bool deleteAtEnd();
    bool deleteById(int id);

    // Search and update operations
    Node* searchById(int id) const;
    Node* searchByTitle(const std::string& title) const;
    bool updateSong(int id, const std::string& newTitle,
                    const std::string& newArtist,
                    const std::string& newFilePath,
                    long long newDurationMs);

    // Traversal operations (prints playlist forward or backward to console)
    void traverseForward() const;
    void traverseBackward() const;

    // Bidirectional navigation using the current pointer
    Node* getNextSong();
    Node* getPreviousSong();

    // Basic list utility operations
    int getSize() const;
    bool isEmpty() const;
    void clear();

    // Simple read-only getters used by the GUI to display list nodes directly
    Node* getHead() const;
    Node* getTail() const;
    Node* getCurrent() const;
    bool setCurrentById(int id);
    int getPositionById(int id) const;
    int getNextAvailableId() const;
    long long getTotalDurationMs() const;
};

#endif // DOUBLYLINKEDLIST_H
