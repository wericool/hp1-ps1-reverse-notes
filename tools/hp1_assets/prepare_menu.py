"""Render the three PAL menu images required by NativeMenuView from the owner's disc."""
from hashlib import sha256
from pathlib import Path
import struct
import zlib

from extract_hp1 import atomic_output

EXTRACTED = Path(__file__).resolve().parents[2] / "extracted"
# Expected pixel hashes come from an independent conversion of the PAL release.
MENU_IMAGES = {
    "SKY": (512, 256, "ed06416f2938562889053339fc680a57d74b0a3d50b5007dbb1c220ef1f3cae2"),
    "SKY2": (512, 256, "3b0722ad43a807cc6e138bdcd66d962959de80367c025d83b3550f04e95e7159"),
    "UK_TEXT": (448, 160, "486dd63c50247682bf023a20d74924a98d04bf244b6b58f6d4f4e8c5861d2c57"),
}


def chunk(kind, data):
    return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))


def render(name, width, height, digest):
    source = (EXTRACTED / "archive" / (name + ".IMG")).read_bytes()
    palette = []
    for (word,) in struct.iter_unpack("<H", source[:512]):
        rgb = [round(((word >> shift) & 31) * 255 / 31) for shift in (0, 5, 10)]
        palette.append(bytes([*rgb, 255 if word else 0]))
    pixels = b"".join(palette[i] for i in source[512:512 + width * height])
    if sha256(pixels).hexdigest() != digest:
        raise ValueError(f"{name} does not match the PAL menu image")
    stride = 4 * width
    rows = b"".join(b"\x00" + pixels[i:i + stride] for i in range(0, len(pixels), stride))
    header = struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0)
    png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", header) + chunk(b"IDAT", zlib.compress(rows)) + chunk(b"IEND", b"")
    dest = EXTRACTED / "assets/images" / (name + ".PNG")
    atomic_output(dest, [png])
    print(f"{name}: verified {width} x {height} RGBA pixels")


if __name__ == "__main__":
    for name, spec in MENU_IMAGES.items():
        render(name, *spec)
