// isu_iq_q2 model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module isu_iq, cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/isu_iq_q2_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/isu_iq_q2_ports.h"
#include "gen/isu_iq_q2_views.h"   // named views of the packed ports (tools/port_views.py)
struct isu_iq_q2 {
  using In = isu_iq_q2_In; using Out = isu_iq_q2_Out; using Care = isu_iq_q2_Care; using Out_S = isu_iq_q2_Out_S;
  using In_0 = isu_iq_q2_In_0; using Out_0 = isu_iq_q2_Out_0;
  static constexpr bool kFrameV3 = true;
  struct Q {
      // >>> YOUR REGISTERS: small registers as plain fields (default 0); every array as llmcpp::DArr<Elem, N> (read q.a[i], write d.a.at(i) = v)
      struct Entry {
        llmcpp::BV<isu_iq_q2_v::UW> uop;
        uint8_t byp1{}, byp2{}, mul1{}, mul2{};
        uint8_t spec{}, rr_spec{};
      };
      llmcpp::DArr<Entry, isu_iq_q2_v::SIZE> slots;
      unsigned valid{}, store_data{}, wait1{}, wait2{}, parked{};
      uint8_t used{}, ready_num{};
      // <<< END OF YOUR REGISTERS
  };
  using D = Q;
  struct Tmp {
      // >>> YOUR PER-CYCLE VALUES: reset every cycle before ph_state; written by a phase, read by later phases / ph_next
      unsigned wait1{}, wait2{}, granted{}, grant_free{};
      // <<< END OF YOUR PER-CYCLE VALUES
  };
    // >>> YOUR HELPERS: static functions shared by the phases
    using Uop = isu_iq_q2_v::isu_uop_t;
    static constexpr unsigned kSlotMask = (1u << isu_iq_q2_v::SIZE) - 1;
    static constexpr unsigned kUsedMask = (1u << isu_iq_q2_v::CW) - 1;
    static constexpr unsigned kIntTagMask = (1u << isu_iq_q2_v::INT_W) - 1;
    // Only slow multiplier matches on lanes 0 and 2 suppress fast cancellation.
    static constexpr unsigned kMulLanes = 0b0101;

    static Uop slot_uop(const Q::Entry& entry) {
      return {entry.uop.w, 0};
    }

    static unsigned lowest(unsigned mask) { return mask & -mask; }

    static bool younger(const Uop& uop, unsigned rob_idx, bool rob_flag) {
      return uop.rob_flag() == rob_flag ? uop.rob_idx() > rob_idx : uop.rob_idx() < rob_idx;
    }

    template<class TagAt>
    static unsigned matching_lanes(unsigned valid, unsigned tag, TagAt tag_at) {
      unsigned hits = 0;
      for (unsigned lanes = valid; lanes; lanes &= lanes - 1) {
        const unsigned k = __builtin_ctz(lanes);
        if (tag_at(k) == tag) hits |= 1u << k;
      }
      return hits;
    }

    struct Wake {
      unsigned fast, slow_exu;
      bool slow_map;
      bool ready() const { return slow_map || fast; }
    };

    static Wake wake(const In& in, unsigned tag, bool mixed_domain) {
      namespace v = isu_iq_q2_v;
      if (mixed_domain && tag >= v::PRF_NUM) {
        const unsigned fp_idx = tag - v::FP_TAG_BASE;
        return {0, 0, fp_idx < v::FP_TAGS && ((in.woken_slow_fp >> fp_idx) & 1) != 0};
      }
      const unsigned int_tag = tag & kIntTagMask;
      const uint64_t slow_tags = in.slow_exu_preg;
      return {matching_lanes(in.fast_valid, int_tag,
                             [&](unsigned k) { return v::fast_preg(in.fast_preg, k); }),
              matching_lanes(in.slow_exu_valid, int_tag,
                             [&](unsigned k) { return v::slow_exu_preg(slow_tags, k); }),
              tag < v::PRF_NUM && in.woken_slow_int.bit(int_tag)};
    }

    static unsigned load_spec(const In& in, const Uop& uop, bool src1, bool src2) {
      namespace v = isu_iq_q2_v;
      if (!src1 && !src2) return 0;
      unsigned spec = 0;
      for (unsigned lanes = in.lsu_l1_wake_valid; lanes; lanes &= lanes - 1) {
        const unsigned k = __builtin_ctz(lanes);
        const auto tag = v::lsu_l1_wake_preg(in.lsu_l1_wake_preg, k);
        if ((src1 && tag == uop.src1_preg()) || (src2 && tag == uop.src2_preg()))
          spec |= 1u << k;
      }
      return spec;
    }

    // The store-data queue retains only these fields in its payload RAM.
    static void store_uop(Q::Entry& entry, const Uop& uop) {
      entry.uop = {};
      const isu_iq_q2_v::isu_uop_t_w dst{entry.uop.w, 0};
      dst.src1_preg(uop.src1_preg());
      dst.src2_preg(uop.src2_preg());
      dst.is_atomic(uop.is_atomic());
      dst.src1_en(uop.src1_en());
      dst.src2_en(uop.src2_en());
      dst.dest_fp(uop.dest_fp());
      dst.src1_fp(uop.src1_fp());
      dst.src2_fp(uop.src2_fp());
      dst.func3(uop.func3());
      dst.func7(uop.func7());
      dst.rob_idx(uop.rob_idx());
      dst.stq_idx(uop.stq_idx());
      dst.stq_flag(uop.stq_flag());
      dst.rob_flag(uop.rob_flag());
      dst.op(uop.op());
    }

    static void update_bypass(Q::Entry& dst, unsigned first, unsigned second,
                              unsigned mul1, unsigned mul2) {
      dst.byp1 = first;
      dst.byp2 = second;
      dst.mul1 = mul1;
      dst.mul2 = mul2;
    }
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 5 outputs:
    //   grant_fp_cls1h grant_fp_f1 grant_fpw grant_wb_cls1h ready_num
    // No store-data port reserves a multiply or FP writeback class.
    out.grant_fp_cls1h = 0;
    out.grant_fp_f1 = (1u << isu_iq_q2_v::NP) - 1;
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
    namespace v = isu_iq_q2_v;
    t.wait1 = q.wait1;
    t.wait2 = q.wait2;
    if (in.cancel_valid || in.fast_cancel_raw) {
      const auto cancelled = [&](unsigned tag) {
        return matching_lanes(in.cancel_valid, tag,
                              [&](unsigned k) { return v::cancel_preg(in.cancel_preg, k); });
      };
      for (unsigned slots = q.valid & ~(q.wait1 & q.wait2); slots; slots &= slots - 1) {
        const unsigned i = __builtin_ctz(slots);
        const unsigned bit = 1u << i;
        const auto& entry = q.slots[i];
        const auto uop = slot_uop(entry);
        if (!(q.wait1 & bit) && uop.src1_en() &&
            ((entry.byp1 & ~entry.mul1 & in.fast_cancel_raw) || cancelled(uop.src1_preg())))
          t.wait1 |= bit;
        if (!(q.wait2 & bit) && uop.src2_en() &&
            ((entry.byp2 & ~entry.mul2 & in.fast_cancel_raw) || cancelled(uop.src2_preg())))
          t.wait2 |= bit;
      }
    }

    out.cand_valid = 0;
    out.grant_valid = 0;
    out.grant_uop = {};
    out.grant_src1_byp = 0;
    out.grant_src2_byp = 0;
    out.grant_spec_mask = 0;

    unsigned candidates = q.valid & q.store_data & ~(q.parked | t.wait1 | t.wait2);
    for (unsigned p = 0; p < v::NP && candidates; ++p) {
      const unsigned i = __builtin_ctz(candidates);
      const unsigned bit = 1u << i;
      candidates &= candidates - 1;
      const auto& entry = q.slots[i];
      const auto dst = v::grant_uop_w(out.grant_uop, p);
      v::pv_put(dst.w, dst.o, 64, entry.uop.w[0]);
      v::pv_put(dst.w, dst.o + 64, 64, entry.uop.w[1]);
      v::pv_put(dst.w, dst.o + 128, v::UW - 128, entry.uop.w[2]);
      out.grant_src1_byp |= entry.byp1 << ((v::NP - 1 - p) * v::ALU_NUM);
      out.grant_src2_byp |= entry.byp2 << ((v::NP - 1 - p) * v::ALU_NUM);
      out.grant_spec_mask |= entry.spec << ((v::NP - 1 - p) * v::LSU_LDU_COUNT);

      // Gate the grant, not the selection or its payload.
      if (!in.issue_block) {
        out.cand_valid |= 1u << p;
        if (in.gate_ok & (1u << p)) {
          out.grant_valid |= 1u << p;
          t.granted |= bit;
          if (!entry.spec) t.grant_free |= bit;
        }
      }
    }
    // <<< END OF YOUR PHASE 0 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_next(const In& in, const Q& q, const Tmp& t, D& d) {
    // >>> YOUR NEXT STATE: d == q on entry; write only the registers that change (arrays: d.a.at(i) = v); read q, not d
    namespace v = isu_iq_q2_v;
    if (!in.rst_n || in.flush_all) {
      d.valid = d.store_data = d.wait1 = d.wait2 = d.parked = 0;
      d.used = 0;
      d.ready_num = v::DW;
      return;
    }

    unsigned rr_retired = 0;
    for (unsigned slots = q.parked; slots; slots &= slots - 1) {
      const unsigned i = __builtin_ctz(slots);
      if (!(q.slots[i].rr_spec & in.cancel_valid)) rr_retired |= 1u << i;
    }
    unsigned survivors = q.valid & ~rr_retired;
    if (in.flush_br) {
      for (unsigned slots = survivors; slots; slots &= slots - 1) {
        const unsigned i = __builtin_ctz(slots);
        if (younger(slot_uop(q.slots[i]), in.flush_rob_idx, in.flush_rob_flag))
          survivors &= ~(1u << i);
      }
    }

    // The registered free count uses dispatch requests, not successful writes.
    // On a branch flush it counts the surviving old entries before issue clears.
    unsigned used = __builtin_popcount(survivors);
    if (!in.flush_br) {
      used = (q.used + __builtin_popcount(in.enq_valid) - __builtin_popcount(rr_retired)
              - __builtin_popcount(t.grant_free)) & kUsedMask;
    }
    d.used = used;
    const unsigned free_count = (v::SIZE - used) & kUsedMask;
    d.ready_num = free_count < v::DW ? free_count : v::DW;

    d.valid = survivors & ~t.grant_free;
    d.parked = d.valid & t.granted;
    d.wait1 = t.wait1 & d.valid;
    d.wait2 = t.wait2 & d.valid;
    for (unsigned slots = d.valid; slots; slots &= slots - 1) {
      const unsigned i = __builtin_ctz(slots);
      const unsigned bit = 1u << i;
      const auto& entry = q.slots[i];
      const auto uop = slot_uop(entry);
      const bool wait1 = t.wait1 & bit;
      const bool wait2 = t.wait2 & bit;
      unsigned byp1 = 0, byp2 = 0, mul1 = 0, mul2 = 0;
      if (wait1) {
        const unsigned tag = uop.src1_preg();
        const auto w = wake(in, tag, false);
        if (w.ready()) d.wait1 &= ~bit;
        if (uop.src1_en() && tag) {
          byp1 = w.fast | w.slow_exu;
          mul1 = w.slow_exu & kMulLanes;
        }
      }
      if (wait2) {
        const unsigned tag = uop.src2_preg();
        const auto w = wake(in, tag, true);
        if (w.ready()) d.wait2 &= ~bit;
        if (uop.src2_en() && tag) {
          byp2 = w.fast | w.slow_exu;
          mul2 = w.slow_exu & kMulLanes;
        }
      }
      const bool park = d.parked & bit;
      const unsigned spec = park ? 0 : load_spec(in, uop, wait1 && uop.src1_en(), wait2 && uop.src2_en());
      const unsigned rr_spec = park ? entry.spec : 0;
      if (byp1 != entry.byp1 || byp2 != entry.byp2 || mul1 != entry.mul1 || mul2 != entry.mul2 ||
          spec != entry.spec || rr_spec != entry.rr_spec) {
        auto& dst = d.slots.at(i);
        update_bypass(dst, byp1, byp2, mul1, mul2);
        dst.spec = spec;
        dst.rr_spec = rr_spec;
      }
    }

    // Allocation uses the old valid mask, even when issue or a flush frees slots.
    unsigned free_slots = kSlotMask & ~q.valid;
    for (unsigned req = in.enq_valid; req && free_slots; req &= req - 1) {
      const unsigned lane = __builtin_ctz(req);
      const unsigned i = __builtin_ctz(free_slots);
      const unsigned bit = lowest(free_slots);
      free_slots &= free_slots - 1;
      const auto enq = v::enq(in.enq, lane);
      const auto uop = enq.uop();
      if (in.flush_br && younger(uop, in.flush_rob_idx, in.flush_rob_flag)) continue;

      d.valid |= bit;
      d.store_data &= ~bit;
      if (uop.op() == v::uop_op_e::UOP_STD) d.store_data |= bit;
      auto& dst = d.slots.at(i);
      store_uop(dst, uop);
      const unsigned tag1 = uop.src1_preg(), tag2 = uop.src2_preg();
      const bool src1 = uop.src1_en(), src2 = uop.src2_en();
      const auto w1 = src1 ? wake(in, tag1, false) : Wake{};
      const auto w2 = src2 ? wake(in, tag2, true) : Wake{};
      if (src1 && enq.src1_busy() && !w1.ready()) d.wait1 |= bit;
      if (src2 && enq.src2_busy() && !w2.ready()) d.wait2 |= bit;
      update_bypass(dst, tag1 ? w1.fast | w1.slow_exu : 0, tag2 ? w2.fast | w2.slow_exu : 0,
                    tag1 ? w1.slow_exu & kMulLanes : 0, tag2 ? w2.slow_exu & kMulLanes : 0);
      dst.spec = load_spec(in, uop, src1, src2);
      dst.rr_spec = 0;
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
static_assert(std::is_same_v<isu_iq_q2::In, isu_iq_q2_In> && std::is_same_v<isu_iq_q2::Out, isu_iq_q2_Out> && isu_iq_q2::kFrameV3, "isu_iq_q2: the generated frame was changed");
