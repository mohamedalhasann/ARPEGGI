# ARPEGGI asset manifest

The texture palette starts with navy grout, blue ceramic and oxidized turquoise, recedes into blue-black stone and muted sea green, then shifts through plum, rust and peach. The guiding fish carries a consistent amber accent through the first three areas.

Dimensions are per frame. Numbered PNGs are separate animation frames beginning at zero. Runtime images are exported as RGBA. The build uses the exported images directly. To regenerate them, run `python3 tools/arpeggi_assets.py` with ImageMagick and the original packs in `weird-fishes/` or `texturess/`.

## Sources and terms

- **Original** means pixel designs or sound synthesis created for the ARPEGGI project with Codex assistance. The original runtime art, glyphs and synthesized audio are offered under [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/).
- **SBS Tiny** means Screaming Brain Studios’ Tiny Texture Pack 2, 128×128 edition. **SBS Abstract** means its Seamless Abstract Pack, 128×128 edition. Both supplied packs contain a CC0 1.0 license. Their material images were resized where needed, color-quantized and dithered, then detailed for the game as indicated below.
- **Deep-sea Creatures** is by PixelCampGames, also credited as pixel_emm. Its supplied sprite sheet is 96×1488. All 31 rows were extracted into original-size frames and are redistributed under CC BY-SA 4.0. The original colors and frame pixels are retained. [Creator’s asset page](https://pixelcampgames.itch.io/deep-sea-creatures) · [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/)

## Wall textures

Files are in `textures/walls/`. All have one frame. Doors, windows, and the mural are individual surfaces.

| PNG | Purpose | Dimensions | Author and source |
| --- | --- | --- | --- |
| `navy` | Navy ceramic wall | 64×64 | Original |
| `turquoise` | Turquoise ceramic wall | 64×64 | Original |
| `damaged` | Cracked and chipped tile | 64×64 | Original |
| `concrete` | Submerged concrete | 64×64 | SBS Tiny Stone 07 |
| `rock` | Blue-black ocean rock | 64×64 | SBS Tiny Stone 11 |
| `moss` | Moss-covered stone | 64×64 | SBS Tiny Stone 05 |
| `weedstone` | Rock with aquatic growth | 64×64 | SBS Tiny Stone 11 with original vegetation |
| `coralstone` | Coral-covered stone | 64×64 | SBS Tiny Stone 11 with original coral |
| `ripple` | Blue-purple interference bands | 128×128 | SBS Abstract 42 |
| `prism` | Warm geometric bands | 128×128 | SBS Abstract 36 |
| `metal` | Submerged facility ribs | 64×64 | SBS Tiny Metal 05 |
| `window` | Observation frame with transparent panes | 64×64 | Original frame on SBS Tiny Metal 05 |
| `door` | Dark lifting passage door | 64×64 | Original detail on SBS Tiny Metal 05 |
| `exit` | Illuminated lifting door and opening surround | 64×64 | Original detail on SBS Tiny Metal 05 |
| `mural` | Ceramic fish plaque | 64×64 | Original mural on SBS Tiny Metal 01 |
| `panel` | Worn architectural panel | 64×64 | SBS Tiny Metal 01 |
| `mirror` | Framed glass for the player reflection | 64×64 | Original |

## Floors and ceilings

| PNG under `textures/` | Purpose | Dimensions | Frames | Author and source |
| --- | --- | --- | --- | --- |
| `floors/sand` | Sand patches | 64×64 | 1 | SBS Tiny Dirt 13 |
| `floors/stone` | Dark stone | 64×64 | 1 | SBS Tiny Stone 11 |
| `floors/ceramic` | Blue tile | 64×64 | 1 | Original |
| `floors/concrete` | Cracked concrete | 64×64 | 1 | SBS Tiny Stone 15 |
| `floors/prism` | Chromatic interference pattern | 128×128 | 1 | SBS Abstract 48 |
| `ceilings/water` | Dark submerged surface | 64×64 | 1 | SBS Tiny Stone 07 |
| `ceilings/architecture` | Worn architectural panel | 64×64 | 1 | SBS Tiny Metal 01 |
| `ceilings/caustics_0`–`3` | Moving water reflections | 64×64 | 4 | Original periodic pixel pattern |
| `ceilings/prism` | Abstract illuminated ceiling | 128×128 | 1 | SBS Abstract 06 |

## Transparent billboards

| PNG under `sprites/` | Purpose | Dimensions | Frames | Author and source |
| --- | --- | --- | --- | --- |
| `fish/school_0`–`1` | Small schooling fish | 48×48 | 2 | Deep-sea Creatures row 23 |
| `fish/guide_0`–`1` | Amber guiding fish | 48×48 | 2 | Deep-sea Creatures row 24 |
| `fish/deep_0`–`1` | Violet deep-sea fish | 48×48 | 2 | Deep-sea Creatures row 28 |
| `creatures/angler_0`–`1` | Anglerfish | 48×48 | 2 | Deep-sea Creatures row 10 |
| `creatures/jelly_0`–`1` | Luminous jelly | 48×48 | 2 | Deep-sea Creatures row 12 |
| `creatures/siphon_0`–`1` | Drifting siphonophore | 48×48 | 2 | Deep-sea Creatures row 15 |
| `creatures/dumbo_0`–`1` | Dumbo octopus | 48×48 | 2 | Deep-sea Creatures row 1 |
| `creatures/sea_angel_0`–`1` | Sea angel | 48×48 | 2 | Deep-sea Creatures row 2 |
| `fish/gulper_0`–`1` | Gulper fish | 48×48 | 2 | Deep-sea Creatures row 3 |
| `creatures/isopod_0`–`1` | Giant isopod | 48×48 | 2 | Deep-sea Creatures row 4 |
| `creatures/vampire_squid_0`–`1` | Vampire squid | 48×48 | 2 | Deep-sea Creatures row 5 |
| `creatures/veil_squid_0`–`1` | Veil squid | 48×48 | 2 | Deep-sea Creatures row 6 |
| `fish/blobfish_0`–`1` | Blobfish | 48×48 | 2 | Deep-sea Creatures row 7 |
| `fish/snipe_eel_0`–`1` | Snipe eel | 48×48 | 2 | Deep-sea Creatures row 8 |
| `creatures/red_crab_0`–`1` | Red crab | 48×48 | 2 | Deep-sea Creatures row 9 |
| `fish/viperfish_0`–`1` | Viperfish | 48×48 | 2 | Deep-sea Creatures row 11 |
| `fish/barreleye_0`–`1` | Barreleye | 48×48 | 2 | Deep-sea Creatures row 13 |
| `fish/golden_fish_0`–`1` | Golden fish | 48×48 | 2 | Deep-sea Creatures row 14 |
| `creatures/spider_crab_0`–`1` | Spider crab | 48×48 | 2 | Deep-sea Creatures row 16 |
| `fish/dragonfish_0`–`1` | Dragonfish | 48×48 | 2 | Deep-sea Creatures row 17 |
| `fish/coelacanth_0`–`1` | Coelacanth | 48×48 | 2 | Deep-sea Creatures row 18 |
| `fish/ghost_shark_0`–`1` | Ghost shark | 48×48 | 2 | Deep-sea Creatures row 19 |
| `fish/orange_roughy_0`–`1` | Orange roughy | 48×48 | 2 | Deep-sea Creatures row 20 |
| `creatures/tube_worms_0`–`1` | Tube worm cluster | 48×48 | 2 | Deep-sea Creatures row 21 |
| `creatures/anemone_crab_0`–`1` | Anemone crab | 48×48 | 2 | Deep-sea Creatures row 22 |
| `fish/parrotfish_0`–`1` | Parrotfish | 48×48 | 2 | Deep-sea Creatures row 25 |
| `creatures/nautilus_0`–`1` | Nautilus | 48×48 | 2 | Deep-sea Creatures row 26 |
| `fish/tripodfish_0`–`1` | Tripodfish | 48×48 | 2 | Deep-sea Creatures row 27 |
| `creatures/sea_snail_0`–`1` | Sea snail | 48×48 | 2 | Deep-sea Creatures row 29 |
| `fish/pelican_eel_0`–`1` | Pelican eel | 48×48 | 2 | Deep-sea Creatures row 30 |
| `creatures/pale_jelly_0`–`1` | Pale jelly | 48×48 | 2 | Deep-sea Creatures row 31 |
| `creatures/relic` | Sunken instrument and relay housing | 48×48 | 1 | Original |
| `plants/kelp_0`–`1` | Swaying kelp | 48×48 | 2 | Original |
| `plants/coral` | Branching coral | 48×48 | 1 | Original |
| `particles/bubble` | Rising bubbles | 32×32 | 1 | Original |
| `particles/mote` | Suspended particles | 32×32 | 1 | Original |
| `particles/polyp` | Small glowing polyp | 32×32 | 1 | Original |
| `particles/signal` | Active instrument light and amber route lamps | 32×32 | 1 | Original |

Sheet rows above are one-based. Sprite motion, mirrored profiles, and particle movement are rendered by the game.

## Font and audio

| Asset | Purpose | Format | Author and source |
| --- | --- | --- | --- |
| `fonts/glyphs.h` | Title, settings and interaction lettering | 5×7 bitmap glyphs | Original |
| `srcs/game/arpeggi_audio.c` | Area-dependent ambience, bubbles, and interaction tones | Synthesized stereo, 48 kHz | Original |
| `audio/Radiohead_-_Weird_FishesArpeggi_(Instrumental_Original).wav` | Optional local music | WAV, converted to 48 kHz stereo at runtime | User-supplied and excluded from version control |
