# Battleship

A 2D Battleship game built in C++ with SFML 3, playable between two machines over a LAN using raw TCP sockets.

## Features

- **Drag-and-drop ship placement** with offset-based dragging, right-click rotation, grid snapping, and overlap/out-of-bounds validation. Ships lock in place once you press Ready.
- **LAN multiplayer** over `sf::TcpListener` / `sf::TcpSocket`. One player hosts (their local IP is displayed), the other joins by typing that IP.
- **Tagged-message gameplay protocol** over `sf::Packet` (`ATTACK`, `HIT_RESULT`, `SUNK_SHIP`, `GAME_END`) that keeps both players' turn state in sync.
- **Defender-authoritative hit resolution.** The defending machine decides hit, miss or sunk and reports the result, so the opponent's ship positions are never sent until a ship is sunk.
- **Bonus turns.** A hit keeps your turn, a miss passes it. A request-in-flight guard stops a player from firing again before the result of their last shot arrives.
- **Sunk-ship detection.** When a ship is destroyed, its cells are revealed and highlighted on the attacker's tracking board and the ship itself is recoloured on the defender's board.
- **Hit markers and a game-over board.** Hits are marked with X's, and the game-over screen shows your own board with every hit you took.
- **Win detection and rematch.** First to land 15 hits (5 + 4 + 3 + 2 + 1) wins. Either player can offer a rematch, and when both agree, both boards reset on the same connection.
- **Disconnect handling** with a dedicated screen if the opponent drops.

## How a game plays

1. The host picks **Server** and the joiner picks **Client**, then enters the host's IP.
2. Both players drag their five ships onto their board (right-click rotates) and press **Ready**. Ready is only available when all ships are placed and none overlap or hang off the board.
3. When both are ready, battle begins. The host (Player 1) shoots first.
4. Click a cell on the tracking board to fire. Hit and you go again, miss and the turn passes.
5. The first player to hit all 15 ship cells wins. Both players then land on a game-over screen where they can offer a rematch.

## Architecture

The game is a screen state machine driven from a single main loop:

```
Host:    CONNECTING -> WAITING_FOR_CLIENT -> PLACING_SHIPS -> GAMEPLAY_LOOP -> GAME_OVER
Client:  CONNECTING ----------------------> PLACING_SHIPS -> GAMEPLAY_LOOP -> GAME_OVER
                                                 ^                               |
                                                 +--------- rematch -------------+
 
Placing ships, gameplay and game over -> DISCONNECTED if the opponent drops
```

**Core types**
- `Ship`: length, board position, orientation, drag state, and per-ship hit count
- `Player`: five ships, a 10x10 board, a 10x10 tracking board (what you know about the opponent), ship locations for hit resolution, turn and ready flags, and the hit-marker lists
- `UI`: all the `sf::Text` and `sf::RectangleShape` objects, grouped in one place
- `GameState`: per-screen display flags (button colours) set during update and read during render

**Update / render split.** The ship-placement and game-over screens are separated into `update...Screen` (input, networking, state changes) and `render...Screen` (drawing only) functions. The remaining screens still live inline in `main()` and are being migrated to the same pattern.

**Networking model**
- The host is always Player 1 and the client is always Player 2
- The client connects with a blocking `connect()` and a 5-second timeout. After the connection succeeds, the socket switches to non-blocking so the render loop never stalls waiting on the network
- Each turn: the attacker sends `ATTACK(row, col)`. The defender resolves it locally, updates its own board, and replies `HIT_RESULT(hit, row, col)`. If that hit finished a ship, the defender also sends `SUNK_SHIP` listing the ship's cells
- The attacker that lands the 15th hit sends `GAME_END`

| Message | Payload |
|---|---|
| `ATTACK` | `row`, `col` |
| `HIT_RESULT` | `hit` (bool), `row`, `col` |
| `SUNK_SHIP` | `count`, then `count` x (`row`, `col`) |
| `GAME_END` | none |

The ready signal in ship placement and the play-again signal on the game-over screen are currently sent as bare bools rather than tagged messages (see Known Limitations).

## Project Structure

| File | Purpose |
|---|---|
| `main.cpp` | The game: connection setup, ship placement, gameplay, game over and rematch, and disconnect handling |
| `Network.cpp` / `Network.h` | TCP helpers: `startHosting`, `tryAccept`, `connectToHost` |
| `CMakeLists.txt` | Build configuration |
| `AsapSharp.ttf` | Font used by the game |

## Requirements

- SFML 3.1.0 (Window, Graphics, Audio, Network components)
- CMake 3.24 or newer
- A C++17 compiler (built and tested with GCC 14.2.0 / MinGW on Windows)

## Building

`CMakeLists.txt` currently sets the SFML location directly, so edit this line to point at your SFML install before configuring:

```cmake
set(SFML_DIR C:/mingw64-sfml/SFML-3.1.0/lib/cmake/SFML)
```

Then:

```bash
cmake -B build
cmake --build build
```

This produces one executable, `NetworkingTest`. It links SFML statically along with the MinGW runtime (`-static -static-libgcc -static-libstdc++`), so the resulting `.exe` has no external DLL dependencies. Those link flags are MinGW-specific.

**Font file:** the game loads `AsapSharp.ttf` from a relative path. CMake copies it into the build directory with `configure_file()`, so it works right after building. If you move or share the `.exe` on its own, copy `AsapSharp.ttf` next to it or the game will fail to start.

## Running (LAN multiplayer)

1. One player launches `NetworkingTest` and chooses **Server**. The app shows its local IP ("Hosting on: `<ip>`").
2. The other player launches `NetworkingTest`, chooses **Client**, types the host's IP and presses Enter.
3. Both players place their ships and press **Ready**.
4. Take turns firing at the tracking board until one side wins.
5. On the game-over screen, either player can click the rematch button. When both have, a new round starts on the same connection.

**Note:** this is LAN-only and does no NAT traversal, so both machines need to be on the same local network. Port 53000 must be allowed through any local firewall. On Windows, the host machine's firewall prompt is the most common reason a join attempt fails.

## Known Limitations

- LAN only, no internet play (no NAT traversal or relay server)
- No reconnection after a disconnect, the match ends
- Ready and play-again messages are untyped bools, while the gameplay messages are tagged
- Fixed 1920x1080 window, with hardcoded pixel positions
- Hosting does not yet handle a failed `listen()` (for example, port already in use) or a missing local IP

## Possible Future Work

- Finish the update/render split for the remaining screens and keep `main()` as a thin loop
- Tag the ready and rematch messages so the whole protocol is typed
- Replace colour-based board state with an explicit cell-state grid
- Sprites, sound effects and animations
- NAT traversal or a lightweight relay server for non-LAN play
- Reconnect-on-drop instead of ending the match
 