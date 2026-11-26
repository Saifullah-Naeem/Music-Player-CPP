# Music Player — C++ & Qt 6 (DSA Edition)

A desktop music player built in **C++17** and **Qt 6 Widgets** demonstrating practical, from-scratch implementations of core Data Structures (**Singly Linked List**, **FIFO Queue**, and **LIFO Stack**) paired with a dark-themed interface and cross-platform audio playback.

---

## Screenshots

### Active Playback with Live Queue & History Panel
Real-time playback showing the Now Playing header, live **Up Next (`SongQueue` • FIFO)** and **Playback History (`SongStack` • LIFO)** side drawer, green progress bar, Shuffle, and Playlist Loop controls.

![Active Playback with Queue and History](assets/screenshots/active-playback-queue.png)

### Compact Main Player View
Collapsible side panel for a focused playlist view with Single-Track Loop, track search bar, and custom SVG playback controls.

![Compact Main Player](assets/screenshots/main-player-compact.png)

### Track Metadata & Technical Properties
Inspects audio metadata including duration, format/codec, bitrate, sample rate, and source file path.

![Song Properties Dialog](assets/screenshots/song-properties-dialog.png)

---

## Project Architecture

```text
Music-Player-CPP/
├── CMakeLists.txt                   # CMake build configuration + CTest suite
├── QTtest.pro                       # Qt qmake project file
├── README.md
├── src/
│   ├── main.cpp                     # Application entry point
│   ├── core/                        # Custom Data Structures & playback controller
│   │   ├── Playlist.h / .cpp        # Singly Linked List playlist & file persistence
│   │   ├── SongQueue.h / .cpp       # FIFO Linked Queue for "Up Next" tracks
│   │   ├── SongStack.h / .cpp       # LIFO Linked Stack for playback history
│   │   └── MusicController.h / .cpp # Coordinates playlist, queue, stack, loop & shuffle
│   ├── audio/                       # Audio engine abstraction
│   │   └── AudioPlayer.h / .cpp     # Qt6::Multimedia + FFmpeg/PulseAudio fallback
│   └── ui/                          # Qt Widgets dark-themed UI
│       └── MusicPlayerGUI.h / .cpp  # Main window, controls, side drawer, shortcuts
├── assets/
│   ├── icons/
│   │   ├── controls/                # Transport & control SVG icons
│   │   └── app/                     # App icons, default cover art & button shadows
│   └── screenshots/                 # Captured screenshots of the running application
├── docs/
│   ├── Project Report File.pdf
│   └── Music-Player.pptx
└── tests/
    └── test_dsa.cpp                 # Standalone unit tests for DSA structures & controller
```

---

## Data Structures & Implementation

Instead of relying on STL containers (`std::list`, `std::queue`, `std::stack`) for playlist and playback state, the backend implements custom pointer-based structures with explicit memory management:

| Component | Data Structure | Purpose | Source |
| :--- | :--- | :--- | :--- |
| **Playlist** | Singly Linked List (`Song* head`) | Dynamic track insertion, deletion, traversal, and file persistence (`playlist.txt`) | [Playlist.h](src/core/Playlist.h), [Playlist.cpp](src/core/Playlist.cpp) |
| **Up Next Queue** | FIFO Linked Queue (`QNode* front, rear`) | Queues upcoming tracks ("Add to Up Next Queue") and cleans dangling references on track removal | [SongQueue.h](src/core/SongQueue.h), [SongQueue.cpp](src/core/SongQueue.cpp) |
| **Playback History** | LIFO Linked Stack (`SNode* top`) | Records previously played songs so the **Back** action pops the exact listening history | [SongStack.h](src/core/SongStack.h), [SongStack.cpp](src/core/SongStack.cpp) |
| **Controller** | `MusicController` | Coordinates playlist traversal, queue priority, history stack, 3-mode looping, and shuffle | [MusicController.h](src/core/MusicController.h), [MusicController.cpp](src/core/MusicController.cpp) |
| **Audio Engine** | `AudioPlayer` | Uses **Qt 6 Multimedia** (`QMediaPlayer` / `QAudioOutput`) when available, with an automatic **FFmpeg + PulseAudio** fallback on Linux systems without `qt6-multimedia-dev` | [AudioPlayer.h](src/audio/AudioPlayer.h), [AudioPlayer.cpp](src/audio/AudioPlayer.cpp) |
| **GUI** | `MusicPlayerGUI` & `ClickableSlider` | Custom Qt Style Sheet dark UI (`#050510` / `#0b0b18` / `#4caf50`), SVG icons, drag-and-drop, context menu, and shortcuts | [MusicPlayerGUI.h](src/ui/MusicPlayerGUI.h), [MusicPlayerGUI.cpp](src/ui/MusicPlayerGUI.cpp) |

---

## Features

- **Custom DSA Backend**: Singly Linked List playlist, FIFO Up Next Queue, and LIFO Playback History Stack with automatic pointer cleanup on song deletion.
- **Multi-Format Audio Playback**: Supports `.mp3`, `.wav`, `.ogg`, `.flac`, and `.m4a` with metadata probing (title, artist, duration, bitrate, sample rate, embedded cover art).
- **Queue & History Drawer**: Toggleable side panel displaying live `SongQueue` and `SongStack` contents, with right-click context menu and clear queue support.
- **3-State Loop & Shuffle**: Cycle between **Loop Off → Loop Playlist → Loop Single Track**, plus **Shuffle Mode**.
- **Playback Speed Control**: Cycle playback rate (`0.75x`, `1.0x`, `1.25x`, `1.5x`, `2.0x`).
- **Live Search & Drag-and-Drop**: Filter tracks by title or artist in real time and drag audio files directly into the player window.
- **Clickable Seek Bar & Volume Controls**: Click anywhere on the progress bar to seek, mute/unmute with volume memory, and view current/total duration.
- **Persistent Playlist**: Automatically saves and reloads tracks via `playlist.txt`.

---

## Keyboard Shortcuts

| Key | Action |
| :--- | :--- |
| `Space` | Play / Pause |
| `N` / `P` | Next / Previous track |
| `Left` / `Right` | Seek `-5s` / `+5s` |
| `E` | Add selected track to Up Next Queue |
| `Q` | Toggle Queue & History side panel |
| `S` | Toggle Shuffle |
| `L` | Cycle Loop Mode (Off / Playlist / Single) |
| `M` | Mute / Unmute |
| `I` | Open Song Properties |
| `Delete` | Remove selected track from playlist |
| `Esc` | Clear search filter & return focus to playlist |

---

## Build & Run

### Prerequisites
- **C++17** compiler (`g++`, `clang++`, or MinGW/MSVC)
- **Qt 6** (`qt6-base-dev` + `libqt6svg6`)
- **Audio backend** (automatically selected by both `CMakeLists.txt` and `QTtest.pro`):
  - **Option A (Recommended on Windows / full Qt installs):** `Qt 6 Multimedia` (`qt6-multimedia-dev`)
  - **Option B (Linux fallback if `qt6-multimedia-dev` is absent):** `libavformat-dev`, `libavcodec-dev`, `libavutil-dev`, `libswresample-dev`, `libpulse-dev`

### Option 1: Build with CMake & Run Tests

```bash
cmake -B build
cmake --build build -j
ctest --test-dir build --output-on-failure
./build/MusicPlayer
```

### Option 2: Build with `qmake6` / Qt Creator

```bash
mkdir -p build && cd build
qmake6 ../QTtest.pro
make -j
./MusicPlayer
```

Or open `QTtest.pro` or `CMakeLists.txt` directly in **Qt Creator** and build & run.
