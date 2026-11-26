#!/usr/bin/env python3
"""Builds MINIDOC.md from the minidoc comments of a C++ header.

Minidoc format (the one used in src/mmcode.hpp):

    // (arguments)
    // What it does, in one or two lines.
    declaration;

Usage: python3 tools/minidoc.py src/mmcode.hpp > MINIDOC.md
"""
import re
import sys


def declaration(lines, i):
    """Joins the declaration that starts at line i (until ';' or '{')."""
    out = []
    while i < len(lines):
        s = lines[i].strip()
        if s.startswith("//"):
            break
        out.append(s)
        if "{" in s or s.endswith(";"):
            break
        i += 1
    text = " ".join(out)
    text = text.split("{")[0].strip().rstrip(";").strip()
    return re.sub(r"\s+", " ", text)


def main(path):
    lines = open(path, encoding="utf-8").read().splitlines()
    section = "Free functions and types"
    sections = {}
    order = []
    i = 0
    while i < len(lines):
        s = lines[i].strip()
        m = re.match(r"(public|private|protected)\s*:", s)
        if m:
            section = {"public": "Public", "private": "Private",
                       "protected": "Protected"}[m.group(1)] + " methods"
        if s.startswith("// (") and s.endswith(")"):
            args = s[3:].strip()
            desc = []
            j = i + 1
            while j < len(lines) and lines[j].strip().startswith("//"):
                desc.append(lines[j].strip()[2:].strip())
                j += 1
            while j < len(lines) and not lines[j].strip():
                j += 1
            decl = declaration(lines, j)
            if section not in sections:
                sections[section] = []
                order.append(section)
            sections[section].append((decl, args, " ".join(desc)))
            i = j
        i += 1

    print("# MINIDOC: mmcode API")
    print()
    print("Generated from the minidoc comments of `%s` with "
          "`make minidoc` (tools/minidoc.py)." % path)
    print("Each entry shows the declaration, what it takes and what it does.")
    for sec in order:
        print()
        print("## " + sec)
        for decl, args, desc in sections[sec]:
            print()
            print("### `%s`" % decl)
            print()
            print("- **Takes:** `%s`" % args)
            print("- **Does:** %s" % desc)


if __name__ == "__main__":
    main(sys.argv[1] if len(sys.argv) > 1 else "src/mmcode.hpp")
