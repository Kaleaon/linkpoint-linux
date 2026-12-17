/* VerifiedPeerPolicy — mirror cycle 687 (Linux).
 *
 * Queued parity from the c686 Android contract list:
 * verifiedPeer in LocalGridServer.kt (Android head
 * 9d5c8129). Linux had circuit/session state but no
 * peer-verification gate: nothing pinned that an inbound
 * datagram's claimed agent/session/circuit must match
 * the stored peer AND its exact bound address+port
 * before the message is handled or acked. This slice
 * lands that gate in Linux parameters.
 *
 * Defects NOT copied: address comparison is normalized
 * (case, brackets, IPv4-mapped IPv6) instead of a raw
 * string compare that would reject the same peer seen
 * through a dual-stack socket; empty agent/session ids
 * never verify (no blank-identity match); a bound port
 * is never silently rebound by a later UseCircuitCode
 * from another port (first bind wins, mismatch is a
 * counted rejection); user-facing text is catalogue
 * keys, not English literals.
 *
 * D-C687-1 identity binding: a peer verifies iff the
 *          stored record's agent and session match the
 *          claim, the circuit code matches when one is
 *          supplied, the stored port is non-zero, and
 *          the datagram's normalized address and port
 *          equal the stored endpoint exactly.
 * D-C687-2 UseCircuitCode bind: resolves by circuit
 *          code; requires agent + session + normalized
 *          address match and stored port 0 (unbound)
 *          or exact; binds only from unbound, rebind
 *          to a different port is refused.
 * D-C687-3 message gate: CompleteAgentMovement needs
 *          the circuit-checked form; the 20 agent/
 *          session messages need a body of at least
 *          32 bytes (agent+session UUIDs) then the
 *          plain form; StartPingCheck resolves by
 *          exact endpoint only; anything else drops.
 *          A reliable packet is acked only after the
 *          gate passes — never before.
 * D-C687-4 consumer: registry keyed by agent and by
 *          circuit, rejection reasons counted per
 *          cause, status projection for the Qt
 *          diagnostics pane, teardown refuses work.
 *
 * Qt parameters: diagnostics pane object name below,
 * keyboard-first (no pointer-only verb), AT-SPI label
 * via catalogue key. Qt-free header; Qt6/moc + real
 * base .so peer feed U-66 pending, labelled. */
#pragma once
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace linkpoint::verifiedpeer {

inline constexpr int kCycle = 687;
inline constexpr int kDecisions = 4;
inline constexpr int kMinAgentSessionBody = 32;
inline constexpr int kAgentSessionMessages = 20;
inline const char* kStatusKey = "shell.net.verified_peer_status";
inline const char* kPaneObjectName = "diagnostics_verified_peer_pane";
inline const char* kLabelKey = "diagnostics.verified_peer";

inline std::string normalizeAddress(std::string a) {
  std::transform(a.begin(), a.end(), a.begin(),
                 [](unsigned char c) { return (char)std::tolower(c); });
  if (a.size() >= 2 && a.front() == '[' && a.back() == ']')
    a = a.substr(1, a.size() - 2);
  const std::string mapped = "::ffff:";
  if (a.rfind(mapped, 0) == 0) {
    std::string rest = a.substr(mapped.size());
    if (rest.find(':') == std::string::npos && !rest.empty())
      return rest;
  }
  return a;
}

struct Peer {
  std::string agent;
  std::string session;
  std::uint32_t circuitCode = 0;
  std::string address;
  int port = 0;
};

struct Claim {
  std::string agent;
  std::string session;
  bool hasCircuit = false;
  std::uint32_t circuitCode = 0;
  std::string address;
  int port = 0;
};

enum class Reject {
  None, UnknownAgent, EmptyIdentity, SessionMismatch,
  CircuitMismatch, UnboundPort, AddressMismatch,
  PortMismatch, ShortBody, UnknownMessage, TornDown
};

inline Reject verify(const Peer* stored, const Claim& c) {
  if (!stored) return Reject::UnknownAgent;
  if (c.agent.empty() || c.session.empty() ||
      stored->agent.empty() || stored->session.empty())
    return Reject::EmptyIdentity;
  if (stored->agent != c.agent) return Reject::UnknownAgent;
  if (stored->session != c.session) return Reject::SessionMismatch;
  if (c.hasCircuit && stored->circuitCode != c.circuitCode)
    return Reject::CircuitMismatch;
  if (stored->port == 0) return Reject::UnboundPort;
  if (normalizeAddress(stored->address) != normalizeAddress(c.address))
    return Reject::AddressMismatch;
  if (stored->port != c.port) return Reject::PortMismatch;
  return Reject::None;
}

enum class BindOutcome {
  Bound, AlreadyBoundSame, UnknownCircuit, EmptyIdentity,
  AgentMismatch, SessionMismatch, AddressMismatch,
  PortMismatch, TornDown
};

inline BindOutcome planBind(const Peer* stored, const Claim& c) {
  if (!stored) return BindOutcome::UnknownCircuit;
  if (c.agent.empty() || c.session.empty())
    return BindOutcome::EmptyIdentity;
  if (stored->agent != c.agent) return BindOutcome::AgentMismatch;
  if (stored->session != c.session) return BindOutcome::SessionMismatch;
  if (normalizeAddress(stored->address) != normalizeAddress(c.address))
    return BindOutcome::AddressMismatch;
  if (stored->port == 0) return c.port == 0
      ? BindOutcome::PortMismatch : BindOutcome::Bound;
  return stored->port == c.port ? BindOutcome::AlreadyBoundSame
                                 : BindOutcome::PortMismatch;
}

enum class MessageKind {
  UseCircuitCode, CompleteAgentMovement, AgentSession,
  StartPingCheck, Unknown
};

inline MessageKind classify(const std::string& name) {
  if (name == "UseCircuitCode") return MessageKind::UseCircuitCode;
  if (name == "CompleteAgentMovement")
    return MessageKind::CompleteAgentMovement;
  if (name == "StartPingCheck") return MessageKind::StartPingCheck;
  static const char* kNames[] = {
      "RegionHandshakeReply", "ChatFromViewer", "AgentUpdate",
      "SetAlwaysRun", "AgentRequestSit", "AgentSit",
      "MapBlockRequest", "MapNameRequest", "MapItemRequest",
      "CreateInventoryFolder", "UpdateInventoryFolder",
      "MoveInventoryFolder", "RemoveInventoryFolder",
      "PurgeInventoryDescendents", "MoveInventoryItem",
      "CopyInventoryItem", "RemoveInventoryItem",
      "LinkInventoryItem", "FetchInventoryDescendents",
      "LogoutRequest"};
  for (const char* n : kNames)
    if (name == n) return MessageKind::AgentSession;
  return MessageKind::Unknown;
}

struct GatePlan {
  bool handle = false;
  bool ack = false;
  Reject reject = Reject::UnknownMessage;
};

inline GatePlan planGate(MessageKind kind, const Peer* stored,
                         const Claim& c, int bodyBytes,
                         bool reliable) {
  GatePlan p;
  if (kind == MessageKind::Unknown) return p;
  if (kind == MessageKind::AgentSession &&
      bodyBytes < kMinAgentSessionBody) {
    p.reject = Reject::ShortBody;
    return p;
  }
  Claim effective = c;
  if (kind == MessageKind::CompleteAgentMovement)
    effective.hasCircuit = true;
  if (kind == MessageKind::StartPingCheck) {
    if (!stored) { p.reject = Reject::UnknownAgent; return p; }
    if (stored->port == 0) { p.reject = Reject::UnboundPort; return p; }
    if (normalizeAddress(stored->address) !=
        normalizeAddress(c.address)) {
      p.reject = Reject::AddressMismatch; return p;
    }
    if (stored->port != c.port) {
      p.reject = Reject::PortMismatch; return p;
    }
    p.reject = Reject::None;
  } else {
    p.reject = verify(stored, effective);
  }
  p.handle = p.reject == Reject::None;
  p.ack = p.handle && reliable;
  return p;
}

struct Consumer {
  std::map<std::string, Peer> byAgent;
  std::map<std::uint32_t, std::string> agentByCircuit;
  long long accepted = 0, rejected = 0, binds = 0;
  std::map<int, long long> rejectCounts;
  bool tornDown = false;

  bool addPeer(const Peer& p) {
    if (tornDown || p.agent.empty() || p.session.empty()) return false;
    byAgent[p.agent] = p;
    if (p.circuitCode != 0) agentByCircuit[p.circuitCode] = p.agent;
    return true;
  }
  const Peer* findByAgent(const std::string& agent) const {
    auto it = byAgent.find(agent);
    return it == byAgent.end() ? nullptr : &it->second;
  }
  const Peer* findByCircuit(std::uint32_t code) const {
    auto it = agentByCircuit.find(code);
    return it == agentByCircuit.end() ? nullptr
                                      : findByAgent(it->second);
  }
  const Peer* findByEndpoint(const std::string& address,
                             int port) const {
    for (const auto& kv : byAgent) {
      const Peer& p = kv.second;
      if (p.port != 0 && p.port == port &&
          normalizeAddress(p.address) == normalizeAddress(address))
        return &p;
    }
    return nullptr;
  }
  BindOutcome bind(const Claim& c) {
    if (tornDown) return BindOutcome::TornDown;
    const Peer* stored = findByCircuit(c.circuitCode);
    BindOutcome out = planBind(stored, c);
    if (out == BindOutcome::Bound) {
      byAgent[stored->agent].port = c.port;
      binds++;
    } else if (out != BindOutcome::AlreadyBoundSame) {
      rejected++;
    }
    return out;
  }
  GatePlan gate(const std::string& name, const Claim& c,
                int bodyBytes, bool reliable) {
    GatePlan p;
    if (tornDown) { p.reject = Reject::TornDown; return p; }
    MessageKind kind = classify(name);
    const Peer* stored = nullptr;
    if (kind == MessageKind::StartPingCheck)
      stored = findByEndpoint(c.address, c.port);
    else if (kind == MessageKind::UseCircuitCode)
      stored = findByCircuit(c.circuitCode);
    else
      stored = findByAgent(c.agent);
    if (kind == MessageKind::UseCircuitCode) {
      BindOutcome b = bind(c);
      p.handle = b == BindOutcome::Bound ||
                 b == BindOutcome::AlreadyBoundSame;
      p.ack = p.handle && reliable;
      p.reject = p.handle ? Reject::None : Reject::CircuitMismatch;
      if (p.handle) accepted++;
      return p;
    }
    p = planGate(kind, stored, c, bodyBytes, reliable);
    if (p.handle) accepted++;
    else { rejected++; rejectCounts[(int)p.reject]++; }
    return p;
  }
  std::string statusLine() const {
    return std::string(kStatusKey) +
           " peers=" + std::to_string(byAgent.size()) +
           " accepted=" + std::to_string(accepted) +
           " rejected=" + std::to_string(rejected) +
           " binds=" + std::to_string(binds);
  }
  void teardown() { tornDown = true; byAgent.clear();
                    agentByCircuit.clear(); }
};

inline bool verifiedPeerOk687() {
  Consumer c;
  Peer p{"agent-1", "session-1", 4242, "127.0.0.1", 0};
  if (!c.addPeer(p)) return false;
  Claim bind{"agent-1", "session-1", true, 4242,
             "::ffff:127.0.0.1", 5001};
  if (c.bind(bind) != BindOutcome::Bound) return false;
  Claim good{"agent-1", "session-1", false, 0, "127.0.0.1", 5001};
  if (!c.gate("ChatFromViewer", good, 64, true).ack) return false;
  Claim bad = good; bad.port = 5002;
  if (c.gate("ChatFromViewer", bad, 64, true).handle) return false;
  Claim move{"agent-1", "session-1", true, 4242, "127.0.0.1", 5001};
  if (!c.gate("CompleteAgentMovement", move, 40, false).handle)
    return false;
  move.circuitCode = 9999;
  if (c.gate("CompleteAgentMovement", move, 40, false).handle)
    return false;
  return c.accepted == 2 && c.rejected == 2 && c.binds == 1;
}

}  // namespace linkpoint::verifiedpeer
