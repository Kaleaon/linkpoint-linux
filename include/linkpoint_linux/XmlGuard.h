/*
 * Linkpoint Viewer for Linux — XXE guard + XML escaping
 * (mirror cycle 453, Android PR #90 XmlSupport).
 *
 * SPDX-License-Identifier: MIT
 *
 * Android PR #90 (merge f089254e) consolidated five
 * hand-rolled XXE-hardened DOM parsers (LLSD, grid-info,
 * XML-RPC, Collada x2) into one XmlSupport: DOCTYPE
 * disallowed, external general/parameter entities off,
 * entity-reference expansion off, escapeXml (& < >,
 * quotes opt-in), direct-children traversal.
 *
 * Linux audit (cycle 453): this shell has NO XML parser
 * today — no QXmlStreamReader/QDomDocument/tinyxml/
 * pugixml/libxml/expat in src/, include/ or CMakeLists.
 * LLSD / XML-RPC login / grid-info / Collada parsing all
 * live base-side behind the C ABI (lp_login etc.); the
 * shell passes text/bytes and never parses. Settings are
 * QSettings (INI/native under ~/.config, not XML);
 * translations load compiled .qm (the i18n .ts sources
 * carry <!DOCTYPE TS> but are build-time, generated,
 * trusted Linguist inputs — never parsed by the shell
 * and never untrusted; the guard below must NOT be run
 * on them, D-C453-4).
 *
 * The gap this header closes: the first future Qt XML
 * surface would otherwise start unguarded. Qt's
 * QXmlStreamReader is non-validating and does not
 * process external parsed entities or DTD validation
 * (Qt 6 docs, verified cycle 453) — so classic XXE
 * file/SSRF disclosure does not apply — BUT it DOES
 * replace internal entities declared in the DTD, so
 * entity-expansion (billion-laughs) DoS remains, only
 * bounded by setEntityExpansionLimit(). PR #90 parity
 * is stricter: reject DOCTYPE outright, which removes
 * internal entities, parameter entities and expansion
 * in one rule. Any future Linux XML parse of untrusted
 * input MUST, in order:
 *   1. run linkpoint::xml::guard() and reject on
 *      anything but Verdict::Ok;
 *   2. only then hand the bytes to QXmlStreamReader,
 *      never install a QXmlStreamEntityResolver, and
 *      keep/set a finite entityExpansionLimit as
 *      defence in depth (D-C453-2).
 * QDomDocument must not be introduced for untrusted
 * input without the same guard (D-C453-3).
 *
 * Header-only, Qt-free, so the harness compiles and
 * tests the real code on this VM. Qt wiring itself is
 * pending (no Qt 6 here) and is not claimed.
 */
#ifndef LINKPOINT_LINUX_XMLGUARD_H
#define LINKPOINT_LINUX_XMLGUARD_H

#include <cstddef>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace linkpoint::xml {

enum class Verdict {
    Ok = 0,
    Doctype = 1,          /* <!DOCTYPE ...> present */
    UndefinedEntity = 2,  /* &name; not predefined */
    MalformedEntity = 3,  /* bare & / bad reference */
};

inline bool startsWith(std::string_view s, std::size_t pos,
                       std::string_view prefix) {
    return s.size() - pos >= prefix.size() &&
           s.compare(pos, prefix.size(), prefix) == 0;
}

inline bool isNameChar(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
           (c >= '0' && c <= '9') || c == '_' || c == '-' ||
           c == '.' || c == ':';
}

/* Pre-scan untrusted XML for the constructs PR #90's
 * XmlSupport rejects. Comments, CDATA sections and
 * processing instructions are skipped, so a literal
 * "<!DOCTYPE" or "&xxe;" inside them is not a false
 * positive. Only the five predefined entities
 * (amp/lt/gt/quot/apos) and numeric character
 * references (&#123; / &#x1F;) may appear; every other
 * named reference is undefined once DOCTYPE is banned,
 * so it is rejected here rather than expanded or
 * silently dropped downstream. This is a guard, not a
 * parser: well-formedness remains the real parser's
 * job. */
inline Verdict guard(std::string_view xml) {
    const std::size_t n = xml.size();
    std::size_t i = 0;
    while (i < n) {
        if (xml[i] == '<') {
            if (startsWith(xml, i, "<!--")) {
                std::size_t end = xml.find("-->", i + 4);
                if (end == std::string_view::npos) return Verdict::Ok;
                i = end + 3;
                continue;
            }
            if (startsWith(xml, i, "<![CDATA[")) {
                std::size_t end = xml.find("]]>", i + 9);
                if (end == std::string_view::npos) return Verdict::Ok;
                i = end + 3;
                continue;
            }
            if (startsWith(xml, i, "<?")) {
                std::size_t end = xml.find("?>", i + 2);
                if (end == std::string_view::npos) return Verdict::Ok;
                i = end + 2;
                continue;
            }
            if (startsWith(xml, i, "<!DOCTYPE") &&
                (i + 9 >= n || xml[i + 9] == ' ' ||
                 xml[i + 9] == '\t' || xml[i + 9] == '\n' ||
                 xml[i + 9] == '\r' || xml[i + 9] == '[')) {
                return Verdict::Doctype;
            }
            i++;
            continue;
        }
        if (xml[i] == '&') {
            std::size_t j = i + 1;
            if (j < n && xml[j] == '#') {
                j++;
                bool hex = j < n && (xml[j] == 'x' || xml[j] == 'X');
                if (hex) j++;
                std::size_t digits = j;
                while (j < n &&
                       ((xml[j] >= '0' && xml[j] <= '9') ||
                        (hex && ((xml[j] >= 'a' && xml[j] <= 'f') ||
                                 (xml[j] >= 'A' && xml[j] <= 'F')))))
                    j++;
                if (j == digits || j >= n || xml[j] != ';')
                    return Verdict::MalformedEntity;
                i = j + 1;
                continue;
            }
            std::size_t nameStart = j;
            while (j < n && isNameChar(xml[j])) j++;
            if (j == nameStart || j >= n || xml[j] != ';')
                return Verdict::MalformedEntity;
            std::string_view name = xml.substr(nameStart, j - nameStart);
            if (name != "amp" && name != "lt" && name != "gt" &&
                name != "quot" && name != "apos")
                return Verdict::UndefinedEntity;
            i = j + 1;
            continue;
        }
        i++;
    }
    return Verdict::Ok;
}

/* XmlSupport.escapeXml, exact: & < > always; " and '
 * only when escapeQuotes (PR #90 added the opt-in; no
 * PR #90 caller enables it — text-node escaping keeps
 * quotes literal, D-C453-5). Order is per-character,
 * so an existing "&amp;" double-escapes to
 * "&amp;amp;" exactly as on Android. */
inline std::string escapeXml(std::string_view text,
                             bool escapeQuotes = false) {
    std::string out;
    out.reserve(text.size());
    for (char c : text) {
        switch (c) {
            case '&': out += "&amp;"; break;
            case '<': out += "&lt;"; break;
            case '>': out += "&gt;"; break;
            case '"': out += escapeQuotes ? "&quot;" : "\""; break;
            case '\'': out += escapeQuotes ? "&apos;" : "'"; break;
            default: out += c; break;
        }
    }
    return out;
}

/* Direct-children traversal, modelled on XmlSupport
 * childElements / firstChildByTag / childElementsByTag:
 * direct children only (never descendants), document
 * order, exact case-sensitive tag match, null parent
 * yields empty/null. Nodes are (tag, depth) with the
 * parent at depth 0, so direct children are depth 1;
 * the Qt wiring applies the same rule to real elements. */
using Node = std::pair<std::string, int>; /* tag, depth */

inline std::vector<std::string> childElements(
    const std::vector<Node>* nodes) {
    std::vector<std::string> out;
    if (!nodes) return out;
    for (const Node& node : *nodes)
        if (node.second == 1) out.push_back(node.first);
    return out;
}

inline const std::string* firstChildByTag(
    const std::vector<Node>* nodes, std::string_view tag) {
    if (!nodes) return nullptr;
    for (const Node& node : *nodes)
        if (node.second == 1 && node.first == tag)
            return &node.first;
    return nullptr;
}

inline std::vector<std::string> childElementsByTag(
    const std::vector<Node>* nodes, std::string_view tag) {
    std::vector<std::string> out;
    if (!nodes) return out;
    for (const Node& node : *nodes)
        if (node.second == 1 && node.first == tag)
            out.push_back(node.first);
    return out;
}

} // namespace linkpoint::xml

#endif /* LINKPOINT_LINUX_XMLGUARD_H */
