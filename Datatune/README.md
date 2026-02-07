# DataTune - Advanced Music Player with Data Structure Visualization

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](https://opensource.org/licenses/MIT)
[![Platform: Linux/macOS](https://img.shields.io/badge/Platform-Linux%2FmacOS-lightgrey.svg)](https://www.gtk.org/)
[![Language: C](https://img.shields.io/badge/Language-C-blue.svg)](https://en.cppreference.com/w/c)

A sophisticated music player that combines powerful music management with real-time data structure visualization. Built with GTK3 and SQLite, DataTune offers a seamless listening experience while demonstrating core computer science concepts in action.

## ✨ Features

### 🎵 Music Playback
- **Multi-format Support**: MP3 and popular audio formats
- **Smart Playlists**: Dynamic playlist management
- **Audio Visualization**: Real-time visual feedback
- **Playback Controls**: Play, pause, skip, shuffle, repeat modes
- **Crossfade**: Smooth transitions (0-10s)

### 👥 Social Features
- **User Accounts**: Secure authentication
- **Friend System**: Add and manage friends
- **Blend Playlists**: Collaborative playlists
- **Activity Feed**: See what friends are playing

### 🏗️ Data Structure Visualization
- **Linked List**: Playlist management
- **Stack**: Recently played (LIFO)
- **Queue**: Up next (FIFO)
- **Real-time Updates**: Visual representation

## 🛠️ Technology Stack

| Component       | Technology           |
|-----------------|----------------------|
| **Language**   | C11                  |
| **GUI**        | GTK3                 |
| **Database**   | SQLite3              |
| **Networking** | libcurl              |
| **Build**      | Make                 |

## 🚀 Getting Started

### Prerequisites
- GCC/Clang compiler
- GTK3 development libraries
- SQLite3
- libcurl

#### macOS
```bash
brew install gtk+3
```

#### Ubuntu/Debian
```bash
sudo apt update
sudo apt install build-essential libgtk-3-dev libsqlite3-dev libcurl4-openssl-dev
```

### Installation
1. **Clone the repository**
   ```bash
   git clone https://github.com/yourusername/DataTune.git
   cd DataTune
   ```

2. **Build the project**
   ```bash
   make clean
   make
   ```

3. **Initialize the database**
   ```bash
   sqlite3 datatune.db < schema.sql
   ```

4. **Run the application**
   ```bash
   ./datatune
   ```

## 📂 Project Structure

```
DataTune/
├── src/                    # Source files
│   ├── main.c             # Application entry point
│   ├── gui.[ch]           # GTK interface
│   ├── db.[ch]            # Database layer
│   ├── player.[ch]        # Audio playback
│   ├── server.[ch]        # Network communication
│   ├── ds_linkedlist.[ch] # Linked List
│   ├── ds_stack.[ch]      # Stack
│   └── ds_queue.[ch]      # Queue
├── songs/                 # Music directory
├── images/                # Album art
├── schema.sql             # Database schema
└── Makefile               # Build configuration
```

## 🔍 How It Works

### 1. User Authentication
- Secure registration with password hashing
- Session management
- Profile customization

### 2. Music Playback
- Load and play audio files
- Manage playlists
- Visualize audio output

### 3. Social Features
- Add/remove friends
- View online status
- Collaborative playlists

### 4. Data Structures
- **Linked List**: Track management
- **Stack**: Playback history
- **Queue**: Upcoming tracks

## 🔒 Security Features

- **Password Hashing**: Secure credential storage
- **Session Management**: Secure user sessions
- **Input Validation**: Protection against injection
- **Memory Safety**: Bounds checking and NULL validation

## 🛠️ Development

### Building from Source
```bash
git clone https://github.com/yourusername/DataTune.git
cd DataTune
make
```

### Code Style
- 4-space indentation
- Doxygen-style comments
- Function documentation

### Testing
Run tests with:
```bash
make test
```

## 📈 Performance Optimizations

- Memory-efficient data structures
- Optimized database queries
- Lazy loading of resources
- Asynchronous UI updates

## 🤝 Contributing

1. **Fork** the repository
2. Create a feature branch: `git checkout -b feature/NewFeature`
3. Commit your changes: `git commit -m 'Add some NewFeature'`
4. Push to the branch: `git push origin feature/NewFeature`
5. Open a **Pull Request**

## 📄 License

Distributed under the MIT License. See `LICENSE` for more information.

## 👨‍💻 Author

**Naitik Dhiman**  
B.Tech CSE Student  
III-Semester Project (DSA_PBL)

## 📅 Last Updated
February 2024
