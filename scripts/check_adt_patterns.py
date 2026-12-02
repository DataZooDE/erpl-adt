#!/usr/bin/env python3
"""Reject source patterns that made erpl-adt lose or deny SAP objects (GitHub #133).

Four patterns, each of which caused a wrong answer with a plausible look:

  hand-built-404   An Error with a literal 404. Only Error::NotFound and
                   Error::FromHttpStatus look at the body, and only the body tells a
                   missing object from a route this release does not serve.
  private-name     A regex with its own idea of an ABAP name. Forgetting /NAMESPACE/
                   drops such fields, parameters and associations without a trace.
                   Use ERPL_ABAP_NAME (src/adt/abap_name.hpp).
                   (Assigning 404 to http_status by hand is the same.)
  raw-name-in-url  A SAP path, or a k...Path/k...Base constant, joined with something
                   that is not UrlEncode(...). /BIC/AZFOO then addresses another
                   resource.
  unchecked-root   RootElement()-> on a document from SAP. A body without a root
                   element parses without an error, and the program crashes.

A line that is right anyway says so, on the line or in the comment above it:

    // adt-pattern-ok: <why this cannot go wrong>

The check reads text, not C++: it misses a path put together in several steps, and a
404 that travels in a variable. The route sweep and the dictionary corpus in
test/integration_py (test_68, test_74) cover behaviour.

Usage: check_adt_patterns.py [SOURCE_DIR]   (exit 1 with one line per violation)
"""

import pathlib
import re
import sys

OK = re.compile(r"adt-pattern-ok:\s*\S+")

# Error{op, endpoint, 404, ...} and the same spread over lines.
HAND_BUILT_404 = re.compile(r"\bError\s*\w*\{[^;{}]*?,\s*404\s*,|\bhttp_status\s*=\s*404\b")
UNCHECKED_ROOT = re.compile(r"RootElement\(\)->")

# A letter class with the rest of an identifier behind it, in a raw string literal.
RAW_STRING = re.compile(r'R"(\w*)\((.*?)\)\1"', re.DOTALL)
PRIVATE_NAME = re.compile(r"\[[^\]/]*(?:A-Za-z|a-zA-Z)[^\]/]*\](?:\\w|\[[^\]]*\])[*+]")

# "/sap/bc/adt/foo/" + expression; also "...?name=" + expression.
URL_JOIN = re.compile(r'"/sap/b[cw]/[^"]*[/=]"\s*\+\s*([\w:.>\-\[\]]+\(?)')
CONSTANT_JOIN = re.compile(r"\bk[A-Z]\w*(?:Path|Base|Url)\s*\+\s*([A-Za-z_][\w:.>\-\[\]]*\(?)")
ENCODED = re.compile(r"^(?:erpl_adt::)?(?:UrlEncode\(|encoded\w*$|\w*_encoded$)")


def line_of(text, offset):
    return text.count("\n", 0, offset) + 1


def excused(lines, first, last):
    """A reason on the lines of the match, or in the comment block above it."""
    if any(OK.search(line) for line in lines[first - 1:last]):
        return True
    above = first - 2
    while above >= 0 and lines[above].lstrip().startswith("//"):
        if OK.search(lines[above]):
            return True
        above -= 1
    return False


def violations(text):
    """(line, rule, excerpt) for every violation in one file."""
    lines = text.splitlines()
    found = []

    def add(match, rule, offset=0):
        first = line_of(text, offset + match.start())
        last = line_of(text, offset + match.end())
        if not excused(lines, first, last):
            found.append((first, rule, " ".join(match.group(0).split())[:100]))

    for match in HAND_BUILT_404.finditer(text):
        add(match, "hand-built-404")
    for literal in RAW_STRING.finditer(text):
        for match in PRIVATE_NAME.finditer(literal.group(2)):
            add(match, "private-name", literal.start(2))
    for pattern in (URL_JOIN, CONSTANT_JOIN):
        for match in pattern.finditer(text):
            if not ENCODED.match(match.group(1)):
                add(match, "raw-name-in-url")
    for match in UNCHECKED_ROOT.finditer(text):
        add(match, "unchecked-root")
    return sorted(found)


def main(argv):
    root = pathlib.Path(argv[1]) if len(argv) > 1 else (
        pathlib.Path(__file__).resolve().parent.parent / "src")
    files = sorted(p for p in root.rglob("*") if p.suffix in (".cpp", ".hpp"))
    if not files:
        print(f"no C++ sources under {root}", file=sys.stderr)
        return 2
    count = 0
    for path in files:
        for line, rule, excerpt in violations(path.read_text(encoding="utf-8")):
            print(f"{path}:{line}: {rule}: {excerpt}")
            count += 1
    if count:
        print(f"\n{count} violation(s). What each rule prevents, and how to excuse a line: "
              f"see {pathlib.Path(__file__).name}.", file=sys.stderr)
    return 1 if count else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
