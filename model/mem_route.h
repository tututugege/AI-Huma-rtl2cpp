// mem_route model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module mem_route, cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/mem_route_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/mem_route_ports.h"
#include "gen/mem_route_views.h"   // named views of the packed ports (tools/port_views.py)
struct mem_route {
  using In = mem_route_In; using Out = mem_route_Out; using Care = mem_route_Care; using Out_S = mem_route_Out_S;
  using In_0 = mem_route_In_0; using Out_0 = mem_route_Out_0;
  using In_1 = mem_route_In_1; using Out_1 = mem_route_Out_1;
  using In_2 = mem_route_In_2; using Out_2 = mem_route_Out_2;
  static constexpr bool kFrameV3 = true;
  struct Q {
      // >>> YOUR REGISTERS: small registers as plain fields (default 0); every array as llmcpp::DArr<Elem, N> (read q.a[i], write d.a.at(i) = v)
      uint32_t displaced_lsu_id{};
      uint8_t issued_owner = mem_route_v::route_owner_e::OWN_NONE;
      uint8_t issued_id{};
      uint8_t next_id{};
      bool issued_high_word{};
      bool ptw_waiting_for_fill{};
      bool displaced_lsu_valid{};
      // <<< END OF YOUR REGISTERS
  };
  using D = Q;
  struct Tmp {
      // >>> YOUR PER-CYCLE VALUES: reset every cycle before ph_state; written by a phase, read by later phases / ph_next
      bool matched_response{};
      bool walk_eligible{};
      bool ptw_waiting_for_fill{};
      uint8_t granted_owner = mem_route_v::route_owner_e::OWN_NONE;
      bool route_high_word{};
      uint32_t displaced_lsu_id{};
      // <<< END OF YOUR PER-CYCLE VALUES
  };
    // >>> YOUR HELPERS: static functions shared by the phases
    static constexpr unsigned kSharedPort = mem_route_v::P3;
    static constexpr uint32_t kRouteTag = 1u << mem_route_v::LD_ID_W;
    static constexpr unsigned kRouteIdMask = (1u << mem_route_v::RT_ID_W) - 1;
    // Packed arrays place the shared (last) port in the least significant lane.
    static constexpr unsigned kSharedLane = mem_route_v::NLD - 1 - kSharedPort;
    static constexpr unsigned kSharedValidBit = 1u << kSharedLane;
    static constexpr unsigned kSharedReplayShift = 2 * kSharedLane;
    static constexpr unsigned kReplayMask = 0b11;
    static constexpr unsigned kSharedReplayMask = kReplayMask << kSharedReplayShift;
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 2 outputs:
    //   ptw_event_req_id ptw_grant_req_id
    out.ptw_event_req_id = q.issued_id;
    out.ptw_grant_req_id = q.next_id;
    // <<< END OF YOUR STATE OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_0(const In_0& in, const Q& q, Tmp& t, Out_0& out) {
    // >>> YOUR PHASE 0 OUTPUTS: write exactly these 2 outputs:
    //   lsu_resp_load_req_id lsu_resp_load_valid
    //   inputs that become readable at this phase (7):
    //     cpu_en dcache_resp_load_req_id dcache_resp_load_valid dcache_resp_store_req_id dcache_resp_store_valid
    //     ptw_walk_req_valid rst_n
    using namespace mem_route_v;
    using namespace route_owner_e;
    t.walk_eligible = in.ptw_walk_req_valid && q.issued_owner != OWN_WALK;

    // Hide tagged responses on every port, even if no request matches the tag.
    const auto& response_ids = in.dcache_resp_load_req_id;
    unsigned route_lanes = 0;
    for (unsigned port = 0; port < NLD; ++port) {
      const bool tagged = dcache_resp_load_req_id(response_ids, port) & kRouteTag;
      route_lanes = (route_lanes << 1) | tagged;
    }
    const auto shared_id = dcache_resp_load_req_id(response_ids, kSharedPort);
    t.matched_response = q.issued_owner != OWN_NONE && (shared_id & kRouteTag)
                      && (shared_id & kRouteIdMask) == q.issued_id
                      && (in.dcache_resp_load_valid & kSharedValidBit);
    out.lsu_resp_load_req_id = response_ids;
    out.lsu_resp_load_valid = in.dcache_resp_load_valid & ~route_lanes;
    if (t.matched_response) {
      lsu_resp_load_req_id_set(out.lsu_resp_load_req_id, kSharedPort, q.displaced_lsu_id);
      if (q.displaced_lsu_valid) out.lsu_resp_load_valid |= kSharedValidBit;
    }
    // <<< END OF YOUR PHASE 0 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_1(const In_1& in, const Q& q, Tmp& t, Out_1& out) {
    // >>> YOUR PHASE 1 OUTPUTS: write exactly these 9 outputs:
    //   icache_resp_data icache_resp_miss icache_resp_retry icache_resp_valid lsu_resp_load_data
    //   lsu_resp_load_replay ptw_event_data ptw_event_valid ptw_wakeup_walk
    //   inputs that become readable at this phase (9):
    //     dcache_resp_load3_retry dcache_resp_load_data dcache_resp_load_replay dcache_resp_mshr_fill
    //     dcache_resp_mshr_fill_line dcache_resp_store_replay lsu_req_load_pc lsu_req_load_req_id lsu_req_load_va
    using namespace mem_route_v;
    using namespace route_owner_e;
    const auto shared_data = dcache_resp_load_data(in.dcache_resp_load_data, kSharedPort);
    const auto replay = (in.dcache_resp_load_replay >> kSharedReplayShift) & kReplayMask;
    const bool hit = t.matched_response && replay == REPLAY_HIT;
    const bool conflict = t.matched_response && replay == REPLAY_CONFLICT;
    const bool needs_fill = t.matched_response
                         && (replay == REPLAY_MSHR_HIT || replay == REPLAY_MSHR_FULL);
    const bool icache_response = t.matched_response && q.issued_owner == OWN_ICACHE;
    const bool walk_response = t.matched_response && q.issued_owner == OWN_WALK;
    const bool fill = in.dcache_resp_mshr_fill;

    out.lsu_resp_load_data = in.dcache_resp_load_data;
    out.lsu_resp_load_replay = in.dcache_resp_load_replay;
    if (t.matched_response) {
      // The displaced LSU load sees a conflict instead of the route payload.
      lsu_resp_load_data_set(out.lsu_resp_load_data, kSharedPort, 0);
      out.lsu_resp_load_replay = (out.lsu_resp_load_replay & ~kSharedReplayMask)
                               | (REPLAY_CONFLICT << kSharedReplayShift);
    }
    out.icache_resp_valid = icache_response;
    out.icache_resp_retry = icache_response && conflict && in.dcache_resp_load3_retry;
    out.icache_resp_miss = icache_response && (needs_fill || (conflict && !in.dcache_resp_load3_retry));
    out.icache_resp_data = icache_response && hit ? shared_data >> (q.issued_high_word ? 32 : 0) : 0;

    out.ptw_event_valid = walk_response && hit;
    out.ptw_event_data = shared_data;
    out.ptw_wakeup_walk = (walk_response && conflict)
                       || (fill && (q.ptw_waiting_for_fill || (walk_response && needs_fill)));
    // Any fill clears the wait. An I-cache MSHR response also replaces it.
    t.ptw_waiting_for_fill = !fill && (needs_fill ? walk_response : q.ptw_waiting_for_fill);
    // <<< END OF YOUR PHASE 1 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_2(const In_2& in, const Q& q, Tmp& t, Out_2& out) {
    // >>> YOUR PHASE 2 OUTPUTS: write exactly these 8 outputs:
    //   dcache_req_icache_probe dcache_req_load_addr dcache_req_load_pc dcache_req_load_replay
    //   dcache_req_load_req_id dcache_req_load_va dcache_req_load_valid ptw_grant_valid
    //   inputs that become readable at this phase (12):
    //     icache_req_addr icache_req_valid lsu_req_load_addr lsu_req_load_replay lsu_req_load_valid
    //     lsu_req_store_addr lsu_req_store_data lsu_req_store_l2 lsu_req_store_req_id lsu_req_store_strb
    //     lsu_req_store_valid ptw_walk_req_addr
    using namespace mem_route_v;
    using namespace route_owner_e;
    // I-cache has priority, but neither client can issue in consecutive CPU ticks.
    const bool probe = in.icache_req_valid && q.issued_owner != OWN_ICACHE;
    const bool walk = !probe && t.walk_eligible;
    t.granted_owner = probe ? OWN_ICACHE : walk ? OWN_WALK : OWN_NONE;
    out.dcache_req_icache_probe = probe;
    out.ptw_grant_valid = walk;

    out.dcache_req_load_valid = in.lsu_req_load_valid;
    out.dcache_req_load_addr = in.lsu_req_load_addr;
    out.dcache_req_load_replay = in.lsu_req_load_replay;
    out.dcache_req_load_pc = in.lsu_req_load_pc;
    out.dcache_req_load_va = in.lsu_req_load_va;

    // Widen each packed LSU ID separately to leave room for its route tag.
    const auto& lsu_ids = in.lsu_req_load_req_id;
    out.dcache_req_load_req_id = 0;
    for (unsigned port = 0; port < kSharedPort; ++port) {
      dcache_req_load_req_id_set(out.dcache_req_load_req_id, port, lsu_req_load_req_id(lsu_ids, port));
    }
    t.displaced_lsu_id = lsu_req_load_req_id(lsu_ids, kSharedPort);
    if (probe || walk) {
      const uint32_t addr = probe ? in.icache_req_addr : in.ptw_walk_req_addr;
      t.route_high_word = (addr >> 2) & 1u;
      out.dcache_req_load_valid |= kSharedValidBit;
      dcache_req_load_addr_set(out.dcache_req_load_addr, kSharedPort, addr);
      dcache_req_load_req_id_set(out.dcache_req_load_req_id, kSharedPort, kRouteTag | q.next_id);
      out.dcache_req_load_replay &= ~kSharedValidBit;
      dcache_req_load_pc_set(out.dcache_req_load_pc, kSharedPort, 0);
      dcache_req_load_va_set(out.dcache_req_load_va, kSharedPort, 0);
    } else {
      dcache_req_load_req_id_set(out.dcache_req_load_req_id, kSharedPort, t.displaced_lsu_id);
    }
    // <<< END OF YOUR PHASE 2 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_next(const In& in, const Q& q, const Tmp& t, D& d) {
    // >>> YOUR NEXT STATE: d == q on entry; write only the registers that change (arrays: d.a.at(i) = v); read q, not d
    if (!in.rst_n) {
      d = {};
      return;
    }
    if (!in.cpu_en) return;

    d.issued_owner = t.granted_owner;
    d.ptw_waiting_for_fill = t.ptw_waiting_for_fill;
    if (t.granted_owner != mem_route_v::route_owner_e::OWN_NONE) {
      d.issued_id = q.next_id;
      d.next_id = (q.next_id + 1) & kRouteIdMask;
      d.issued_high_word = t.route_high_word;
      d.displaced_lsu_valid = in.lsu_req_load_valid & kSharedValidBit;
      d.displaced_lsu_id = t.displaced_lsu_id;
    }
    // <<< END OF YOUR NEXT STATE
  }
  // one cycle as the composed tile runs it (the unit check uses this): in/out/q/d/t are the members below
  In in; Out out; Q q, d; Tmp t;
  void cycle() {
    t = Tmp{}; ph_state(q, t, out);
    ph_0(in, q, t, out);
    ph_1(in, q, t, out);
    ph_2(in, q, t, out);
    { llmcpp::DArrSync s_; d = q; }
    ph_next(in, q, t, d);
  }
  void seq() { llmcpp::DArrSync s_; q = d; }
  // >>> OPTIONAL care rule: payload outputs compared only while their valid is set (never valids/readies/control)
  // static void care(const Out& ref, Care& c) { if (!ref.x_valid) c.x_bits_y = false; }
  // <<< END OF OPTIONAL care rule
};
static_assert(std::is_same_v<mem_route::In, mem_route_In> && std::is_same_v<mem_route::Out, mem_route_Out> && mem_route::kFrameV3, "mem_route: the generated frame was changed");
