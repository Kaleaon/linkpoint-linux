/* Mirror cycle 461 (Linux): Android PR #117A core only.
 * Feature c99b1162bce17093b26f8553a67c8a32b4bda3db:
 * streaming inventory packets (UpdateCreateInventoryItem
 * Low 267, BulkUpdateInventory Low 281), authentic
 * LLInventoryItem CRC32, RezObject metadata, fetch
 * metadata mapping, and hardened ObjectBuy (Low 102)
 * core. 117B shopping/unpack UI is NOT here.
 * Qt-free exact contract; Qt/session wiring pending. */
#pragma once
#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <cstring>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace linkpoint::invstream {

inline constexpr int kMsgObjectBuy = 102;
inline constexpr int kMsgUpdateCreateInventoryItem = 267;
inline constexpr int kMsgBulkUpdateInventory = 281;
inline constexpr int kDeliveryBufferCapacity = 64; /* DROP_OLDEST */
inline constexpr int kFolderReceivedItems = 50;
inline constexpr int kFolderObjects = 6;
inline constexpr uint32_t kDefaultMask = 0x7FFFFFFFu;
inline constexpr uint32_t kSaleTypeCrcMultiplier = 0x07073096u;
inline constexpr std::size_t kRezNameMax = 254;

struct Uuid {
    std::array<uint8_t, 16> b{};
    bool operator==(const Uuid& o) const { return b == o.b; }
    bool operator!=(const Uuid& o) const { return !(*this == o); }
    bool operator<(const Uuid& o) const { return b < o.b; }
    bool isNull() const { return *this == Uuid{}; }
};
inline Uuid uuidFromHex(const char* s) {
    Uuid u{}; int n = 0;
    auto hv = [](char c) -> int {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    };
    for (const char* p = s; *p && n < 32; ++p) {
        int v = hv(*p); if (v < 0) continue;
        if (n % 2 == 0) u.b[n / 2] = static_cast<uint8_t>(v << 4);
        else u.b[n / 2] |= static_cast<uint8_t>(v);
        ++n;
    }
    return u;
}
/* LLUUID::getCRC32: sum of four little-endian U32 words
 * of the 16-byte big-endian UUID array. */
inline uint32_t uuidCrc32(const Uuid& id) {
    uint32_t crc = 0;
    for (int w = 0; w < 4; ++w) {
        uint32_t word = static_cast<uint32_t>(id.b[w * 4]) |
            (static_cast<uint32_t>(id.b[w * 4 + 1]) << 8) |
            (static_cast<uint32_t>(id.b[w * 4 + 2]) << 16) |
            (static_cast<uint32_t>(id.b[w * 4 + 3]) << 24);
        crc += word;
    }
    return crc;
}

struct InventoryFolder {
    Uuid id{};
    std::optional<Uuid> parentId;
    std::string name;
    int typeDefault = -1;
    int version = 0;
};
struct InventoryItem {
    Uuid id{}; Uuid parentId{}; std::string name;
    int assetType = 0; int invType = 0; std::string description;
    std::optional<Uuid> assetId;
    int32_t flags = 0;
    Uuid creatorId{}; Uuid ownerId{}; Uuid lastOwnerId{}; Uuid groupId{};
    bool groupOwned = false;
    uint32_t baseMask = kDefaultMask, ownerMask = kDefaultMask;
    uint32_t groupMask = 0, everyoneMask = 0;
    uint32_t nextOwnerMask = kDefaultMask;
    int saleType = 0; int32_t salePrice = 0; int32_t creationDate = 0;
    uint32_t crc32 = 0;
    bool isLink() const { return assetType == 24 || assetType == 25; }
    uint32_t computeCrc32() const {
        uint32_t crc = 0;
        crc += uuidCrc32(id); crc += uuidCrc32(parentId);
        crc += uuidCrc32(creatorId); crc += uuidCrc32(ownerId);
        crc += uuidCrc32(lastOwnerId); crc += uuidCrc32(groupId);
        crc += baseMask; crc += ownerMask; crc += everyoneMask;
        crc += groupMask; crc += nextOwnerMask;
        crc += uuidCrc32(assetId.value_or(Uuid{}));
        crc += static_cast<uint32_t>(assetType);
        crc += static_cast<uint32_t>(invType);
        crc += static_cast<uint32_t>(flags);
        crc += static_cast<uint32_t>(salePrice);
        crc += static_cast<uint32_t>(saleType & 0xFF) * kSaleTypeCrcMultiplier;
        crc += static_cast<uint32_t>(creationDate);
        return crc;
    }
    uint32_t effectiveCrc32() const { return crc32 != 0 ? crc32 : computeCrc32(); }
};
struct InventoryDeliveryEvent {
    std::set<Uuid> folderIds;
    std::vector<InventoryFolder> folders;
    std::vector<InventoryItem> items;
};

/* ---- minimal LE wire reader/writer (SL variable1 = u8
 * length including NUL; UUIDs big-endian bytes) ---- */
struct Reader {
    const uint8_t* p; std::size_t n; std::size_t at = 0; bool ok = true;
    std::size_t remaining() const { return ok ? n - at : 0; }
    uint8_t u8() { if (at + 1 > n) { ok = false; return 0; } return p[at++]; }
    int8_t s8() { return static_cast<int8_t>(u8()); }
    bool boolean() { return u8() != 0; }
    uint32_t u32() { uint32_t v = 0; for (int i = 0; i < 4; ++i) v |= uint32_t(u8()) << (8 * i); return v; }
    int32_t s32() { return static_cast<int32_t>(u32()); }
    float f32() { uint32_t v = u32(); float f; std::memcpy(&f, &v, 4); return f; }
    Uuid uuid() { Uuid u; for (int i = 0; i < 16; ++i) u.b[i] = u8(); return u; }
    std::string str1() {
        int len = u8(); std::string s;
        for (int i = 0; i < len; ++i) { uint8_t c = u8(); if (c) s += char(c); }
        return s;
    }
};
struct Writer {
    std::vector<uint8_t> b;
    Writer& u8(int v) { b.push_back(uint8_t(v & 0xFF)); return *this; }
    Writer& boolean(bool v) { return u8(v ? 1 : 0); }
    Writer& u32(uint32_t v) { for (int i = 0; i < 4; ++i) b.push_back(uint8_t(v >> (8 * i))); return *this; }
    Writer& s32(int32_t v) { return u32(static_cast<uint32_t>(v)); }
    Writer& f32(float f) { uint32_t v; std::memcpy(&v, &f, 4); return u32(v); }
    Writer& uuid(const Uuid& u) { b.insert(b.end(), u.b.begin(), u.b.end()); return *this; }
    Writer& str1(const std::string& s) {
        std::string t = s.substr(0, 254);
        u8(int(t.size()) + 1);
        b.insert(b.end(), t.begin(), t.end()); b.push_back(0);
        return *this;
    }
};

struct UpdateCreate { Uuid agentId{}; bool simApproved = false; Uuid transactionId{}; std::vector<InventoryItem> items; };
struct BulkUpdate { Uuid agentId{}; Uuid transactionId{}; std::vector<InventoryFolder> folders; std::vector<InventoryItem> items; };

inline InventoryItem readItemTail(Reader& r, Uuid itemId, Uuid folderId) {
    InventoryItem it; it.id = itemId; it.parentId = folderId;
    it.creatorId = r.uuid(); it.ownerId = r.uuid(); it.groupId = r.uuid();
    it.baseMask = r.u32(); it.ownerMask = r.u32(); it.groupMask = r.u32();
    it.everyoneMask = r.u32(); it.nextOwnerMask = r.u32();
    it.groupOwned = r.boolean();
    Uuid asset = r.uuid(); if (!asset.isNull()) it.assetId = asset;
    it.assetType = r.s8(); it.invType = r.s8();
    it.flags = static_cast<int32_t>(r.u32());
    it.saleType = r.u8(); it.salePrice = r.s32();
    it.name = r.str1(); it.description = r.str1();
    it.creationDate = r.s32(); it.crc32 = r.u32();
    return it;
}
/* Low 267: AgentID, SimApproved, TransactionID, count;
 * per item ItemID, FolderID, CallbackID, then tail. */
inline std::optional<UpdateCreate> parseUpdateCreate(const uint8_t* p, std::size_t n) {
    Reader r{p, n}; UpdateCreate out;
    out.agentId = r.uuid(); out.simApproved = r.boolean(); out.transactionId = r.uuid();
    int count = r.u8();
    for (int i = 0; i < count; ++i) {
        Uuid itemId = r.uuid(); Uuid folderId = r.uuid(); r.u32(); /* CallbackID */
        out.items.push_back(readItemTail(r, itemId, folderId));
    }
    if (!r.ok) return std::nullopt;
    return out;
}
/* Low 281: AgentID, TransactionID, folder count
 * (FolderID, ParentID, S8 type, name), item count;
 * per item ItemID, CallbackID (BEFORE FolderID), tail. */
inline std::optional<BulkUpdate> parseBulkUpdate(const uint8_t* p, std::size_t n) {
    Reader r{p, n}; BulkUpdate out;
    out.agentId = r.uuid(); out.transactionId = r.uuid();
    int fc = r.u8();
    for (int i = 0; i < fc; ++i) {
        InventoryFolder f; f.id = r.uuid();
        Uuid parent = r.uuid(); if (!parent.isNull()) f.parentId = parent;
        f.typeDefault = r.s8(); f.name = r.str1(); f.version = 0;
        out.folders.push_back(f);
    }
    int ic = r.u8();
    for (int i = 0; i < ic; ++i) {
        Uuid itemId = r.uuid(); r.u32(); /* CallbackID precedes FolderID */
        Uuid folderId = r.uuid();
        out.items.push_back(readItemTail(r, itemId, folderId));
    }
    if (!r.ok) return std::nullopt;
    return out;
}

/* ---- live merge (mergeLiveInventoryUpdate) ---- */
struct InventoryState {
    std::map<Uuid, InventoryFolder> folders;
    std::map<Uuid, std::vector<InventoryItem>> items;
    std::optional<Uuid> rootId;
};
inline std::string lower(std::string s) {
    for (auto& c : s) c = char(std::tolower((unsigned char)c));
    return s;
}
/* Returns nullopt when both lists empty (no event);
 * else merged state is updated in place and the event
 * carries touched folder ids + raw folders/items. */
inline std::optional<InventoryDeliveryEvent> mergeLiveInventoryUpdate(
        InventoryState& st, const std::vector<InventoryFolder>& folders,
        const std::vector<InventoryItem>& items) {
    if (folders.empty() && items.empty()) return std::nullopt;
    std::set<Uuid> touched;
    for (auto folder : folders) {
        if (folder.id.isNull()) continue;
        auto it = st.folders.find(folder.id);
        const InventoryFolder* prior = it == st.folders.end() ? nullptr : &it->second;
        int effType = folder.typeDefault != -1 ? folder.typeDefault : (prior ? prior->typeDefault : -1);
        std::optional<Uuid> effParent = folder.parentId ? folder.parentId : (prior ? prior->parentId : std::nullopt);
        folder.parentId = effParent;
        if (folder.name.empty() && prior) folder.name = prior->name;
        folder.typeDefault = effType;
        if (folder.version == 0 && prior) folder.version = prior->version;
        st.folders[folder.id] = folder;
        touched.insert(folder.id);
        if (effParent) touched.insert(*effParent);
    }
    for (auto raw : items) {
        if (raw.id.isNull() || raw.parentId.isNull()) continue;
        InventoryItem item = raw;
        if (item.crc32 == 0) item.crc32 = item.computeCrc32();
        for (auto& kv : st.items) {
            if (kv.first != item.parentId)
                kv.second.erase(std::remove_if(kv.second.begin(), kv.second.end(),
                    [&](const InventoryItem& x) { return x.id == item.id; }), kv.second.end());
        }
        auto& list = st.items[item.parentId];
        list.erase(std::remove_if(list.begin(), list.end(),
            [&](const InventoryItem& x) { return x.id == item.id; }), list.end());
        list.push_back(item);
        std::stable_sort(list.begin(), list.end(),
            [](const InventoryItem& a, const InventoryItem& b) { return lower(a.name) < lower(b.name); });
        touched.insert(item.parentId);
    }
    return InventoryDeliveryEvent{touched, folders, items};
}

inline std::optional<Uuid> folderByType(const InventoryState& st, int type) {
    for (auto& kv : st.folders) if (kv.second.typeDefault == type) return kv.first;
    return std::nullopt;
}
/* Received Items (50) -> Objects (6) -> root -> null. */
inline Uuid receivedItemsOrObjectsFolderId(const InventoryState& st) {
    if (auto f = folderByType(st, kFolderReceivedItems)) return *f;
    if (auto f = folderByType(st, kFolderObjects)) return *f;
    if (st.rootId) return *st.rootId;
    return Uuid{};
}

/* ---- buy core ---- */
enum class BuyKind { Sent, InsufficientBalance, InvalidSale, Disconnected };
struct BuyDecision {
    BuyKind kind = BuyKind::Disconnected;
    Uuid destinationFolderId{};
    bool createNamedFolder = false;   /* Contents + base folder: create via AIS, fallback base */
    bool deferredAsync = false;       /* sync buyObject Contents path launches async */
    bool hasNotice = false;           /* price > 0 */
    int32_t noticeAmount = 0;
    std::string noticeDescription;
    bool sendObjectBuy = false;
    bool sendMoneyBalanceRequest = false;
    std::string errorNotice;
    int32_t balance = 0, price = 0;
    std::string invalidReason;
};
inline std::string saleLabel(int saleType) {
    return saleType == 1 ? "Original" : saleType == 2 ? "Copy" : saleType == 3 ? "Contents" : "Sale";
}
/* Pure form of buyObjectAsync (async=true) / buyObject.
 * Order: disconnected, invalid sale, balance, send.
 * Sync Contents returns Sent(base, no notice) deferred;
 * async Contents creates named folder under base.
 * Non-Contents destination: Objects folder else base. */
inline BuyDecision decideBuy(bool connected, const InventoryState& st,
        int saleType, int32_t salePrice, std::optional<int32_t> balance, bool async) {
    BuyDecision d; d.price = salePrice;
    if (!connected) { d.kind = BuyKind::Disconnected; return d; }
    if (saleType < 1 || saleType > 3 || salePrice < 0) {
        d.kind = BuyKind::InvalidSale;
        d.invalidReason = "Object is not validly listed for sale.";
        return d;
    }
    if (salePrice > 0 && balance && *balance < salePrice) {
        d.kind = BuyKind::InsufficientBalance; d.balance = *balance;
        d.errorNotice = "Insufficient L$ balance (need L$" + std::to_string(salePrice) +
                        ", have L$" + std::to_string(*balance) + ").";
        return d;
    }
    Uuid base = receivedItemsOrObjectsFolderId(st);
    d.kind = BuyKind::Sent;
    if (!async && saleType == 3) {
        d.destinationFolderId = base; d.deferredAsync = true;
        return d; /* notice null, sends happen in async leg */
    }
    if (saleType == 3 && !base.isNull()) {
        d.createNamedFolder = true; d.destinationFolderId = base; /* replaced by created id */
    } else if (saleType == 3) {
        d.destinationFolderId = folderByType(st, kFolderObjects).value_or(base);
    } else {
        d.destinationFolderId = folderByType(st, kFolderObjects).value_or(base);
    }
    if (salePrice > 0) {
        d.hasNotice = true; d.noticeAmount = salePrice;
        d.noticeDescription = "Object purchase (" + saleLabel(saleType) + ")";
    }
    d.sendObjectBuy = true; d.sendMoneyBalanceRequest = true;
    return d;
}
/* ObjectBuy body per Android test: Agent, Session,
 * Group, Category, u8 count=1, u32 localId, u8 saleType,
 * s32 salePrice. */
inline std::vector<uint8_t> packObjectBuy(const Uuid& agent, const Uuid& session,
        const Uuid& group, const Uuid& category, uint32_t localId,
        int saleType, int32_t salePrice) {
    Writer w; w.uuid(agent).uuid(session).uuid(group).uuid(category)
        .u8(1).u32(localId).u8(saleType).s32(salePrice);
    return w.b;
}

/* ---- RezObject with authentic metadata + CRC ---- */
struct Vec3f { float x = 0, y = 0, z = 0; };
inline std::vector<uint8_t> packRezObject(const Uuid& agent, const Uuid& session,
        const InventoryItem& item, const Uuid& assetId, Vec3f rayStart, Vec3f rayEnd) {
    Uuid creator = item.creatorId.isNull() ? agent : item.creatorId;
    Uuid owner = item.ownerId.isNull() ? agent : item.ownerId;
    InventoryItem eff = item; eff.creatorId = creator; eff.ownerId = owner;
    uint32_t crc = item.crc32 != 0 ? item.crc32 : eff.computeCrc32();
    Writer w;
    w.uuid(agent).uuid(session).uuid(item.groupId);
    w.uuid(Uuid{}).u8(1)
     .f32(rayStart.x).f32(rayStart.y).f32(rayStart.z)
     .f32(rayEnd.x).f32(rayEnd.y).f32(rayEnd.z)
     .uuid(Uuid{}).u8(0).u8(1).u8(0)
     .u32(static_cast<uint32_t>(item.flags))
     .u32(item.groupMask).u32(item.everyoneMask).u32(item.nextOwnerMask);
    w.uuid(item.id).uuid(item.parentId).uuid(creator).uuid(owner).uuid(item.groupId)
     .u32(item.baseMask).u32(item.ownerMask).u32(item.groupMask)
     .u32(item.everyoneMask).u32(item.nextOwnerMask)
     .boolean(item.groupOwned).uuid(assetId)
     .u8(item.assetType).u8(item.invType)
     .u32(static_cast<uint32_t>(item.flags))
     .u8(item.saleType).s32(item.salePrice)
     .str1(item.name.substr(0, kRezNameMax))
     .str1(item.description.substr(0, kRezNameMax))
     .s32(item.creationDate).u32(crc);
    return w.b;
}

/* ---- fetch metadata mapping helpers ---- */
/* C610 adversarial repair (iOS saleType>0 class):
 * only 0..3 are sale types; invalid wire/metadata
 * values normalise to 0 (not for sale), never pass
 * through to be counted for-sale downstream. */
inline int parseSaleTypeNumber(long long v) {
    return (v >= 0 && v <= 3) ? int(v) : 0;
}
inline int parseSaleTypeString(std::string raw) {
    std::string s = lower(raw);
    std::size_t a = s.find_first_not_of(" \t\r\n"), b = s.find_last_not_of(" \t\r\n");
    s = a == std::string::npos ? "" : s.substr(a, b - a + 1);
    if (s == "not" || s == "none" || s == "0") return 0;
    if (s == "orig" || s == "original" || s == "1") return 1;
    if (s == "copy" || s == "2") return 2;
    if (s == "cntn" || s == "contents" || s == "3") return 3;
    try { std::size_t used = 0; int v = std::stoi(s, &used);
          return (used == s.size() && v >= 0 && v <= 3) ? v : 0;
    } catch (...) { return 0; }
}
inline int32_t parseCreationDateNumber(long long v) { return int32_t(v); }
inline int32_t parseCreationDateString(const std::string& raw) {
    { std::size_t used = 0;
      try { long long v = std::stoll(raw, &used);
            if (used == raw.size()) return int32_t(v); } catch (...) {} }
    /* ISO instant YYYY-MM-DDTHH:MM:SSZ (civil -> epoch) */
    int Y, M, D, h = 0, m = 0, sec = 0;
    if (std::sscanf(raw.c_str(), "%d-%d-%dT%d:%d:%d", &Y, &M, &D, &h, &m, &sec) >= 3) {
        int y = Y - (M <= 2);
        long long era = (y >= 0 ? y : y - 399) / 400;
        unsigned yoe = unsigned(y - era * 400);
        unsigned doy = (153u * unsigned(M + (M > 2 ? -3 : 9)) + 2) / 5 + unsigned(D - 1);
        unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
        long long days = era * 146097 + doe - 719468;
        return int32_t(days * 86400 + h * 3600 + m * 60 + sec);
    }
    return 0;
}
/* ObjectProperties sale fields overwrite unconditionally
 * (no latch): a later 0/0 reset clears isForSale. */
struct SaleFields { int saleType = 0; int32_t salePrice = 0;
    /* C610: only 1 Original / 2 Copy / 3 Contents sell;
     * invalid 4+ / negative is NOT for sale (was != 0). */
    bool isForSale() const { return saleType >= 1 && saleType <= 3; } };
inline SaleFields applyObjectPropertiesSale(SaleFields, int saleType, int32_t salePrice) {
    return SaleFields{saleType, salePrice};
}

inline bool planOk(int streaming, int crc, int rez, int buy, int fetchMeta,
                   int saleReset, int uiExcluded, int qtPending) {
    return streaming && crc && rez && buy && fetchMeta && saleReset && uiExcluded && qtPending;
}
} // namespace linkpoint::invstream
