# What the redesign fixes

| Earlier issue in the original code | Replacement in this project |
|---|---|
| `glBegin` / `glEnd` immediate-mode geometry | Indexed meshes uploaded once to VAO/VBO/EBO buffers |
| Display Lists for room, gate, poles and cubes | Reusable cube and sphere meshes, drawn with model matrices |
| Fixed-function lighting and matrix stack | GLSL 3.3 shaders plus explicit view, projection and model matrices |
| GLU `gluPerspective` / `gluLookAt` | Small local matrix implementation; no GLU dependency |
| Movement performed as a side effect of rendering | Game state updates separately using elapsed frame time |
| Frame-dependent `SPEED_OF_BALL` and jump timer | Delta-time movement and gravity-based jump integration |
| Global jump clock shared by the game | Jump velocity and grounded state belong to the `Ball` instance |
| Basic hard-coded boundary collision | Sphere-vs-AABB checks for actual course hazards |
| `drawing` owns a raw `Ball*` and constructs the ball | `Game` owns its ball; renderer reads game state only |
| Global mutable camera/input/game variables | Input is sampled in `main`; game state is encapsulated in `Game` |
| Camera movement and ball movement mixed on arrow keys | Third-person camera follows automatically; arrows/A/D change lanes |
| Hardcoded mouse-width angle calculation | Mouse look removed from this runner design |
| `glutIdleFunc(renderScene)` creates an uncontrolled busy loop | GLFW main loop with V-sync and measured delta time |
| Potentially duplicated `glutSwapBuffers()` | Exactly one `glfwSwapBuffers()` in the application loop |
| Uninitialized Ball fields | Ball members have safe in-class defaults |
| Zero-vector normalization can divide by zero | `Vec3f::normalized()` safely returns a zero vector for near-zero length |
| `operator<<` writes to `cout` instead of the supplied stream | Stream operator writes to its `output` argument |
| Custom `auto_array` ownership transfer | `Image` owns pixels through `std::vector` |
| BMP loader uses assertions and limited checks | BMP loader returns an error for unsupported or truncated input; supports uncompressed 24/32-bit Windows BMPs, padding and both row orientations |
| GL resources may be released after context destruction | Renderer resources are explicitly shut down before GLFW destroys the context |
| SDL audio is mandatory to compile/run | SDL2_mixer is optional and audio failure does not prevent gameplay |

## Intentional design changes

- The old corridor and fixed scene layout are replaced with a three-lane obstacle course.
- The camera is now a third-person chase camera rather than a manually moved free camera.
- Input and controls have been simplified around lane changes and jumping.
- The new course uses procedural meshes and colors. The BMP loader remains available, but the old texture assets were not present in the supplied source material and are not required by this build.

## Gameplay additions in this update

- Score is calculated from distance travelled (2 points per unit) plus 100 points per collectible.
- High score persists in `highscore.txt`; it is loaded at startup and saved when a run ends or the application exits.
- The course has been extended from roughly 160 to 655 world units, with 39 hazard rows and a finish arch positioned from the shared game endpoint.
- The renderer draws score, high score, progress, three heart icons, and centered ready/win/loss overlays. The heart icons dim as lives are lost.
- `Audio` independently loads `assets/jump.wav` and `assets/over.wav`. The latter plays once when the game transitions from Running to Won or Lost. SDL2_mixer and the WAV files remain optional.
