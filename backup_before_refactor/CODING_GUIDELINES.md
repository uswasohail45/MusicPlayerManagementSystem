# MusicFlow — Permanent Coding Guidelines

This document defines the mandatory coding style and architecture rules for all remaining phases of the **MusicFlow** Data Structures semester project. **Consult this file before implementing every future phase.**

---

## Core Goal

- The **GUI** (Qt Widgets + Qt Designer + QSS) should look polished, modern, and professional.
- The **C++ Data Structures backend** must remain **simple, beginner-friendly, and undergraduate-level** so the student can easily read, explain, and manually dry-run every line during the university project viva.
- **Keep GUI code and Data Structures code strictly separate** so the Data Structures classes can be studied independently of Qt (standard C++ only — e.g., `<string>`, `<iostream>`, `<fstream>`, `<sstream>`).

---

## Mandatory C++ Backend Rules

1. **Beginner-Friendly & Traditional C++ Style**
   - Write clear, step-by-step code taught in introductory C++ and Data Structures courses.
   - Prefer understandable multi-line logic over clever or shortened one-liners.
   - Use basic control flow: `if-else`, `switch`, `for`, `while`, and `do-while` loops.

2. **Structs, Classes, and Raw Pointers**
   - Use `struct` for data records (e.g., `Song`, `SongRequest`, `HistoryRecord`, `UndoAction`) and linked-list/stack nodes (e.g., `SongNode`, `RequestNode`, `CircularNode`, `StackNode`).
   - Use a separate C++ class (`.h` + `.cpp`) for each required Data Structure.
   - Use normal raw pointers, `nullptr`, `new`, and `delete` for dynamic memory management.
   - Write simple constructors, destructors (properly freeing all nodes), function declarations, and definitions.

3. **Standard Pointer & Method Naming**
   - Use straightforward pointer variable names during traversal and manipulation:
     `head`, `tail`, `top`, `current`, `temp`, `next`, `prev`.
   - Use clear, descriptive textbook method names:
     `insertAtFront`, `insertAtEnd`, `insertAtPosition`, `insertAfterId`, `deleteAtFront`, `deleteAtEnd`, `deleteById`, `search`, `update`, `display`, `push`, `pop`, `peek`, `isEmpty`, `getSize`, `clear`.

4. **Manual Data Structures From Scratch (No Replacements)**
   - Implement all four required Data Structures manually using nodes and pointers:
     1. **Singly Linked List** — Song Requests
     2. **Doubly Linked List** — Playlist Management
     3. **Circular Singly Linked List** — Repeat-All Playback
     4. **Linked Stack** — Playback History and Undo Operations
   - **Do NOT** use STL containers (`std::vector`, `std::list`, `std::stack`, `std::queue`, `std::map`, etc.) or Qt containers (`QList`, `QVector`, `QStack`, `QMap`, etc.) to replace any of the four required Data Structures.

5. **Features to Avoid in the DS Backend**
   - No advanced templates.
   - No smart pointers (`std::unique_ptr`, `std::shared_ptr`).
   - No unnecessary recursion (prefer iterative `while` / `for` loops).
   - No lambda expressions in the Data Structures backend.
   - No complex STL algorithms (`<algorithm>`), operator overloading, advanced inheritance, or complicated design patterns.
   - If any advanced C++ technique is ever unavoidable, explain **why** it is needed and use the simplest possible version.

6. **Edge Cases & Memory Safety**
   - Explicitly handle all common Data Structures edge cases with clear `if-else` checks:
     - Empty list / empty stack
     - Single-node list / stack
     - Deleting the head node, middle node, or tail node
     - Invalid IDs or invalid positions
     - Complete memory cleanup in every destructor (`delete` every allocated node without leaks)

7. **Beginner-Friendly Comments**
   - Add clear, simple English comments explaining:
     - Important `if-else` conditions and edge cases
     - Step-by-step pointer movements (`temp->next = ...`, `prev`, `head`, `tail`, `top`)
     - Insertion, deletion, search, update, push, pop, and wrap-around logic

---

## Traditional University Lab C++ Syntax (Backend Style Rules)

Follow the exact C++ style taught in introductory university Data Structures labs for all backend files:

- Put `using namespace std;` at the top of backend `.cpp` files instead of repeatedly writing `std::`.
- Use `string`, `cout`, `cin`, `endl`, `ifstream`, and `ofstream` directly in backend `.cpp` files wherever appropriate.
- **Do NOT** place `using namespace std;` in shared `.h` header files (to avoid naming conflicts).
- Use simple constructors with assignments inside the constructor body instead of member initializer lists wherever possible.
- Use explicit data types (`int`, `Node*`, `string`, `bool`, etc.) instead of `auto`.
- Use traditional `for` and `while` loops instead of range-based `for` loops.
- Avoid ternary operators (`condition ? a : b`) and complicated shorthand expressions; use simple, readable `if-else` statements instead.
- Use `nullptr` consistently for null pointers (avoid mixing `NULL` and `nullptr`).
- Use traditional function declarations in `.h` files and matching definitions in `.cpp` files.
- Use simple, descriptive pointer names: `temp`, `newNode`, `deleteNode`, `head`, `tail`, `current`, `top`, `next`, `prev`.
- Prefer straightforward, step-by-step code instead of compact or advanced implementations.

---

## Qt / GUI Separation Rule

- Use Qt-specific classes and syntax (`QWidget`, `QMainWindow`, `QTableWidget`, `QString`, signals & slots, `QMediaPlayer`, `QAudioOutput`, etc.) **only in the GUI / application layer**.
- Keep all Data Structure classes pure standard C++ (`std::string`, `int`, raw pointers, `new`/`delete`) with no `#include <Q...>` dependencies.
- Never rewrite unrelated working code or remove existing project requirements when adding new phases.

---

## GUI Preservation Rule

- Preserve the approved **MusicFlow** dark navy & charcoal + lavender/purple Spotify-inspired theme, branding, sidebar, typography, icons, button styles, and layout across all remaining phases — do not redesign the GUI unnecessarily.
- Keep the bottom playback bar and progress slider fully visible on smaller laptop screens and during window resizing.
- When all project phases are complete, replace temporary development phase labels (such as sidebar footer phase notes) with polished final application information.
