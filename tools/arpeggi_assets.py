"""Build ARPEGGI's runtime art from the supplied packs and original pixel designs."""
from pathlib import Path
from math import sin, cos, tau
import random
import struct
import subprocess
import zlib

ROOT = Path(__file__).resolve().parents[1]
ASSETS = ROOT / "assets"
SOURCE = ROOT / "weird-fishes"
if not SOURCE.is_dir() and (ROOT / "texturess").is_dir():
    SOURCE = ROOT / "texturess"
CLEAR = (0, 0, 0, 0)


def run(*args):
    return subprocess.check_output(["convert", *map(str, args)])


def rgb(hex_color):
    return tuple(bytes.fromhex(hex_color)) + (255,)


class Pixels:
    def __init__(self, size, base=CLEAR):
        self.size = size
        self.data = [base] * (size * size)

    def put(self, x, y, color, wrap=False):
        if wrap:
            x, y = x % self.size, y % self.size
        if 0 <= x < self.size and 0 <= y < self.size:
            self.data[y * self.size + x] = color

    def box(self, x, y, w, h, color):
        for dy in range(h):
            for dx in range(w):
                self.put(x + dx, y + dy, color)

    def line(self, a, b, width, color):
        n = max(abs(a[0] - b[0]), abs(a[1] - b[1]), 1)
        for i in range(n + 1):
            x, y = (round(a[k] + (b[k] - a[k]) * i / n) for k in (0, 1))
            self.box(x - width // 2, y - width // 2, width, width, color)

    def oval(self, x, y, rx, ry, color):
        for j in range(-ry, ry + 1):
            for i in range(-rx, rx + 1):
                if (i / rx) ** 2 + (j / ry) ** 2 <= 1:
                    self.put(x + i, y + j, color)

    def save(self, path):
        def chunk(kind, data):
            return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))

        n = self.size
        raw = b"".join(b"\0" + bytes(c for p in self.data[y*n:(y+1)*n] for c in p) for y in range(n))
        target = ASSETS / (path + ".png")
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", n, n, 8, 6, 0, 0, 0))
                           + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))


def source_texture(path, palette, size):
    raw = run(path, "-background", "black", "-alpha", "remove", "-filter", "box",
              "-resize", f"{size}x{size}!", "-colorspace", "gray", "-depth", "8", "gray:-")
    colors = [rgb(c) for c in palette.split()]
    if len(raw) != size * size:
        raise ValueError(f"Unexpected texture dimensions for {path}")
    art = Pixels(size)
    for i, value in enumerate(raw):
        x, y = i % size, i // size
        ordered = ((0, 4), (6, 2))[y % 2][x % 2] / 8
        art.data[i] = colors[min(len(colors)-1, int(value * (len(colors)-1) / 255 + ordered))]
    return art


def tiled(name, group, index, palette, size=64):
    folder = next(SOURCE.glob("SBS - Tiny*")) / "128x128" / group
    art = source_texture(folder / f"{group}_{index:02}-128x128.png", palette, size)
    art.save(name)
    return art


def abstract(name, index, palette):
    folder = next(SOURCE.glob("SBS - Seamless*")) / "128x128"
    source_texture(folder / f"Texture_128x128_{index}.png", palette, 128).save(name)


def ceramic(colors, damaged=False):
    p = [rgb(c) for c in colors.split()]
    art = Pixels(64)
    for y in range(64):
        for x in range(64):
            col, u = divmod(x, 16)
            row, v = divmod(y, 16)
            shade = 2 + ((row * 7 + col * 3) % 5 == 0)
            if min(u, v) == 0:
                shade = 0
            elif max(u, v) == 15:
                shade = 1
            elif u == 1 or v == 1:
                shade = 4
            elif (u + v * 3 + col) % 13 == 0:
                shade = 3
            if damaged and ((col + row * 5) % 7 == 0) and 2 < v < 14:
                crack = (u - v // 2 + (v // 4) % 2) % 16
                if crack < 2:
                    shade = crack
            art.put(x, y, p[shade])
    return art


def architecture():
    for name, palette in {
        "navy": "111d34 1c304e 274465 325476 3d6383",
        "turquoise": "112d3a 1b4851 2c6871 397c82 539491",
        "damaged": "182239 28384f 3c5269 506379 637988",
    }.items():
        ceramic(palette, name == "damaged").save("textures/walls/" + name)
    ceramic("121e31 1d3549 284b62 355f75 426d81").save("textures/floors/ceramic")
    metal = tiled("textures/walls/metal", "Metal", 5, "102232 203747 2b4860 416172 54777f")
    panel = tiled("textures/walls/panel", "Metal", 1, "181f31 253341 354653 455760 65747a")
    panel.save("textures/ceilings/architecture")
    for name, edge, inner in [
        ("door", "54747d", "9fb8a5"), ("exit", "bf826e", "ffdfaa"),
        ("window", "426a78", "78a6a3"), ("mural", "5d8591", "c9b789")]:
        art = Pixels(64)
        art.data = (panel if name == "mural" else metal).data.copy()
        art.box(1, 1, 62, 62, rgb("142532"))
        art.box(3, 3, 58, 58, rgb(edge))
        art.box(5, 5, 54, 54, rgb("263b4c"))
        if name == "window":
            art.box(8, 11, 48, 41, rgb(inner))
            art.box(9, 12, 46, 39, CLEAR)
            art.box(31, 11, 2, 42, rgb(edge))
            for i in range(13, 52):
                art.put(i, 14 + i // 4, (113, 167, 166, 78))
                art.put(i, 34 + i // 5, (85, 124, 145, 38))
        elif name == "mural":
            art.box(7, 8, 50, 48, rgb("355770"))
            for px, py, l in [(27, 22, 10), (37, 31, 8), (28, 41, 11)]:
                art.oval(px, py, l, 4, rgb(inner))
                art.line((px-l+1, py), (px-l-5, py-4), 2, rgb(inner))
                art.line((px-l+1, py), (px-l-5, py+4), 2, rgb(inner))
                art.put(px+l-3, py-1, rgb("17283b"))
            for x, y in [(17, 28), (42, 16), (47, 38), (20, 47)]:
                art.oval(x, y, 1, 1, rgb("7caaa6"))
        else:
            art.box(10, 7, 44, 56, rgb(edge))
            art.box(12, 9, 40, 54, rgb("202f41"))
            art.box(15, 13, 34, 50, rgb("314858" if name == "door" else "805969"))
            art.box(31, 13, 2, 51, rgb("162733"))
            art.box(16, 15, 14, 2, rgb(inner))
            art.box(34, 15, 14, 2, rgb(inner))
            if name == "exit":
                art.box(24, 20, 16, 44, rgb("cf9b83"))
                art.box(29, 20, 6, 44, rgb(inner))
            else:
                art.box(35, 32, 7, 3, rgb(inner))
            art.box(13, 57, 8, 3, rgb(edge))
            art.box(43, 57, 8, 3, rgb(edge))
        for x, y in [(4, 4), (58, 4), (4, 58), (58, 58)]:
            art.box(x, y, 2, 2, rgb(inner))
        art.save("textures/walls/" + name)



def mirror():
    art = Pixels(64, rgb("151e29"))
    art.box(2, 1, 60, 63, rgb("314852"))
    art.box(4, 3, 56, 59, rgb("77908b"))
    art.box(6, 5, 52, 56, rgb("3f5b62"))
    art.box(8, 7, 48, 52, rgb("233e4c"))
    art.box(10, 9, 44, 48, CLEAR)
    art.box(10, 9, 44, 1, (104, 178, 173, 91))
    art.box(10, 10, 1, 45, (112, 178, 169, 104))
    art.box(53, 13, 1, 43, (79, 154, 158, 64))
    for side in (5, 57):
        for y in (7, 28, 54):
            art.box(side, y, 2, 2, rgb("b5a27a"))
    for x, y in [(14, 12), (15, 11), (16, 10), (49, 51), (48, 52), (47, 53)]:
        art.put(x, y, (122, 190, 189, 95))
    art.save("textures/walls/mirror")

def rocks():
    tiled("textures/walls/concrete", "Stone", 7, "263341 354752 465762 5a6c73 788887")
    tiled("textures/walls/rock", "Stone", 11, "101827 182337 26334b 36465d 576778")
    tiled("textures/walls/moss", "Stone", 5, "121e2a 24343d 304b4b 456155 657a60")
    for name, palette in [
        ("weedstone", "193240 24535a 487361 72a07a"),
        ("coralstone", "433147 704451 966060 c1897b"),
    ]:
        folder = next(SOURCE.glob("SBS - Tiny*")) / "128x128" / "Stone"
        art = source_texture(folder / "Stone_11-128x128.png", "162437 233246 344b60 42576a", 64)
        rng = random.Random(772)
        colors = [rgb(c) for c in palette.split()]
        for _ in range(17):
            x, y = rng.randrange(64), rng.randrange(64)
            length = rng.randrange(6, 18)
            for i in range(length):
                for a in range(1 + (length - i) // 6):
                    art.put(x + int(3 * sin(i * .27)) + a, y - i, colors[min(3, a)], True)
                if i % 5 == 2:
                    art.put(x + int(3 * sin(i * .27)) - 1, y - i, colors[2], True)
        art.save("textures/walls/" + name)
    tiled("textures/floors/sand", "Dirt", 13, "28343a 414d51 4b6464 5f7370 74827a")
    tiled("textures/floors/stone", "Stone", 11, "0c1421 162131 202e40 2d3e52 475969")
    tiled("textures/floors/concrete", "Stone", 15, "282438 363345 55505a 69616a 82777b")
    tiled("textures/ceilings/water", "Stone", 7, "101625 171f31 202b3f 29364b 394d5b")


def water():
    for f in range(4):
        art = Pixels(64)
        p = [rgb(c) for c in "142438 1c3348 28475a 3b616d 557d82 71a09e".split()]
        for y in range(64):
            for x in range(64):
                a, b, t = x*tau/64, y*tau/64, f*tau/4
                wave = abs(sin(2*a + .46*sin(3*b+.50*sin(t))) + .6*cos(2*b-.34*cos(t)))
                band = abs(cos(3*b + .7*sin(2*a-.46*cos(t))) - .4*sin(3*a+.37*sin(t)))
                edge = min(wave, band)
                art.put(x, y, p[max(0, min(5, int((.42-edge)*13)))])
        art.save(f"textures/ceilings/caustics_{f}")


def sprites():
    sheet = next(SOURCE.glob("Deep-sea*/*.png"))
    selected = {
        "creatures/dumbo": 0,
        "creatures/sea_angel": 1,
        "fish/gulper": 2,
        "creatures/isopod": 3,
        "creatures/vampire_squid": 4,
        "creatures/veil_squid": 5,
        "fish/blobfish": 6,
        "fish/snipe_eel": 7,
        "creatures/red_crab": 8,
        "creatures/angler": 9,
        "fish/viperfish": 10,
        "creatures/jelly": 11,
        "fish/barreleye": 12,
        "fish/golden_fish": 13,
        "creatures/siphon": 14,
        "creatures/spider_crab": 15,
        "fish/dragonfish": 16,
        "fish/coelacanth": 17,
        "fish/ghost_shark": 18,
        "fish/orange_roughy": 19,
        "creatures/tube_worms": 20,
        "creatures/anemone_crab": 21,
        "fish/school": 22,
        "fish/guide": 23,
        "fish/parrotfish": 24,
        "creatures/nautilus": 25,
        "fish/tripodfish": 26,
        "fish/deep": 27,
        "creatures/sea_snail": 28,
        "fish/pelican_eel": 29,
        "creatures/pale_jelly": 30,
    }
    for name, row in selected.items():
        for frame in range(2):
            image = Pixels(48)
            raw = run(sheet, "-crop", f"48x48+{frame*48}+{row*48}", "+repage", "-depth", "8", "rgba:-")
            image.data = [tuple(raw[i:i+4]) for i in range(0, len(raw), 4)]
            image.save(f"sprites/{name}_{frame}")

    for f in range(2):
        art = Pixels(48)
        for base, height, sway in [(8, 24, -3), (15, 34, 8), (22, 46, 3), (30, 36, -6), (33, 23, 7)]:
            for y in range(height):
                x = base + round((sway + f*2) * (y/height)**2 + 2*sin(y*.33+base))
                art.box(x, 47-y, 2 if y > height*.78 else 3, 1, rgb("285b64"))
                art.put(x+1, 47-y, rgb("589182" if y % 6 < 3 else "417968"))
                if 10 < y < height - 4 and y % 6 == 0:
                    art.line((x, 47-y), (x + (-1)**(y//6)*5, 44-y), 1, rgb("75a492"))
        art.save(f"sprites/plants/kelp_{f}")

    art = Pixels(48)
    for a, b, width in [
        ((24,47),(23,17),6), ((23,31),(12,23),4), ((12,23),(8,12),3),
        ((12,23),(5,19),3), ((23,34),(34,27),4), ((34,27),(41,14),3),
        ((34,27),(34,17),3), ((23,20),(27,7),3), ((23,21),(17,12),3),
        ((25,40),(38,37),4), ((38,37),(43,31),3), ((21,39),(13,35),4),
    ]:
        art.line(a, b, width, rgb("845165"))
        art.line((a[0]-1, a[1]), (b[0]-1, b[1]), 1, rgb("ce8d8b"))
        art.box(b[0]-1, b[1]-1, 2, 2, rgb("e9ad95"))
    art.save("sprites/plants/coral")

    art = Pixels(48)
    art.box(8, 34, 31, 14, rgb("2e4053"))
    art.box(11, 29, 26, 18, rgb("587476"))
    art.box(13, 32, 21, 13, rgb("29384a"))
    art.box(17, 36, 14, 7, rgb("678e8d"))
    art.box(19, 37, 10, 5, rgb("152e3d"))
    art.box(22, 38, 4, 2, rgb("e6c090"))
    art.line((27,31), (33,20), 2, rgb("415e60"))
    art.box(32, 18, 4, 3, rgb("98aa93"))
    art.save("sprites/creatures/relic")

    for name, colors in [("bubble", "79a1a1 c8ded5"), ("mote", "7f8092 d6b7a7"),
                         ("polyp", "759591 d5d7a7"), ("signal", "aa6e75 ffca93")]:
        art = Pixels(32)
        c, d = map(rgb, colors.split())
        if name == "bubble":
            art.oval(15, 16, 12, 12, c)
            art.oval(15, 16, 10, 10, CLEAR)
            art.line((7, 14), (11, 8), 2, d)
        else:
            art.oval(15, 16, 6 if name == "mote" else 11, 2, c)
            art.oval(15, 16, 2, 8, c)
            art.oval(15, 16, 3, 3, d)
        art.save("sprites/particles/" + name)


def main():
    architecture()
    mirror()
    rocks()
    water()
    sprites()
    abstract("textures/walls/ripple", 42, "211e38 31274b 42345d 5a4671 786387 b1a1bb")
    abstract("textures/walls/prism", 36, "24223f 403052 713f65 9d536c c16f70 d29379 e8b38c")
    abstract("textures/floors/prism", 48, "211d36 352642 4c365e 754867 a26c7f c59c98")
    abstract("textures/ceilings/prism", 6, "2d203b 402a43 654353 8f615f bb887b d5a287")


if __name__ == "__main__":
    main()
