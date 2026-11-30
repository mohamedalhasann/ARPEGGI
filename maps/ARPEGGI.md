# ARPEGGI worlds

Start with the usual `.cub` texture and color headers, then add an `AR` line. The lines immediately after `AR` form a rectangular grid up to 128×128 with a solid perimeter. A line containing `--` starts the directive section. Blank lines and comments beginning with `#` are allowed in the directive section.

| Character | Meaning |
| --- | --- |
| `0` | Attraction |
| `1` | The Depths |
| `2` | Arpeggi |
| `3` | Escape |
| `@` | Player start |
| `A–K` | Navy, turquoise, damaged tile, concrete, rock, moss, weedstone, coralstone, ripple, prism, metal |
| `L–P` | Observation window, static door surface, static exit surface, mural, panel |
| `Q` | Mirror with a live fish reflection. Adjacent mirror tiles share a frame. |
| `+` | Interactable door |
| `?` | Hidden passage unlocked by the relay |
| `$` | Interactable exit door |
| `o` | Relay interaction cell |
| `!` | Ending trigger |

An interactable door runs north–south when solid tiles directly flank it to the north and south. Otherwise it runs east–west. Walkable special cells inherit the nearest adjacent room marker.

- `angle RADIANS` sets the starting view. Zero looks right on the grid and positive angles turn clockwise.
- `speed UNITS_PER_SECOND` sets walking speed.
- `guidepoint X Y` extends the guide’s route in file order. Each pair needs a clear straight segment. Door cells count as part of the route.
- `ceiling X0 Y0 X1 Y1 HEIGHT` sets the ceiling height in an inclusive rectangle. Defaults to one world unit. A height of zero opens onto the water above. Roofed heights range from 1 to 8 units.
- `shaft X Y RADIUS STRENGTH` places a descending light shaft at a walkable point. Radius ranges from 0.1 to 4 units and strength is greater than zero and at most 1.
- `light X Y RADIUS GAIN` adds a diffuse light pool to nearby surfaces. Radius is 1–16 and gain is greater than zero and at most 1.
- `KIND X Y HEIGHT SIZE DRIFT` places an actor. Its height is measured from the floor. The kind is the sprite filename without its frame number or extension. See the [asset manifest](../assets/MANIFEST.md#transparent-billboards) for the fish, creatures, plants, and particles. Use the guidepoint route for the navigation fish. The static `guide` kind is available for visual fixtures.
- `encounter KIND X Y HEIGHT SIZE DRIFT [DELAY]` places a fish in the shoal. Use a fish kind or `angler`. The optional delay sets the reveal time in seconds after the door opens, or after Start for a shoal without a door.
- `music shoal` cues the track when a fish from an `encounter` record first comes into view. Add door grid coordinates as in `music shoal 40 35` to reveal the shoal only after that door opens. Other maps can use `music exit` for a `$` door or `music area 2` for entry into area 2. The track is cued once per playthrough.
- `fixture` allows a gallery without a relay and ending trigger.

Coordinates are continuous with the top-left cell starting at `0,0`. An actor at `2.5 4.5` is centered in the third column and fifth row.
