#!/usr/bin/env python3
"""Convert an uncompressed LVGL v8 C font to the SiFli EPIC Ax layout."""

import argparse
import re
import sys
from dataclasses import dataclass
from pathlib import Path
from typing import List, Match, Optional, Sequence, Tuple


EPIC_MARKER_PREFIX = "EPIC_FONT_BITMAP_FORMAT:"
EPIC_MARKER = f"{EPIC_MARKER_PREFIX} row_aligned_lsb_first"
EPIC_GETTER = "lv_font_get_bitmap_fmt_txt_epic"
LVGL_BPP = (1, 2, 4, 8)
EPIC_BPP = (2, 4, 8)
DEFAULT_EPIC_MIN_BPP = 4
NUMBER_PATTERN = r"(?:0[xX][0-9a-fA-F]+|[0-9]+)"
COMMENT_RE = re.compile(r"/\*.*?\*/|//[^\r\n]*", re.DOTALL)
NUMBER_RE = re.compile(rf"(?<![A-Za-z0-9_]){NUMBER_PATTERN}(?![A-Za-z0-9_])")
ENTRY_RE = re.compile(r"\{[^{}]*\}", re.DOTALL)


class ConversionError(ValueError):
    pass


@dataclass(frozen=True)
class Glyph:
    entry: Match[str]
    bitmap_index: int
    box_w: int
    box_h: int


@dataclass(frozen=True)
class ConversionStats:
    source_bpp: int
    epic_bpp: int
    glyph_count: int
    source_bytes: int
    epic_bytes: int

    @property
    def bpp(self) -> int:
        """Retain compatibility with callers that used the old source-bpp field."""
        return self.source_bpp


def _find_array(source: str, type_name: str, array_name: str) -> Match[str]:
    pattern = re.compile(
        rf"(?P<head>^[^\r\n;{{}}]*\b{re.escape(type_name)}\s+"
        rf"{re.escape(array_name)}\s*\[\s*\]\s*=\s*\{{)"
        rf"(?P<body>.*?)(?P<tail>^[ \t]*\}};)",
        re.DOTALL | re.MULTILINE,
    )
    matches = list(pattern.finditer(source))
    if len(matches) != 1:
        raise ConversionError(
            f"expected one {array_name} array, found {len(matches)}"
        )
    return matches[0]


def _parse_single_field(source: str, field_name: str) -> int:
    matches = re.findall(rf"\.{re.escape(field_name)}\s*=\s*({NUMBER_PATTERN})", source)
    if len(matches) != 1:
        raise ConversionError(
            f"expected one .{field_name} field, found {len(matches)}"
        )
    return int(matches[0], 0)


def _parse_bitmap(body: str) -> List[int]:
    without_comments = COMMENT_RE.sub("", body)
    values = [int(token, 0) for token in NUMBER_RE.findall(without_comments)]
    remainder = NUMBER_RE.sub("", without_comments)
    if re.sub(r"[\s,]", "", remainder):
        raise ConversionError("glyph_bitmap contains unsupported C expressions")
    if any(value > 0xFF for value in values):
        raise ConversionError("glyph_bitmap contains a value greater than 0xff")
    return values


def _entry_field(entry: str, field_name: str) -> int:
    match = re.search(rf"\.{re.escape(field_name)}\s*=\s*({NUMBER_PATTERN})", entry)
    if not match:
        raise ConversionError(f"glyph descriptor is missing .{field_name}")
    return int(match.group(1), 0)


def _parse_glyphs(body: str) -> List[Glyph]:
    glyphs = []
    for entry in ENTRY_RE.finditer(body):
        glyphs.append(
            Glyph(
                entry=entry,
                bitmap_index=_entry_field(entry.group(0), "bitmap_index"),
                box_w=_entry_field(entry.group(0), "box_w"),
                box_h=_entry_field(entry.group(0), "box_h"),
            )
        )
    if not glyphs:
        raise ConversionError("glyph_dsc contains no descriptors")
    return glyphs


def _resolve_epic_bpp(source_bpp: int, target_bpp: Optional[int]) -> int:
    if source_bpp not in LVGL_BPP:
        raise ConversionError(
            f"only 1bpp, 2bpp, 4bpp and 8bpp fonts are supported, got {source_bpp}bpp"
        )

    if target_bpp is None:
        return max(source_bpp, DEFAULT_EPIC_MIN_BPP)
    if target_bpp not in EPIC_BPP:
        raise ConversionError("target bpp must be 2, 4 or 8")
    if target_bpp < source_bpp:
        raise ConversionError(
            f"target {target_bpp}bpp cannot represent source {source_bpp}bpp without loss"
        )
    return target_bpp


def convert_glyph(
    bitmap: Sequence[int],
    width: int,
    height: int,
    source_bpp: int,
    target_bpp: Optional[int] = None,
) -> bytes:
    """Repack one glyph into byte-aligned rows and optionally raise its bpp."""
    if source_bpp not in LVGL_BPP:
        raise ConversionError(f"unsupported source bpp: {source_bpp}")
    if target_bpp is None:
        target_bpp = source_bpp
    if target_bpp not in LVGL_BPP or target_bpp < source_bpp:
        raise ConversionError(
            f"invalid bpp conversion: {source_bpp}bpp -> {target_bpp}bpp"
        )

    source_size = (width * height * source_bpp + 7) // 8
    if len(bitmap) != source_size:
        raise ConversionError(
            f"glyph needs {source_size} source bytes, got {len(bitmap)}"
        )

    row_bytes = (width * target_bpp + 7) // 8
    result = bytearray(row_bytes * height)
    source_mask = (1 << source_bpp) - 1
    target_mask = (1 << target_bpp) - 1

    for y in range(height):
        for x in range(width):
            source_bit = (y * width + x) * source_bpp
            source_shift = 8 - source_bpp - (source_bit & 7)
            pixel = (bitmap[source_bit >> 3] >> source_shift) & source_mask
            pixel = pixel * target_mask // source_mask

            target_bit = x * target_bpp
            target_shift = target_bit & 7
            result[y * row_bytes + (target_bit >> 3)] |= pixel << target_shift

    return bytes(result)


def _convert_bitmaps(
    bitmap: Sequence[int],
    glyphs: Sequence[Glyph],
    source_bpp: int,
    target_bpp: int,
) -> Tuple[List[bytes], List[int]]:
    source_offset = 0
    epic_offset = 0
    converted = []
    new_indices = []

    for glyph_id, glyph in enumerate(glyphs):
        if glyph.bitmap_index != source_offset:
            raise ConversionError(
                f"glyph {glyph_id} bitmap_index is {glyph.bitmap_index}, "
                f"expected {source_offset}"
            )

        source_size = (glyph.box_w * glyph.box_h * source_bpp + 7) // 8
        glyph_bitmap = bitmap[source_offset : source_offset + source_size]
        if len(glyph_bitmap) != source_size:
            raise ConversionError(f"glyph {glyph_id} bitmap exceeds glyph_bitmap")

        new_indices.append(epic_offset)
        epic_bitmap = convert_glyph(
            glyph_bitmap, glyph.box_w, glyph.box_h, source_bpp, target_bpp
        )
        converted.append(epic_bitmap)
        source_offset += source_size
        epic_offset += len(epic_bitmap)

    if source_offset != len(bitmap):
        raise ConversionError(
            f"glyph descriptors consume {source_offset} bytes, "
            f"but glyph_bitmap contains {len(bitmap)}"
        )

    return converted, new_indices


def _format_bitmap(body: str, glyph_bitmaps: Sequence[bytes]) -> str:
    comments = re.findall(r"/\*\s*U\+[0-9a-fA-F]+.*?\*/", body, re.DOTALL)
    keep_comments = len(comments) == len(glyph_bitmaps) - 1
    lines = ["", f"    /* {EPIC_MARKER} */"]

    for glyph_id, glyph_bitmap in enumerate(glyph_bitmaps):
        if glyph_id == 0 and not glyph_bitmap:
            continue

        lines.append("")
        if keep_comments and glyph_id > 0:
            lines.append(f"    {comments[glyph_id - 1].strip()}")
        else:
            lines.append(f"    /* glyph id {glyph_id} */")

        for offset in range(0, len(glyph_bitmap), 8):
            chunk = glyph_bitmap[offset : offset + 8]
            values = ", ".join(f"0x{value:02x}" for value in chunk)
            lines.append(f"    {values},")

    lines.append("")
    return "\n".join(lines)


def _rewrite_descriptors(
    body: str, glyphs: Sequence[Glyph], new_indices: Sequence[int]
) -> str:
    parts = []
    cursor = 0
    for glyph, new_index in zip(glyphs, new_indices):
        parts.append(body[cursor : glyph.entry.start()])
        entry = re.sub(
            rf"(\.bitmap_index\s*=\s*){NUMBER_PATTERN}",
            lambda match: f"{match.group(1)}{new_index}",
            glyph.entry.group(0),
            count=1,
        )
        parts.append(entry)
        cursor = glyph.entry.end()
    parts.append(body[cursor:])
    return "".join(parts)


def _rewrite_font_bpp(source: str, bpp: int) -> str:
    pattern = re.compile(rf"(\.bpp\s*=\s*){NUMBER_PATTERN}")
    if len(pattern.findall(source)) != 1:
        raise ConversionError("expected one .bpp field")
    return pattern.sub(lambda match: f"{match.group(1)}{bpp}", source, count=1)


def _mark_epic_getter(source: str) -> str:
    getter_pattern = re.compile(
        r"(\.get_glyph_bitmap\s*=\s*)lv_font_get_bitmap_fmt_txt\b"
    )
    if len(getter_pattern.findall(source)) != 1:
        raise ConversionError("expected one lv_font_get_bitmap_fmt_txt assignment")

    public_font = re.search(
        r"(?m)^/\*-----------------\s*\r?\n\s*\*\s+PUBLIC FONT\b", source
    )
    if not public_font:
        raise ConversionError("PUBLIC FONT section was not found")

    wrapper = (
        "/* A distinct callback marks this bitmap as EPIC-compatible to the GPU path. */\n"
        f"static const uint8_t *{EPIC_GETTER}(const lv_font_t *font, "
        "uint32_t unicode_letter)\n"
        "{\n"
        "    return lv_font_get_bitmap_fmt_txt(font, unicode_letter);\n"
        "}\n\n"
    )
    source = source[: public_font.start()] + wrapper + source[public_font.start() :]
    return getter_pattern.sub(rf"\g<1>{EPIC_GETTER}", source, count=1)


def convert_source(
    source: str, target_bpp: Optional[int] = None
) -> Tuple[str, ConversionStats]:
    if EPIC_MARKER_PREFIX in source:
        raise ConversionError("font is already in EPIC bitmap format")

    source_bpp = _parse_single_field(source, "bpp")
    epic_bpp = _resolve_epic_bpp(source_bpp, target_bpp)
    if _parse_single_field(source, "bitmap_format") != 0:
        raise ConversionError("compressed LVGL fonts are not supported")

    subpx = re.findall(r"\.subpx\s*=\s*([A-Za-z0-9_]+)", source)
    if subpx and any(value != "LV_FONT_SUBPX_NONE" for value in subpx):
        raise ConversionError("subpixel fonts are not supported by the EPIC glyph path")

    bitmap_array = _find_array(source, "uint8_t", "glyph_bitmap")
    descriptor_array = _find_array(
        source, "lv_font_fmt_txt_glyph_dsc_t", "glyph_dsc"
    )
    bitmap = _parse_bitmap(bitmap_array.group("body"))
    glyphs = _parse_glyphs(descriptor_array.group("body"))
    glyph_bitmaps, new_indices = _convert_bitmaps(
        bitmap, glyphs, source_bpp, epic_bpp
    )

    replacements = [
        (
            bitmap_array.start("body"),
            bitmap_array.end("body"),
            _format_bitmap(bitmap_array.group("body"), glyph_bitmaps),
        ),
        (
            descriptor_array.start("body"),
            descriptor_array.end("body"),
            _rewrite_descriptors(
                descriptor_array.group("body"), glyphs, new_indices
            ),
        ),
    ]
    for start, end, replacement in sorted(replacements, reverse=True):
        source = source[:start] + replacement + source[end:]

    source = _rewrite_font_bpp(source, epic_bpp)
    source = _mark_epic_getter(source)
    stats = ConversionStats(
        source_bpp=source_bpp,
        epic_bpp=epic_bpp,
        glyph_count=len(glyphs),
        source_bytes=len(bitmap),
        epic_bytes=sum(len(item) for item in glyph_bitmaps),
    )
    return source, stats


def _parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description=(
            "Convert an uncompressed LVGL v8 1bpp/2bpp/4bpp/8bpp C font from its "
            "bit-continuous layout to SiFli EPIC's row-aligned, LSB-first layout."
        )
    )
    parser.add_argument("input", type=Path, help="LVGL-generated input .c file")
    parser.add_argument("-o", "--output", required=True, type=Path, help="output .c file")
    parser.add_argument("--force", action="store_true", help="overwrite an existing output")
    parser.add_argument(
        "--target-bpp",
        type=int,
        choices=EPIC_BPP,
        help=(
            "output bpp; default promotes 1bpp/2bpp to 4bpp for EPIC compatibility "
            "and preserves 4bpp/8bpp"
        ),
    )
    return parser.parse_args()


def main() -> int:
    args = _parse_args()
    if args.input.resolve() == args.output.resolve():
        print("error: input and output must be different files", file=sys.stderr)
        return 2
    if args.output.exists() and not args.force:
        print(f"error: output already exists: {args.output}", file=sys.stderr)
        return 2

    try:
        source = args.input.read_text(encoding="utf-8")
        converted, stats = convert_source(source, args.target_bpp)
        args.output.write_text(converted, encoding="utf-8")
    except (ConversionError, OSError) as error:
        print(f"error: {error}", file=sys.stderr)
        return 2

    print(
        f"converted {stats.glyph_count} glyph descriptors "
        f"from {stats.source_bpp}bpp to {stats.epic_bpp}bpp: "
        f"{stats.source_bytes} -> {stats.epic_bytes} bytes"
    )
    print(f"output: {args.output}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
