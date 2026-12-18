# 3D Bounce: Neon Run — redesign brief

## Core loop

The ball automatically rolls forward through a three-lane course. The player switches lanes to avoid red hazards, jumps over obstacles when necessary, collects gold orbs, and reaches the finish arch. The chase camera follows the ball and reveals upcoming hazards.

## Gameplay rules

- Three lanes are centred at X = -4, 0 and +4.
- The ball advances along negative Z; its lateral lane movement is smoothed.
- Jumping is a ballistic motion with gravity and a grounded check.
- Hazards use a sphere-versus-axis-aligned-box collision test.
- Each hazard can cause at most one life loss because it is deactivated on impact.
- Collectibles add 100 points; forward progress adds 2 points per world unit travelled.
- The best score is loaded from and saved to `highscore.txt` in the launch working directory.
- The player starts with three lives, shown as three heart icons. Lost hearts become dim; zero lives means Game Over.
- The route is 655 world units long and contains 39 hazard rows plus a collectible near the end.
- Crossing the finish coordinate means victory. Both victory and defeat show a centered end screen and play `assets/over.wav` once if it is installed.

## Camera and visual direction

The fixed third-person follow camera sits above and behind the ball, looking ahead along the track. The course uses a dark navy environment, cyan rails and guide lines, orange-red hazards, a bright cyan ball and gold collectibles. The finish is marked by a glowing-color arch.

## Architecture

`main.cpp` handles the GLFW application lifecycle and samples keyboard state. `Game` consumes input and updates world state with delta time. `drawing` reads game state and renders it through OpenGL 3.3 Core shaders and indexed meshes. `Audio` is an optional adapter around SDL2_mixer. The BMP loader is independent of OpenGL and can be connected to a future texture system.

## Follow-on enhancements

- The current build includes a compact in-game HUD, score/best-score display, three heart indicators, progress bar, and title/end-state overlays using a small built-in bitmap font.
- Add more obstacle types, moving hazards, power-ups and multiple hand-authored levels.
- Add texture atlases and material maps through the BMP/image pipeline or a broader image library.
- Add camera smoothing, screen shake and collision feedback.
- Add controller support, settings and key remapping.
- Add a level editor or data-driven course files (JSON).
