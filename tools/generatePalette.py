#!/usr/bin/env python3
"""Generates src/game/generated/Palette.hpp from the neon color list below.

Edit NEON_COLORS and run:  python3 tools/generatePalette.py
"""
from pathlib import Path

NEON_COLORS = [
    ("hotPink", "#ff2a9d"),
    ("cyan", "#00e5ff"),
    ("lime", "#7dff1a"),
    ("orange", "#ff7a00"),
    ("violet", "#9b30ff"),
    ("yellow", "#ffe600"),
    ("electricBlue", "#2f5bff"),
    ("red", "#ff2640"),
]


def hexToRgb(value):
    value = value.lstrip("#")
    return tuple(int(value[i:i + 2], 16) / 255.0 for i in (0, 2, 4))


def buildHeader():
    lines = [
        "// GENERATED FILE, DO NOT EDIT. Source: tools/generatePalette.py",
        "#pragma once",
        "",
        "#include <array>",
        "#include <cstddef>",
        "",
        "namespace overloaded::game::palette {",
        "",
        f"inline constexpr std::size_t neonCount = {len(NEON_COLORS)};",
        "",
        "// Order: " + ", ".join(name for name, _ in NEON_COLORS),
        f"inline constexpr std::array<std::array<float, 3>, {len(NEON_COLORS)}> neon = {{{{",
    ]
    for name, value in NEON_COLORS:
        r, g, b = hexToRgb(value)
        lines.append(f"    {{{{{r:.4f}f, {g:.4f}f, {b:.4f}f}}}},  // {name} {value}")
    lines += ["}};", "", "}  // namespace overloaded::game::palette", ""]
    return "\n".join(lines)


def main():
    target = Path(__file__).resolve().parent.parent / "src" / "game" / "generated" / "Palette.hpp"
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_text(buildHeader())
    print(f"Wrote {target}")


if __name__ == "__main__":
    main()
