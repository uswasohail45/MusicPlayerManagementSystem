# MusicFlow — Music Player Management System

MusicFlow is a C++ desktop music player developed for **209111 — Data Structures, Assignment 2**. It uses a Qt-based graphical interface to manage locally stored songs and demonstrates the practical use of manually implemented linked data structures.

## Features

- Add/import songs and automatically read available title, artist, and duration metadata.
- Manage a playlist: search, edit, delete, and insert songs at different positions.
- Play, pause, stop, skip tracks, seek, and adjust volume.
- Add and process song requests in arrival order.
- Enable repeat playback from the bottom player controls.
- View recently played songs and undo supported playlist changes.
- Save and restore playlist information using C++ file handling.

*Feature availability should match the final tested version of the application.*

## Data Structures

All required structures are implemented manually using nodes and pointers.

| Data structure | Application | Reason |
|---|---|---|
| Doubly Linked List | Playlist | Supports forward and backward song navigation. |
| Singly Linked List | Song requests | Supports adding requests at the end and processing from the front (FIFO). |
| Circular Singly Linked List | Repeat playback | Links the last song back to the first song. |
| Linked Stack | Playback history and undo | Uses LIFO order: the newest record or action is at the top. |

Separate stack instances are used for playback history and undo because they store different information.

## Technologies

- C++17
- Qt 6 Widgets
- Qt 6 Multimedia
- Qt Creator
- CMake and Ninja
- MinGW 64-bit

## Build and Run

1. Install Qt 6 with the matching Desktop MinGW kit and Qt Multimedia.
2. Open `CMakeLists.txt` in Qt Creator.
3. Select the matching Desktop MinGW kit and configure the project.
4. Build and run the application.

Alternatively, from a terminal configured with the Qt and MinGW tools:

```bash
cmake -S . -B build -G Ninja
cmake --build build
```

## Implementation Notes

The GUI is built with Qt Widgets. GUI actions call C++ functions that operate on the linked data structures, and the displayed tables are refreshed after changes. Qt Multimedia handles audio playback, while the linked lists manage song records and playback order. C++ file handling is used to preserve playlist information; audio files remain at their original file locations.

The backend is kept at an introductory Data Structures level, using structures, classes, ordinary pointers, `new` and `delete`, simple functions, conditions, and loops. Built-in collection classes are not used as replacements for the required linked lists.

## Author

Uswa Sohail - 251301048

```
