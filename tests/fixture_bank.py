"""Read the same test bank from a locally supplied PAL disc extraction."""
from hashlib import sha256
from pathlib import Path

from sys import path
ROOT = Path(__file__).resolve().parents[1]
path.insert(0, str(ROOT / "tools/reverse"))
from asl import read_wad_dpsx
from lookup import records
from inspect_dpsx import View, locate_level_header

DIGESTS = {('T1L1M007', 1): 'a09272c692aaa9ddadaebdcf29f28411939b28f75c3f83590c5a36302bd4e522', ('T1L4M002', 11): '2c9b4064be7088ed9eecdf36b8a7205b92bf1ff9af0c27769a2f33d2f7d392a8', ('T1L4M002', 43): 'cddba40fd064747fcf20aabcf9532ebcf75d6c60216e99a78660da76499d8db0'}

def script_bytes(wad, bank):
    row = next(r for r in records(ROOT / "research/campaign/maps.tsv") if r["wad"] == wad + ".WAD")
    _, payload = read_wad_dpsx(row)
    ranges = []
    locate_level_header(View(payload), script_ranges=ranges)
    start, end = ranges[bank]
    data = payload[start:end]
    if sha256(data).hexdigest() != DIGESTS[wad, bank]:
        raise ValueError(f"{wad} bank {bank} differs from the independently exported fixture")
    return data
