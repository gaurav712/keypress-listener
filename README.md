> **Note:** This project is moved to Codeberg: https://codeberg.org/gaurav712/keypress-listener

# Keyboard Listener

A simple C program that listens for specific keyboard key presses and executes commands when those keys are pressed.

## Features

- Listens for specific keyboard keys (113, 114, 115, 248, 224, 225)
- Executes commands when keys are pressed
- configuration in `config.h`

## Dependencies

- libinput development libraries
- libudev development libraries
- GCC compiler
- Make

### Installing Dependencies

On Ubuntu/Debian:
```bash
sudo apt-get install libinput-dev libudev-dev build-essential
```

On Arch Linux:
```bash
sudo pacman -S libinput libudev base-devel
```

On Fedora:
```bash
sudo dnf install libinput-devel systemd-devel gcc make
```

## Building

1. Check dependencies:
```bash
make check-deps
```

2. Build the project:
```bash
make
```

## Usage

### Basic Usage
```bash
./listener
```

### With Verbose Output
```bash
./listener -v
```

### Command Line Options
- `-v, --verbose`: Enable verbose output
- `-d, --daemon`: Run as daemon
- `-h, --help`: Show help message

## Configuration

Edit `config.h` to modify key handlers:

```c
/* Define your key handlers here */
static const key_handler_t key_handlers[KEY_HANDLERS_COUNT] = {
    {113, "echo 'Key 113 pressed'"},
    {114, "echo 'Key 114 pressed'"},
    {115, "echo 'Key 115 pressed'"},
    {248, "echo 'Key 248 pressed'"},
    {224, "echo 'Key 224 pressed'"},
    {225, "echo 'Key 225 pressed'"}
};
```

### Adding New Key Handlers

1. Simply add your key handler to the `key_handlers` array in `config.h`
2. Rebuild: `make clean && make`
3. The count is automatically calculated - no need to update any constants!

### Example Key Mappings

```c
{KEY_F1, "notify-send 'F1 pressed'"},
{KEY_ESC, "systemctl suspend"},
{KEY_F12, "xdotool key ctrl+alt+t"}
```

## Installation

Install system-wide:
```bash
sudo make install
```

Uninstall:
```bash
sudo make uninstall
```

## Troubleshooting

### Permission Issues (Most Common)
The program needs access to input devices. If you see "Failed to create libinput context", this is a permission issue:

**Solution 1 (Recommended):**
```bash
# Add user to input group
sudo usermod -a -G input $USER

# Log out and log back in, then test
./listener -v
```

**Solution 2 (Quick test):**
```bash
# Run with sudo (not recommended for production)
sudo ./listener -v
```

**Solution 3 (Check permissions):**
```bash
# Check if you can read input devices
ls -la /dev/input/event*

# If you see permission denied, you need the input group
```

### Program Behavior
The program will only run when it can successfully initialize libinput and access input devices. If initialization fails, the program will exit with an error message explaining the permission issue.

### No Events Detected
- Check if you have the required permissions
- Run with `-v` flag to see verbose output

### Build Errors
- Make sure all dependencies are installed
- Verify `gcc` and `make` are installed

## License

This project is released under the MIT License.
