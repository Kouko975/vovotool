"""Generate the ARM64 header from the reviewed profile, without a local game library."""
import argparse
import json
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
HEADER = ROOT / "app/src/main/cpp/profile.hpp"
# Only these groups share entries or split up the historic functions list.
DISPATCHERS = {
    "core": "tick setDevice setController selectMaps mouseUpdate keyboardUpdate "
            "escapeRoutePredicate escapeRouteCall escapeHandler switchInputMode",
    "craft": "openPageByName stringFromUtf16",
    "daily": "dailyClaimCallback dailyRewardTaken",
    "expedition": "openExpedition",
    "uid": "uidTextSetter textPopulateMesh objectName stringFromUtf16 componentTransform "
           "componentGameObject transformParent objectSetActive objectActiveSelf",
}


def render(profile):
    if profile["arch"] != "arm64-v8a" or not re.fullmatch(r"[0-9._]+", profile["version"]):
        raise ValueError("Invalid profile architecture or version")
    slots = profile["slots"]
    lines = ["#pragma once", "#include <cstdint>", "namespace profile {",
             f'inline constexpr char version[]="{profile["version"]}";',
             f'inline constexpr uintptr_t singletonRoot={int(slots["singletonRoot"], 16):#x};']
    entries = {}
    groups = {name: names.split() for name, names in DISPATCHERS.items()}
    for group, rows in profile.items():
        if group in ("arch", "version", "slots"):
            continue
        if group != "functions":
            groups[group] = [row["name"] for row in rows]
        for row in rows:
            name, rva = row["name"], row["rva"]
            data = bytes.fromhex(row["bytes"])
            if name in entries or not name.isidentifier() or rva <= 0 or rva % 4 or len(data) != 16:
                raise ValueError(f"Invalid or duplicate entry: {name}")
            entries[name] = (rva, data)
            lines.append(f"inline constexpr uintptr_t {name}={rva:#x};")
        if group == "menuTap":
            lines.append(f'inline constexpr uintptr_t menuTapDownTypeSlot={int(slots["menuTapDownTypeSlot"], 16):#x},'
                         f'menuTapClickTypeSlot={int(slots["menuTapClickTypeSlot"], 16):#x};')

    groups["menuTap"][:0] = ["componentGameObject", "transformParent"]
    if set(entries) != {name for names in groups.values() for name in names}:
        raise ValueError("Pin groups and profile entries disagree")
    lines.append("struct Pin { uintptr_t rva; unsigned char bytes[16]; };")
    for group, names in groups.items():
        lines.append(f"inline constexpr Pin {group}Pins[]={{")
        for name in names:
            rva, data = entries[name]
            values = ",".join(f"0x{b:02x}" for b in data)
            lines.append("{%#x,{%s}}," % (rva, values))
        lines.append("};")
    return "\n".join([*lines, "}", ""])


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="Fail if the checked-in header is stale")
    args = parser.parse_args()
    config = json.loads((ROOT / "profile.json").read_text(encoding="utf8"))
    expected = render(config)
    if not HEADER.is_file() or HEADER.read_text(encoding="utf8") != expected:
        if args.check:
            raise SystemExit("Stale or missing profile.hpp. Run python tools/generate_profile.py")
        HEADER.write_text(expected, encoding="utf8", newline="\n")
    print(f'Using ARM64 profile {config["version"]}')
