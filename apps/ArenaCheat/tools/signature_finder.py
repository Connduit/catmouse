#!/usr/bin/env python3
"""Generate a candidate byte signature from a known PE RVA.

This tool helps turn a location identified during reverse engineering into a
signature usable by ArenaCheat. It does not identify the correct game object
automatically; the RVA still comes from a disassembler.
"""

from __future__ import annotations

import argparse
import re
import struct
import subprocess
from dataclasses import dataclass
from pathlib import Path


@dataclass(frozen=True)
class Section:
    virtual_address: int
    virtual_size: int
    raw_offset: int
    raw_size: int

    def contains(self, rva: int) -> bool:
        size = max(self.virtual_size, self.raw_size)
        return self.virtual_address <= rva < self.virtual_address + size


def read_sections(image: bytes) -> list[Section]:
    if image[:2] != b"MZ":
        raise ValueError("input is not a PE image")

    pe_offset = struct.unpack_from("<I", image, 0x3C)[0]
    if image[pe_offset:pe_offset + 4] != b"PE\0\0":
        raise ValueError("invalid PE signature")

    file_header = pe_offset + 4
    section_count = struct.unpack_from("<H", image, file_header + 2)[0]
    optional_size = struct.unpack_from("<H", image, file_header + 16)[0]
    section_table = file_header + 20 + optional_size

    sections = []
    for index in range(section_count):
        offset = section_table + index * 40
        virtual_size, virtual_address, raw_size, raw_offset = struct.unpack_from(
            "<IIII", image, offset + 8
        )
        sections.append(Section(virtual_address, virtual_size, raw_offset, raw_size))
    return sections


def rva_to_file_offset(sections: list[Section], rva: int) -> int:
    for section in sections:
        if section.contains(rva):
            return section.raw_offset + (rva - section.virtual_address)
    raise ValueError(f"RVA 0x{rva:X} is not in a file-backed section")


def file_offset_to_rva(sections: list[Section], offset: int) -> int:
    for section in sections:
        if section.raw_offset <= offset < section.raw_offset + section.raw_size:
            return section.virtual_address + offset - section.raw_offset
    raise ValueError(f"file offset 0x{offset:X} is not in a section")


def parse_range(value: str) -> tuple[int, int]:
    try:
        start, end = value.split(":", 1)
        return int(start, 0), int(end, 0)
    except ValueError as error:
        raise argparse.ArgumentTypeError("range must be START:END") from error


def matches(data: bytes, pattern: bytes, mask: str, offset: int) -> bool:
    return all(mask[index] == "?" or data[offset + index] == value
               for index, value in enumerate(pattern))


def count_matches(data: bytes, pattern: bytes, mask: str) -> list[int]:
    return [
        offset
        for offset in range(0, len(data) - len(pattern) + 1)
        if matches(data, pattern, mask, offset)
    ]


def build_pattern(
    primary: bytes,
    secondary: bytes | None,
    file_offset: int,
    length: int,
    wildcard_ranges: list[tuple[int, int]],
) -> tuple[bytes, str]:
    pattern = primary[file_offset:file_offset + length]
    if len(pattern) != length:
        raise ValueError("requested signature extends past the input file")

    wildcard = [False] * length
    for start, end in wildcard_ranges:
        if start < 0 or end < start or end > length:
            raise ValueError("wildcard range is outside the requested signature")
        for index in range(start, end):
            wildcard[index] = True

    if secondary is not None:
        other = secondary[file_offset:file_offset + length]
        if len(other) != length:
            raise ValueError("comparison image is shorter at the requested offset")
        wildcard = [left != right or is_wildcard
                    for left, right, is_wildcard in zip(pattern, other, wildcard)]

    mask = "".join("?" if is_wildcard else "x" for is_wildcard in wildcard)
    return pattern, mask


def find_symbol_rva(pdb: Path, symbol: str, pdb_tool: str) -> int:
    try:
        output = subprocess.run(
            [pdb_tool, "dump", "-globals", str(pdb)],
            check=True,
            capture_output=True,
            text=True,
        ).stdout
    except FileNotFoundError as error:
        raise ValueError(
            f"PDB tool not found: {pdb_tool}; install LLVM or pass --pdb-tool"
        ) from error
    except subprocess.CalledProcessError as error:
        raise ValueError(
            f"could not inspect PDB with {pdb_tool}: {error.stderr.strip()}"
        ) from error

    candidates = []
    for line in output.splitlines():
        if symbol not in line:
            continue
        for value in re.findall(r"0x([0-9A-Fa-f]+)", line):
            candidates.append(int(value, 16))

    candidates = sorted(set(candidates))
    if not candidates:
        raise ValueError(f"symbol {symbol!r} was not found in {pdb}")
    if len(candidates) > 1:
        values = ", ".join(f"0x{value:X}" for value in candidates)
        raise ValueError(
            f"symbol {symbol!r} has multiple candidate addresses: {values}; "
            "pass --rva explicitly"
        )
    return candidates[0]


def main() -> int:
    parser = argparse.ArgumentParser(
        description=__doc__,
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""Examples:
  %(prog)s ArenaGame.exe
  %(prog)s ArenaGame.exe --symbol g_world
  %(prog)s ArenaGame.exe --pdb ArenaGame.pdb --compare ArenaGame-old.exe
  %(prog)s ArenaGame.exe --rva 0x123456 --length 48 --wildcard 2:6

The minimal mode looks for ArenaGame.pdb beside ArenaGame.exe and resolves
the default g_world symbol. Use --rva when the location was identified
manually in a disassembler.""",
    )
    parser.add_argument("binary", type=Path)
    parser.add_argument("--rva", type=lambda value: int(value, 0),
                        help="RVA identified in a disassembler")
    parser.add_argument("--symbol", default="g_world",
                        help="symbol name to resolve through the PDB "
                             "(default: g_world)")
    parser.add_argument("--pdb", type=Path,
                        help="PDB containing the symbol")
    parser.add_argument("--pdb-tool", default="llvm-pdbutil",
                        help="llvm-pdbutil executable used with --pdb")
    parser.add_argument("--length", type=int, default=32)
    parser.add_argument("--compare", type=Path,
                        help="second build; differing bytes become wildcards")
    parser.add_argument("--wildcard", action="append", default=[], type=parse_range,
                        metavar="START:END",
                        help="byte range to wildcard relative to the signature")
    args = parser.parse_args()

    primary = args.binary.read_bytes()
    sections = read_sections(primary)
    rva = args.rva
    if rva is None:
        pdb = args.pdb or args.binary.with_suffix(".pdb")
        if not pdb.is_file():
            parser.error(
                "could not infer an RVA: provide --rva or place a matching PDB "
                "next to the binary with --pdb"
            )
        rva = find_symbol_rva(pdb, args.symbol, args.pdb_tool)
        print(f"Resolved symbol {args.symbol!r} to RVA 0x{rva:X}")

    file_offset = rva_to_file_offset(sections, rva)
    secondary = args.compare.read_bytes() if args.compare else None

    pattern, mask = build_pattern(
        primary, secondary, file_offset, args.length, args.wildcard
    )
    occurrences = count_matches(primary, pattern, mask)

    print(f"RVA:  0x{rva:X}")
    print(f"Bytes: {' '.join(f'{byte:02X}' for byte in pattern)}")
    print(f"Mask:  {mask}")
    print(f"Matches in primary image: {len(occurrences)}")
    if len(occurrences) <= 10:
        print("Match RVAs: " + ", ".join(
            f"0x{file_offset_to_rva(sections, offset):X}" for offset in occurrences
        ))

    print()
    print("C++ pattern:")
    print(f"constexpr std::array<std::uint8_t, "
          f"{len(pattern)}> signature{{{{")
    print("    " + ", ".join(f"0x{byte:02X}" for byte in pattern) + "}};")
    print(f'constexpr std::string_view mask{{"{mask}"}};')
    return 0


if __name__ == "__main__":
    raise SystemExit(main())