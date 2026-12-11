# C453 — XmlSupport XXE consolidation (Android PR #90)

Mirror cycle 453 (2026-12-11), Linux leg. Target read exact via the
PAT route: Android PR #90 merge
`f089254ed3dd32e35991eada4d19c6bfb362d278`, commit
`90d3ee76d7a34545a2f6ca1fe463cf3372dbcfc0`, 7 files +341/-172
(`XmlSupportTest` +221). Base untouched (U-67).

## What PR #90 did

Five hand-rolled XXE-hardened DOM parsers were consolidated into one
internal `core/util/XmlSupport.kt` (+77):

- `newSafeDocumentBuilder()`: features
  `disallow-doctype-decl=true`,
  `external-general-entities=false`,
  `external-parameter-entities=false`, each `runCatching` (an
  unsupported feature is skipped; the DOCTYPE ban is load-bearing),
  plus `isExpandEntityReferences=false`.
- `parseDocument(bytes)`, `childElements` / `firstChildByTag` /
  `childElementsByTag` (direct children only, document order, exact
  case-sensitive tag, null parent → empty/null).
- `escapeXml(text, escapeQuotes=false)`: `&` `<` `>` always; `"` `'`
  only with the new opt-in, which no PR #90 caller enables.

Sites migrated, with their failure shapes preserved:

| Site | Failure shape |
|---|---|
| `Llsd.parseXml` | raw `SAXParseException` propagates |
| `LoginClient.parseGridInfoXml` | any failure → `null` (incl. HTML MFA page) |
| `XmlRpc.parseResponse/parseMethodCall` | `IllegalArgumentException("The server's response was not valid XML")`; missing value/param/name/data now `NoSuchElementException` with named messages (`No <value> in <param>` etc.) |
| `ColladaToGltfConverter.convert` | `IllegalArgumentException("Invalid Collada (.dae) XML: …")` |
| `MeshUploadEncoder.parseCollada` | raw `SAXParseException` propagates |

Escape call sites: LLSD string/date/key; XML-RPC methodName, string
value, struct member name.

## Linux audit — every XML surface

- **No XML parser exists in this shell.** No `QXmlStreamReader`,
  `QDomDocument`, tinyxml, pugixml, libxml or expat in `src/`,
  `include/` or `CMakeLists.txt` (harness-pinned against the real
  files). LLSD, XML-RPC login, grid-info and Collada parsing all live
  base-side behind the C ABI (`lp_login` and friends); the shell
  passes text/bytes and never parses, so there is no shell site to
  harden today — those five sites are credited to the base contract,
  contract-only here.
- **Settings are not XML.** `QSettings("Linkpoint", "Linkpoint
  Viewer")` in `SessionController`/`LoginDialog` is INI/native under
  `~/.config`; no XML settings file is read.
- **Translations:** `main.cpp` loads compiled `.qm` via
  `QTranslator`. The `i18n/*.ts` sources carry `<!DOCTYPE TS>` but
  are generated, trusted, build-time Linguist inputs — never parsed
  by the shell, never untrusted (D-C453-4).
- **Credited, verified not assumed:** Qt's `QXmlStreamReader` is a
  non-validating parser that does not process external parsed
  entities or perform DTD validation (Qt 6 documentation, checked
  this cycle), so classic XXE file/SSRF disclosure would not apply
  to a future Qt surface. But it *does* replace internal entities
  declared in the DTD, so entity-expansion (billion-laughs) DoS
  would remain, bounded only by `setEntityExpansionLimit()`.

## Gap fixed

`include/linkpoint_linux/XmlGuard.h` (new, Qt-free, header-only,
listed in the app target's sources): the PR #90 rule expressed for
this shell, so the first future Qt XML surface starts guarded.

- `linkpoint::xml::guard()` pre-scans untrusted XML and rejects
  `<!DOCTYPE …>` (verdict 1), undefined named entities (2) and
  malformed references (3); comments, CDATA and PIs are skipped so
  literals inside them are not false positives; only the five
  predefined entities and numeric character references pass.
  Banning DOCTYPE removes internal/parameter entities and expansion
  in one rule — stricter than relying on the reader's expansion
  limit.
- `escapeXml()` exact, including double-escaping and the quote
  opt-in.
- Direct-children traversal modelled on XmlSupport.
- C453 contract in `linkpoint_base.h` + stub:
  `lp_c453_xml_constant/string/guard/escape/plan`.

Decisions: D-C453-1 guard-first before any Qt reader; D-C453-2 never
install a `QXmlStreamEntityResolver`, keep a finite
`entityExpansionLimit` as defence in depth; D-C453-3 no
`QDomDocument` for untrusted input without the same guard;
D-C453-4 `.ts` DOCTYPE exempt (build-time, trusted); D-C453-5
text-node escaping keeps quotes literal unless a caller opts in
(attribute contexts must).

## Verification / pending

`tools/xml_support_harness.cpp` replays the exact PR #90
`XmlSupportTest` vectors (five XXE payloads, simple/HTML DOCTYPE,
escape modes, traversal) against the real `XmlGuard.h` and pins the
audit against the real files. Qt build and any Qt XML wiring remain
pending (no Qt 6 on this VM; no live XML surface exists to wire) —
contract-only, honestly labelled. Base `.so` link still pending.
