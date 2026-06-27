# 🐦 SkyDash

A 2D arcade game where you control a bird — escape from enemies, avoid obstacles, and collect food to score points. The game gets harder the longer you survive!

Built with a **C++ game engine** for the backend and **Python (Pygame)** for the frontend.

## 🎮 Gameplay

- Use **Arrow Keys** to move the bird in all four directions
- Collect **fruits** 🍎 and **insects** 🦗 for points
- Dodge **enemy birds** and **walls**
- Difficulty increases over time — enemies spawn faster and move quicker
- Your **best score** is saved automatically

## 🛠️ Tech Stack

| Component | Technology |
|-----------|------------|
| Game Engine | C++ |
| Frontend | Python, Pygame |
| Data Format | JSON (jsoncpp) |
| Build System | CMake |

## 📁 Project Structure

```
SkyDash/
├── bird_game.h        # C++ header — game classes and declarations
├── bird_game.cpp      # C++ source — engine logic, physics, collisions
├── main.cpp           # C++ entry point — game loop and I/O handling
├── bird_game.py       # Python frontend — rendering and input
├── CMakeLists.txt     # CMake build configuration
├── Makefile           # Linux/macOS build helper
└── README.md
```

## 🚀 How to Run

### Prerequisites

- **C++ compiler** (g++ / MinGW)
- **CMake**
- **jsoncpp** library
- **Python 3** with `pygame` installed

### Build & Run (Windows)

```bash
# Install pygame
pip install pygame

# Build the C++ engine
mkdir build
cd build
cmake .. -G "MinGW Makefiles"
cmake --build .
copy bird_game.exe ..
cd ..

# Run the game
python bird_game.py
```

### Build & Run (Linux/macOS)

```bash
# Install dependencies
sudo apt install build-essential cmake libjsoncpp-dev
pip install pygame

# Build and run
make build
python3 bird_game.py
```

## 🏗️ Architecture

The project uses a **two-process architecture**:

1. **C++ Engine** — Runs as a background process. Handles physics, collision detection, entity spawning, difficulty scaling, and writes the game state to a JSON file every frame.
2. **Python Frontend** — Reads the JSON game state at 60 FPS and renders everything using Pygame. Sends keyboard inputs to the C++ engine via stdin.

## 📜 License

This project is open source and free to use.
