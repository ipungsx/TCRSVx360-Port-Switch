#!/usr/bin/env python3
"""Extract raw Xenos shader containers (0x102A1100/1101) from Rainbow Six: Vegas's *.shaders files.

    python3 r6v/tools/extract_shaders.py game -o shaders_dump

Writes deduplicated {vs,ps}_<xxh3_64>.bin containers ready for shaders/build_library.sh.
"""
import argparse, hashlib, os, struct, sys
from pathlib import Path

try:
    import xxhash
    def hash64(data: bytes) -> int:
        return xxhash.xxh3_64_intdigest(data)
except ImportError:
    # Fallback to SHA-256 truncated to 64 bits if python-xxhash is not installed
    # (ds_empaquetar / r6v_shaders.cpp recompute XXH3-64 from the container bytes anyway).
    def hash64(data: bytes) -> int:
        return int.from_bytes(hashlib.sha256(data).digest()[:8], "big")

VALID_FLAGS = {0x102A1100, 0x102A1101, 0x102A0E00, 0x102A0E01, 0x102A1000, 0x102A1001}


def scan_file(path: Path, out_dir: Path, seen: set[int]) -> tuple[int, int]:
    data = path.read_bytes()
    n_vs = n_ps = 0
    i = 0
    end = len(data)
    while i < end:
        idx = data.find(b"\x10\x2a", i)
        if idx < 0 or idx + 12 > end:
            break
        flags, vsz, psz = struct.unpack_from(">III", data, idx)
        total = vsz + psz
        if flags in VALID_FLAGS and 36 <= total <= (4 << 20) and idx + total <= end:
            blob = data[idx:idx + total]
            h = hash64(blob)
            if h not in seen:
                seen.add(h)
                stage = "vs" if (flags & 1) else "ps"
                if stage == "vs":
                    n_vs += 1
                else:
                    n_ps += 1
                (out_dir / f"{stage}_{h:016x}.bin").write_bytes(blob)
            i = idx + total
            continue
        i = idx + 2
    return n_vs, n_ps


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("game_dir", help="Extracted game/ directory containing *.shaders")
    ap.add_argument("-o", "--out", default="shaders_dump", help="Output directory for {vs,ps}_*.bin")
    args = ap.parse_args()

    game_dir = Path(args.game_dir)
    out_dir = Path(args.out)
    out_dir.mkdir(parents=True, exist_ok=True)

    shader_files = sorted(game_dir.rglob("*.shaders"))
    if not shader_files:
        sys.exit(f"No *.shaders files found under {game_dir}")

    seen: set[int] = set()
    total_vs = total_ps = 0
    for sf in shader_files:
        vs, ps = scan_file(sf, out_dir, seen)
        total_vs += vs
        total_ps += ps
    print(f"Scanned {len(shader_files)} .shaders files -> {total_vs} unique VS + {total_ps} unique PS = {len(seen)} containers in {out_dir}")


if __name__ == "__main__":
    main()
