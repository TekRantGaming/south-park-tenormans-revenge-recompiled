"""Adds VERBATIM to every add_custom_command in a downloaded SDL2 source tree, so its commands are quoted for the
shell. Without it CMake's Ninja generator leaves an apostrophe in the build path (like "Let's") unescaped and the
build stops. Used by build_linux.sh when the repository's path has one; changes nothing else.

usage: python3 sdl2_verbatim.py <SDL2 source folder>
"""
import pathlib
import sys


def patch(text):
    out, i, changed = [], 0, 0
    key = "add_custom_command("
    while True:
        j = text.find(key, i)
        if j < 0:
            out.append(text[i:])
            break
        depth, k = 0, j + len(key) - 1
        while k < len(text):
            if text[k] == "(":
                depth += 1
            elif text[k] == ")":
                depth -= 1
                if depth == 0:
                    break
            k += 1
        block = text[j:k]
        if "VERBATIM" not in block:
            block += " VERBATIM"
            changed += 1
        out.append(text[i:j] + block)
        i = k
    return "".join(out), changed


root = pathlib.Path(sys.argv[1])
total = 0
for f in [root / "CMakeLists.txt", *sorted((root / "cmake").glob("*.cmake"))]:
    if not f.is_file():
        continue
    text, n = patch(f.read_text(encoding="utf-8"))
    if n:
        f.write_text(text, encoding="utf-8")
        total += n
print(f"SDL2: VERBATIM added to {total} custom commands")
