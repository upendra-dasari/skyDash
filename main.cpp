#include "bird_game.h"
#include <iostream>
#include <chrono>
#include <thread>
#include <mutex>
#include <queue>
#include <atomic>

// ==================== FIX: NON-BLOCKING INPUT ====================
//
// Original code used std::cin >> input inside the main game loop.
// std::cin >> is a BLOCKING call — the entire loop (physics, enemy
// movement, gravity, spawning) stalled indefinitely waiting for a
// keypress.  The fix is a dedicated input-reader thread that pushes
// lines into a queue; the main loop drains the queue without blocking.

static std::queue<std::string> inputQueue;
static std::mutex               inputMutex;
static std::atomic<bool>        shouldQuit(false);

void inputReaderThread() {
    std::string line;
    while (!shouldQuit && std::getline(std::cin, line)) {
        if (!line.empty()) {
            std::lock_guard<std::mutex> lock(inputMutex);
            inputQueue.push(line);
        }
    }
}

// ================================================================

int main() {
    std::cout << "Bird Game Engine Started" << std::endl;

    GameEngine game(1024, 768);

    // Spin up the input reader so the main loop is never blocked
    std::thread readerThread(inputReaderThread);

    auto last_time = std::chrono::high_resolution_clock::now();

    while (!shouldQuit) {

        // --- Drain all pending inputs (non-blocking) ---
        {
            std::lock_guard<std::mutex> lock(inputMutex);
            while (!inputQueue.empty()) {
                std::string input = inputQueue.front();
                inputQueue.pop();
                if (input == "quit") {
                    shouldQuit = true;
                    break;
                }
                game.handleInput(input);
            }
        }

        if (shouldQuit) break;

        // --- Delta time ---
        auto  current_time = std::chrono::high_resolution_clock::now();
        float deltaTime    = std::chrono::duration<float>(current_time - last_time).count();
        last_time = current_time;

        // Cap deltaTime to avoid huge jumps after pauses
        if (deltaTime > 0.05f) deltaTime = 0.05f;

        // --- Update & persist ---
        game.update(deltaTime);
        game.saveGameState("game_state.json");

        // ~60 FPS cap
        std::this_thread::sleep_for(std::chrono::milliseconds(16));
    }

    // Signal reader thread to exit and detach (it will unblock when stdin closes)
    shouldQuit = true;
    readerThread.detach();

    std::cout << "Bird Game Engine Stopped" << std::endl;
    return 0;
}
