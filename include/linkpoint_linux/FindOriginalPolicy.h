/* FindOriginalPolicy.h -- mirror cycle 691 (Linux).
 * Target: queued Find Original (#1086 class): from an
 * inventory link item/folder, resolve and reveal the
 * original it points at. Linux had link-aware outfit/
 * remove guards (c678/c679 class) but no find-original
 * eligibility/resolution/reveal policy. Android burst
 * remainder + themed-button semantics remain queued;
 * no duplicate themed policy minted (ThemedGuardrails
 * c553 + PressHoldJoystick already carry that core).
 *
 * Linux translation (Qt6 desktop parameters): context
 * menu / Ctrl+Shift+O in the inventory tree (QTreeView),
 * AT-SPI action "find original", ancestors expanded
 * root-first, original selected + scrolled into view +
 * keyboard focus, active filter cleared only when it
 * would hide the original. Broken links report, never
 * silently select the link itself. Qt6/moc + base .so
 * inventory feed pending U-66 -- contract only.
 *
 * D-C691-1 eligibility, D-C691-2 chain resolution,
 * D-C691-3 reveal plan, D-C691-4 consumer.
 */
#pragma once
#include <cstdint>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace linkpoint::findoriginal {

inline constexpr int kCycle = 691;
inline constexpr int kDecisions = 4;
inline constexpr int kMaxChainDepth = 16;
inline constexpr const char* kDockObjectName =
    "inventory_find_original_action";
inline constexpr const char* kLabelKey =
    "inventory.find_original";
inline constexpr const char* kStatusKey =
    "shell.inventory.find_original_status";
inline constexpr const char* kShortcut = "Ctrl+Shift+O";

enum class EntryKind { Original, ItemLink, FolderLink };
enum class Refusal {
  None, NotALink, MissingLinkedId, SelfLink,
  BrokenLink, Cycle, TooDeep, OriginalInTrash,
  NotPresent, TornDown
};

struct Entry {
  std::string id;
  std::string parentId;
  EntryKind kind = EntryKind::Original;
  std::string linkedId;  // empty for originals
  bool inTrash = false;
  bool operator==(const Entry& o) const {
    return id == o.id && parentId == o.parentId &&
           kind == o.kind && linkedId == o.linkedId &&
           inTrash == o.inTrash;
  }
};

/* D-C691-1: eligibility. Only links qualify; a link
 * must name a different, non-empty target. Zero UUID
 * (all-zero string) counts as missing, never resolved. */
inline bool isZeroId(const std::string& id) {
  if (id.empty()) return true;
  for (char c : id)
    if (c != '0' && c != '-') return false;
  return true;
}
inline Refusal eligibility(const Entry& e) {
  if (e.kind == EntryKind::Original)
    return Refusal::NotALink;
  if (isZeroId(e.linkedId))
    return Refusal::MissingLinkedId;
  if (e.linkedId == e.id) return Refusal::SelfLink;
  return Refusal::None;
}
inline bool eligible(const Entry& e) {
  return eligibility(e) == Refusal::None;
}

/* D-C691-2: chain resolution. Follow link->link hops
 * until an original; missing hop = BrokenLink (the
 * broken hop id is reported, selection unchanged);
 * revisiting an id = Cycle; >kMaxChainDepth hops =
 * TooDeep. Original in trash resolves but is refused
 * for reveal (OriginalInTrash) unless caller opts in. */
struct Resolution {
  bool ok = false;
  Refusal refusal = Refusal::BrokenLink;
  std::string originalId;
  std::string brokenAtId;
  int hops = 0;
};
using Index = std::unordered_map<std::string, Entry>;

inline Resolution resolve(const Index& index,
                          const std::string& startId,
                          bool allowTrash = false) {
  Resolution r;
  auto it = index.find(startId);
  if (it == index.end()) {
    r.refusal = Refusal::NotPresent;
    r.brokenAtId = startId;
    return r;
  }
  Refusal e = eligibility(it->second);
  if (e != Refusal::None) { r.refusal = e; return r; }
  std::unordered_set<std::string> seen{startId};
  std::string cur = it->second.linkedId;
  while (true) {
    r.hops++;
    if (r.hops > kMaxChainDepth) {
      r.refusal = Refusal::TooDeep;
      return r;
    }
    if (!seen.insert(cur).second) {
      r.refusal = Refusal::Cycle;
      r.brokenAtId = cur;
      return r;
    }
    auto hit = index.find(cur);
    if (hit == index.end()) {
      r.refusal = Refusal::BrokenLink;
      r.brokenAtId = cur;
      return r;
    }
    const Entry& node = hit->second;
    if (node.kind == EntryKind::Original) {
      r.originalId = node.id;
      if (node.inTrash && !allowTrash) {
        r.refusal = Refusal::OriginalInTrash;
        return r;
      }
      r.ok = true;
      r.refusal = Refusal::None;
      return r;
    }
    Refusal ne = eligibility(node);
    if (ne != Refusal::None) {
      r.refusal = ne;
      r.brokenAtId = node.id;
      return r;
    }
    cur = node.linkedId;
  }
}

/* Ancestor chain root-first, excluding the entry
 * itself; stops at missing parent or a parent cycle
 * (never loops). */
inline std::vector<std::string> ancestors(
    const Index& index, const std::string& id) {
  std::vector<std::string> up;
  std::unordered_set<std::string> seen{id};
  auto it = index.find(id);
  if (it == index.end()) return up;
  std::string parent = it->second.parentId;
  while (!parent.empty() && seen.insert(parent).second) {
    auto pit = index.find(parent);
    if (pit == index.end()) break;
    up.push_back(parent);
    parent = pit->second.parentId;
  }
  return {up.rbegin(), up.rend()};
}

/* D-C691-3: reveal plan. Expand ancestors root-first,
 * clear filter only if it hides the original, then
 * select + scroll + focus. A refused resolution plans
 * nothing except a status report (no selection move). */
enum class Step {
  ClearFilter, ExpandAncestor, SelectOriginal,
  ScrollIntoView, FocusTree, ReportStatus
};
struct RevealPlan {
  bool ok = false;
  Refusal refusal = Refusal::BrokenLink;
  std::string originalId;
  std::vector<std::string> expandIds;
  std::vector<Step> steps;
};
inline RevealPlan revealPlan(const Index& index,
                             const std::string& startId,
                             bool filterHidesOriginal,
                             bool allowTrash = false) {
  RevealPlan p;
  Resolution r = resolve(index, startId, allowTrash);
  p.refusal = r.refusal;
  p.originalId = r.originalId;
  if (!r.ok) {
    p.steps = {Step::ReportStatus};
    return p;
  }
  p.ok = true;
  p.expandIds = ancestors(index, r.originalId);
  if (filterHidesOriginal)
    p.steps.push_back(Step::ClearFilter);
  for (size_t i = 0; i < p.expandIds.size(); i++)
    p.steps.push_back(Step::ExpandAncestor);
  p.steps.push_back(Step::SelectOriginal);
  p.steps.push_back(Step::ScrollIntoView);
  p.steps.push_back(Step::FocusTree);
  return p;
}

/* D-C691-4: consumer. Holds the inventory index the
 * shell feeds it; findOriginal returns the plan and
 * counts outcomes; teardown refuses everything after. */
class Consumer {
 public:
  void upsert(const Entry& e) {
    if (!tornDown_) index_[e.id] = e;
  }
  void erase(const std::string& id) { index_.erase(id); }
  size_t size() const { return index_.size(); }

  RevealPlan findOriginal(const std::string& id,
                          bool filterHidesOriginal,
                          bool allowTrash = false) {
    if (tornDown_) {
      RevealPlan p;
      p.refusal = Refusal::TornDown;
      p.steps = {Step::ReportStatus};
      refused_++;
      return p;
    }
    RevealPlan p = revealPlan(index_, id,
                              filterHidesOriginal,
                              allowTrash);
    if (p.ok) revealed_++; else refused_++;
    return p;
  }
  long long revealed() const { return revealed_; }
  long long refused() const { return refused_; }
  const char* statusKey() const { return kStatusKey; }
  void teardown() {
    tornDown_ = true;
    index_.clear();
  }
  bool tornDown() const { return tornDown_; }

 private:
  Index index_;
  long long revealed_ = 0, refused_ = 0;
  bool tornDown_ = false;
};

inline bool findOriginalOk691() {
  Index ix;
  ix["root"] = {"root", "", EntryKind::Original, "", false};
  ix["folder"] = {"folder", "root", EntryKind::Original,
                  "", false};
  ix["orig"] = {"orig", "folder", EntryKind::Original,
                "", false};
  ix["link"] = {"link", "root", EntryKind::ItemLink,
                "orig", false};
  auto p = revealPlan(ix, "link", false);
  return p.ok && p.originalId == "orig" &&
         p.expandIds.size() == 2 &&
         p.expandIds[0] == "root" &&
         !eligible(ix["orig"]) && eligible(ix["link"]);
}

}  // namespace linkpoint::findoriginal
