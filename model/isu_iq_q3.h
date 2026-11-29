// isu_iq_q3 model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module isu_iq, cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/isu_iq_q3_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/isu_iq_q3_ports.h"
#include "gen/isu_iq_q3_views.h"   // named views of the packed ports (tools/port_views.py)
struct isu_iq_q3 {
  using In = isu_iq_q3_In; using Out = isu_iq_q3_Out; using Care = isu_iq_q3_Care; using Out_S = isu_iq_q3_Out_S;
  using In_0 = isu_iq_q3_In_0; using Out_0 = isu_iq_q3_Out_0;
  static constexpr bool kFrameV3 = true;
  struct Q {
      // >>> YOUR REGISTERS: small registers as plain fields (default 0); every array as llmcpp::DArr<Elem, N> (read q.a[i], write d.a.at(i) = v)
      struct Entry {
        uint32_t imm{};
        uint16_t src1{}, src2{};
        uint8_t ftq_idx{}, ftq_offset{}, func3{}, rob_idx{}, op{};
        bool src1_en{}, src2_en{}, rob_flag{};
        uint16_t byp{}, fast_only_byp{};  // Two six-bit lane masks, src1 in the low bits.
        uint8_t spec_ports{};             // L1 wake ports, at T1 or RR according to rr.
      };
      llmcpp::DArr<Entry, isu_iq_q3_v::SIZE> entries;
      uint64_t valid{}, capable{}, wait1{}, wait2{};
      uint64_t bypass{}, spec{}, rr{};
      uint8_t used{}, ready_num{};
      // <<< END OF YOUR REGISTERS
  };
  using D = Q;
  struct Tmp {
      // >>> YOUR PER-CYCLE VALUES: reset every cycle before ph_state; written by a phase, read by later phases / ph_next
      uint64_t wait1{}, wait2{};  // Registered waits plus same-cycle cancellations.
      uint64_t retired{}, free_grants{}, parked_grants{};
      // <<< END OF YOUR PER-CYCLE VALUES
  };
    // >>> YOUR HELPERS: static functions shared by the phases
    template <class TagAt>
    static unsigned matching_ports(unsigned ports, unsigned tag, TagAt tag_at) {
      unsigned hits = 0;
      for (; ports; ports &= ports - 1) {
        const int port = __builtin_ctz(ports);
        if (tag_at(port) == tag) hits |= 1u << port;
      }
      return hits;
    }

    static bool younger(unsigned idx, bool flag, const In& in) {
      return flag == in.flush_rob_flag ? idx > in.flush_rob_idx : idx < in.flush_rob_idx;
    }

    static void write_uop(const Q::Entry& entry, const isu_iq_q3_v::isu_uop_t_w& dst) {
      // The branch queue only stores these fields; the rest of the mux output is zero.
      dst.src1_preg(entry.src1);
      dst.src2_preg(entry.src2);
      dst.src1_en(entry.src1_en);
      dst.src2_en(entry.src2_en);
      dst.ftq_idx(entry.ftq_idx);
      dst.ftq_offset(entry.ftq_offset);
      dst.func3(entry.func3);
      dst.imm(entry.imm);
      dst.rob_idx(entry.rob_idx);
      dst.rob_flag(entry.rob_flag);
      dst.op(entry.op);
    }

    struct SourceWake {
      unsigned byp{}, fast_only{};
      bool waiting{};
    };

    static SourceWake wake_source(const In& in, unsigned tag, bool enabled, bool waiting) {
      using namespace isu_iq_q3_v;
      if (!enabled) return {};
      // The EXU comparators use the low eight bits; the slow scoreboard uses full tags.
      const unsigned low_tag = tag & (PRF_NUM - 1);
      const unsigned fast = matching_ports(in.fast_valid, low_tag,
          [&](int port) { return fast_preg(in.fast_preg, port); });
      const bool still_waiting = waiting && !fast &&
          !(tag < PRF_NUM && (in.woken_slow_int.w[tag >> 6] & (1ull << (tag & 63))));
      if (!tag) return {0, 0, still_waiting};
      const unsigned slow = matching_ports(in.slow_exu_valid, low_tag,
          [&](int port) { return slow_exu_preg<uint64_t>(in.slow_exu_preg, port); });
      const unsigned byp = fast | slow;
      constexpr unsigned mul_lanes = (1u << 0) | (1u << 2);
      return {byp, byp & ~(slow & mul_lanes), still_waiting};
    }
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 5 outputs:
    //   grant_fp_cls1h grant_fp_f1 grant_fpw grant_wb_cls1h ready_num
    // Neither branch port serves a multi-cycle integer or FP writeback class.
    out.grant_fp_cls1h = 0;
    out.grant_fp_f1 = 3;
    out.grant_fpw = 0;
    out.grant_wb_cls1h = 0;
    out.ready_num = q.ready_num;
    // <<< END OF YOUR STATE OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_0(const In_0& in, const Q& q, Tmp& t, Out_0& out) {
    // >>> YOUR PHASE 0 OUTPUTS: write exactly these 6 outputs:
    //   cand_valid grant_spec_mask grant_src1_byp grant_src2_byp grant_uop grant_valid
    //   inputs that become readable at this phase (14):
    //     cancel_preg cancel_valid cls_free fast_cancel_preg_chk fast_cancel_raw fast_cancel_valid_chk flush_all
    //     flush_br flush_rob_flag flush_rob_idx fp_free1_cls gate_ok issue_block rst_n
    using namespace isu_iq_q3_v;
    t.wait1 = q.wait1;
    t.wait2 = q.wait2;
    t.retired = q.rr;

    if (in.cancel_valid || in.fast_cancel_raw) {
      const auto cancel_tag = [&](int port) { return cancel_preg(in.cancel_preg, port); };
      // Load cancellations compare full tags; fast cancellations use the saved bypass lanes.
      uint64_t affected = in.cancel_valid ? q.valid : q.bypass;
      for (; affected; affected &= affected - 1) {
        const int idx = __builtin_ctzll(affected);
        const uint64_t slot = 1ull << idx;
        const auto& entry = q.entries[idx];
        const unsigned canceled_byp = (q.bypass & slot)
            ? entry.fast_only_byp & (in.fast_cancel_raw | (in.fast_cancel_raw << ALU_NUM)) : 0;
        if (entry.src1_en && ((canceled_byp & 63) || matching_ports(in.cancel_valid, entry.src1, cancel_tag)))
          t.wait1 |= slot;
        if (entry.src2_en && ((canceled_byp >> ALU_NUM) || matching_ports(in.cancel_valid, entry.src2, cancel_tag)))
          t.wait2 |= slot;
        if ((q.rr & slot) && (entry.spec_ports & in.cancel_valid)) t.retired &= ~slot;
      }
    }

    out.cand_valid = 0;
    out.grant_valid = 0;
    out.grant_uop = {};
    out.grant_src1_byp = 0;
    out.grant_src2_byp = 0;
    out.grant_spec_mask = 0;

    // Both ports have the same capability and take the lowest remaining slot.
    // Gate and issue block suppress consumption, not selection or the mux payload.
    uint64_t ready = q.valid & q.capable & ~(q.rr | t.wait1 | t.wait2);
    for (int port = 0; port < NP && ready; ++port, ready &= ready - 1) {
      const int idx = __builtin_ctzll(ready);
      const uint64_t slot = 1ull << idx;
      const auto& entry = q.entries[idx];
      write_uop(entry, grant_uop_w(out.grant_uop, port));
      const int packed_lane = NP - 1 - port;
      if (q.bypass & slot) {
        out.grant_src1_byp |= (entry.byp & 63) << (packed_lane * ALU_NUM);
        out.grant_src2_byp |= (entry.byp >> ALU_NUM) << (packed_lane * ALU_NUM);
      }
      const unsigned spec_ports = (q.spec & slot) ? entry.spec_ports : 0;
      out.grant_spec_mask |= spec_ports << (packed_lane * LSU_LDU_COUNT);
      if (in.issue_block) continue;
      out.cand_valid |= 1u << port;
      if (!(in.gate_ok & (1u << port))) continue;
      out.grant_valid |= 1u << port;
      if (spec_ports) t.parked_grants |= slot;
      else t.free_grants |= slot;
    }
    // <<< END OF YOUR PHASE 0 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_next(const In& in, const Q& q, const Tmp& t, D& d) {
    // >>> YOUR NEXT STATE: d == q on entry; write only the registers that change (arrays: d.a.at(i) = v); read q, not d
    using namespace isu_iq_q3_v;
    if (!in.rst_n || in.flush_all) {
      d.valid = d.wait1 = d.wait2 = d.bypass = d.spec = d.rr = 0;
      d.used = 0;
      d.ready_num = DW;
      return;
    }

    uint64_t survivors = q.valid & ~t.retired;
    if (in.flush_br) {
      for (uint64_t scan = survivors; scan; scan &= scan - 1) {
        const int idx = __builtin_ctzll(scan);
        const auto& entry = q.entries[idx];
        if (younger(entry.rob_idx, entry.rob_flag, in)) survivors &= ~(1ull << idx);
      }
      // Branch recovery counts the surviving old slots, independent of the enqueue/issue counts.
      d.used = __builtin_popcountll(survivors);
    } else {
      d.used = (q.used + __builtin_popcount(in.enq_valid) -
                __builtin_popcountll(t.retired | t.free_grants)) & ((1u << CW) - 1);
    }
    const unsigned free_count = (SIZE - d.used) & ((1u << CW) - 1);
    d.ready_num = free_count < DW ? free_count : DW;

    d.valid = survivors & ~t.free_grants;
    d.rr = d.valid & t.parked_grants;
    d.spec = d.rr;  // Parked slots keep their speculation mask, now at RR rather than T1.
    d.bypass = d.wait1 = d.wait2 = 0;
    const auto l1_tag = [&](int port) { return lsu_l1_wake_preg(in.lsu_l1_wake_preg, port); };
    const auto l1_hits = [&](unsigned tag) { return matching_ports(in.lsu_l1_wake_valid, tag, l1_tag); };

    // With no pending dependency a slot cannot pick up a new bypass or T1 mask.
    for (uint64_t pending = d.valid & (t.wait1 | t.wait2); pending; pending &= pending - 1) {
      const int idx = __builtin_ctzll(pending);
      const uint64_t slot = 1ull << idx;
      const auto& entry = q.entries[idx];
      const bool wait1 = slot & t.wait1;
      const bool wait2 = slot & t.wait2;
      const auto src1 = wake_source(in, entry.src1, wait1, wait1);
      const auto src2 = wake_source(in, entry.src2, wait2, wait2);
      if (src1.waiting) d.wait1 |= slot;
      if (src2.waiting) d.wait2 |= slot;
      if (src1.byp || src2.byp) {
        auto& next = d.entries.at(idx);
        next.byp = src1.byp | (src2.byp << ALU_NUM);
        next.fast_only_byp = src1.fast_only | (src2.fast_only << ALU_NUM);
        d.bypass |= slot;
      }
      const unsigned spec_ports = (wait1 && entry.src1_en ? l1_hits(entry.src1) : 0) |
                                  (wait2 && entry.src2_en ? l1_hits(entry.src2) : 0);
      if (spec_ports) {
        d.entries.at(idx).spec_ports = spec_ports;
        d.spec |= slot;
      }
    }

    // Enqueues take the lowest slots free *before* this edge, even when issue frees others.
    uint64_t free_slots = ~q.valid;
    for (unsigned lanes = in.enq_valid; lanes && free_slots; lanes &= lanes - 1, free_slots &= free_slots - 1) {
      const int lane = __builtin_ctz(lanes);
      const int idx = __builtin_ctzll(free_slots);
      const uint64_t slot = 1ull << idx;
      const auto request = enq(in.enq, lane);
      const auto uop = request.uop();
      if (in.flush_br && younger(uop.rob_idx(), uop.rob_flag(), in)) continue;

      auto& entry = d.entries.at(idx);
      entry.src1 = uop.src1_preg();
      entry.src2 = uop.src2_preg();
      entry.src1_en = uop.src1_en();
      entry.src2_en = uop.src2_en();
      entry.ftq_idx = uop.ftq_idx();
      entry.ftq_offset = uop.ftq_offset();
      entry.func3 = uop.func3();
      entry.rob_idx = uop.rob_idx();
      entry.rob_flag = uop.rob_flag();
      entry.op = uop.op();
      constexpr uint32_t imm_sign = 1u << (IMM_W_Q - 1);
      const uint32_t imm = uop.imm() & ((1u << IMM_W_Q) - 1);
      entry.imm = (imm ^ imm_sign) - imm_sign;
      d.valid |= slot;
      if ((1u << entry.op) & QCAP) d.capable |= slot;
      else d.capable &= ~slot;

      const auto src1 = wake_source(in, entry.src1, entry.src1_en, request.src1_busy());
      const auto src2 = wake_source(in, entry.src2, entry.src2_en, request.src2_busy());
      if (src1.waiting) d.wait1 |= slot;
      if (src2.waiting) d.wait2 |= slot;
      if (src1.byp || src2.byp) {
        entry.byp = src1.byp | (src2.byp << ALU_NUM);
        entry.fast_only_byp = src1.fast_only | (src2.fast_only << ALU_NUM);
        d.bypass |= slot;
      }
      const unsigned spec_ports = (entry.src1_en ? l1_hits(entry.src1) : 0) |
                                  (entry.src2_en ? l1_hits(entry.src2) : 0);
      if (spec_ports) {
        entry.spec_ports = spec_ports;
        d.spec |= slot;
      }
    }
    // <<< END OF YOUR NEXT STATE
  }
  // one cycle as the composed tile runs it (the unit check uses this): in/out/q/d/t are the members below
  In in; Out out; Q q, d; Tmp t;
  void cycle() {
    t = Tmp{}; ph_state(q, t, out);
    ph_0(in, q, t, out);
    { llmcpp::DArrSync s_; d = q; }
    ph_next(in, q, t, d);
  }
  void seq() { llmcpp::DArrSync s_; q = d; }
  // >>> OPTIONAL care rule: payload outputs compared only while their valid is set (never valids/readies/control)
  // static void care(const Out& ref, Care& c) { if (!ref.x_valid) c.x_bits_y = false; }
  // <<< END OF OPTIONAL care rule
};
static_assert(std::is_same_v<isu_iq_q3::In, isu_iq_q3_In> && std::is_same_v<isu_iq_q3::Out, isu_iq_q3_Out> && isu_iq_q3::kFrameV3, "isu_iq_q3: the generated frame was changed");
