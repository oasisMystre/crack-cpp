# chess

Play chess online with anyone, private matches supported.

## Overview

`chess` is a C++20 project built from scratch with SDL3 for graphics and a custom TCP/binary protocol stack for networking.

Right now the codebase is split into two main parts:

- **Graphics and UI (`bins/chess`, `include/chess`)**: An SDL3 + `SDL3_image` rendering loop, RAII wrappers for SDL resources, and a sprite sheet loader (`Sprite2D`) for the piece textures in `resources/pieces.png`.
- **Networking and core libraries (`libs/`, `bins/chat`)**: Custom poll-based async utilities, binary reader/writer encoding, TCP packet framing, and PDU serialization, with a working chat client/server prototype and unit tests.

Board state, move validation, and online matchmaking/private rooms are still being wired together on top of these pieces.

## Requirements

- CMake 3.20 or newer
- A C++20 compiler (Clang or GCC)
- `SDL3` and `SDL3_image`
- `GTest` (for running the test suite)

On macOS with Homebrew:

```sh
brew install cmake sdl3 sdl3_image googletest
```

## Building and Running

From the repository root:

```sh
cmake -S . -B build
cmake --build build -j
```

Run the chess client:

```sh
./build/bins/chess/chess
```

Run the unit tests:

```sh
ctest --test-dir build --output-on-failure
```

## Project Layout

```text
bins/
  chess/        SDL3 chess application and piece sprite sheet
  chat/         TCP client/server prototype using the networking libs
include/        Public headers for chess, graphics, and networking
libs/           async, encoding, graphics, pdu, and tcp static libraries
tests/          GoogleTest suite for encoding, PDUs, and async utilities
```
