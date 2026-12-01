"""Instruction boundaries and bounded linear listings for the European HP1 ASL format."""
import argparse
import csv
from hashlib import sha256
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
CATALOG = ROOT / "research/catalog/opcodes.tsv"
sys.path.insert(0, str(ROOT / "tools/reverse/hp1recomp"))
from inspect_dpsx import FormatError, View, chunks


def read_wad_dpsx(row):
    wad = (ROOT / row["path"]).read_bytes()
    if sha256(wad).hexdigest() != row["sha256"]:
        raise ValueError(f"{row['wad']}: European WAD hash mismatch")
    chunk = next((c for c in chunks(wad) if c.tag == "DPSX"), None)
    if chunk is None:
        raise ValueError(f"{row['wad']}: missing DPSX")
    return chunk, wad[chunk.payload_offset:chunk.payload_offset + chunk.payload_size]


class EuropeanASL:
    def __init__(self):
        self.widths = {}
        self.names = {}
        with CATALOG.open(encoding="utf-8-sig", newline="") as stream:
            for row in csv.DictReader(stream, delimiter="\t"):
                op = int(row["op_dec"])
                width = int(row["following_words"])
                if (int(row["op_hex"], 16) != op or op in self.widths or width < 0
                        or row["handler_vs_original_table"] != "matches-original-table"):
                    raise ValueError(f"Invalid opcode catalog entry: {row}")
                self.names[op] = row["native_name"]
                self.widths[op] = width

    def next_offset(self, view, offset, limit):
        limit = min(limit, len(view.data))
        if offset < 0 or offset % 4 or offset + 4 > limit:
            raise FormatError("unaligned or incomplete instruction")
        op = view.u32(offset, "ASL opcode") & 0xFFFF
        if op not in self.widths:
            raise FormatError(f"no verified EU layout for opcode {op}")
        end = offset + 4 * (1 + self.widths[op])
        if end > limit:
            raise FormatError("truncated inline operands")
        if op in (2, 3):
            # The record count follows the opcode. These embedded records have
            # their own format: 0x45 and 0xE2 each consume an extra word here.
            count = view.u32(offset + 4, "ASL embedded record count")
            for _ in range(count):
                if end + 4 > limit:
                    raise FormatError("truncated embedded record")
                kind = view.u32(end, "ASL embedded record") & 0xFFFF
                end += 8 if kind in (0x45, 0xE2) else 4
                if end > limit:
                    raise FormatError("truncated embedded record operand")
        return end


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("script", type=Path, help="exported script_NNNN.bin")
    parser.add_argument("--word", type=int, required=True, help="known entry word or instruction boundary")
    parser.add_argument("--count", type=int, default=12)
    args = parser.parse_args()
    data = args.script.read_bytes()
    if args.word < 0 or args.word * 4 >= len(data) or args.count < 1:
        parser.error("Provide a word inside the script and a positive instruction count")
    decoder = EuropeanASL()
    view = View(data)
    offset = args.word * 4
    for _ in range(args.count):
        if offset == len(data):
            break
        try:
            end = decoder.next_offset(view, offset, len(data))
        except FormatError as error:
            parser.exit(1, f"Stopped at word {offset // 4}: {error}\n")
        raw = view.u32(offset, "instruction")
        args_hex = " ".join(f"{view.u32(pos, 'operand'):08x}" for pos in range(offset + 4, end, 4))
        op = raw & 0xFFFF
        print(f"{offset // 4:5}  {raw:08x}  {op:3} {decoder.names[op]:30} {args_hex}".rstrip())
        offset = end


if __name__ == "__main__":
    main()
