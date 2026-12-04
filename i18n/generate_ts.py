#!/usr/bin/env python3
"""Generate the Qt Linguist .ts catalogues from the U-63 core inventory.

Reads linkpoint-base (default: the sibling base-seed checkout):
  - src/commonMain/kotlin/app/linkpoint/core/i18n/StringKeys.kt
    (`const val NAME = "dotted.key"` + `StringKey(NAME, "en text")`)
  - src/commonMain/kotlin/app/linkpoint/core/i18n/StringsTable.kt
    (the FR and JA maps: `StringKeys.NAME to "text"`)

Writes one linkpoint_<lang>.ts per catalogue code under i18n/
(en/fr/ja in this chunk), the Linux half of the per-shell follow-up
decided in docs/U63-I18N-PARAMETERS.md §8.1 (D-U63-L5) and the direct
mirror of winui/generate_resw.py on linkpoint-pc (same inventory
reader, same rules, .ts instead of .resw).

Rules (mirror cycle 143, WinUI 3 shell bootstrap):
  - GENERATED, never hand-edited. Edit the core inventory and
    regenerate; the header names the source files. A hand-edit to a
    .ts file is a drift bug, fixed by regenerating.
  - fr/ja are consumed VERBATIM from the core StringsTable — this
    script never translates, never "fixes" text. A missing
    translation is a hard failure, not a silent fallback to en
    (the core asserts missing() is empty in this chunk; a gap must
    be visible, not papered over).
  - `{name}` placeholders pass through untouched. The core's
    variable-parity assertion is what keeps the placeholder sets
    identical across en/fr/ja; `lrelease` does NOT check
    placeholders, so this generator does (G-U63-L2).
  - Context is the dotted-key prefix (`login`, `screen`,
    `settings`, ... — §8.1). Call sites use
    QCoreApplication::translate(<prefix>, <en text>) — see
    include/linkpoint_linux/Strings.h — because tr() would use the
    widget class name as the context instead.
  - The dotted key travels in each <message> as a <comment> so the
    key <-> source mapping survives; Qt looks strings up by
    (context, source), never by key.
  - Kotlin escapes are decoded (`\\"` `\\\\` `\\$` `\\n` `\\t`
    `\\uXXXX`; `\\${amount}` decodes to the literal `${amount}`),
    then values are XML-escaped for the .ts.
  - `--check-only` re-parses the written .ts files and verifies
    every value against the core maps (round-trip), the key sets
    are identical across languages, each file holds exactly
    StringKeys.COUNT entries, no value is empty, and every
    `{name}` placeholder set matches across en/fr/ja. It writes
    nothing.

Usage:
  python3 i18n/generate_ts.py [--base-seed PATH] [--check-only]
"""
import re
import sys
import xml.etree.ElementTree as ET
from pathlib import Path
from xml.sax.saxutils import escape as xml_escape

LINUX_SEED = Path(__file__).resolve().parents[1]
DEFAULT_BASE_SEED = LINUX_SEED.parents[0] / "base-seed"
OUT_DIR = LINUX_SEED / "i18n"
LANGUAGES = ("en", "fr", "ja")

# A Kotlin double-quoted literal, with escapes: "(?:\\.|[^"\\])*"
LITERAL = r'"((?:\\.|[^"\\])*)"'
CONST_RE = re.compile(r'^\s*const val ([A-Z][A-Z0-9_]*) = ' + LITERAL + r'\s*$')
ALL_RE = re.compile(r'^\s*StringKey\(([A-Z][A-Z0-9_]*),\s*' + LITERAL + r'\),?\s*$')
MAP_RE = re.compile(r'^\s*StringKeys\.([A-Z][A-Z0-9_]*) to ' + LITERAL + r',?\s*$')
MAP_START_RE = re.compile(r'^\s*private val (FR|JA): Map<String, String> = mapOf\(')
PLACEHOLDER_RE = re.compile(r'\{[A-Za-z0-9_]+\}')


def decode_kotlin_literal(body: str) -> str:
    """Decode a Kotlin double-quoted string body (escapes only; no $ interpolation survives — \\$ is the escape)."""
    out = []
    i = 0
    while i < len(body):
        c = body[i]
        if c != "\\":
            out.append(c)
            i += 1
            continue
        nxt = body[i + 1] if i + 1 < len(body) else ""
        if nxt == "n":
            out.append("\n")
            i += 2
        elif nxt == "t":
            out.append("\t")
            i += 2
        elif nxt == "r":
            out.append("\r")
            i += 2
        elif nxt == "\\":
            out.append("\\")
            i += 2
        elif nxt == '"':
            out.append('"')
            i += 2
        elif nxt == "$":
            out.append("$")
            i += 2
        elif nxt == "'":
            out.append("'")
            i += 2
        elif nxt == "u" and i + 5 < len(body) + 1 and len(body) >= i + 6:
            out.append(chr(int(body[i + 2:i + 6], 16)))
            i += 6
        else:
            raise ValueError(f"unsupported Kotlin escape in literal: {body[i:i + 6]!r}")
    return "".join(out)


def read_inventory(base_seed: Path):
    keys_path = base_seed / "src/commonMain/kotlin/app/linkpoint/core/i18n/StringKeys.kt"
    table_path = base_seed / "src/commonMain/kotlin/app/linkpoint/core/i18n/StringsTable.kt"
    const_to_key = {}
    en = {}
    for line in keys_path.read_text(encoding="utf-8").splitlines():
        m = CONST_RE.match(line)
        if m:
            const_to_key[m.group(1)] = decode_kotlin_literal(m.group(2))
            continue
        m = ALL_RE.match(line)
        if m:
            en[m.group(1)] = decode_kotlin_literal(m.group(2))
    fr, ja = {}, {}
    current = None
    for line in table_path.read_text(encoding="utf-8").splitlines():
        m = MAP_START_RE.match(line)
        if m:
            current = m.group(1)
            continue
        if line.strip() == ")" and current is not None:
            current = None
            continue
        if current is None:
            continue
        m = MAP_RE.match(line)
        if m:
            (fr if current == "FR" else ja)[m.group(1)] = decode_kotlin_literal(m.group(2))
    # Every ALL entry must resolve to a dotted key and have all three texts.
    missing = [c for c in en if c not in const_to_key]
    if missing:
        raise SystemExit(f"ALL entries with no const val key: {missing[:5]} ({len(missing)} total)")
    for lang, table in (("fr", fr), ("ja", ja)):
        absent = [c for c in en if c not in table]
        if absent:
            raise SystemExit(
                f"{lang} is missing {len(absent)} translations for keys in the core inventory "
                f"(e.g. {absent[:5]}); refusing to generate a partial catalogue — fix the core table first"
            )
        extra = [c for c in table if c not in en]
        if extra:
            raise SystemExit(f"{lang} has {len(extra)} entries with no inventory key (e.g. {extra[:5]})")
    tables = {"en": en, "fr": fr, "ja": ja}
    return const_to_key, tables


def render_ts(lang: str, const_to_key, tables, source_note: str) -> str:
    table = tables[lang]
    # Group by dotted-key prefix; contexts sorted, keys sorted within.
    contexts = {}
    for const in table:
        key = const_to_key[const]
        prefix = key.split(".", 1)[0]
        contexts.setdefault(prefix, []).append(const)
    lines = [
        '<?xml version="1.0" encoding="utf-8"?>',
        "<!DOCTYPE TS>",
        f'<TS version="2.1" language="{lang}">',
        "  <!--",
        "    GENERATED by i18n/generate_ts.py from the U-63 core inventory — DO NOT HAND-EDIT.",
        f"    Source: {source_note}",
        "    French and Japanese are consumed verbatim from the core StringsTable (D63.5 first-pass);",
        "    regenerate after the core inventory changes, never edit text here.",
        "    Context is the dotted-key prefix; the dotted key travels in <comment>.",
        "  -->",
    ]
    for prefix in sorted(contexts):
        lines.append("  <context>")
        lines.append(f"    <name>{xml_escape(prefix)}</name>")
        for const in sorted(contexts[prefix], key=lambda c: const_to_key[c]):
            key = const_to_key[const]
            source = tables["en"][const]
            value = table[const]
            lines.append("    <message>")
            lines.append(f"      <source>{xml_escape(source)}</source>")
            lines.append(f"      <comment>{xml_escape(key)}</comment>")
            lines.append(f"      <translation>{xml_escape(value)}</translation>")
            lines.append("    </message>")
        lines.append("  </context>")
    lines.append("</TS>")
    return "\n".join(lines) + "\n"


def check_ts(lang: str, const_to_key, tables) -> int:
    table = tables[lang]
    path = OUT_DIR / f"linkpoint_{lang}.ts"
    root = ET.parse(path).getroot()
    seen = {}
    for context in root.findall("context"):
        for message in context.findall("message"):
            source_el = message.find("source")
            comment_el = message.find("comment")
            value_el = message.find("translation")
            key = comment_el.text if comment_el is not None else None
            source = source_el.text if source_el is not None else None
            value = value_el.text if value_el is not None else None
            if key is None or source is None or value is None:
                raise SystemExit(f"{lang}: message missing source/comment/translation")
            if key in seen:
                raise SystemExit(f"{lang}: duplicate .ts entry {key!r}")
            seen[key] = (source, value if value is not None else "")
    expected = {const_to_key[c]: (tables["en"][c], table[c]) for c in table}
    if set(seen) != set(expected):
        only_ts = sorted(set(seen) - set(expected))[:5]
        only_core = sorted(set(expected) - set(seen))[:5]
        raise SystemExit(f"{lang}: key sets differ — only in .ts {only_ts}, only in core {only_core}")
    for key in expected:
        want_source, want_value = expected[key]
        got_source, got_value = seen[key]
        if got_source != want_source:
            raise SystemExit(f"{lang}: {key} source differs from the core en text")
        if got_value != want_value:
            raise SystemExit(f"{lang}: {key} translation differs from the core {lang} text")
    empties = [k for k, (_, v) in seen.items() if v == ""]
    if empties:
        raise SystemExit(f"{lang}: {len(empties)} empty values (e.g. {empties[:5]})")
    return len(seen)


def check_placeholders(const_to_key, tables) -> int:
    checked = 0
    for const in tables["en"]:
        key = const_to_key[const]
        sets = {lang: set(PLACEHOLDER_RE.findall(tables[lang][const])) for lang in LANGUAGES}
        if len({frozenset(s) for s in sets.values()}) != 1:
            raise SystemExit(f"{key}: placeholder sets differ across languages: {sets}")
        checked += 1
    return checked


def main(argv) -> int:
    base_seed = DEFAULT_BASE_SEED
    check_only = False
    i = 0
    while i < len(argv):
        if argv[i] == "--base-seed":
            i += 1
            base_seed = Path(argv[i])
        elif argv[i] == "--check-only":
            check_only = True
        else:
            raise SystemExit(f"unknown argument: {argv[i]}")
        i += 1
    const_to_key, tables = read_inventory(base_seed)
    count = len(tables["en"])
    if check_only:
        for lang in LANGUAGES:
            n = check_ts(lang, const_to_key, tables)
            print(f"{lang}: {n} entries, all values match the core inventory")
        n = check_placeholders(const_to_key, tables)
        print(f"placeholders: {n} keys, sets identical across en/fr/ja")
        print(f"CHECK OK: {count} keys x {len(LANGUAGES)} languages")
        return 0
    source_note = (
        f"StringKeys.kt + StringsTable.kt in linkpoint-base "
        f"({base_seed.resolve()}); {count} keys"
    )
    for lang in LANGUAGES:
        out = OUT_DIR / f"linkpoint_{lang}.ts"
        out.parent.mkdir(parents=True, exist_ok=True)
        out.write_text(render_ts(lang, const_to_key, tables, source_note), encoding="utf-8")
        print(f"wrote {out} ({count} entries)")
    for lang in LANGUAGES:
        n = check_ts(lang, const_to_key, tables)
        print(f"verified {lang}: {n} entries, all values match the core inventory")
    n = check_placeholders(const_to_key, tables)
    print(f"placeholders: {n} keys, sets identical across en/fr/ja")
    print(f"OK: {count} keys x {len(LANGUAGES)} languages")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
