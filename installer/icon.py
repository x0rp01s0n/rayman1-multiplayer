#!/usr/bin/env python3
"""Draws the Rayman 1 Co-op icon. The frame and lettering are drawn here; the two Raymans come from
the player's own game files (PCMAP/ALLFIX.DAT), so no Ubisoft artwork ships with the setup.
`icon.py OUTDIR` writes the setup's own icon (the frame without Raymans) as .png, .ico and .icns."""
from pathlib import Path
import struct
import sys
import zlib

SIZE = 52                      # the icon is pixel art on a 52x52 grid
IDLE = 22                      # Rayman's idle animation in ALLFIX.DAT
EYE_WHITE = (101, 102)
EYE = set(range(1, 9)) | {101, 102, 111}
FONT = {
    "C": ("0111", "1111", "1100", "1100", "1100", "1111", "0111"),
    "O": ("0110", "1111", "1101", "1101", "1101", "1111", "0110"),
    "-": ("00", "00", "00", "11", "11", "00", "00"),
    "P": ("1110", "1111", "1101", "1111", "1110", "1100", "1100"),
}
SMALL_FONT = {                 # narrower letters so "SETUP" fits the frame
    "S": ("111", "100", "100", "111", "001", "001", "111"),
    "E": ("111", "100", "100", "111", "100", "100", "111"),
    "T": ("111", "010", "010", "010", "010", "010", "010"),
    "U": ("101", "101", "101", "101", "101", "101", "111"),
    "P": ("111", "101", "101", "111", "100", "100", "100"),
}
GOLD = ((50, 0, 8), (215, 30, 20), ((255, 240, 70), (255, 205, 35), (250, 150, 20)))
ICE = ((5, 10, 50), (25, 70, 190), ((190, 250, 255), (100, 215, 255), (45, 150, 240)))


class Canvas:
    def __init__(self, size=SIZE):
        self.size = size
        self.pixels = [None] * (size * size)        # None is transparent, else (r, g, b)

    def put(self, x, y, color):
        if 0 <= x < self.size and 0 <= y < self.size:
            self.pixels[y * self.size + x] = color

    def get(self, x, y):
        return self.pixels[y * self.size + x]

    def rect(self, x0, y0, x1, y1, color):
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1):
                self.put(x, y, color)

    def rounded(self, x0, y0, x1, y1, radius, color):
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1):
                if inside_rounded(x, y, x0, y0, x1, y1, radius):
                    self.put(x, y, color)


def inside_rounded(x, y, x0, y0, x1, y1, radius):
    if not (x0 <= x <= x1 and y0 <= y <= y1):
        return False
    cx = x0 + radius if x < x0 + radius else x1 - radius if x > x1 - radius else x
    cy = y0 + radius if y < y0 + radius else y1 - radius if y > y1 - radius else y
    return (x - cx) ** 2 + (y - cy) ** 2 <= radius ** 2 + radius


# --- game data ---------------------------------------------------------------------------------

class Reader:
    def __init__(self, data):
        self.data, self.pos = data, 0

    def read(self, fmt):
        values = struct.unpack_from("<" + fmt, self.data, self.pos)
        self.pos += struct.calcsize("<" + fmt)
        return values[0] if len(values) == 1 else values

    def skip(self, count):
        self.pos += count


def load_rayman(allfix):
    """Rayman's image atlas, sprite table and animations from ALLFIX.DAT."""
    r = Reader(Path(allfix).read_bytes())
    for _ in range(r.read("B")):                  # state tables, not needed here
        for _ in range(r.read("B")):
            r.skip(8 * r.read("B"))
    objects = {}
    for index in range(1, r.read("H")):
        r.skip(12)
        size = r.read("I")
        atlas = bytes(b ^ 0x8F for b in r.data[r.pos:r.pos + size])
        r.skip(size + 1 + 4)
        sprites = [r.read("IBBBBBBBB") for _ in range(r.read("H"))]
        animations = []
        for _ in range(r.read("B")):
            layers_per_frame, frames, frames_ptr, table_size = r.read("HHiH")
            layers = [struct.unpack_from("BBBB", r.data, r.pos + 4 * k) for k in range(table_size // 4)]
            r.skip(table_size + (4 * frames if frames_ptr != -1 else 0))
            animations.append((layers_per_frame & 0x3FFF, layers))
        objects[index] = (atlas, sprites, animations)
    r.skip(4)
    return objects[r.read("i")]


def load_palette(level):
    """The first palette of a level file, 6-bit VGA values scaled to 8 bits."""
    data = Path(level).read_bytes()[12:12 + 768]
    return [tuple(min(255, c << 2) for c in data[i:i + 3]) for i in range(0, 768, 3)]


def compose_frame(rayman, animation, frame=0):
    """{(x, y): palette index} for one animation frame, moved so it starts at (0, 0)."""
    atlas, sprites, animations = rayman
    layers_per_frame, layers = animations[animation]
    pixels = {}
    for mirrored, lx, ly, sprite_index in layers[frame * layers_per_frame:(frame + 1) * layers_per_frame]:
        if sprite_index == 0 or sprites[sprite_index][1] == 0:
            continue
        offset, _, width, height = sprites[sprite_index][:4]
        for y in range(height):
            row = atlas[offset + y * width:offset + (y + 1) * width]
            x = 0
            while x < width:
                if row[x] < 160:
                    pixels[(lx + (width - 1 - x if mirrored else x), ly + y)] = row[x]
                    x += 1
                else:                               # 160 and up encode a run of transparent pixels
                    x += row[x] - 159
    left = min(x for x, _ in pixels)
    top = min(y for _, y in pixels)
    return {(x - left, y - top): c for (x, y), c in pixels.items()}


def luminance(color):
    r, g, b = color
    return min(1.0, (0.3 * r + 0.59 * g + 0.11 * b) / 255 * 1.15)


def ramp(amount, dark, light):
    return tuple(int(dark[k] + (light[k] - dark[k]) * amount) for k in range(3))


def colored(pixels, palette, blue):
    """Colors for every pixel: the original palette, or player 2's blue with purple eyes."""
    if not blue:
        return {p: palette[c] for p, c in pixels.items()}
    whites = [p for p, c in pixels.items() if c in EYE_WHITE and p[1] < 26]
    x0, x1 = min(x for x, _ in whites) - 1, max(x for x, _ in whites) + 1
    y0, y1 = min(y for _, y in whites) - 1, max(y for _, y in whites) + 1
    result = {}
    for (x, y), c in pixels.items():
        amount = luminance(palette[c])
        if c in EYE and x0 <= x <= x1 and y0 <= y <= y1:
            result[(x, y)] = ramp(amount, (60, 0, 110), (235, 140, 255))
        else:
            result[(x, y)] = ramp(amount, (0, 35, 110), (160, 240, 255))
    return result


# --- drawing -----------------------------------------------------------------------------------

def draw_frame(canvas):
    n = canvas.size
    canvas.rounded(0, 0, n - 1, n - 1, 6, (10, 8, 40))
    canvas.rounded(1, 1, n - 2, n - 2, 5, (80, 70, 210))
    canvas.rounded(3, 3, n - 4, n - 4, 4, (24, 14, 96))


def draw_text(canvas, text, top, font=FONT, colors=GOLD, scale=2):
    n = canvas.size
    width = sum(len(font[c][0]) + 1 for c in text) * scale - scale
    x = (n - width) // 2
    cells = []
    for char in text:
        for row, bits in enumerate(font[char]):
            cells += [(x + col * scale, top + row * scale, row) for col, bit in enumerate(bits) if bit == "1"]
        x += (len(font[char][0]) + 1) * scale
    s = scale
    edge, outline, (light, middle, dark) = colors
    for cx, cy, _ in cells:
        canvas.rect(cx - 2, cy - 2, cx + s + 1, cy + s + 1, edge)
    for cx, cy, _ in cells:
        canvas.rect(cx - 1, cy - 1, cx + s, cy + s, outline)
    for cx, cy, row in cells:
        canvas.rect(cx, cy, cx + s - 1, cy + s - 1, light if row < 3 else middle if row < 5 else dark)


def draw_raymans(canvas, game):
    """Player 1 and a blue player 2 back to back, cropped by the inner frame."""
    rayman = load_rayman(Path(game, "PCMAP", "ALLFIX.DAT"))
    palette = load_palette(Path(game, "PCMAP", "JUNGLE", "RAY1.LEV"))
    pixels = compose_frame(rayman, IDLE)
    width = max(x for x, _ in pixels) + 1
    head_left = min(x for x, y in pixels if y < 26)
    n = canvas.size
    flipped_left = width - 1 - head_left
    placements = [
        (colored(pixels, palette, blue=True), True, n - 6 - flipped_left, 3),   # player 2, behind
        (colored(pixels, palette, blue=False), False, 5 - head_left, 4),        # player 1
    ]
    for colors, flip, left, top in placements:
        for (x, y), color in colors.items():
            px, py = left + (width - 1 - x if flip else x), top + y
            if inside_rounded(px, py, 3, 3, n - 4, n - 4, 4):
                canvas.put(px, py, color)


def draw(game=None, setup=False):
    """The icon, with the Raymans when `game` (a folder with PCMAP) is given and readable.
    The setup's own icon (`setup`) says SETUP where the Raymans would be."""
    canvas = Canvas()
    draw_frame(canvas)
    if game is not None:
        try:
            draw_raymans(canvas, game)
        except (OSError, LookupError, ValueError, struct.error):
            pass                                    # unexpected game files: keep the plain icon
    if setup:
        draw_text(canvas, "SETUP", 12, SMALL_FONT, ICE)
    draw_text(canvas, "CO-OP", canvas.size - 18)
    return canvas


# --- file formats ------------------------------------------------------------------------------

def png(canvas, scale, crop=0):
    """PNG bytes, every grid pixel scaled up to a scale x scale block, minus `crop` pixels per side."""
    full = canvas.size * scale
    size = full - 2 * crop
    rows = bytearray()
    for y in range(crop, crop + size):
        rows.append(0)
        for x in range(crop, crop + size):
            color = canvas.get(x // scale, y // scale)
            rows += bytes(color) + b"\xff" if color else b"\0\0\0\0"

    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))
    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", size, size, 8, 6, 0, 0, 0))
            + chunk(b"IDAT", zlib.compress(bytes(rows), 9)) + chunk(b"IEND", b""))


def ico(images):
    """.ico holding PNG images, as {size: png bytes}."""
    header = struct.pack("<HHH", 0, 1, len(images))
    offset = 6 + 16 * len(images)
    entries, data = b"", b""
    for size, image in sorted(images.items()):
        entries += struct.pack("<BBBBHHII", size % 256, size % 256, 0, 0, 1, 32, len(image), offset + len(data))
        data += image
    return header + entries + data


def icns(images):
    """.icns holding PNG images, as {type: png bytes}."""
    body = b"".join(kind + struct.pack(">I", 8 + len(image)) + image for kind, image in images.items())
    return b"icns" + struct.pack(">I", 8 + len(body)) + body


def write_icons(directory, game=None, name="rayman1-coop", setup=False):
    """Writes NAME.png (256 px), NAME.ico and NAME.icns into `directory`; returns their paths."""
    canvas = draw(game, setup)
    big, huge = png(canvas, 5, crop=2), png(canvas, 10, crop=4)     # 256 and 512 px
    directory = Path(directory)
    directory.mkdir(parents=True, exist_ok=True)
    paths = {ext: directory / f"{name}.{ext}" for ext in ("png", "ico", "icns")}
    paths["png"].write_bytes(big)
    paths["ico"].write_bytes(ico({256: big}))
    paths["icns"].write_bytes(icns({b"ic08": big, b"ic09": huge}))
    return paths


if __name__ == "__main__":
    if len(sys.argv) not in (2, 3):
        sys.exit("usage: icon.py OUTDIR [GAME_FOLDER]")
    game = sys.argv[2] if len(sys.argv) == 3 else None
    for path in write_icons(sys.argv[1], game, "rayman1-coop" if game else "setup", setup=not game).values():
        print(path)
