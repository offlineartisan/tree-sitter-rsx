#!/usr/bin/env python3
"""Generate and verify packed-u64 length-bucketed tag tables and P-disallowed bitmasks
from tree-sitter-rsx's upstream enum TagType / TAG() list."""

import re
import sys
from pathlib import Path


def pack_u64_be(name: str) -> int:
    b = name.encode("ascii")
    assert 1 <= len(b) <= 8
    v = 0
    for ch in b:
        v = (v << 8) | ch
    return v


def parse_upstream_tag_h(tag_h_path: Path):
    text = tag_h_path.read_text()
    enum_body = re.search(r"enum TagType\s*\{(.*?)\};", text, re.S).group(1)
    enums = [m.group(1) for m in re.finditer(r"^\s*([A-Z0-9_]+)\s*,", enum_body, re.M)]
    enum_idx = {name: i for i, name in enumerate(enums)}
    tags = re.findall(r"TAG\(([A-Z0-9_]+)\);", text)
    if not tags:
        # Already refactored src/tag.h: derive from enum excluding sentinels
        tags = [e for e in enums if e not in ("END_OF_VOID_TAGS", "CUSTOM")]
    p_match = re.search(r"TAG_TYPES_NOT_ALLOWED_IN_PARAGRAPHS\[\]\s*=\s*\{(.*?)\};", text, re.S)
    if p_match:
        p_tags = [m.group(1) for m in re.finditer(r"^\s*([A-Z0-9_]+)\s*,", p_match.group(1), re.M)]
    else:
        p_tags = [
            "ADDRESS", "ARTICLE", "ASIDE", "BLOCKQUOTE", "DETAILS", "DIV", "DL",
            "FIELDSET", "FIGCAPTION", "FIGURE", "FOOTER", "FORM",
            "H1", "H2", "H3", "H4", "H5", "H6", "HEADER", "HR",
            "MAIN", "NAV", "OL", "P", "PRE", "SECTION",
        ]
    return enums, enum_idx, tags, p_tags


def build_tables(enum_idx, tags, p_tags):
    # Bitmasks for P_DISALLOWED
    p_lo = 0
    p_hi = 0
    for t in p_tags:
        idx = enum_idx[t]
        assert 0 <= idx < 127
        if idx < 64:
            p_lo |= 1 << idx
        else:
            p_hi |= 1 << (idx - 64)

    # Length-bucketed packed u64 tables for len 1..8, plus len 10
    buckets = {l: [] for l in range(1, 9)}
    len10 = []
    for t in tags:
        if len(t) <= 8:
            buckets[len(t)].append((pack_u64_be(t), t, enum_idx[t]))
        else:
            assert len(t) == 10, f"Unexpected tag length: {t}"
            len10.append((t, enum_idx[t]))

    flat_keys = []
    flat_names = []
    flat_vals = []
    offsets = [0] * 10  # offsets[len] .. offsets[len+1] for len in 1..8
    cur = 0
    for l in range(1, 9):
        offsets[l] = cur
        b = sorted(buckets[l], key=lambda x: x[0])
        # Verify strictly increasing keys
        for i in range(1, len(b)):
            assert b[i - 1][0] < b[i][0], f"Duplicate or unsorted key in len {l}"
        for k, name, val in b:
            flat_keys.append(k)
            flat_names.append(name)
            flat_vals.append(val)
            cur += 1
    offsets[9] = cur
    len10.sort()
    return p_lo, p_hi, flat_keys, flat_names, flat_vals, offsets, len10


def main():
    tag_h = Path(sys.argv[1]) if len(sys.argv) > 1 else Path("src/tag.h")
    enums, enum_idx, tags, p_tags = parse_upstream_tag_h(tag_h)
    p_lo, p_hi, flat_keys, flat_names, flat_vals, offsets, len10 = build_tables(
        enum_idx, tags, p_tags
    )

    if "--verify-cpp" in sys.argv:
        cpp_text = tag_h.read_text()
        assert f"0x{p_lo:016x}ULL" in cpp_text.lower(), "P_DISALLOWED_LO mismatch"
        assert f"0x{p_hi:016x}ULL" in cpp_text.lower(), "P_DISALLOWED_HI mismatch"
        for k, name, val in zip(flat_keys, flat_names, flat_vals):
            needle = f"0x{k:016x}ULL"
            assert needle in cpp_text.lower(), f"Missing key {needle} for {name}"
        print(f"OK: verified {len(flat_keys)} packed keys + {len(len10)} len-10 tags + P masks in {tag_h}")
        return

    print(f"// P_DISALLOWED_LO = 0x{p_lo:016x}ULL")
    print(f"// P_DISALLOWED_HI = 0x{p_hi:016x}ULL")
    print(f"// offsets[0..9] = {offsets}")
    print(f"// total len<=8 = {len(flat_keys)}, len==10 = {len10}")
    print("\n// C++ TAG_KEYS[123]:")
    for i, (k, name, val) in enumerate(zip(flat_keys, flat_names, flat_vals)):
        print(f"  0x{k:016x}ULL, // [{i:3d}] {name} = {val}")
    print("\n// C++ TAG_VALS[123]:")
    for i, (k, name, val) in enumerate(zip(flat_keys, flat_names, flat_vals)):
        print(f"  {name}, // [{i:3d}] {val}")


if __name__ == "__main__":
    main()
