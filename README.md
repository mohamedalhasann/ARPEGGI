# ARPEGGI

A short first-person exploration game inspired by the atmosphere and progression of Radiohead’s *Weird Fishes/Arpeggi*. Follow the amber fish from a submerged observation gallery through the Depths and a chromatic reef. The full route takes about four minutes at walking speed, with side rooms to explore.

## Play

On Debian or Ubuntu, install the build tools and graphics development packages once.

```sh
sudo apt install build-essential cmake libgl-dev libglx-dev libglfw3-dev
```

On Fedora, install the equivalent packages.

```sh
sudo dnf install gcc make cmake libglvnd-devel glfw-devel
```

Build and launch from the repository root in a graphical desktop session.

```sh
make
./cub3D
```

MLX42 is included. If GLFW 3.3 development files are unavailable, CMake downloads and builds a pinned GLFW release. This path needs internet access on the first build and the X11 development packages. On Debian or Ubuntu, install `xorg-dev`. On Fedora, install `libXcursor-devel libXi-devel libXinerama-devel libXrandr-devel`. A system GLFW installation works offline. Install the SDL2 runtime if you want sound.

- **WASD** moves. Hold **Shift** to sprint. **Mouse** or the **arrow keys** look around, including up and down.
- **E** interacts with doors and the sunken instrument.
- **Esc** pauses. **F11** toggles fullscreen.
- Use **Up/Down** and **Enter** or the mouse in menus. Use **Left/Right** to change settings.

The game defaults to 384×216 and uses nearest-neighbor scaling. To choose a different internal resolution, pass `--resolution 320x180`. The Settings menu includes volume, mouse sensitivity, fullscreen and camera motion.

The local WAV you added starts when you open the first passage door and the shoal beyond it comes into view. **Esc** pauses the track during exploration. To use a different PCM WAV, add `--music /path/to/file.wav`. The game uses synthesized underwater ambience until the cue.

The ARPEGGI level uses the existing `cub3D` executable, parser, player movement, ray traversal, and MLX42 loop. It adds animated materials, creatures, and interactions using an optional `AR` section in a `.cub` map.

[Asset manifest and credits](assets/MANIFEST.md) · [World format](maps/ARPEGGI.md)

### Gallery and frame capture

```sh
./cub3D maps/arpeggi-gallery.cub
./cub3D maps/arpeggi-gallery.cub --frame /tmp/gallery.ppm
```

The gallery is a small visual test room. Frame capture uses the game renderer and works without a display. Add `--title` to include the title menu, or `--view X Y DEGREES` to position the camera. Use `--pitch DEGREES` to look up or down in the capture.

---

*This project has been created as part of the 42 curriculum by malhassa and yabuawad.*

# cub3D

## Description

`cub3D` is a raycasting project inspired by wolf3d game

its goal is to turn a simple two-dimensional map into a first-person view that
looks three-dimensional.

the map is made of a grid where some cells are walls and others are open
spaces.
the player starts in one of the open cells and can move around the
map. for every vertical column of the window, the program sends a ray from the
player in the direction of the camera. the ray travels through the map using
the DDA algorithm until it reaches a wall.

the distance between the player and the wall controls how tall that wall is
drawn on screen. close walls appear tall and distant walls appear short. the
program also chooses the correct wall texture based on the side that the ray
hits, then draws the floor and ceiling with their configured colours.

alongside the renderer,  the project checks that map files are valid, verifies
that the map is closed, loads the required textures, and prevents the player
from walking through walls

## Instructions

### Requirements

See the [build and launch instructions above](#play).

### Compile

From the repository root:

```sh
make
```

this builds the MLX42 library and libft before creating the `cub3D` executable.
to remove object files, run `make clean`. To remove all generated files and
the executable, run `make fclean`.

### Run

pass one `.cub` map file to the executable: (there are ready valid,invalid maps)

```sh
./cub3D maps/map.cub
```

controls:

- `W` and `S`: move forward and backward
- `A` and `D`: move left and right
- left and right arrow keys: rotate the view
- `Esc`: close the window

### Map format

a map file contains four wall texture paths, floor and ceiling colours, and a
closed map. the required identifiers are `NO`, `SO`, `WE`, `EA`, `F`, and `C`.
the map uses `1` for walls, `0` for walkable space, and one player start
character: `N`, `S`, `E`, or `W`. the map must have exactly one player and must
be enclosed by walls

## Resources

- [Introduction to Raycasting](https://lodev.org/cgtutor/raycasting.html)
- [Ray-Casting Tutorial](https://permadi.com/1996/05/ray-casting-tutorial-table-of-contents/)
- [raycasting basics](https://splashkit.io/guides/physics/6-raycasting-basics/)
- [what is DDA algorithm](https://en.wikipedia.org/wiki/Digital_differential_analyzer)


AI was used to help define and explain the mathematical and raycasting
formulas, as well as the colour and texture calculations used in the project








