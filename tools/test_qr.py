"""Reads tools/qr.py's codes back the way a phone camera would, and checks the
printed cards still match src/config.h.

Run it from the CampfireBox folder. Plain Python, nothing to install:

    python tools/test_qr.py

Why this exists: a wrong QR code doesn't look wrong. It's still a crisp black
and white square, and you only find out when a phone at the campfire won't
scan it. qr.py is hand-written, so the decoder here is written separately,
from the QR spec (ISO/IEC 18004), and deliberately borrows none of qr.py's
tables or arithmetic. A mistake in qr.py can't quietly agree with itself.

It reads a code the way a phone does - the format information first, to learn
the mask and the error-correction level, then the blocks laid out the way the
spec says for that level - rather than hunting for whatever layout happens to
produce sensible text. And it recomputes the error-correction bytes and
compares them. A clean code decodes without ever touching those bytes, so a
broken Reed-Solomon would pass any "does it scan on a screen?" check, then
fail on a creased card: exactly the case the paper cards' extra error
correction is there for.

What it can't tell you is that a real phone reads the code. Module positions
follow the spec's figures, as the reference QR libraries do, and this checks
qr.py agrees with them. Scan one printed card with a phone before you print a
stack of them.
"""
import re
import sys
import unittest
from collections import namedtuple
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
sys.path.insert(0, str(HERE))
import make_join_card  # noqa: E402
import qr  # noqa: E402


# ---------- the spec's tables, for versions 1-10 (all qr.py makes) ----------

# Codewords in the whole symbol, data and error correction together.
TOTAL_CODEWORDS = {1: 26, 2: 44, 3: 70, 4: 100, 5: 134,
                   6: 172, 7: 196, 8: 242, 9: 292, 10: 346}
# Of those, how many carry data, per error-correction level.
DATA_CODEWORDS = {
    "L": [19, 34, 55, 80, 108, 136, 156, 194, 232, 274],
    "M": [16, 28, 44, 64, 86, 108, 124, 154, 182, 216],
    "Q": [13, 22, 34, 48, 62, 76, 88, 110, 132, 154],
    "H": [9, 16, 26, 36, 46, 60, 66, 86, 100, 122],
}
# How many separate blocks that is split into, each with its own correction.
BLOCKS = {
    "L": [1, 1, 1, 1, 1, 2, 2, 2, 2, 4],
    "M": [1, 1, 1, 2, 2, 4, 4, 4, 5, 5],
    "Q": [1, 1, 2, 2, 4, 4, 6, 6, 8, 8],
    "H": [1, 1, 2, 4, 4, 4, 5, 6, 8, 8],
}
# Spare modules left over after the last codeword.
REMAINDER_BITS = {1: 0, 2: 7, 3: 7, 4: 7, 5: 7, 6: 7, 7: 0, 8: 0, 9: 0, 10: 0}
# Centres of the small "alignment" squares, along each axis.
ALIGNMENT = {1: [], 2: [6, 18], 3: [6, 22], 4: [6, 26], 5: [6, 30], 6: [6, 34],
             7: [6, 22, 38], 8: [6, 24, 42], 9: [6, 26, 46], 10: [6, 28, 50]}
LEVEL_BITS = {"L": 0b01, "M": 0b00, "Q": 0b11, "H": 0b10}

# The eight masks, as the spec writes them: i is the row, j the column.
MASK_RULES = [
    lambda i, j: (i + j) % 2 == 0,
    lambda i, j: i % 2 == 0,
    lambda i, j: j % 3 == 0,
    lambda i, j: (i + j) % 3 == 0,
    lambda i, j: (i // 2 + j // 3) % 2 == 0,
    lambda i, j: (i * j) % 2 + (i * j) % 3 == 0,
    lambda i, j: ((i * j) % 2 + (i * j) % 3) % 2 == 0,
    lambda i, j: ((i + j) % 2 + (i * j) % 3) % 2 == 0,
]


# ---------- arithmetic: GF(256) by log tables, BCH by long division ----------
# qr.py multiplies bit by bit and divides with a shift register, so the two
# are not the same code typed twice.

EXP = [0] * 510
LOG = [0] * 256
_v = 1
for _i in range(255):
    EXP[_i] = EXP[_i + 255] = _v
    LOG[_v] = _i
    _v <<= 1
    if _v & 0x100:
        _v ^= 0x11D


def gf_mul(a, b):
    return 0 if a == 0 or b == 0 else EXP[LOG[a] + LOG[b]]


def ecc_bytes(data, count):
    """The Reed-Solomon bytes the spec says must follow `data`."""
    gen = [1]                       # (x + a^0)(x + a^1)...(x + a^(count-1))
    for i in range(count):
        gen = [p ^ q for p, q in zip(gen + [0], [0] + [gf_mul(c, EXP[i]) for c in gen])]
    rem = list(data) + [0] * count
    for i in range(len(data)):
        if rem[i]:
            for j in range(1, len(gen)):
                rem[i + j] ^= gf_mul(gen[j], rem[i])
    return rem[len(data):]


def format_word(level, mask):
    data = LEVEL_BITS[level] << 3 | mask
    rem = data << 10
    for top in range(14, 9, -1):
        if rem >> top & 1:
            rem ^= 0x537 << (top - 10)
    return (data << 10 | rem) ^ 0x5412


def version_word(ver):
    rem = ver << 12
    for top in range(17, 11, -1):
        if rem >> top & 1:
            rem ^= 0x1F25 << (top - 12)
    return ver << 12 | rem


# ---------- the decoder ----------

class QRError(Exception):
    """The code breaks a rule of the spec; the message says which."""


Decoded = namedtuple("Decoded", "text version level mask")


def decode(m):
    n = len(m)
    if any(len(row) != n for row in m) or (n - 17) % 4 or not 21 <= n <= 57:
        raise QRError(f"{n} modules across isn't a version 1-10 QR code")
    ver = (n - 17) // 4
    used = [[False] * n for _ in range(n)]

    def expect(x, y, dark, what):
        if bool(m[y][x]) != dark:
            raise QRError(f"{what} is wrong at column {x}, row {y}")
        used[y][x] = True

    # Finder squares, each with its white border.
    for ox, oy in ((0, 0), (n - 7, 0), (0, n - 7)):
        for y in range(oy - 1, oy + 8):
            for x in range(ox - 1, ox + 8):
                if 0 <= x < n and 0 <= y < n:
                    ring = max(abs(x - ox - 3), abs(y - oy - 3))
                    expect(x, y, ring in (0, 1, 3), "a finder square")
    # Timing lines.
    for k in range(8, n - 8):
        expect(k, 6, k % 2 == 0, "the timing line")
        expect(6, k, k % 2 == 0, "the timing line")
    # Alignment squares (not where a finder square already is).
    c = ALIGNMENT[ver]
    for cy in c:
        for cx in c:
            if (cx, cy) in ((c[0], c[0]), (c[0], c[-1]), (c[-1], c[0])):
                continue
            for y in range(cy - 2, cy + 3):
                for x in range(cx - 2, cx + 3):
                    expect(x, y, max(abs(x - cx), abs(y - cy)) != 1, "an alignment square")
    expect(8, n - 8, True, "the always-dark module")

    # Format information: two copies, which must agree with each other.
    first = ([(8, i) for i in range(6)] + [(8, 7), (8, 8), (7, 8)]
             + [(14 - i, 8) for i in range(9, 15)])
    second = [(n - 1 - i, 8) for i in range(8)] + [(8, n - 15 + i) for i in range(8, 15)]
    words = []
    for cells in (first, second):
        word = 0
        for bit, (x, y) in enumerate(cells):
            word |= (1 if m[y][x] else 0) << bit
            used[y][x] = True
        words.append(word)
    if words[0] != words[1]:
        raise QRError(f"the two format copies disagree: {words[0]:015b} vs {words[1]:015b}")
    found = [(lv, mk) for lv in "LMQH" for mk in range(8) if format_word(lv, mk) == words[0]]
    if not found:
        raise QRError(f"format information {words[0]:015b} isn't a valid code word")
    level, mask = found[0]

    # Version information, versions 7 and up: two copies again.
    if ver >= 7:
        for corner in ("top right", "bottom left"):
            word = 0
            for bit in range(18):
                a, b = n - 11 + bit % 3, bit // 3
                x, y = (a, b) if corner == "top right" else (b, a)
                word |= (1 if m[y][x] else 0) << bit
                used[y][x] = True
            if word != version_word(ver):
                raise QRError(f"version information ({corner}) doesn't say {ver}")

    # The data, snaking up and down two columns at a time from the bottom right.
    rule, bits, right, upward = MASK_RULES[mask], [], n - 1, True
    while right > 0:
        if right == 6:
            right = 5                       # the vertical timing line
        for y in (range(n - 1, -1, -1) if upward else range(n)):
            for x in (right, right - 1):
                if not used[y][x]:
                    bits.append((1 if m[y][x] else 0) ^ (1 if rule(y, x) else 0))
        upward = not upward
        right -= 2

    total = TOTAL_CODEWORDS[ver]
    if len(bits) != total * 8 + REMAINDER_BITS[ver]:
        raise QRError(f"{len(bits)} data modules; version {ver} should have "
                      f"{total * 8 + REMAINDER_BITS[ver]}")
    if any(bits[total * 8:]):
        raise QRError("the spare modules after the last codeword aren't blank")
    codewords = [int("".join(map(str, bits[i * 8:i * 8 + 8])), 2) for i in range(total)]

    # Undo the interleaving: data byte i of every block in turn, then the
    # correction bytes the same way. Shorter blocks come first.
    v = ver - 1
    ndata, nblocks = DATA_CODEWORDS[level][v], BLOCKS[level][v]
    ec = (total - ndata) // nblocks
    short = ndata // nblocks
    sizes = [short] * (nblocks - ndata % nblocks) + [short + 1] * (ndata % nblocks)
    stream = iter(codewords)
    data_blocks = [[] for _ in sizes]
    for i in range(max(sizes)):
        for b, size in enumerate(sizes):
            if i < size:
                data_blocks[b].append(next(stream))
    ecc_blocks = [[] for _ in sizes]
    for i in range(ec):
        for b in range(nblocks):
            ecc_blocks[b].append(next(stream))
    for b, (dat, ecc) in enumerate(zip(data_blocks, ecc_blocks)):
        if ecc != ecc_bytes(dat, ec):
            raise QRError(f"block {b + 1}'s error-correction bytes are wrong - it would "
                          "scan while clean, then fail once the card is smudged")

    # Byte mode, length, the text, a terminator, then the standard padding.
    payload = [(byte >> (7 - k)) & 1 for blk in data_blocks for byte in blk for k in range(8)]
    pos = 0

    def take(count):
        nonlocal pos
        if pos + count > len(payload):
            raise QRError("ran out of data partway through")
        value = 0
        for bit in payload[pos:pos + count]:
            value = value << 1 | bit
        pos += count
        return value

    if take(4) != 0b0100:
        raise QRError("isn't in byte mode")
    length = take(8 if ver < 10 else 16)
    text = bytes(take(8) for _ in range(length))
    if take(min(4, len(payload) - pos)):
        raise QRError("the terminator after the text isn't zero")
    while pos % 8:
        if take(1):
            raise QRError("the bits up to the next whole byte aren't zero")
    pad = 0
    while pos < len(payload):
        if take(8) != (0xEC, 0x11)[pad % 2]:
            raise QRError("the padding isn't the 0xEC 0x11 the spec asks for")
        pad += 1
    return Decoded(text.decode("utf-8"), ver, level, mask)


def matrix_from_svg(svg):
    """Rebuilds the module grid from one of qr.py's SVGs, checking the parts of
    it a camera depends on: black on white, and a wide enough quiet border."""
    side = int(re.search(r'viewBox="0 0 (\d+) \1"', svg).group(1))
    if f'<rect width="{side}" height="{side}" fill="#fff"/>' not in svg:
        raise QRError("the background isn't plain white")
    path = re.search(r'<path fill="#000" d="([^"]*)"/>', svg)
    if not path:
        raise QRError("the modules aren't plain black")
    if not re.fullmatch(r"(?:M\d+ \d+h(\d+)v1h-\1z)*", path.group(1)):
        raise QRError("the path has shapes this checker doesn't understand")
    runs = [tuple(map(int, r)) for r in re.findall(r"M(\d+) (\d+)h(\d+)", path.group(1))]
    quiet = min(x for x, _, _ in runs)
    if quiet != min(y for _, y, _ in runs):
        raise QRError("the code isn't centred in its border")
    if quiet < 4:
        raise QRError(f"the white border is {quiet} modules; cameras need 4")
    n = side - 2 * quiet
    m = [[False] * n for _ in range(n)]
    for x, y, w in runs:
        for k in range(w):
            m[y - quiet][x - quiet + k] = True
    return m


def qr_svgs(page):
    """The join QR codes on a page (one SVG file, or a card with several)."""
    return re.findall(r"<svg\b[^>]*>\s*<title>Join Wi-Fi.*?</svg>", page, re.S)


# ---------- the tests ----------

def fill(nbytes, seed):
    """Varied, readable test text, so different codes pick different masks."""
    alphabet = "Campfire marshmallow sticks, stars & s'mores: 0123456789!?"
    return "".join(alphabet[(i * 7 + seed * 13) % len(alphabet)] for i in range(nbytes))


def max_bytes(level, ver):
    header = 4 + (8 if ver < 10 else 16)
    return (DATA_CODEWORDS[level][ver - 1] * 8 - header) // 8


class Case(unittest.TestCase):
    def read(self, matrix):
        try:
            return decode(matrix)
        except QRError as e:
            self.fail(str(e))


class TheCheckerIsRight(Case):
    """Before trusting the checker, check it against numbers the spec
    publishes - otherwise a mistake here could pass a mistake in qr.py."""

    def test_format_and_version_words_match_the_spec(self):
        self.assertEqual(format_word("M", 0), 0b101010000010010)
        self.assertEqual(format_word("L", 0), 0b111011111000100)
        self.assertEqual(version_word(7), 0b000111110010010100)

    def test_error_correction_matches_the_specs_worked_example(self):
        # "01234567" as a version 1-M code, from the spec's own example.
        data = [0x10, 0x20, 0x0C, 0x56, 0x61, 0x80, 0xEC, 0x11,
                0xEC, 0x11, 0xEC, 0x11, 0xEC, 0x11, 0xEC, 0x11]
        self.assertEqual(ecc_bytes(data, 10),
                         [0xA5, 0x24, 0xD4, 0xC1, 0xED, 0x36, 0xC7, 0x87, 0x2C, 0x55])

    def test_tables_add_up(self):
        for level in "LMQH":
            for ver in range(1, 11):
                ec_total = TOTAL_CODEWORDS[ver] - DATA_CODEWORDS[level][ver - 1]
                self.assertEqual(ec_total % BLOCKS[level][ver - 1], 0, (level, ver))


class EveryVersionAndLevel(Case):
    """Fills each version to the brim and one byte past the last, at every
    error-correction level: the edges are where an encoder slips."""

    def test_round_trip(self):
        masks = set()
        for level in "LMQH":
            for ver in range(1, 11):
                sizes = {max_bytes(level, ver)}
                if ver > 1:
                    sizes.add(max_bytes(level, ver - 1) + 1)
                for nbytes in sorted(sizes):
                    text = fill(nbytes, ver * 4 + "LMQH".index(level))
                    with self.subTest(level=level, version=ver, bytes=nbytes):
                        got = self.read(qr.encode(text, level))
                        self.assertEqual(got.text, text)
                        self.assertEqual(got.level, level)
                        self.assertEqual(got.version, ver, "not the smallest code that fits")
                        masks.add(got.mask)
        # Three of the eight masks are lopsided (rows vs columns); a swapped
        # x and y only shows up on those, so make sure they were all used.
        self.assertEqual(masks, set(range(8)), "some masks never got checked")

    def test_non_english_text(self):
        for text in ("Smith Family Camp 🔥", "Café Ñandú", "キャンプ"):
            with self.subTest(text=text):
                self.assertEqual(self.read(qr.encode(text, "Q")).text, text)

    def test_too_long_is_refused_not_mangled(self):
        with self.assertRaises(ValueError):
            qr.encode("x" * (max_bytes("L", 10) + 1), "L")


class TheSvg(Case):
    def test_draws_exactly_the_code(self):
        for text, level in (("hi", "H"), (fill(100, 3), "M"), (fill(200, 5), "L")):
            m = qr.encode(text, level)
            with self.subTest(level=level, bytes=len(text)):
                try:
                    self.assertEqual(matrix_from_svg(qr.to_svg(m, title="Join Wi-Fi x")), m)
                except QRError as e:
                    self.fail(str(e))


class ThePrintedCards(Case):
    """The cards are generated files, so they go stale the moment someone
    changes the Wi-Fi name or password and forgets to re-run the card tool.
    A stale card is the worst kind of bug here: it looks perfect."""

    def test_cards_match_config(self):
        ssid, password, _ = make_join_card.read_config()
        want = make_join_card.wifi_payload(ssid, password)
        # Paper gets creased and sat on, so it carries more error correction
        # than the hub's screen does (see make_join_card.py).
        for name, level in (("card/join-card.html", "Q"),
                            ("card/tent-card.html", "Q"),
                            ("data/join-qr.svg", "M")):
            svgs = qr_svgs((ROOT / name).read_text(encoding="utf-8"))
            self.assertTrue(svgs, f"no join QR code found in {name}")
            for k, svg in enumerate(svgs):
                with self.subTest(file=name, code=k + 1):
                    try:
                        got = decode(matrix_from_svg(svg))
                    except QRError as e:
                        self.fail(f"{name}: {e}")
                    self.assertEqual(
                        got.text, want,
                        f"{name} doesn't match src/config.h - run: python tools/make_join_card.py")
                    self.assertEqual(got.level, level, f"{name} has the wrong error correction")


if __name__ == "__main__":
    unittest.main(verbosity=2)
