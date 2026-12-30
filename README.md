# Mini Platformer

**[▶ Play it in your browser](https://misbhahaha.github.io/mini-platformer/)**

A 2D platformer written in C and C++ with [raylib](https://www.raylib.com/). Run, jump, stomp enemies, collect coins and reach the flag.

![Gameplay screenshot](screenshot.png)

## Features

- Two levels with checkpoints
- Patrolling enemies you can stomp
- Three lives and a saved high score
- Title screen and pause
- Graphics drawn and sounds generated in code, with no asset files

## Controls

| Key | Action |
| --- | --- |
| A / D or arrow keys | Move |
| Space | Jump |
| P | Pause |
| R | Restart |
| Enter | Start |
| Esc | Quit |

## Build and run

You need Git, CMake 3.16 or newer and a C/C++ compiler. The first build downloads raylib 5.5.

```sh
git clone https://github.com/misbhahaha/mini-platformer.git
cd mini-platformer/files
cmake -B build
cmake --build build
./build/platformer
```

Built and run on an Apple M1 Mac.

## Project layout

- `files/main.cpp`: game logic, levels, drawing and sound (C++)
- `files/physics.c`, `files/physics.h`: gravity and collisions (C)
- `files/CMakeLists.txt`: build setup
