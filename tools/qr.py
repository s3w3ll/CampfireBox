"""A small, dependency-free QR code encoder (byte mode, versions 1-10).

Plenty for Wi-Fi join codes and short URLs (up to ~170 bytes at level M).
The steps follow the QR spec (ISO/IEC 18004):

  1. Turn the text into a bit stream: mode, length, bytes, padding.
  2. Split it into blocks and add Reed-Solomon error-correction bytes,
     so a code still scans with part of it scratched, creased or smudged.
  3. Draw the fixed patterns (the three big corner squares, timing lines,
     alignment squares), then snake the data bits through the free space.
  4. Try all 8 XOR "masks" and keep the one that looks least confusing to
     a camera (no big blobs, no fake corner squares).

Usage:  matrix = encode("WIFI:T:nopass;S:CampfireBox;;")   # list of rows of bools
        svg = to_svg(matrix)
"""

from html import escape

# Error-correction level -> (index into the tables, 2-bit format code)
LEVELS = {"L": (0, 1), "M": (1, 0), "Q": (2, 3), "H": (3, 2)}

# Per version 1..10: ECC bytes per block, and number of blocks.
ECC_PER_BLOCK = [
    [7, 10, 15, 20, 26, 18, 20, 24, 30, 18],    # L
    [10, 16, 26, 18, 24, 16, 18, 22, 22, 26],   # M
    [13, 22, 18, 26, 18, 24, 18, 22, 20, 24],   # Q
    [17, 28, 22, 16, 22, 28, 26, 26, 24, 28],   # H
]
NUM_BLOCKS = [
    [1, 1, 1, 1, 1, 2, 2, 2, 2, 4],
    [1, 1, 1, 2, 2, 4, 4, 4, 5, 5],
    [1, 1, 2, 2, 4, 4, 6, 6, 8, 8],
    [1, 1, 2, 4, 4, 4, 5, 6, 8, 8],
]
MAX_VERSION = 10


# ---------- Reed-Solomon over GF(256) ----------

def _gf_mul(x, y):
    z = 0
    for i in reversed(range(8)):
        z = (z << 1) ^ ((z >> 7) * 0x11D)
        z ^= ((y >> i) & 1) * x
    return z


def _rs_divisor(degree):
    result = [0] * (degree - 1) + [1]
    root = 1
    for _ in range(degree):
        for j in range(degree):
            result[j] = _gf_mul(result[j], root)
            if j + 1 < degree:
                result[j] ^= result[j + 1]
        root = _gf_mul(root, 0x02)
    return result


def _rs_remainder(data, divisor):
    result = [0] * len(divisor)
    for b in data:
        factor = b ^ result.pop(0)
        result.append(0)
        for i, coef in enumerate(divisor):
            result[i] ^= _gf_mul(coef, factor)
    return result


# ---------- sizes ----------

def _raw_modules(ver):
    """Modules left for data + ECC once all fixed patterns are drawn."""
    result = (16 * ver + 128) * ver + 64
    if ver >= 2:
        n = ver // 7 + 2
        result -= (25 * n - 10) * n - 55
        if ver >= 7:
            result -= 36
    return result


def _data_capacity(ver, lvl):
    return _raw_modules(ver) // 8 - ECC_PER_BLOCK[lvl][ver - 1] * NUM_BLOCKS[lvl][ver - 1]


def _alignment_positions(ver, size):
    if ver == 1:
        return []
    n = ver // 7 + 2
    step = (ver * 8 + n * 3 + 5) // (n * 4 - 4) * 2
    return sorted([size - 7 - i * step for i in range(n - 1)] + [6])


# ---------- encoding ----------

def _codewords(payload, ver, lvl):
    bits = []

    def put(value, length):
        bits.extend((value >> i) & 1 for i in reversed(range(length)))

    put(0b0100, 4)                       # byte mode
    put(len(payload), 8 if ver < 10 else 16)
    for b in payload:
        put(b, 8)
    cap_bits = _data_capacity(ver, lvl) * 8
    put(0, min(4, cap_bits - len(bits)))  # terminator
    put(0, -len(bits) % 8)                # pad to a whole byte
    data = [int("".join(map(str, bits[i:i + 8])), 2) for i in range(0, len(bits), 8)]
    pad = 0xEC
    while len(data) < cap_bits // 8:
        data.append(pad)
        pad ^= 0xEC ^ 0x11                # alternate 0xEC, 0x11

    # Split into blocks, give each its own ECC bytes, then interleave so a
    # smudge in one spot damages a little of several blocks, not one badly.
    nblocks = NUM_BLOCKS[lvl][ver - 1]
    ecclen = ECC_PER_BLOCK[lvl][ver - 1]
    raw = _raw_modules(ver) // 8
    nshort = nblocks - raw % nblocks
    shortlen = raw // nblocks
    divisor = _rs_divisor(ecclen)
    blocks, k = [], 0
    for i in range(nblocks):
        datlen = shortlen - ecclen + (0 if i < nshort else 1)
        dat = data[k:k + datlen]
        k += datlen
        ecc = _rs_remainder(dat, divisor)
        if i < nshort:
            dat = dat + [None]            # placeholder so all blocks line up
        blocks.append(dat + ecc)
    out = []
    for i in range(len(blocks[0])):
        for blk in blocks:
            if blk[i] is not None:
                out.append(blk[i])
    return out


class _Grid:
    def __init__(self, ver):
        self.ver = ver
        self.size = ver * 4 + 17
        self.dark = [[False] * self.size for _ in range(self.size)]
        self.fixed = [[False] * self.size for _ in range(self.size)]

    def set_fixed(self, x, y, dark):
        self.dark[y][x] = dark
        self.fixed[y][x] = True

    def draw_function_patterns(self):
        n = self.size
        for i in range(n):                # timing lines
            self.set_fixed(6, i, i % 2 == 0)
            self.set_fixed(i, 6, i % 2 == 0)
        for cx, cy in ((3, 3), (n - 4, 3), (3, n - 4)):   # finder squares + white border
            for dy in range(-4, 5):
                for dx in range(-4, 5):
                    x, y = cx + dx, cy + dy
                    if 0 <= x < n and 0 <= y < n:
                        self.set_fixed(x, y, max(abs(dx), abs(dy)) not in (2, 4))
        pos = _alignment_positions(self.ver, n)
        last = len(pos) - 1
        for i, ax in enumerate(pos):
            for j, ay in enumerate(pos):
                if (i, j) in ((0, 0), (0, last), (last, 0)):
                    continue              # those spots hold finder squares
                for dy in range(-2, 3):
                    for dx in range(-2, 3):
                        self.set_fixed(ax + dx, ay + dy, max(abs(dx), abs(dy)) != 1)
        self.draw_format(0, 0)            # reserve the space; redrawn later
        if self.ver >= 7:
            rem = self.ver
            for _ in range(12):
                rem = (rem << 1) ^ ((rem >> 11) * 0x1F25)
            bits = self.ver << 12 | rem
            for i in range(18):
                bit = (bits >> i) & 1 == 1
                a, b = n - 11 + i % 3, i // 3
                self.set_fixed(a, b, bit)
                self.set_fixed(b, a, bit)

    def draw_format(self, level_code, mask):
        data = level_code << 3 | mask
        rem = data
        for _ in range(10):
            rem = (rem << 1) ^ ((rem >> 9) * 0x537)
        bits = (data << 10 | rem) ^ 0x5412
        bit = lambda i: (bits >> i) & 1 == 1
        n = self.size
        for i in range(6):
            self.set_fixed(8, i, bit(i))
        self.set_fixed(8, 7, bit(6))
        self.set_fixed(8, 8, bit(7))
        self.set_fixed(7, 8, bit(8))
        for i in range(9, 15):
            self.set_fixed(14 - i, 8, bit(i))
        for i in range(8):
            self.set_fixed(n - 1 - i, 8, bit(i))
        for i in range(8, 15):
            self.set_fixed(8, n - 15 + i, bit(i))
        self.set_fixed(8, n - 8, True)    # the one module that's always dark

    def draw_data(self, codewords):
        n, i, total = self.size, 0, len(codewords) * 8
        right = n - 1
        while right >= 1:                 # two-column-wide snake, bottom-right first
            if right == 6:
                right = 5                 # skip the vertical timing line
            for vert in range(n):
                for j in range(2):
                    x = right - j
                    upward = ((right + 1) & 2) == 0
                    y = n - 1 - vert if upward else vert
                    if not self.fixed[y][x] and i < total:
                        self.dark[y][x] = (codewords[i >> 3] >> (7 - (i & 7))) & 1 == 1
                        i += 1
            right -= 2

    def apply_mask(self, mask):
        rule = MASKS[mask]
        for y in range(self.size):
            for x in range(self.size):
                if not self.fixed[y][x] and rule(x, y):
                    self.dark[y][x] = not self.dark[y][x]

    def penalty(self):
        n, m, score = self.size, self.dark, 0
        lines = [row for row in m] + [[m[y][x] for y in range(n)] for x in range(n)]
        finder_a = [True, False, True, True, True, False, True, False, False, False, False]
        finder_b = finder_a[::-1]
        for line in lines:
            run = 1                       # rule 1: runs of 5+ same colour
            for i in range(1, n + 1):
                if i < n and line[i] == line[i - 1]:
                    run += 1
                else:
                    if run >= 5:
                        score += run - 2
                    run = 1
            for i in range(n - 10):       # rule 3: things that look like a finder square
                seg = line[i:i + 11]
                if seg == finder_a or seg == finder_b:
                    score += 40
        for y in range(n - 1):            # rule 2: 2x2 blocks of one colour
            for x in range(n - 1):
                if m[y][x] == m[y][x + 1] == m[y + 1][x] == m[y + 1][x + 1]:
                    score += 3
        dark = sum(map(sum, m))           # rule 4: far from half dark
        score += abs(dark * 20 - n * n * 10) // (n * n) * 10
        return score


MASKS = [
    lambda x, y: (x + y) % 2 == 0,
    lambda x, y: y % 2 == 0,
    lambda x, y: x % 3 == 0,
    lambda x, y: (x + y) % 3 == 0,
    lambda x, y: (x // 3 + y // 2) % 2 == 0,
    lambda x, y: x * y % 2 + x * y % 3 == 0,
    lambda x, y: (x * y % 2 + x * y % 3) % 2 == 0,
    lambda x, y: ((x + y) % 2 + x * y % 3) % 2 == 0,
]


def encode(text, level="M"):
    """Returns the QR code as a list of rows; True = dark module."""
    payload = text.encode("utf-8")
    lvl, level_code = LEVELS[level]
    for ver in range(1, MAX_VERSION + 1):
        if len(payload) <= _data_capacity(ver, lvl) - (2 if ver < 10 else 3):
            break
    else:
        raise ValueError(f"{len(payload)} bytes is too long for this small encoder")
    codewords = _codewords(payload, ver, lvl)

    best = None
    for mask in range(8):
        g = _Grid(ver)
        g.draw_function_patterns()
        g.draw_data(codewords)
        g.apply_mask(mask)
        g.draw_format(level_code, mask)
        score = g.penalty()
        if best is None or score < best[0]:
            best = (score, g)
    return best[1].dark


def to_svg(matrix, quiet=4, title=None):
    """SVG with one path; each run of dark modules in a row is one rectangle."""
    n = len(matrix)
    parts = []
    for y, row in enumerate(matrix):
        x = 0
        while x < n:
            if row[x]:
                start = x
                while x < n and row[x]:
                    x += 1
                parts.append(f"M{start + quiet} {y + quiet}h{x - start}v1h-{x - start}z")
            else:
                x += 1
    size = n + 2 * quiet
    label = f"<title>{escape(title)}</title>" if title else ""
    return (f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {size} {size}" '
            f'width="{size * 8}" height="{size * 8}" '
            f'shape-rendering="crispEdges" role="img">{label}'
            f'<rect width="{size}" height="{size}" fill="#fff"/>'
            f'<path fill="#000" d="{"".join(parts)}"/></svg>')
