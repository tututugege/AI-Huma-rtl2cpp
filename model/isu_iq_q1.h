// isu_iq_q1 model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module isu_iq, cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/isu_iq_q1_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/isu_iq_q1_ports.h"
#include "gen/isu_iq_q1_views.h"   // named views of the packed ports (tools/port_views.py)
struct isu_iq_q1 {
  using In = isu_iq_q1_In; using Out = isu_iq_q1_Out; using Care = isu_iq_q1_Care; using Out_S = isu_iq_q1_Out_S;
  using In_0 = isu_iq_q1_In_0; using Out_0 = isu_iq_q1_Out_0;
  static constexpr bool kFrameV3 = true;
  struct Q {
      // >>> YOUR REGISTERS: small registers as plain fields (default 0); every array as llmcpp::DArr<Elem, N> (read q.a[i], write d.a.at(i) = v)
    static constexpr int kSlots = isu_iq_q1_v::SIZE;
    struct Entry {
      llmcpp::BV<isu_iq_q1_v::UW> uop;
      uint8_t bypass{}, slow_mul{}, spec_t1{}, spec_rr{};
    };
    llmcpp::DArr<Entry, kSlots> entries;
    llmcpp::DArr<uint64_t, kSlots> older;
    uint64_t valid{}, loads{}, stores{}, waiting{}, parked{}, transient{};
    uint8_t used{}, ready_num{};
      // <<< END OF YOUR REGISTERS
  };
  using D = Q;
  struct Tmp {
      // >>> YOUR PER-CYCLE VALUES: reset every cycle before ph_state; written by a phase, read by later phases / ph_next
    uint64_t waiting{}, issued{}, park{};
      // <<< END OF YOUR PER-CYCLE VALUES
  };
    // >>> YOUR HELPERS: static functions shared by the phases
  using Uop = isu_iq_q1_v::isu_uop_t;
  using UopWriter = isu_iq_q1_v::isu_uop_t_w;
  static constexpr int kLanes = isu_iq_q1_v::DW;
  static constexpr int kPorts = isu_iq_q1_v::NP;
  static constexpr int kLoadPorts = isu_iq_q1_v::LSU_LDU_COUNT;
  static constexpr int kSharedPorts = isu_iq_q1_v::LSU_AGU_SHARED;
  static constexpr int kLoadOnly = kLoadPorts - kSharedPorts;
  static constexpr int kStoreOnly = isu_iq_q1_v::LSU_STA_COUNT - kSharedPorts;
  static constexpr int kIntTagBits = isu_iq_q1_v::INT_W;
  static constexpr int kTagBits = isu_iq_q1_v::PRF_IDX_WIDTH;
  static constexpr unsigned kMulPorts = (1u << 0) | (1u << 2);

  static uint64_t first(uint64_t mask) { return mask & -mask; }

  static uint64_t oldest(const Q& q, uint64_t candidates) {
    // Each step discards the current slot and all younger slots.
    while (candidates) {
      const int i = __builtin_ctzll(candidates);
      const uint64_t earlier = candidates & q.older[i];
      if (!earlier) return 1ull << i;
      candidates = earlier;
    }
    return 0;
  }

  template<int Count, int TagBits>
  static unsigned matching_ports(unsigned valid, uint64_t tags, unsigned preg) {
    // Tag arrays pack lane 0 at the MSB, while valid bit 0 names lane 0.
    constexpr unsigned tag_mask = (1u << TagBits) - 1;
    unsigned matches = 0;
    for (; valid; valid &= valid - 1) {
      const int lane = __builtin_ctz(valid);
      if (((tags >> ((Count - 1 - lane) * TagBits)) & tag_mask) == preg)
        matches |= 1u << lane;
    }
    return matches;
  }

  static bool cancelled(const In_0& in, const Q::Entry& e, const Uop& uop) {
    using namespace isu_iq_q1_v;
    return uop.src1_en() &&
           ((e.bypass & ~e.slow_mul & in.fast_cancel_raw) ||
            matching_ports<CANCEL_N, kTagBits>(in.cancel_valid, in.cancel_preg, uop.src1_preg()));
  }

  static bool killed(const In& in, const Uop& uop) {
    if (!in.flush_br) return false;
    return uop.rob_flag() == in.flush_rob_flag ? uop.rob_idx() > in.flush_rob_idx
                                              : uop.rob_idx() < in.flush_rob_idx;
  }

  static bool slow_ready(const In& in, unsigned preg) {
    return preg < isu_iq_q1_v::PRF_NUM && in.woken_slow_int.bit(preg);
  }

  static void copy_uop(const UopWriter& to, const Uop& from) {
    using namespace isu_iq_q1_v;
    for (unsigned offset = 0; offset < UW; offset += 64) {
      const unsigned bits = UW - offset < 64 ? UW - offset : 64;
      pv_put(to.w, to.o + offset, bits, pv_get(from.w, from.o + offset, bits));
    }
  }

  static void store_uop(Q::Entry& e, const Uop& from) {
    const UopWriter to{e.uop.w, 0};
    copy_uop(to, from);
    // The memory IQ stores neither the data operand nor fetch/CSR metadata.
    to.src2_preg(0);
    to.src3_preg(0);
    to.src2_en(0);
    to.src3_en(0);
    to.ftq_idx(0);
    to.ftq_offset(0);
    to.csr_idx(0);
    to.src1_is_pc(0);
    to.src2_is_imm(0);
    to.is_word(0);
    constexpr unsigned imm_bits = isu_iq_q1_v::IMM_W_Q;
    constexpr unsigned sign = 1u << (imm_bits - 1);
    const unsigned imm = from.imm() & ((1u << imm_bits) - 1);
    to.imm((imm ^ sign) - sign);
  }
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 5 outputs:
    //   grant_fp_cls1h grant_fp_f1 grant_fpw grant_wb_cls1h ready_num
    out.ready_num = q.ready_num;
    // No AGU port serves an FP arithmetic or multiply completion class.
    out.grant_fp_f1 = (1u << kPorts) - 1;
    out.grant_fp_cls1h = 0;
    out.grant_fpw = 0;
    out.grant_wb_cls1h = 0;
    // <<< END OF YOUR STATE OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_0(const In_0& in, const Q& q, Tmp& t, Out_0& out) {
    // >>> YOUR PHASE 0 OUTPUTS: write exactly these 6 outputs:
    //   cand_valid grant_spec_mask grant_src1_byp grant_src2_byp grant_uop grant_valid
    //   inputs that become readable at this phase (14):
    //     cancel_preg cancel_valid cls_free fast_cancel_preg_chk fast_cancel_raw fast_cancel_valid_chk flush_all
    //     flush_br flush_rob_flag flush_rob_idx fp_free1_cls gate_ok issue_block rst_n
    using namespace isu_iq_q1_v;
    t.waiting = q.waiting;
    if (in.cancel_valid || in.fast_cancel_raw) {
      for (uint64_t slots = q.valid & ~q.waiting; slots; slots &= slots - 1) {
        const int i = __builtin_ctzll(slots);
        const auto& e = q.entries[i];
        if (cancelled(in, e, {e.uop.w, 0})) t.waiting |= 1ull << i;
      }
    }

    out.cand_valid = 0;
    out.grant_valid = 0;
    out.grant_uop = {};
    out.grant_src1_byp = 0;
    out.grant_src2_byp = 0;
    out.grant_spec_mask = 0;
    const uint64_t ready = q.valid & ~(t.waiting | q.parked);
    if (!ready) return;

    uint64_t loads = ready & q.loads;
    uint64_t stores = ready & q.stores;
    uint64_t pick[kPorts]{};
    pick[0] = oldest(q, loads);
    loads &= ~pick[0];
    for (int p = 1; p < kLoadPorts; ++p) {
      pick[p] = first(loads);
      loads &= loads - 1;
    }
    // Shared ports prefer loads. Stores use the dedicated port first,
    // then the shared ports in reverse order, even if a load takes that port.
    pick[kLoadPorts] = oldest(q, stores);
    stores &= ~pick[kLoadPorts];
    for (int p = kLoadOnly + kSharedPorts - 1; p >= kLoadOnly; --p) {
      if (!pick[p]) pick[p] = first(stores);
      stores &= stores - 1;
    }

    unsigned selected = 0;
    const unsigned enabled = in.issue_block ? 0 : in.gate_ok;
    for (int p = 0; p < kPorts; ++p) {
      if (!pick[p]) continue;
      const auto& e = q.entries[__builtin_ctzll(pick[p])];
      selected |= 1u << p;
      copy_uop(grant_uop_w(out.grant_uop, p), {e.uop.w, 0});
      out.grant_src1_byp |= uint32_t{e.bypass} << ((kPorts - 1 - p) * ALU_NUM);
      out.grant_spec_mask |= uint32_t{e.spec_t1} << ((kPorts - 1 - p) * LSU_LDU_COUNT);
      if (enabled & (1u << p)) {
        t.issued |= pick[p];
        if (e.spec_t1) t.park |= pick[p];
      }
    }
    out.cand_valid = in.issue_block ? 0 : selected;
    out.grant_valid = selected & enabled;
    // <<< END OF YOUR PHASE 0 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_next(const In& in, const Q& q, const Tmp& t, D& d) {
    // >>> YOUR NEXT STATE: d == q on entry; write only the registers that change (arrays: d.a.at(i) = v); read q, not d
    using namespace isu_iq_q1_v;
    if (!in.rst_n || in.flush_all) {
      d.valid = d.loads = d.stores = d.waiting = d.parked = d.transient = 0;
      d.used = 0;
      d.ready_num = kLanes;
      return;
    }

    // A parked issue resolves one cycle later: retire on success, or release
    // the slot back to the scheduler on cancellation.
    uint64_t retired = q.parked;
    if (in.cancel_valid) {
      for (uint64_t slots = q.parked; slots; slots &= slots - 1) {
        const int i = __builtin_ctzll(slots);
        if (q.entries[i].spec_rr & in.cancel_valid) retired &= ~(1ull << i);
      }
    }
    uint64_t survivors = q.valid & ~retired;
    const uint64_t freed = t.issued & ~t.park;
    constexpr unsigned occupancy_mask = (1u << CW) - 1;
    if (in.flush_br) {
      for (uint64_t slots = survivors; slots; slots &= slots - 1) {
        const int i = __builtin_ctzll(slots);
        if (killed(in, {q.entries[i].uop.w, 0})) survivors &= ~(1ull << i);
      }
      // Branch recovery counts the old survivors before this cycle's issues.
      d.used = __builtin_popcountll(survivors);
    } else {
      d.used = (q.used + __builtin_popcount(in.enq_valid) -
                __builtin_popcountll(retired | freed)) & occupancy_mask;
    }
    const unsigned free_count = (Q::kSlots - d.used) & occupancy_mask;
    d.ready_num = free_count < kLanes ? free_count : kLanes;
    survivors &= ~freed;
    d.parked = t.park & survivors;
    d.waiting = t.waiting & survivors;
    d.loads = q.loads & survivors;
    d.stores = q.stores & survivors;
    d.transient = 0;

    // Ready entries need no wake work unless a one-cycle bypass or LSU
    // speculation mask must expire (or be transferred to the parked state).
    for (uint64_t slots = survivors & (t.waiting | q.transient); slots; slots &= slots - 1) {
      const int i = __builtin_ctzll(slots);
      const uint64_t bit = 1ull << i;
      const auto& e = q.entries[i];
      unsigned bypass = 0, slow_mul = 0, spec = 0;
      if (t.waiting & bit) {
        const Uop uop{e.uop.w, 0};
        const unsigned preg = uop.src1_preg();
        const unsigned int_tag = preg & ((1u << kIntTagBits) - 1);
        const unsigned fast = matching_ports<ALU_NUM, kIntTagBits>(in.fast_valid, in.fast_preg, int_tag);
        if (fast || slow_ready(in, preg)) d.waiting &= ~bit;
        if (preg) {
          const unsigned slow = matching_ports<4, kIntTagBits>(in.slow_exu_valid, in.slow_exu_preg, int_tag);
          bypass = fast | slow;
          slow_mul = slow & kMulPorts;
        }
        spec = matching_ports<kLoadPorts, kTagBits>(in.lsu_l1_wake_valid, in.lsu_l1_wake_preg, preg);
      }
      if (d.parked & bit) d.entries.at(i).spec_rr = e.spec_t1;
      if (e.bypass != bypass || e.slow_mul != slow_mul || e.spec_t1 != spec) {
        auto& entry = d.entries.at(i);
        entry.bypass = bypass;
        entry.slow_mul = slow_mul;
        entry.spec_t1 = spec;
      }
      if (bypass || spec) d.transient |= bit;
    }

    // Enqueue allocates against old valid bits, so even a slot freed this
    // cycle is unavailable until the next one.
    uint64_t free = ~q.valid;
    uint64_t added = 0;
    for (unsigned lanes = in.enq_valid; lanes && free; lanes &= lanes - 1, free &= free - 1) {
      const auto enq_lane = enq(in.enq, __builtin_ctz(lanes));
      const auto uop = enq_lane.uop();
      if (killed(in, uop)) continue;
      const int i = __builtin_ctzll(free);
      const uint64_t bit = 1ull << i;
      d.older.at(i) = survivors | added;
      added |= bit;
      if (uop.op() == uop_op_e::UOP_LOAD) d.loads |= bit;
      if (uop.op() == uop_op_e::UOP_STA) d.stores |= bit;

      auto& entry = d.entries.at(i);
      store_uop(entry, uop);
      unsigned bypass = 0, slow_mul = 0, spec = 0;
      if (uop.src1_en()) {
        const unsigned preg = uop.src1_preg();
        const unsigned int_tag = preg & ((1u << kIntTagBits) - 1);
        const unsigned fast = matching_ports<ALU_NUM, kIntTagBits>(in.fast_valid, in.fast_preg, int_tag);
        if (enq_lane.src1_busy() && !fast && !slow_ready(in, preg)) d.waiting |= bit;
        if (preg) {
          const unsigned slow = matching_ports<4, kIntTagBits>(in.slow_exu_valid, in.slow_exu_preg, int_tag);
          bypass = fast | slow;
          slow_mul = slow & kMulPorts;
        }
        spec = matching_ports<kLoadPorts, kTagBits>(in.lsu_l1_wake_valid, in.lsu_l1_wake_preg, preg);
      }
      entry.bypass = bypass;
      entry.slow_mul = slow_mul;
      entry.spec_t1 = spec;
      if (bypass || spec) d.transient |= bit;
    }
    if (added) {
      for (uint64_t slots = survivors; slots; slots &= slots - 1) {
        const int i = __builtin_ctzll(slots);
        if (q.older[i] & added) d.older.at(i) = q.older[i] & ~added;
      }
    }
    d.valid = survivors | added;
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
static_assert(std::is_same_v<isu_iq_q1::In, isu_iq_q1_In> && std::is_same_v<isu_iq_q1::Out, isu_iq_q1_Out> && isu_iq_q1::kFrameV3, "isu_iq_q1: the generated frame was changed");
