#!/usr/bin/env python3
"""Find functions ReXGlue's analysis left in gaps between detected functions and emit TOML for the manifest.

Leaf functions with no .pdata entry that are only reached through a function pointer (vtable thunks,
single-blr stubs, C++ static initializers, SEH funclets) stay in gaps between detected functions.

Usage:
    find_gap_functions.py <generated/default> <.text section dump> <text base hex> \\
        [--xidata-lo HEX --xidata-hi HEX] > r6v/recomp/r6v_leaf_functions.toml
"""
import argparse, collections, glob, os, re, struct, sys

ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
ap.add_argument("gen", help="ReXGlue generated/default directory")
ap.add_argument("text_path", help="Decrypted .text section dump (from REX_DUMP_SECTIONS)")
ap.add_argument("base", help=".text virtual base address in hex (e.g. 0x82060000)")
ap.add_argument("--xidata-lo", default="0x0", help="Optional .xidata import thunk start VA (hex) to skip SEH tables")
ap.add_argument("--xidata-hi", default="0x0", help="Optional .xidata import thunk end VA (hex) to skip SEH tables")
args = ap.parse_args()

base = int(args.base, 16)
handler_lo = int(args.xidata_lo, 16)
handler_hi = int(args.xidata_hi, 16)

sizes, ins = {}, re.compile(r"^\t// [a-z]")
for fn in glob.glob(os.path.join(args.gen, "*_recomp.*.cpp")):
    cur, n = None, 0
    for line in open(fn, errors="replace"):
        if line.startswith("DEFINE_REX_FUNC("):
            cur, n = re.match(r"DEFINE_REX_FUNC\((\w+)\)", line).group(1), 0
            continue
        if cur and ins.match(line):
            n += 1
        if cur and line.startswith("}"):
            sizes[cur], cur = n, None

reg = {}
for fn in glob.glob(os.path.join(args.gen, "*_register.cpp")):
    for line in open(fn):
        m = re.search(r"SetFunction\(0x([0-9A-F]+), (\w+)\)", line)
        if m:
            reg[int(m.group(1), 16)] = m.group(2)

text = open(args.text_path, "rb").read() + b"\0" * 4
end_text = (base + len(text) - 4) & ~3
starts = sorted(a for a in reg if base <= a < end_text)
W = lambda a: struct.unpack_from(">I", text, a - base)[0]


def terminal(w):
    return w in (0x4E800020, 0x4E800420) or ((w >> 26) == 18 and not (w & 1))


def plausible(w):
    return w != 0 and (w >> 26) not in (0, 1, 5, 6, 22, 56, 57, 60, 61)


def cfg_func_end(s, limit):
    """Follow internal branches (pc+4, bc, internal b, inline bctr jump tables) to find true function end."""
    visited = set()
    stack = [s]
    max_pc = s
    while stack:
        pc = stack.pop()
        if pc in visited or pc < s or pc >= limit:
            continue
        w = W(pc)
        if not plausible(w):
            return None
        visited.add(pc)
        if pc > max_pc:
            max_pc = pc
        op = w >> 26
        if w == 0x4E800020:  # blr
            continue
        if w == 0x4E800420:  # bctr (check for inline jump table)
            jt = pc + 4
            while jt < limit:
                tw = W(jt)
                if s < tw < limit and (tw & 3) == 0:
                    stack.append(tw)
                    if jt > max_pc:
                        max_pc = jt
                    jt += 4
                else:
                    break
            continue
        if op == 18 and not (w & 1):  # b / ba (internal branch vs external tail call)
            li = w & 0x03FFFFFC
            if li & 0x02000000:
                li -= 0x04000000
            target = li if (w & 2) else (pc + li)
            if s <= target < limit:
                stack.append(target)
            continue
        if op == 16 and not (w & 1):  # bc
            bd = w & 0xFFFC
            if bd & 0x8000:
                bd -= 0x10000
            target = bd if (w & 2) else (pc + bd)
            if s <= target < limit:
                stack.append(target)
            bo = (w >> 21) & 31
            if (bo & 0x14) != 0x14:
                stack.append(pc + 4)
            continue
        if op == 19:
            xo = (w >> 1) & 1023
            if xo in (16, 528) and not (w & 1):
                bo = (w >> 21) & 31
                if (bo & 0x14) == 0x14:
                    continue
        stack.append(pc + 4)
    return max_pc + 4 if max_pc < limit else None


new, skipped = [], collections.Counter()
for i, a in enumerate(starts):
    n = sizes.get(reg[a])
    if n is None:
        continue
    end, nxt = a + 4 * n, starts[i + 1] if i + 1 < len(starts) else end_text
    if nxt <= end:
        continue
    words = [W(o) for o in range(end, nxt, 4)]
    if not any(words):
        continue
    if handler_hi > handler_lo and any(handler_lo <= w < handler_hi for w in words):
        skipped["seh-table"] += 1
        continue
    o = end
    while o < nxt:
        while o < nxt and W(o) == 0:
            o += 4
        if o >= nxt:
            break
        s = o
        fend = cfg_func_end(s, nxt)
        if fend and fend > s and terminal(W(fend - 4)):
            new.append((s, fend - s))
            o = fend
        else:
            skipped["not-code"] += 1
            while o < nxt and W(o) != 0:
                o += 4

print("# Leaf functions and thunks with no .pdata entry that the analysis left in gaps between functions")
print("# (vtable thunks, single-blr stubs, static initializers, SEH funclets). Generated by")
print("# r6v/tools/find_gap_functions.py from the codegen output and the XEX .text section.")
print("[functions]")
for s, l in new:
    print(f"0x{s:08X} = {{ size = 0x{l:X} }}")
print(f"{len(new)} functions; skipped {dict(skipped)}", file=sys.stderr)
