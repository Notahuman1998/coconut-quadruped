#!/usr/bin/env python3
"""
Check that CODE_MAP.md still matches the code ("docs as code").

  python3 tools/check_code_map.py

It checks, in CODE_MAP.md:
  1. every file or folder path written in `backticks` or as a [link](path) exists,
  2. every function written as `name()` exists somewhere in the firmware,
  3. every row of the "I want to change..." table: the file exists AND the name
     to search for really appears in that file.
Exit code 0 = all good, 1 = something in the map is out of date (it says what).
"""
import os
import re
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
MAP = os.path.join(ROOT, "CODE_MAP.md")
CODE_DIRS = ["include", "src", "lib", "tools"]
CODE_EXT = (".h", ".cpp", ".c", ".py", ".html", ".ini", ".sh")


def read(path):
    with open(path, encoding="utf-8", errors="replace") as f:
        return f.read()


def all_code():
    text = []
    for d in CODE_DIRS:
        for base, _, files in os.walk(os.path.join(ROOT, d)):
            for name in files:
                if name.endswith(CODE_EXT):
                    text.append(read(os.path.join(base, name)))
    text.append(read(os.path.join(ROOT, "platformio.ini")))
    return "\n".join(text)


def looks_like_path(tok):
    if tok.startswith(("/", "http", "-", ".")) or " " in tok or "=" in tok:
        return False
    return "/" in tok or tok.endswith((".h", ".cpp", ".md", ".html", ".py", ".ini", ".sh"))


def main():
    doc = read(MAP)
    code = all_code()
    problems, checked = [], 0

    # 1. paths in `backticks` and [links](paths)
    paths = set(re.findall(r"`([^`\n]+)`", doc)) | set(re.findall(r"\]\(([^)#\s]+)\)", doc))
    for tok in sorted(paths):
        if looks_like_path(tok):
            checked += 1
            # short forms like `config.h` or `movements/` are relative to include/
            if not any(os.path.exists(os.path.join(ROOT, base, tok)) for base in ("", "include")):
                problems.append(f"path does not exist: {tok}")

    # 2. functions written as `name()`
    for fn in sorted(set(re.findall(r"`([A-Za-z_]\w*)\(\)`", doc))):
        checked += 1
        if not re.search(r"\b" + re.escape(fn) + r"\s*\(", code):
            problems.append(f"function not found in the code: {fn}()")

    # 3. the "I want to change..." table: | task | `file` ... | `NAME` |
    in_table = False
    for line in doc.splitlines():
        if line.startswith("## 6."):
            in_table = True
            continue
        if in_table and line.startswith("## "):
            break
        if not (in_table and line.startswith("|")) or line.startswith("|---") or "I want to" in line:
            continue
        cells = [c.strip() for c in line.strip().strip("|").split("|")]
        if len(cells) < 3:
            continue
        files = [t for t in re.findall(r"`([^`]+)`", cells[1]) if looks_like_path(t)]
        names = re.findall(r"`([^`]+)`", cells[2])
        if not files or not names:
            problems.append(f"table row is missing a `file` or a `name`: {cells[0]}")
            continue
        checked += 1
        path = os.path.join(ROOT, files[0])
        if not os.path.isfile(path):
            problems.append(f"'{cells[0]}': file does not exist: {files[0]}")
        elif names[0] not in read(path):
            problems.append(f"'{cells[0]}': `{names[0]}` is not in {files[0]} any more")

    if problems:
        print(f"CODE_MAP.md is out of date ({len(problems)} problem(s), {checked} checks):")
        for p in problems:
            print("  ✗ " + p)
        sys.exit(1)
    print(f"CODE_MAP.md OK: {checked} checks, every file and name it mentions exists.")


if __name__ == "__main__":
    main()
