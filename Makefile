# Compiler and flags
CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -O2 -g $(shell pkg-config --cflags libinput)
LDFLAGS = $(shell pkg-config --libs libinput) -ludev

# Project name
TARGET = keypress-listener

# Source files
SOURCES = main.c config.c
OBJECTS = $(SOURCES:.c=.o)

# Default target
all: $(TARGET)

# Build the main executable
$(TARGET): $(OBJECTS)
	$(CC) $(OBJECTS) -o $(TARGET) $(LDFLAGS)

# Compile source files to object files
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Clean build artifacts
clean:
	rm -f $(OBJECTS) $(TARGET)

# Install the binary (requires root)
install: $(TARGET)
	cp $(TARGET) /usr/local/bin/

# Uninstall the binary
uninstall:
	rm -f /usr/local/bin/$(TARGET)

# Run the program (for testing)
run: $(TARGET)
	./$(TARGET) -v

# Debug build
debug: CFLAGS += -DDEBUG -g3
debug: $(TARGET)

# Release build
release: CFLAGS += -DNDEBUG -O3
release: clean $(TARGET)

# Check for required dependencies
check-deps:
	@echo "Checking for required dependencies..."
	@pkg-config --exists libinput || (echo "libinput not found. Install with: sudo apt-get install libinput-dev" && exit 1)
	@pkg-config --exists libudev || (echo "libudev not found. Install with: sudo apt-get install libudev-dev" && exit 1)
	@echo "All dependencies found."

# Show help
help:
	@echo "Available targets:"
	@echo "  all       - Build the project (default)"
	@echo "  clean     - Remove build artifacts"
	@echo "  install   - Install binary to /usr/local/bin"
	@echo "  uninstall - Remove binary from /usr/local/bin"
	@echo "  run       - Build and run with verbose output"
	@echo "  debug     - Build with debug symbols"
	@echo "  release   - Build optimized release version"
	@echo "  check-deps- Check for required dependencies"
	@echo "  help      - Show this help"

# Phony targets
.PHONY: all clean install uninstall run debug release check-deps help
