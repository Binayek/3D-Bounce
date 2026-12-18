# 3D Bounce: Neon Run
## About the Project

**3D Bounce: Neon Run** is a 3D arcade-style running game developed using C++ and OpenGL as an independent exploration of Computer Graphics and Visualization.

The project was inspired by my Computer Graphics coursework at Tribhuvan University. While the course introduced the theoretical foundations of computer graphics, there was limited opportunity for practical implementation and hands-on laboratory experience. This motivated me to independently explore the subject and put the concepts I had studied into practice by developing an interactive 3D game.

Through this project, I explored 3D transformations, geometric modeling, perspective projection, rendering, lighting, object animation, and real-time user interaction. Rather than implementing these concepts as isolated exercises, I brought them together in a single application to better understand how computer graphics works in a practical environment.

The development involved self-learning, experimentation, and AI-assisted problem-solving, making this project both a practical application of academic concepts and a personal learning experience.

## Build on Ubuntu / Debian

Install the required development packages:

```bash
sudo apt update
sudo apt install build-essential cmake libgl1-mesa-dev libglfw3-dev libglew-dev
```

Optional audio effects:

```bash
sudo apt install libsdl2-dev libsdl2-mixer-dev pkg-config
```

Build and run:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/3d_bounce
```

Run the gameplay smoke test:

```bash
ctest --test-dir build --output-on-failure
```

To enable both sound effects, place these files in the `assets/` folder:

```text
assets/jump.wav   # played when the ball jumps
assets/over.wav   # played once on game over or course completion
```

The game still works without either WAV file. The audio system prints a message when an optional sound is missing.

To force a build without SDL audio:

```bash
cmake -S . -B build -DBOUNCE_ENABLE_AUDIO=OFF
cmake --build build -j
```

## Controls

| Input | Action |
|---|---|
| Enter | Start from the ready screen |
| A / Left Arrow | Move one lane left |
| D / Right Arrow | Move one lane right |
| Space | Jump (only when grounded) |
| S / Down Arrow | Brake |
| R | Restart after winning or losing |
| Escape | Quit |

The score increases by 2 points per world unit travelled and 100 points per collectible. The best score is saved to `highscore.txt` in the directory from which the game is launched, and is retained between runs. The route is approximately 655 world units long. You begin with three lives, displayed as three hearts in the HUD. Hitting a hazard consumes one life; the corresponding heart dims. Reaching zero lives displays **GAME OVER**; reaching the finish displays **COURSE CLEARED**. Both end states play `assets/over.wav` once when that file is available, and both can be restarted with R.

## Source layout

```text
include/
  audio.h       Optional SDL2_mixer wrapper
  drawing.h     Renderer interface (legacy class name retained)
  game.h        Ball, obstacles, collectibles, input and game state
  loadBMP.h     Safe BMP image container and loader interface
  vec3f.h       3D vector math
src/
  audio.cpp
  drawing.cpp   OpenGL 3.3 core renderer, shaders and generated meshes
  game.cpp      Delta-time movement, jumping, collisions and scoring
  loadBMP.cpp   Validated 24/32-bit uncompressed BMP reader
  main.cpp      GLFW window, input polling, update/render loop and cleanup
  vec3f.cpp
 tests/
  game_smoke.cpp
```


