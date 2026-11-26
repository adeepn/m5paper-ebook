#!/usr/bin/env python3
"""Generate flash tables from the vendored hyph-utf8 patterns."""

import argparse
import hashlib
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SOURCE = ROOT / "third_party" / "hyphenation"
OUTPUT = ROOT / "src" / "book" / "hyphenation_data.cpp"
COMMIT = "5684c0f51c0b81133db2efbe60a408b4155a3ff5"
SHA256 = {
    "hyph-en-us.hyp.txt": "5e785c27e151f878c312991d937b5582615b77737ab30bac413d5967d6aa21da",
    "hyph-en-us.pat.txt": "0f57318b878b132547ae92db39a6e1d1cf2a05d9008874955d6ecb910007a463",
    "hyph-en-us.tex": "f4ffcd96c5cbc886bdad23f95dcae8edc3cd3620eae62f7946eceda97c4e68f8",
    "hyph-ru.hyp.txt": "11b1c36c26bab4770505c2331eb85fb3e13f0c0841a7fa80142aee3be332facb",
    "hyph-ru.pat.txt": "12fa91c83d56ffefa589cf022d9f24ec5a5f4035b4c09484cf4270128c2c162a",
    "hyph-ru.tex": "ce988fcc66e5e29d7474df5ab5b489d3f52a50ebccf570997f992d84221b922a",
}


def read_source(name):
    data = (SOURCE / name).read_bytes()
    actual = hashlib.sha256(data).hexdigest()
    if actual != SHA256[name]:
        raise ValueError(f"{name}: SHA256 {actual} does not match the pinned file")
    return data.decode("utf-8")


def hyphen_minimums(metadata):
    match = re.search(
        r"% hyphenmins:\s*\n%\s+typesetting:\s*\n"
        r"%\s+left:\s+(\d+)\s*\n%\s+right:\s+(\d+)",
        metadata,
    )
    if not match:
        raise ValueError("hyphenmins.typesetting is missing")
    return int(match.group(1)), int(match.group(2))


def parse_patterns(text):
    patterns = []
    for line in text.splitlines():
        token = line.strip()
        if not token or token.startswith(("#", "%")):
            continue
        key = []
        weights = [0]
        for char in token:
            if char.isdigit():
                weights[-1] = int(char)
            else:
                key.append(char)
                weights.append(0)
        if not key or len(weights) != len(key) + 1:
            raise ValueError(f"invalid pattern: {token}")
        encoded = "".join(key).encode("utf-8")
        if len(encoded) > 255 or len(weights) > 255:
            raise ValueError(f"pattern is too long: {token}")
        patterns.append((encoded, bytes(weights), len(key)))
    patterns.sort(key=lambda item: item[0])
    if len({item[0] for item in patterns}) != len(patterns):
        raise ValueError("duplicate pattern keys")
    return patterns


def parse_exceptions(text):
    exceptions = []
    for line in text.splitlines():
        token = line.strip()
        if not token or token.startswith(("#", "%")):
            continue
        plain = token.replace("-", "").encode("utf-8")
        hyphenated = token.encode("utf-8")
        if len(plain) > 255 or len(hyphenated) > 255:
            raise ValueError(f"exception is too long: {token}")
        exceptions.append((plain, hyphenated))
    exceptions.sort(key=lambda item: item[0])
    if len({item[0] for item in exceptions}) != len(exceptions):
        raise ValueError("duplicate exception keys")
    return exceptions


def packed_records(records):
    data = bytearray()
    offsets = []
    for record in records:
        offsets.append(len(data))
        data.extend(record)
    return bytes(data), offsets


def byte_array(name, data):
    lines = [f"const uint8_t {name}[] = {{"]
    for start in range(0, len(data), 16):
        values = ", ".join(f"0x{value:02x}" for value in data[start : start + 16])
        lines.append(f"    {values},")
    lines.append("};")
    return "\n".join(lines)


def offset_array(name, offsets):
    lines = [f"const uint32_t {name}[] = {{"]
    for start in range(0, len(offsets), 12):
        values = ", ".join(f"{value}u" for value in offsets[start : start + 12])
        lines.append(f"    {values},")
    lines.append("};")
    return "\n".join(lines)


def emit_language(variable, prefix, language):
    metadata = read_source(f"{language}.tex")
    left, right = hyphen_minimums(metadata)
    patterns = parse_patterns(read_source(f"{language}.pat.txt"))
    exceptions = parse_exceptions(read_source(f"{language}.hyp.txt"))
    pattern_records = [
        bytes((len(key), len(weights))) + key + weights
        for key, weights, _ in patterns
    ]
    exception_records = [
        bytes((len(plain), len(hyphenated))) + plain + hyphenated
        for plain, hyphenated in exceptions
    ]
    pattern_data, pattern_offsets = packed_records(pattern_records)
    exception_data, exception_offsets = packed_records(exception_records)
    sections = [
        byte_array(f"{prefix}_patterns", pattern_data),
        offset_array(f"{prefix}_pattern_offsets", pattern_offsets),
        byte_array(f"{prefix}_exceptions", exception_data),
        offset_array(f"{prefix}_exception_offsets", exception_offsets),
        (
            f"const HyphenationPatternSet {variable} = {{\n"
            f"    {prefix}_patterns, {prefix}_pattern_offsets, {len(patterns)},\n"
            f"    {prefix}_exceptions, {prefix}_exception_offsets, {len(exceptions)},\n"
            f"    {left}, {right}, {max(item[2] for item in patterns)}}};"
        ),
    ]
    return "\n\n".join(sections)


def generate():
    return (
        "// Generated by tools/generate_hyphenation.py; do not edit.\n"
        f"// Source: hyphenation/tex-hyphen@{COMMIT}\n\n"
        '#include "book/hyphenation_data.h"\n\n'
        "namespace reader {\nnamespace book {\nnamespace {\n\n"
        + emit_language("kRussianData", "kRu", "hyph-ru")
        + "\n\n"
        + emit_language("kEnglishData", "kEn", "hyph-en-us")
        + "\n\n}  // namespace\n\n"
        + "const HyphenationPatternSet kRussianHyphenation = kRussianData;\n"
        + "const HyphenationPatternSet kEnglishHyphenation = kEnglishData;\n\n"
        + "}  // namespace book\n}  // namespace reader\n"
    )


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--check", action="store_true", help="check committed output")
    args = parser.parse_args()
    output = generate()
    if args.check:
        if not OUTPUT.exists() or OUTPUT.read_text(encoding="utf-8") != output:
            raise SystemExit(f"{OUTPUT.relative_to(ROOT)} is out of date")
        print("Hyphenation tables are up to date")
        return
    OUTPUT.write_text(output, encoding="utf-8")
    print(f"Wrote {OUTPUT.relative_to(ROOT)} ({len(output)} bytes)")


if __name__ == "__main__":
    main()
