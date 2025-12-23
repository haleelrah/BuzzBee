ls# Music Player Widget

A GTK3-based GUI music player that loads and plays MP3 files from a local directory.

## Features

- **GTK3 GUI** with playlist listbox and playback controls
- **MP3 Playback** using libmpg123 and libao for audio output
- **Directory Scanning** to automatically discover .mp3 files
- **Playback Controls**: Play, Next, Previous buttons
- **Track Selection** via clickable playlist

## Prerequisites

Install required dependencies:

**Fedora/RHEL:**
```bash
sudo dnf install gtk3-devel mpg123-devel libao-devel
```

**Ubuntu/Debian:**
```bash
sudo apt-get install libgtk-3-dev libmpg123-dev libao-dev
```

**Arch:**
```bash
sudo pacman -S gtk3 mpg123 libao
```

## Building

```bash
make clean && make
```

The executable `music_player_widget` will be created in the project root.

## Running the Player

```bash
# Use default music directory (./music)
./music_player_widget

# Or specify a custom music directory
MUSIC_DIR=/path/to/your/music ./music_player_widget
```

## How to Use

1. **Start the application** - It will scan the music directory for .mp3 files
2. **Select a track** - Click on any track in the playlist listbox
3. **Play** - Click the "Play" button to start playback
4. **Navigate** - Use "Previous" and "Next" buttons to change tracks
5. **Close** - Close the window to exit the application

## Project Structure

```
music-player-widget/
├── include/
│   └── config.h          # Configuration settings
├── src/
│   ├── main.c            # Application entry point
│   ├── player.c/h        # Playback engine (mpg123 + libao)
│   ├── playlist.c/h      # Playlist management & MP3 discovery
│   ├── ui.c/h            # GTK3 GUI implementation
├── music/                # Default music directory
├── Makefile              # Build configuration
└── README.md             # This file
```

## Architecture

- **Player**: Handles MP3 decoding and audio playback using mpg123 + libao in a separate thread
- **Playlist**: Scans directories for .mp3 files using dirent.h
- **UI**: GTK3 application with listbox, label, and button controls
- **Main**: Coordinates initialization and GTK event loop

## Notes

- Place .mp3 files in `./music/` directory before running
- The player runs audio playback in a background thread to keep UI responsive
- Playback stops when a new track is selected or the app closes

to be continued

