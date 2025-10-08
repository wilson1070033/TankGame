# Multiplayer Tank Game

A real-time multiplayer CLI tank battle game based on TCP Socket.

## Features

- Real-time multiplayer combat: Support up to 5 players simultaneously
- Tactical combat: Movement, shooting, one-hit kill
- Obstacle maps: Randomly generated battlefield terrain
- CLI interface: Rendered using Windows Console API
- Multi-threaded architecture: Server efficiently handles multiple clients

## Game Rules

1. **Player count**: 2-5 players
2. **Victory condition**: Last tank standing wins
3. **Controls**:
   - `W/A/S/D`: Move up/left/down/right
   - `Space`: Fire bullet (in the direction of last movement)
4. **Game mechanics**:
   - Bullets kill in one hit
   - Tanks are blocked by obstacles
   - Bullets disappear when hitting walls
   - Multiple bullets can be fired simultaneously

## Build Instructions

### Prerequisites
- CMake 3.10+
- C++17 compiler (Windows support)
- Windows platform (uses Winsock2)

### Build Steps

```bash
# Create build directory
mkdir build
cd build

# Generate CMake project
cmake ..

# Build
cmake --build . --config Release

# Executables are in build/bin/ directory
```

## Running the Game

### 1. Start the Server

```bash
cd build/bin
./server.exe
```

The server will listen for connections on port 8888.

### 2. Start Clients (multiple terminals)

```bash
# Terminal 1
cd build/bin
./client.exe

# Terminal 2
cd build/bin
./client.exe

# ... up to 5 clients
```

## Map Symbols

- `#`: Wall / Obstacle
- `1-5`: Player tanks (number represents player ID)
- `*`: Bullet
- `.`: Empty space

## Project Structure

```
tank_game/
├── tcp_socket.h/cpp      # TCP Socket wrapper
├── game_types.h          # Game data structures
├── game_map.h/cpp        # Map management
├── game_engine.h/cpp     # Game logic engine
├── protocol.h            # Network communication protocol
├── server.cpp            # Server main program
├── client.cpp            # Client main program
└── CMakeLists.txt        # CMake build configuration
```

## Network Protocol

### Client to Server
```
ACTION|player_id|action
```

### Server to Client
```
STATE|tanks_data|bullets_data|game_over|winner_id
```

## Troubleshooting

- Ensure firewall allows port 8888
- Server must be started first
- Client default connection IP is `127.0.0.1`
- Server automatically closes after game ends

## Technical Highlights

- **Multi-threaded design**: Each client handled by independent thread
- **Thread safety**: Mutex protection for shared state
- **Real-time synchronization**: 100ms state broadcast interval
- **Collision detection**: Precise bullet and tank collision logic
- **Custom protocol**: Lightweight text protocol with no third-party dependencies

## Future Enhancements

- Support for custom maps
- Tank health system
- More weapon types
- Spectator mode
- Game replay functionality
- Cross-platform support (Linux/macOS)
