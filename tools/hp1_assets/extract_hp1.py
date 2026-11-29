#!/usr/bin/env python3
"""Byte-preserving extraction of a local HP1 PS1 disc and POTTER.DIR/DAT.

No third-party packages are required. The input image is opened read-only.
Mode 2 Form 2 files also receive a raw-sector companion for XA/STR consumers.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import math
import os
from pathlib import Path
import re
import struct
from collections import Counter

SECTOR_SIZE = 2352
BLOCK_SIZE = 2048
ARCHIVE_RECORD = struct.Struct("<12sII")


def sha256_file(path: Path) -> str:
    result = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(4 * 1024 * 1024), b""):
            result.update(block)
    return result.hexdigest()


def safe_path(parent: Path, relative: str) -> Path:
    parent = parent.resolve()
    if "\\" in relative or ":" in relative:
        raise ValueError(f"Unsafe name: {relative!r}")
    target = (parent / relative).resolve()
    if not target.is_relative_to(parent) or target == parent:
        raise ValueError(f"Unsafe output path: {relative!r}")
    return target


def atomic_output(path: Path, chunks) -> tuple[str, int]:
    """Reuse matching existing files; refuse to replace changed extracted data."""
    path.parent.mkdir(parents=True, exist_ok=True)
    temp = path.with_name(path.name + f".extract-{os.getpid()}.tmp")
    digest = hashlib.sha256()
    length = 0
    try:
        with temp.open("xb") as stream:
            for chunk in chunks:
                stream.write(chunk)
                digest.update(chunk)
                length += len(chunk)
        result = digest.hexdigest()
        if path.exists():
            if path.stat().st_size != length or sha256_file(path) != result:
                raise FileExistsError(
                    f"Refusing to replace changed extracted file: {path}"
                )
            temp.unlink()
        else:
            temp.replace(path)
        return result, length
    finally:
        if temp.exists():
            temp.unlink()


class RawDisc:
    def __init__(self, cue: Path):
        self.cue = cue.resolve()
        cue_text = self.cue.read_text(encoding="utf-8-sig")
        file_names = re.findall(r'^\s*FILE\s+"([^"]+)"\s+BINARY\s*$', cue_text, re.M | re.I)
        tracks = re.findall(r'^\s*TRACK\s+(\d+)\s+(\S+)\s*$', cue_text, re.M | re.I)
        indices = re.findall(r'^\s*INDEX\s+01\s+(\d+):(\d+):(\d+)\s*$', cue_text, re.M | re.I)
        if len(file_names) != 1 or len(tracks) != 1 or tracks[0][1].upper() != "MODE2/2352":
            raise ValueError("Expected one BINARY MODE2/2352 track")
        if len(indices) != 1:
            raise ValueError("Expected exactly one INDEX 01")
        minute, second, frame = map(int, indices[0])
        if second >= 60 or frame >= 75:
            raise ValueError("Invalid cue time")
        self.base_sector = (minute * 60 + second) * 75 + frame
        self.image = safe_path(self.cue.parent, file_names[0])
        self.image_bytes = self.image.stat().st_size
        if self.image_bytes % SECTOR_SIZE:
            raise ValueError("Truncated raw-sector image")
        self.sector_count = self.image_bytes // SECTOR_SIZE - self.base_sector
        self.stream = self.image.open("rb")

    def close(self):
        self.stream.close()

    def raw_sectors(self, lba: int, count: int):
        if lba < 0 or count < 0 or lba + count > self.sector_count:
            raise ValueError(f"Extent outside disc: {lba}+{count}")
        self.stream.seek((self.base_sector + lba) * SECTOR_SIZE)
        while count:
            current = min(count, 512)
            data = self.stream.read(current * SECTOR_SIZE)
            if len(data) != current * SECTOR_SIZE:
                raise EOFError("Truncated sector data")
            yield data
            count -= current

    @staticmethod
    def user_data(sector: bytes) -> tuple[bytes, str]:
        if sector[:12] != b"\x00" + b"\xff" * 10 + b"\x00":
            raise ValueError("Invalid raw-sector sync")
        mode = sector[15]
        if mode == 1:
            return sector[16:16 + BLOCK_SIZE], "mode1"
        if mode == 2:
            if sector[16:20] != sector[20:24]:
                raise ValueError("XA subheader copies disagree")
            # ISO9660 indexes extents in 2048-byte units even for XA Form 2.
            # Retain a raw2352 companion whenever such sectors are present.
            form = "mode2_form2" if sector[18] & 0x20 else "mode2_form1"
            return sector[24:24 + BLOCK_SIZE], form
        raise ValueError(f"Unsupported sector mode {mode}")

    def extent_chunks(self, lba: int, size: int, modes: Counter | None = None):
        remaining = size
        for raw in self.raw_sectors(lba, math.ceil(size / BLOCK_SIZE)):
            parts = []
            for offset in range(0, len(raw), SECTOR_SIZE):
                payload, mode = self.user_data(raw[offset:offset + SECTOR_SIZE])
                if modes is not None:
                    modes[mode] += 1
                length = min(remaining, BLOCK_SIZE)
                parts.append(payload[:length])
                remaining -= length
            yield b"".join(parts)
        if remaining:
            raise EOFError("Extent length mismatch")

    def extent(self, lba: int, size: int) -> bytes:
        return b"".join(self.extent_chunks(lba, size))


def both_endian(data: bytes, offset: int, length: int) -> int:
    a = int.from_bytes(data[offset:offset + length], "little")
    b = int.from_bytes(data[offset + length:offset + 2 * length], "big")
    if a != b:
        raise ValueError("ISO9660 endian copies disagree")
    return a


def iso_record(record: bytes) -> dict:
    if len(record) < 34 or record[0] != len(record):
        raise ValueError("Malformed ISO9660 directory record")
    name_len = record[32]
    if 33 + name_len > len(record):
        raise ValueError("Truncated ISO9660 name")
    name = record[33:33 + name_len]
    return {
        "identifier": name.decode("ascii"),
        "lba": both_endian(record, 2, 4),
        "size": both_endian(record, 10, 4),
        "flags": record[25],
    }


def iso_inventory(disc: RawDisc) -> tuple[dict, list[dict]]:
    pvd = disc.extent(16, BLOCK_SIZE)
    if pvd[:7] != b"\x01CD001\x01":
        raise ValueError("Primary ISO9660 volume descriptor is missing")
    if both_endian(pvd, 128, 2) != BLOCK_SIZE:
        raise ValueError("Unsupported logical block size")
    root = iso_record(pvd[156:156 + pvd[156]])
    seen_directories = set()
    files = []

    def walk(directory: dict, prefix: str):
        key = (directory["lba"], directory["size"])
        if key in seen_directories:
            raise ValueError("Repeated/circular ISO directory")
        seen_directories.add(key)
        data = disc.extent(*key)
        offset = 0
        pending = None
        while offset < len(data):
            size = data[offset]
            if not size:
                offset = (offset // BLOCK_SIZE + 1) * BLOCK_SIZE
                continue
            if offset % BLOCK_SIZE + size > BLOCK_SIZE:
                raise ValueError("Directory record spans a logical block")
            entry = iso_record(data[offset:offset + size])
            offset += size
            identifier = entry["identifier"]
            if identifier in ("\x00", "\x01"):
                continue
            name = re.sub(r";\d+$", "", identifier)
            if name in ("", ".", "..") or "/" in name or "\\" in name:
                raise ValueError(f"Invalid ISO filename: {identifier!r}")
            relative = prefix + name
            if entry["flags"] & 2:
                walk(entry, relative + "/")
            else:
                extent = {"lba": entry["lba"], "size": entry["size"]}
                if pending is None:
                    pending = {"path": relative, "iso_identifier": identifier, "extents": [], "size": 0}
                elif pending["path"] != relative:
                    raise ValueError("Inconsistent multi-extent file")
                pending["extents"].append(extent)
                pending["size"] += entry["size"]
                if not entry["flags"] & 0x80:
                    files.append(pending)
                    pending = None
        if pending is not None:
            raise ValueError("Unterminated multi-extent file")

    walk(root, "")
    paths = [entry["path"].casefold() for entry in files]
    if len(paths) != len(set(paths)):
        raise ValueError("Case-insensitive output filename collision")
    return {
        "volume_id": pvd[40:72].decode("ascii").rstrip(),
        "logical_block_size": BLOCK_SIZE,
        "volume_blocks": both_endian(pvd, 80, 4),
    }, files


def extract_disc(disc: RawDisc, output: Path) -> tuple[dict, list[dict]]:
    volume, files = iso_inventory(disc)
    for entry in files:
        destination = safe_path(output, entry["path"])
        modes = Counter()

        def chunks():
            for extent in entry["extents"]:
                yield from disc.extent_chunks(extent["lba"], extent["size"], modes)

        digest, size = atomic_output(destination, chunks())
        if size != entry["size"]:
            raise ValueError("ISO extraction size mismatch")
        entry["sha256"] = digest
        entry["sector_modes"] = dict(modes)
        if modes.get("mode2_form2") or destination.suffix.upper() in (".STR", ".XA"):
            raw_relative = entry["path"] + ".raw2352"

            def raw_chunks():
                for extent in entry["extents"]:
                    yield from disc.raw_sectors(extent["lba"], math.ceil(extent["size"] / BLOCK_SIZE))

            raw_digest, raw_size = atomic_output(safe_path(output, raw_relative), raw_chunks())
            entry["raw_companion"] = {"path": raw_relative, "size": raw_size, "sha256": raw_digest}
        print(f"disc: {entry['path']} ({size} bytes)", flush=True)
    return volume, files


def extract_archive(disc_output: Path, output: Path) -> list[dict]:
    directory = disc_output / "POTTER.DIR"
    archive = disc_output / "POTTER.DAT"
    directory_data = directory.read_bytes()
    if len(directory_data) < 4:
        raise ValueError("Truncated POTTER.DIR")
    count = struct.unpack_from("<I", directory_data)[0]
    expected_size = 4 + count * ARCHIVE_RECORD.size
    if len(directory_data) != expected_size:
        raise ValueError(f"POTTER.DIR length mismatch: expected {expected_size}")
    archive_size = archive.stat().st_size
    entries = []
    seen_names = set()
    with archive.open("rb") as stream:
        for index in range(count):
            raw_name, size, offset = ARCHIVE_RECORD.unpack_from(directory_data, 4 + index * ARCHIVE_RECORD.size)
            name = raw_name.rstrip(b"\x00").decode("ascii")
            if name.casefold() in seen_names:
                raise ValueError(f"Duplicate archive name: {name}")
            seen_names.add(name.casefold())
            if offset + size > archive_size:
                raise ValueError(f"Archive extent outside POTTER.DAT: {name}")
            destination = safe_path(output, name)
            stream.seek(offset)
            header = stream.read(min(size, 64))
            stream.seek(offset)

            def chunks():
                remaining = size
                while remaining:
                    chunk = stream.read(min(remaining, 4 * 1024 * 1024))
                    if not chunk:
                        raise EOFError(f"Truncated archive entry: {name}")
                    remaining -= len(chunk)
                    yield chunk

            digest, actual_size = atomic_output(destination, chunks())
            if actual_size != size:
                raise ValueError("Archive size mismatch")
            entries.append({
                "index": index, "path": name, "size": size, "offset": offset,
                "sha256": digest, "header_hex": header.hex(),
                "extension": Path(name).suffix.upper(),
            })
            print(f"archive: {index + 1}/{count} {name} ({size} bytes)", flush=True)
    sorted_entries = sorted(entries, key=lambda entry: entry["offset"])
    previous_end = 0
    for entry in sorted_entries:
        if entry["offset"] < previous_end:
            raise ValueError("Overlapping archive entries")
        previous_end = entry["offset"] + entry["size"]
    return entries


def main():
    project = Path(__file__).resolve().parents[2]
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cue", type=Path)
    parser.add_argument("--disc-dir", type=Path, default=project / "extracted" / "disc")
    parser.add_argument("--archive-dir", type=Path, default=project / "extracted" / "archive")
    parser.add_argument("--inventory", type=Path, default=project / "analysis" / "asset_inventory.json")
    args = parser.parse_args()
    cue = args.cue
    if cue is None:
        cues = list(project.glob("*.cue"))
        if len(cues) != 1:
            parser.error("Supply --cue when the project contains more than one cue")
        cue = cues[0]
    disc = RawDisc(cue)
    source_digest_before = sha256_file(disc.image)
    try:
        volume, files = extract_disc(disc, args.disc_dir)
        archive_entries = extract_archive(args.disc_dir, args.archive_dir)
    finally:
        disc.close()
    source_digest_after = sha256_file(disc.image)
    if source_digest_before != source_digest_after:
        raise RuntimeError("Source image changed while extracting")
    inventory = {
        "schema": "hp1-assets-v1", "volume": volume,
        "source": {"cue": str(cue.resolve()), "image": str(disc.image), "size": disc.image_bytes,
                   "sha256": source_digest_after, "sha256_cue": sha256_file(cue),
                   "preserved_verified": True, "data_track_start_sector": disc.base_sector},
        "disc_directory": str(args.disc_dir.resolve()),
        "archive_directory": str(args.archive_dir.resolve()),
        "disc_file_count": len(files), "disc_files": files,
        "archive_file_count": len(archive_entries),
        "archive_extension_counts": dict(sorted(Counter(entry["extension"] for entry in archive_entries).items())),
        "archive_files": archive_entries,
        "validation": {
            "iso_lengths_and_endian_fields": True, "archive_bounds_and_nonoverlap": True,
            "hashes_streamed_from_source": True,
            "note": "XA Form 2 files have raw2352 companions. Parsed/converted assets are separate derived exports; binary originals remain authoritative.",
        },
    }
    args.inventory.parent.mkdir(parents=True, exist_ok=True)
    args.inventory.write_text(json.dumps(inventory, indent=2) + "\n", encoding="utf-8")
    print(f"Verified {len(files)} ISO files and {len(archive_entries)} archive members. Source SHA256: {source_digest_after}")


if __name__ == "__main__":
    main()
