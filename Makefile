.PHONY: all build clean run setup help

# Default target
all: build

# Setup build directory and compile
build:
	@echo "Creating build directory..."
	@mkdir -p build
	@echo "Running CMake..."
	@cd build && cmake ..
	@echo "Building project..."
	@cd build && cmake --build . --config Release
	@echo "Copying executable to project root..."
	@cp build/bird_game . 2>/dev/null || echo "Note: If build failed, check dependencies"
	@echo "Build complete!"

# Run the game
run:
	@if [ ! -f bird_game ]; then \
		echo "Error: bird_game executable not found!"; \
		echo "Please run 'make build' first."; \
		exit 1; \
	fi
	@echo "Starting Bird Game..."
	@python3 bird_game.py

# Clean build files
clean:
	@echo "Cleaning build files..."
	@rm -rf build
	@rm -f bird_game game_state.json
	@echo "Clean complete!"

# Install dependencies (Ubuntu/Debian)
install-deps:
	@echo "Installing dependencies..."
	@sudo apt-get update
	@sudo apt-get install -y build-essential cmake libjsoncpp-dev python3-pip
	@pip3 install pygame
	@echo "Dependencies installed!"

# Full setup: install deps and build
setup: install-deps build

# Help
help:
	@echo "Bird Game - Make targets:"
	@echo ""
	@echo "  make build        - Build the C++ game engine"
	@echo "  make run          - Run the game (requires build)"
	@echo "  make clean        - Remove build files"
	@echo "  make install-deps - Install required dependencies (Ubuntu/Debian)"
	@echo "  make setup        - Full setup: install deps + build"
	@echo "  make help         - Show this help message"
	@echo ""
	@echo "Quick start:"
	@echo "  make setup        # First time setup"
	@echo "  make run          # Start playing!"
