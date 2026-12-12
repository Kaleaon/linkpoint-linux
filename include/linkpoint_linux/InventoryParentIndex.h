/* Mirror cycle 483 (Linux): Android PR #194 merge
 * c47f9d334563624a5cbebebb3e553052fe1aa066 (head
 * ee0b345c, 4f +462/-73): itemParentIndex HashMap +
 * sort touched folders once per batch in
 * mergeLiveInventoryUpdate. PR #197 (75b2f526,
 * rulesets/Dependabot) tooling-only, fell through.
 * Credits c461 InventoryStreaming.h (pre-#194 live
 * merge: scan-all-folders + sort-per-item) and
 * c473/c474 InventoryTabs.h (tab sort/filter).
 * Qt-free exact contract; Qt/session wiring pending.
 *
 * D-C483-1 INDEX + LOCK: itemParentIndex: item->folder,
 *   mutated only inside updateInventoryState under
 *   inventoryLock (synchronized), atomically with the
 *   StateFlow value. Cleared on login reset. Every
 *   mutation path maintains it (catalogue below).
 * D-C483-2 BATCH MERGE: replaceItemIds first (index
 *   remove, remove from indexed folder only), then
 *   items in order: null id/parent skipped, crc32==0
 *   recomputed, prior folder from index O(1) (remove
 *   there if different), same-folder replace in place
 *   (first match) else append, index updated. After
 *   the loop each touched destination sorted ONCE,
 *   stable, by lowercased name only (no tie-break:
 *   equal lowercased names keep pre-sort order).
 *   Source folders are NOT re-sorted. No batch cap.
 * D-C483-3 FOLDER MERGE + EVENT: null folder skipped;
 *   typeDefault -1 / null parent / blank name /
 *   version 0 / descendents <0 inherit prior; touched
 *   = folder + effective parent + item parents +
 *   replace folders that actually removed, insertion
 *   ordered. Empty folders+items: no event. Event
 *   carries raw folders/items (nulls included).
 * D-C483-4 MAINTENANCE: add/copy/link/upload/create/
 *   synthetic(+favourite)/shape set index; move sets;
 *   remove/rezzed-no-copy remove; delete/purge/
 *   fetched-replace remove only if index still points
 *   at that folder; COF add/remove via callbacks
 *   inside the update; fetched-items merge removes
 *   from indexed prior folder then appends+sorts
 *   per item (that path still sorts per item).
 * D-C483-5 LINUX/Qt: one inventory model shared by
 *   all windows; merge on worker under QMutex (or
 *   GUI-thread only), publish via queued signal,
 *   QAbstractItemModel begin/endInsertRows etc. per
 *   touched folder once per batch, AT-SPI row-change
 *   coalesced. Name fold: QString::toCaseFolded for
 *   display, but ordering key must stay the contract
 *   lowercased name (Kotlin lowercase() is Unicode,
 *   locale-invariant; ASCII fold here is a subset).
 * D-C483-6 DEFECTS NOT COPIED (recorded, Linux adds
 *   validate/rebuild): (a) duplicate copies in other
 *   folders no longer cleaned (old scan did); stale
 *   index => duplicate survives or item lost from
 *   view; (b) applyFetchedItems overwrites index
 *   without removing the item from a non-refetched
 *   prior folder list; (c) COF callbacks fire inside
 *   the state transform (side effects under lock;
 *   removed-callback fires even if item absent,
 *   guarded only by folder match); (d) same-folder
 *   pre-existing duplicates: only first replaced;
 *   (e) replaceId index entry dropped even when the
 *   item was not in the indexed list; (f) no index
 *   validation/rebuild anywhere; (h) empty folders+items
 *   returns before replaceItemIds run — replace-only
 *   batch is a silent no-op; (g) stray
 *   SharedTextureStreamer dedup hunk in same PR
 *   (stored!==decoded: release + maybe drop active,
 *   early return) — decision fn below, no surface. */
#pragma once
#include "linkpoint_linux/InventoryStreaming.h"
#include <map>
#include <set>
#include <string>
#include <vector>

namespace linkpoint::invindex {
using invstream::InventoryItem;
using invstream::Uuid;
using invstream::lower;

inline constexpr int kPrFiles = 4;
inline constexpr int kPrAdditions = 462;
inline constexpr int kPrDeletions = 73;
inline constexpr int kBenchFolders = 200;
inline constexpr int kBenchPerFolder = 100; /* 20k */
inline constexpr int kBenchBatch = 100; /* 30+30+40 */
inline constexpr int kBenchWarmup = 50;
inline constexpr int kBenchSamples = 25;
inline constexpr double kBenchMedianClaimMs = 0.613;
inline constexpr double kBenchMedianBoundMs = 10.0;

struct FolderRec {
    Uuid id{}; std::optional<Uuid> parentId;
    std::string name; int typeDefault = -1;
    int version = 0; int descendents = -1;
};
struct State {
    std::map<Uuid, FolderRec> folders;
    std::map<Uuid, std::vector<InventoryItem>> items;
    std::map<Uuid, Uuid> itemParentIndex; /* the index */
    std::optional<Uuid> rootId;
};
struct Event {
    std::vector<Uuid> touched; /* insertion ordered */
    std::vector<FolderRec> folders; /* raw */
    std::vector<InventoryItem> items; /* raw */
};

/* D-C483-1/4 primitives */
inline void indexSet(State& st, const Uuid& item,
                     const Uuid& folder) {
    st.itemParentIndex[item] = folder;
}
inline void indexRemove(State& st, const Uuid& item) {
    st.itemParentIndex.erase(item);
}
/* Conditional: only if index still points at folder. */
inline bool indexRemoveIfIn(State& st, const Uuid& item,
                            const Uuid& folder) {
    auto it = st.itemParentIndex.find(item);
    if (it == st.itemParentIndex.end() || !(it->second == folder))
        return false;
    st.itemParentIndex.erase(it);
    return true;
}
inline void loginReset(State& st, std::optional<Uuid> root,
                       const std::vector<FolderRec>& skeleton) {
    st.itemParentIndex.clear();
    st.folders.clear(); st.items.clear(); st.rootId = root;
    for (auto& f : skeleton) st.folders[f.id] = f;
}
/* Linux hardening (defect f): rebuild + validate. */
inline std::size_t rebuildIndex(State& st) {
    st.itemParentIndex.clear();
    for (auto& kv : st.items)
        for (auto& it : kv.second)
            st.itemParentIndex[it.id] = kv.first;
    return st.itemParentIndex.size();
}
inline int validateIndex(const State& st) {
    int bad = 0;
    for (auto& kv : st.itemParentIndex) {
        auto f = st.items.find(kv.second);
        bool found = false;
        if (f != st.items.end())
            for (auto& it : f->second)
                if (it.id == kv.first) found = true;
        if (!found) bad++;
    }
    for (auto& kv : st.items)
        for (auto& it : kv.second) {
            auto ix = st.itemParentIndex.find(it.id);
            if (ix == st.itemParentIndex.end() ||
                !(ix->second == kv.first)) bad++;
        }
    return bad;
}

/* Mutation catalogue: does the path maintain index? */
enum class Mutation : int {
    LoginReset, SyntheticLandmark, DeleteFolderSubtree,
    MoveItem, CopyItem, LinkItem, RemoveItem,
    RezzedNoCopy, PurgeFolder, ShapeUpload, ItemUpload,
    CreatedItem, CofAdd, CofRemove, FetchedItems,
    FetchedReplace, RenameItem, UpdateProps, FolderMeta,
    Count
};
inline bool mutationMaintainsIndex(Mutation m) {
    /* Rename/props/folder-meta change no parent. */
    return m != Mutation::RenameItem &&
           m != Mutation::UpdateProps &&
           m != Mutation::FolderMeta;
}

/* D-C483-2/3 batch merge. Returns nullopt iff both
 * raw lists empty (no event, state untouched). */
inline std::optional<Event> mergeBatch(
        State& st, const std::vector<FolderRec>& folders,
        const std::vector<InventoryItem>& items,
        const std::set<Uuid>& replaceItemIds = {}) {
    if (folders.empty() && items.empty()) return std::nullopt;
    Event ev; ev.folders = folders; ev.items = items;
    auto touch = [&](const Uuid& id) {
        for (auto& t : ev.touched) if (t == id) return;
        ev.touched.push_back(id);
    };
    for (auto folder : folders) {
        if (folder.id.isNull()) continue;
        auto it = st.folders.find(folder.id);
        const FolderRec* prior =
            it == st.folders.end() ? nullptr : &it->second;
        if (folder.typeDefault == -1 && prior)
            folder.typeDefault = prior->typeDefault;
        if (!folder.parentId && prior)
            folder.parentId = prior->parentId;
        if (folder.name.empty() && prior)
            folder.name = prior->name;
        if (folder.version == 0 && prior)
            folder.version = prior->version;
        if (folder.descendents < 0 && prior)
            folder.descendents = prior->descendents;
        std::optional<Uuid> effParent = folder.parentId;
        st.folders[folder.id] = folder;
        touch(folder.id);
        if (effParent) touch(*effParent);
    }
    std::map<Uuid, std::vector<InventoryItem>> mutableLists;
    auto listFor = [&](const Uuid& fid)
            -> std::vector<InventoryItem>* {
        auto m = mutableLists.find(fid);
        if (m != mutableLists.end()) return &m->second;
        auto s = st.items.find(fid);
        if (s == st.items.end()) return nullptr;
        return &mutableLists.emplace(fid, s->second).first->second;
    };
    for (auto& rid : replaceItemIds) {
        auto ix = st.itemParentIndex.find(rid);
        if (ix == st.itemParentIndex.end()) continue;
        Uuid priorFolder = ix->second;
        st.itemParentIndex.erase(ix); /* even if absent (e) */
        auto* list = listFor(priorFolder);
        if (!list) continue;
        std::size_t before = list->size();
        list->erase(std::remove_if(list->begin(), list->end(),
            [&](const InventoryItem& x) { return x.id == rid; }),
            list->end());
        if (list->size() != before) touch(priorFolder);
    }
    std::vector<Uuid> foldersToSort;
    for (auto raw : items) {
        if (raw.id.isNull() || raw.parentId.isNull()) continue;
        InventoryItem item = raw;
        if (item.crc32 == 0) item.crc32 = item.computeCrc32();
        auto ix = st.itemParentIndex.find(item.id);
        std::optional<Uuid> priorFolder;
        if (ix != st.itemParentIndex.end()) priorFolder = ix->second;
        if (priorFolder && !(*priorFolder == item.parentId)) {
            if (auto* prev = listFor(*priorFolder))
                prev->erase(std::remove_if(prev->begin(),
                    prev->end(), [&](const InventoryItem& x) {
                        return x.id == item.id; }), prev->end());
        }
        auto* dest = listFor(item.parentId);
        if (!dest)
            dest = &mutableLists.emplace(item.parentId,
                std::vector<InventoryItem>{}).first->second;
        bool replaced = false;
        if (priorFolder && *priorFolder == item.parentId) {
            for (auto& x : *dest)
                if (x.id == item.id) { x = item; replaced = true; break; }
        }
        if (!replaced) dest->push_back(item);
        st.itemParentIndex[item.id] = item.parentId;
        bool seen = false;
        for (auto& f : foldersToSort) if (f == item.parentId) seen = true;
        if (!seen) foldersToSort.push_back(item.parentId);
        touch(item.parentId);
    }
    for (auto& fid : foldersToSort) {
        auto m = mutableLists.find(fid);
        if (m == mutableLists.end()) continue;
        std::stable_sort(m->second.begin(), m->second.end(),
            [](const InventoryItem& a, const InventoryItem& b) {
                return lower(a.name) < lower(b.name); });
    }
    for (auto& kv : mutableLists) st.items[kv.first] = kv.second;
    return ev;
}

/* D-C483-4 fetched-items path (per-item sort kept). */
inline void mergeFetchedItems(
        State& st, const std::vector<InventoryItem>& fetched) {
    for (auto& item : fetched) {
        if (item.id.isNull()) continue;
        auto ix = st.itemParentIndex.find(item.id);
        if (ix != st.itemParentIndex.end() &&
            !(ix->second == item.parentId)) {
            auto& prior = st.items[ix->second];
            prior.erase(std::remove_if(prior.begin(), prior.end(),
                [&](const InventoryItem& x) {
                    return x.id == item.id; }), prior.end());
        }
        auto& list = st.items[item.parentId];
        list.erase(std::remove_if(list.begin(), list.end(),
            [&](const InventoryItem& x) {
                return x.id == item.id; }), list.end());
        list.push_back(item);
        std::stable_sort(list.begin(), list.end(),
            [](const InventoryItem& a, const InventoryItem& b) {
                return lower(a.name) < lower(b.name); });
        st.itemParentIndex[item.id] = item.parentId;
    }
}
/* COF callbacks (defect c recorded). */
inline void cofAdded(State& st, const Uuid& folder,
                     const std::vector<Uuid>& ids) {
    for (auto& id : ids) indexSet(st, id, folder);
}
inline void cofRemoved(State& st, const Uuid& folder,
                       const std::vector<Uuid>& ids) {
    for (auto& id : ids) indexRemoveIfIn(st, id, folder);
}
/* Delete/purge: conditional index cleanup per folder. */
inline void dropFolderItemsFromIndex(State& st,
                                     const Uuid& folder) {
    auto it = st.items.find(folder);
    if (it == st.items.end()) return;
    for (auto& item : it->second)
        indexRemoveIfIn(st, item.id, folder);
}

/* D-C483-6(g) stray texture dedup decision. */
struct TextureDedup { bool release; bool releaseMip;
                      bool dropActive; bool earlyReturn; };
inline TextureDedup textureDedup(bool storedIsDecoded,
                                 bool isPreviewMip,
                                 bool isPrefetch) {
    if (storedIsDecoded) return {false, false, false, false};
    return {!isPreviewMip, isPreviewMip,
            isPrefetch || !isPreviewMip, true};
}

/* D-C483-5 Qt plan predicates. */
inline bool planOk(int windows, int touchedFolders,
                   int sorts, bool mutexHeld,
                   bool coalescedNotify) {
    return windows >= 1 && touchedFolders >= 0 &&
           sorts == touchedFolders && mutexHeld &&
           coalescedNotify;
}
} // namespace linkpoint::invindex
