/* Mirror cycle 613: Apple PR #207 social/profile/
 * contacts/llTextBox. Qt-free exact contract, Linux
 * desktop (C++ Qt6, mouse+keyboard, multi-window,
 * XDG config, Filament Vulkan over linkpoint-base
 * linuxX64/linuxArm64 .so C ABI) -- translation,
 * never copy. Origin 722483d7fde621ec9c90093aa392aa
 * 71e04b7cf3 (16f; PR #207 merged 2c8cad21, head
 * ec5e7604). Credits: script-dialog wire Low 190/191
 * + 254-byte reply already Linux parity (c37,
 * lp_script_dialog_*); payment two-step + presence
 * pre-existing -- this slice adds the unified
 * profile/contacts/gateway layer, no dup wire.
 *
 * D-C613-1: gateway outcome is tri-state Live /
 * Unsupported / Failed, never conflated. Eight verbs:
 * fetchProfile, updateOwnProfile, sendFriendRequest,
 * removeFriend, offerTeleport, requestMuteList,
 * muteResident, unmuteResident. No session -> Failed
 * "Not connected to Second Life." for every verb.
 * Session but no base verb (pending gateway) ->
 * Unsupported with the origin per-verb reason, never
 * Live, never fabricated data. AgentProfile cap
 * absent -> Unsupported (region lacks cap), invalid
 * cap URL -> Failed: distinct, labelled.
 * D-C613-2: nil UUID (all-zeros) is the canonical
 * unresolved resident, never a random UUID.
 * hasValidUUID == id != nil. Id-bearing verbs on nil
 * are refused before any gateway call; profile
 * refresh on nil is a no-op. Nil image/snapshot ids
 * normalise to absent, never rendered/fetched.
 * D-C613-3: profile details carry bio, first-life
 * bio, born-on, partner, profile URL, image +
 * first-life image, picks (id/name/description/sim/
 * snapshot), groups (id/name/title/insignia),
 * allowPublish. Load states Loading / PendingBaseVerb
 * / Loaded / Unavailable(reason). Live -> Loaded;
 * Unsupported+pendingBase -> PendingBaseVerb;
 * Unsupported/Failed otherwise -> Unavailable(reason)
 * with cached details only, bio never invented.
 * A late fetch applies only while its id is still
 * the single canonical profile target.
 * D-C613-4: AgentProfile self-edit codec: LLSD XML
 * map sl_about_text / fl_about_text / allow_publish
 * boolean 1|0, escaping & < > " ' exactly
 * (&amp; &lt; &gt; &quot; &apos;), declaration
 * <?xml version="1.0" encoding="UTF-8"?>.
 * D-C613-5: contacts directory merger. Grid friends
 * merge with local contacts (notes/SLurl preserved,
 * local store unmodified): match by parsed resident
 * UUID first; name match (case-insensitive) only
 * when the local has no parsed UUID. Blank friend
 * name falls back to matched local name, else UUID
 * string. Remaining locals append as non-friends,
 * offline. Sort: friends before locals, online
 * friends first, then case-insensitive name, then
 * entry id (friend-<uuid> / local-<uuid> lower).
 * Query (trimmed, case-insensitive substring) filters
 * name / resident UUID / notes / SLurl.
 * D-C613-6: one canonical profile target + action
 * gating. Invalid UUID: no actions. Self: Edit
 * Profile + Copy UUID only. Other valid resident:
 * Message, Copy UUID, Add XOR Remove Friend, Pay
 * L$ (existing two-step modal), Offer Teleport,
 * Mute XOR Unmute. Loading shows progress, actions
 * unchanged. Profile photos/picks fetch only when
 * asset fetch is allowed (No-Asset-Fetch honoured).
 * D-C613-7: local social state mutates ONLY on
 * Live: removeFriend drops friend + clears profile
 * isFriend; mute/unmute update muted set + profile
 * isMuted; Unsupported/Failed change nothing.
 * Server mute list replaces the muted set wholesale
 * on sync (entries id/name/flags, default 0xF).
 * D-C613-8: llTextBox reply outcome: non-text-box,
 * empty text, or >254 UTF-8 bytes -> Refused
 * (origin reasons for non-text-box/over-limit;
 * empty wording is Linux), dialog stays queued; valid ->
 * Sent, bridge sends ScriptDialogReply (Low 191,
 * marker index/label = typed text) and dequeues.
 * Linux wire already parity -- outcome mapping only.
 * D-C613-9: Linux translation. SessionController::
 * openResidentProfile(id,name) is the real Qt entry:
 * nil guard + pending-gateway outcome -> resident-
 * ProfileNotice -> main status bar plain text, focus
 * never stolen, AT-SPI readable. Desktop profile is
 * a resizable non-modal window (not a phone sheet),
 * keyboard-first, contacts in a dockable panel;
 * local contacts persist under XDG config. Base
 * .so absent (U-66): no live verb claimed.
 *
 * Defects NOT copied: (a) ambiguous name-only merge
 * first-wins (two locals same name, no UUID) could
 * attach wrong notes/SLurl -- here ambiguous name
 * merges nothing; (b) pending gateway verbs accepted
 * nil UUID -- refused here; (c) pending reasons say
 * "require an active grid connection" even with a
 * session -- kept verbatim as origin strings but
 * outcome kind carries the truth (Unsupported, not
 * Failed); (d) codec does not strip XML control
 * chars / cap bio length -- caller must sanitise,
 * pinned not silently widened; (e) duplicate friend
 * rows are not deduped by origin merger -- pinned;
 * (f) allowPublish defaults true in origin models --
 * explicit here, never assumed on edit.
 */
#pragma once
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace linkpoint::socialprofile {

inline constexpr int kCycle = 613;
inline constexpr const char* kNilUuid =
    "00000000-0000-0000-0000-000000000000";
inline constexpr std::size_t kTextBoxMaxBytes = 254;
inline constexpr int kMuteFlagsDefault = 0xF;

inline std::string lower(std::string s) {
    for (auto& c : s)
        c = static_cast<char>(std::tolower(
            static_cast<unsigned char>(c)));
    return s;
}
inline std::string trim(const std::string& s) {
    std::size_t b = 0, e = s.size();
    while (b < e && std::isspace(
               static_cast<unsigned char>(s[b]))) ++b;
    while (e > b && std::isspace(
               static_cast<unsigned char>(s[e - 1]))) --e;
    return s.substr(b, e - b);
}
inline bool hasValidUuid(const std::string& id) {
    return !id.empty() && lower(id) != kNilUuid;
}
inline std::optional<std::string> validIdOrAbsent(
        const std::optional<std::string>& id) {
    if (!id || !hasValidUuid(*id)) return std::nullopt;
    return id;
}

enum class Verb { FetchProfile, UpdateOwnProfile,
    SendFriendRequest, RemoveFriend, OfferTeleport,
    RequestMuteList, MuteResident, UnmuteResident };
inline constexpr int kVerbCount = 8;
enum class OutcomeKind { Live, Unsupported, Failed };
struct Outcome {
    OutcomeKind kind;
    std::string reason;
    bool live() const { return kind == OutcomeKind::Live; }
};
inline const char* pendingReason(Verb v) {
    switch (v) {
    case Verb::FetchProfile:
        return "Grid profile service is not connected.";
    case Verb::UpdateOwnProfile:
        return "Profile editing is not available without "
               "an active grid connection.";
    case Verb::SendFriendRequest:
        return "Friend requests require an active grid "
               "connection.";
    case Verb::RemoveFriend:
        return "Removing friends requires an active grid "
               "connection.";
    case Verb::OfferTeleport:
        return "Teleport offers require an active grid "
               "connection.";
    case Verb::RequestMuteList:
        return "Mute list sync requires an active grid "
               "connection.";
    case Verb::MuteResident:
        return "Muting residents requires an active grid "
               "connection.";
    case Verb::UnmuteResident:
        return "Unmuting residents requires an active "
               "grid connection.";
    }
    return "";
}
inline bool verbNeedsId(Verb v) {
    return v != Verb::RequestMuteList;
}
/* Pending-base gateway: honest Unsupported, never Live. */
inline Outcome pendingOutcome(Verb v, bool hasSession,
        const std::string& id = "") {
    if (verbNeedsId(v) && !id.empty() && !hasValidUuid(id))
        return {OutcomeKind::Failed,
                "Resident UUID is unresolved."};
    if (!hasSession)
        return {OutcomeKind::Failed,
                "Not connected to Second Life."};
    return {OutcomeKind::Unsupported, pendingReason(v)};
}
inline Outcome agentProfileCapOutcome(bool capPresent,
        bool capUrlValid) {
    if (!capPresent)
        return {OutcomeKind::Unsupported,
            "This region does not offer the AgentProfile "
            "capability for profile editing."};
    if (!capUrlValid)
        return {OutcomeKind::Failed,
            "The AgentProfile capability URL is invalid."};
    return {OutcomeKind::Live, ""};
}

enum class LoadState { Loading, PendingBaseVerb,
    Loaded, Unavailable };
struct LoadResolution {
    LoadState state;
    std::string reason;
    bool useCachedOnly;
};
inline LoadResolution resolveLoad(const Outcome& o,
        bool gatewayPendingBase) {
    if (o.kind == OutcomeKind::Live)
        return {LoadState::Loaded, "", false};
    if (o.kind == OutcomeKind::Unsupported &&
        gatewayPendingBase)
        return {LoadState::PendingBaseVerb, o.reason, true};
    return {LoadState::Unavailable, o.reason, true};
}
inline bool lateFetchApplies(const std::string& fetchedId,
        const std::string& currentTargetId) {
    return hasValidUuid(fetchedId) &&
           lower(fetchedId) == lower(currentTargetId);
}

struct Pick { std::string id, name, description, simName;
    std::optional<std::string> snapshotId; };
struct Group { std::string id, name, title;
    std::optional<std::string> insigniaId; };
struct ProfileDetails {
    std::optional<std::string> bio, firstLifeBio, bornOn,
        partnerId, profileUrl, imageId, firstLifeImageId;
    std::vector<Pick> picks;
    std::vector<Group> groups;
    bool allowPublish = false;
};
inline ProfileDetails normalize(ProfileDetails d) {
    d.partnerId = validIdOrAbsent(d.partnerId);
    d.imageId = validIdOrAbsent(d.imageId);
    d.firstLifeImageId = validIdOrAbsent(d.firstLifeImageId);
    for (auto& p : d.picks)
        p.snapshotId = validIdOrAbsent(p.snapshotId);
    for (auto& g : d.groups)
        g.insigniaId = validIdOrAbsent(g.insigniaId);
    return d;
}
inline std::vector<std::string> groupNames(
        const ProfileDetails& d,
        const std::vector<std::string>& shared) {
    if (!shared.empty()) return shared;
    std::vector<std::string> out;
    for (auto& g : d.groups)
        if (!g.name.empty()) out.push_back(g.name);
    return out;
}
inline bool mayFetchProfileAsset(bool assetFetchAllowed,
        const std::optional<std::string>& imageId) {
    return assetFetchAllowed &&
           validIdOrAbsent(imageId).has_value();
}

struct EditDraft { std::string about, firstLifeAbout;
    bool allowPublish; };
inline std::string xmlEscape(const std::string& t) {
    std::string out;
    for (char c : t) {
        switch (c) {
        case '&': out += "&amp;"; break;
        case '<': out += "&lt;"; break;
        case '>': out += "&gt;"; break;
        case '"': out += "&quot;"; break;
        case '\'': out += "&apos;"; break;
        default: out += c;
        }
    }
    return out;
}
inline std::string encodeAgentProfile(const EditDraft& d) {
    return "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
        "<llsd><map><key>sl_about_text</key><string>" +
        xmlEscape(d.about) +
        "</string><key>fl_about_text</key><string>" +
        xmlEscape(d.firstLifeAbout) +
        "</string><key>allow_publish</key><boolean>" +
        (d.allowPublish ? "1" : "0") +
        "</boolean></map></llsd>";
}

struct FriendRow { std::string id, name; bool online; };
struct LocalContact { std::string id, name, notes, slurl;
    std::optional<std::string> residentId; };
struct ContactEntry {
    std::string id, displayName;
    std::optional<std::string> residentId;
    bool isFriend, isOnline;
    std::optional<LocalContact> local;
    std::string notes() const {
        return local ? local->notes : ""; }
    std::string slurl() const {
        return local ? local->slurl : ""; }
};
inline std::vector<ContactEntry> mergeContacts(
        const std::vector<FriendRow>& friends,
        const std::vector<LocalContact>& locals,
        const std::string& query = "") {
    std::vector<LocalContact> remaining = locals;
    std::vector<ContactEntry> merged;
    for (auto& f : friends) {
        int idx = -1;
        for (int i = 0; i < (int)remaining.size(); ++i) {
            auto& l = remaining[i];
            if (l.residentId && hasValidUuid(*l.residentId)) {
                if (lower(*l.residentId) == lower(f.id)) {
                    idx = i; break;
                }
            }
        }
        if (idx < 0) {
            int found = -1, count = 0;
            for (int i = 0; i < (int)remaining.size(); ++i) {
                auto& l = remaining[i];
                if ((!l.residentId ||
                     !hasValidUuid(*l.residentId)) &&
                    lower(l.name) == lower(f.name)) {
                    found = i; ++count;
                }
            }
            if (count == 1) idx = found; /* ambiguous: none */
        }
        std::optional<LocalContact> matched;
        if (idx >= 0) {
            matched = remaining[idx];
            remaining.erase(remaining.begin() + idx);
        }
        std::string name = trim(f.name).empty()
            ? (matched ? matched->name : f.id) : f.name;
        merged.push_back({"friend-" + lower(f.id), name,
            f.id, true, f.online, matched});
    }
    for (auto& l : remaining)
        merged.push_back({"local-" + lower(l.id), l.name,
            validIdOrAbsent(l.residentId), false, false, l});
    std::sort(merged.begin(), merged.end(),
        [](const ContactEntry& a, const ContactEntry& b) {
            if (a.isFriend != b.isFriend) return a.isFriend;
            if (a.isFriend && a.isOnline != b.isOnline)
                return a.isOnline;
            std::string an = lower(a.displayName),
                        bn = lower(b.displayName);
            if (an != bn) return an < bn;
            return a.id < b.id;
        });
    std::string q = lower(trim(query));
    if (q.empty()) return merged;
    std::vector<ContactEntry> out;
    for (auto& e : merged) {
        if (lower(e.displayName).find(q) !=
                std::string::npos ||
            (e.residentId &&
             lower(*e.residentId).find(q) !=
                 std::string::npos) ||
            lower(e.notes()).find(q) != std::string::npos ||
            lower(e.slurl()).find(q) != std::string::npos)
            out.push_back(e);
    }
    return out;
}

enum Action : unsigned { ActNone = 0, ActMessage = 1,
    ActCopyUuid = 2, ActAddFriend = 4, ActRemoveFriend = 8,
    ActPay = 16, ActOfferTeleport = 32, ActMute = 64,
    ActUnmute = 128, ActEditProfile = 256 };
inline unsigned profileActions(bool validUuid, bool isSelf,
        bool isFriend, bool isMuted) {
    if (!validUuid) return ActNone;
    if (isSelf) return ActEditProfile | ActCopyUuid;
    return ActMessage | ActCopyUuid |
        (isFriend ? ActRemoveFriend : ActAddFriend) |
        ActPay | ActOfferTeleport |
        (isMuted ? ActUnmute : ActMute);
}

struct SocialState {
    std::vector<std::string> friendIds, mutedIds;
    bool profileIsFriend = false, profileIsMuted = false;
};
inline bool containsId(const std::vector<std::string>& v,
        const std::string& id) {
    for (auto& x : v) if (lower(x) == lower(id)) return true;
    return false;
}
inline void eraseId(std::vector<std::string>& v,
        const std::string& id) {
    v.erase(std::remove_if(v.begin(), v.end(),
        [&](const std::string& x) {
            return lower(x) == lower(id); }), v.end());
}
/* Mutates only on Live; returns whether it mutated. */
inline bool applyVerbOutcome(SocialState& s, Verb v,
        const std::string& id, const Outcome& o) {
    if (!o.live() || !hasValidUuid(id)) return false;
    switch (v) {
    case Verb::SendFriendRequest:
        if (!containsId(s.friendIds, id))
            s.friendIds.push_back(id);
        s.profileIsFriend = true; return true;
    case Verb::RemoveFriend:
        eraseId(s.friendIds, id);
        s.profileIsFriend = false; return true;
    case Verb::MuteResident:
        if (!containsId(s.mutedIds, id))
            s.mutedIds.push_back(id);
        s.profileIsMuted = true; return true;
    case Verb::UnmuteResident:
        eraseId(s.mutedIds, id);
        s.profileIsMuted = false; return true;
    default: return false;
    }
}
struct MutedEntry { std::string id, name;
    int flags = kMuteFlagsDefault; };
inline void applyMuteSync(SocialState& s,
        const std::vector<MutedEntry>& entries,
        const std::string& profileId) {
    s.mutedIds.clear();
    for (auto& e : entries)
        if (hasValidUuid(e.id)) s.mutedIds.push_back(e.id);
    s.profileIsMuted = containsId(s.mutedIds, profileId);
}

enum class TextBoxOutcome { Sent, Refused };
struct TextBoxReply { TextBoxOutcome outcome;
    std::string reason; bool dequeue; };
inline TextBoxReply validateTextBox(bool isTextBox,
        const std::string& text) {
    if (!isTextBox)
        return {TextBoxOutcome::Refused,
            "This dialog has buttons — pick one, "
            "don't type.", false};
    if (text.empty())
        return {TextBoxOutcome::Refused,
            "Type a reply first.", false};
    if (text.size() > kTextBoxMaxBytes)
        return {TextBoxOutcome::Refused,
            "That text is too long to send (254 bytes "
            "at most).", false};
    return {TextBoxOutcome::Sent, "", true};
}

inline bool defectsNotCopied() {
    std::vector<LocalContact> amb = {
        {"l1", "Sam", "n1", "", std::nullopt},
        {"l2", "sam", "n2", "", std::nullopt}};
    auto m = mergeContacts({{"aaaaaaaa-0000-0000-0000-"
        "000000000001", "Sam", true}}, amb);
    bool ambiguousSafe = m.size() == 3 && !m[0].local;
    bool nilRefused = pendingOutcome(Verb::MuteResident,
        true, kNilUuid).kind == OutcomeKind::Failed;
    return ambiguousSafe && nilRefused;
}
inline bool planOk(bool a, bool b, bool c, bool d, bool e,
        bool f, bool g, bool h, bool i, bool j) {
    return a && b && c && d && e && f && g && h && i && j;
}

}  // namespace linkpoint::socialprofile
