// isu_iq_q5 model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module isu_iq, cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/isu_iq_q5_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/isu_iq_q5_ports.h"
#include "gen/isu_iq_q5_views.h"   // named views of the packed ports (tools/port_views.py)
struct isu_iq_q5 {
  using In = isu_iq_q5_In; using Out = isu_iq_q5_Out; using Care = isu_iq_q5_Care; using Out_S = isu_iq_q5_Out_S;
  using In_0 = isu_iq_q5_In_0; using Out_0 = isu_iq_q5_Out_0;
  using In_1 = isu_iq_q5_In_1; using Out_1 = isu_iq_q5_Out_1;
  static constexpr bool kFrameV3 = true;
  struct Q {
      // >>> YOUR REGISTERS: small registers as plain fields (default 0); every array as llmcpp::DArr<Elem, N> (read q.a[i], write d.a.at(i) = v)
    struct Source {
      uint8_t bypass{};
      uint8_t mul_bypass{};  // in bypass-lane positions, not compressed to two bits
    };
    struct Slot {
      llmcpp::BV<138> uop{};
      Source src[2]{};
      uint8_t spec_t1{};
      uint8_t spec_rr{};
    };
    llmcpp::DArr<Slot, 32> slots;
    uint32_t valid{}, waiting[2]{}, parked{};
    uint32_t alu{}, mul{}, i2f{}, needs_pc{};
    uint8_t used{}, ready_num{};
      // <<< END OF YOUR REGISTERS
  };
  using D = Q;
  struct Tmp {
      // >>> YOUR PER-CYCLE VALUES: reset every cycle before ph_state; written by a phase, read by later phases / ph_next
    uint32_t waiting[2]{};  // registered waits plus this cycle's cancels
    uint32_t pick[3]{};
    uint32_t granted{};
    uint8_t candidates{};
      // <<< END OF YOUR PER-CYCLE VALUES
  };
    // >>> YOUR HELPERS: static functions shared by the phases
  static constexpr unsigned kSlots = isu_iq_q5_v::SIZE;
  static constexpr unsigned kDispatch = isu_iq_q5_v::DW;
  static constexpr unsigned kPorts = isu_iq_q5_v::NP;
  static constexpr unsigned kFastLanes = isu_iq_q5_v::ALU_NUM;
  static constexpr unsigned kLoadLanes = isu_iq_q5_v::CANCEL_N;
  static constexpr unsigned kIntTagCount = isu_iq_q5_v::PRF_NUM;
  static constexpr unsigned kUopBits = 138;
  static constexpr unsigned kAluClass = 1u << 0;
  static constexpr unsigned kMulClass = 1u << 1;
  static constexpr unsigned kI2fClass = 1u << 10;
  static constexpr unsigned kMulBypassLanes = (1u << 2) | 1u;

  static bool is_alu(unsigned op) {
    using namespace isu_iq_q5_v::uop_op_e;
    switch (op) {
      case UOP_ADD: case UOP_FENCE: case UOP_ECALL: case UOP_EBREAK:
      case UOP_SFENCE_VMA: case UOP_FENCE_I: case UOP_MRET: case UOP_SRET:
      case UOP_WFI: return true;
      default: return false;
    }
  }

  static uint32_t first(uint32_t bits) { return bits & (0u - bits); }

  static void set_slot_bit(uint32_t& bits, uint32_t slot, bool value) {
    bits = (bits & ~slot) | (value ? slot : 0);
  }

  // Copy the packed uop in word-sized chunks, using the offsets from its views.
  static void copy_uop(isu_iq_q5_v::isu_uop_t_w to, isu_iq_q5_v::isu_uop_t from) {
    using namespace isu_iq_q5_v;
    pv_put(to.w, to.o, 64, pv_get(from.w, from.o, 64));
    pv_put(to.w, to.o + 64, 64, pv_get(from.w, from.o + 64, 64));
    pv_put(to.w, to.o + 128, kUopBits - 128, pv_get(from.w, from.o + 128, kUopBits - 128));
  }

  static void store_uop(llmcpp::BV<138>& dst, isu_iq_q5_v::isu_uop_t src) {
    const isu_iq_q5_v::isu_uop_t_w stored{dst.w, 0};
    copy_uop(stored, src);
    // This queue has no third source, CSR, or memory payload fields.
    stored.src3_preg(0);
    stored.src3_en(0);
    stored.csr_idx(0);
    stored.is_atomic(0);
    stored.stq_idx(0);
    stored.stq_flag(0);
    stored.ldq_idx(0);
  }

  static bool killed(const In_0& in, isu_iq_q5_v::isu_uop_t uop) {
    return in.flush_br && (uop.rob_flag() == in.flush_rob_flag
        ? uop.rob_idx() > in.flush_rob_idx : uop.rob_idx() < in.flush_rob_idx);
  }

  // Valid lanes are packed vectors (lane 0 at the LSB), tags are unpacked arrays.
  template<unsigned Lanes, unsigned TagBits>
  static unsigned match_tags(uint64_t tags, unsigned valid, unsigned preg) {
    unsigned hits = 0;
    for (unsigned lanes = valid; lanes; lanes &= lanes - 1) {
      const unsigned lane = __builtin_ctz(lanes);
      const unsigned tag = (tags >> (TagBits * (Lanes - 1 - lane))) & ((1u << TagBits) - 1);
      if (tag == preg) hits |= 1u << lane;
    }
    return hits;
  }

  static bool cancelled(const In_0& in, const Q::Source& src, unsigned preg) {
    return (src.bypass & ~src.mul_bypass & in.fast_cancel_raw)
        || match_tags<kLoadLanes, 9>(in.cancel_preg, in.cancel_valid, preg);
  }

  // A slow EXU match contributes bypass wiring, but readiness comes from the
  // slow scoreboard or a fast producer. Fast/EXU comparisons use the low tag bits.
  static Q::Source wake_source(const In& in, unsigned preg, bool bypass_enabled, bool& wait) {
    const unsigned int_tag = preg & (kIntTagCount - 1);
    const unsigned fast = match_tags<kFastLanes, 8>(in.fast_preg, in.fast_valid, int_tag);
    wait = wait && !fast && !(preg < kIntTagCount && in.woken_slow_int.bit(preg));
    if (!bypass_enabled || !preg) return {};
    const unsigned exu = match_tags<4, 8>(in.slow_exu_preg, in.slow_exu_valid, int_tag);
    Q::Source result;
    result.bypass = fast | exu;
    result.mul_bypass = exu & kMulBypassLanes;
    return result;
  }
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 1 outputs:
    //   ready_num
    out.ready_num = q.ready_num;
    // <<< END OF YOUR STATE OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_0(const In_0& in, const Q& q, Tmp& t, Out_0& out) {
    // >>> YOUR PHASE 0 OUTPUTS: write exactly these 9 outputs:
    //   cand_valid grant_fp_cls1h grant_fp_f1 grant_fpw grant_spec_mask grant_src1_byp grant_src2_byp grant_uop
    //   grant_wb_cls1h
    //   inputs that become readable at this phase (13):
    //     cancel_preg cancel_valid cls_free fast_cancel_preg_chk fast_cancel_raw fast_cancel_valid_chk flush_all
    //     flush_br flush_rob_flag flush_rob_idx fp_free1_cls issue_block rst_n
    using namespace isu_iq_q5_v;
    out.cand_valid = 0;
    out.grant_fp_cls1h = 0;
    out.grant_fp_f1 = 0;
    out.grant_fpw = 0;
    out.grant_spec_mask = 0;
    out.grant_src1_byp = 0;
    out.grant_src2_byp = 0;
    out.grant_uop = {};
    out.grant_wb_cls1h = 0;

    t.waiting[0] = q.waiting[0];
    t.waiting[1] = q.waiting[1];
    if (in.cancel_valid || in.fast_cancel_raw) {
      for (uint32_t slots = q.valid; slots; slots &= slots - 1) {
        const unsigned i = __builtin_ctz(slots);
        const uint32_t bit = first(slots);
        const auto& slot = q.slots[i];
        const isu_uop_t uop{slot.uop.w, 0};
        if (uop.src1_en() && cancelled(in, slot.src[0], uop.src1_preg())) t.waiting[0] |= bit;
        if (uop.src2_en() && cancelled(in, slot.src[1], uop.src2_preg())) t.waiting[1] |= bit;
      }
    }
    uint32_t ready = q.valid & ~(t.waiting[0] | t.waiting[1] | q.parked);
    for (unsigned p = 0; p < kPorts && ready; ++p) {
      // Port 2 can issue MUL, ports 2 and 3 can issue I2F, and all three
      // handle ALU ops. Only port 2 has a PC read port. A class is blocked
      // only when a longer-latency class on that physical port can occupy it.
      const unsigned free = cls_free(in.cls_free, p);
      uint32_t eligible = (p == 2 || (free & kAluClass)) ? q.alu : 0;
      if (p == 0) eligible |= q.mul;
      if (p == 1 || (p == 0 && (free & kI2fClass))) eligible |= q.i2f;
      if (p != 0) eligible &= ~q.needs_pc;
      const uint32_t pick = first(ready & eligible);
      if (!pick) continue;
      ready &= ~pick;
      t.pick[p] = pick;
      const unsigned lane_bit = 1u << p;
      if (!in.issue_block) t.candidates |= lane_bit;
      const auto& slot = q.slots[__builtin_ctz(pick)];
      const isu_uop_t uop{slot.uop.w, 0};
      copy_uop(grant_uop_w(out.grant_uop, p), uop);
      // Unpacked payload arrays put their port 0 element at the MSB.
      const unsigned packed_lane = kPorts - 1 - p;
      out.grant_spec_mask |= slot.spec_t1 << (kLoadLanes * packed_lane);
      out.grant_src1_byp |= slot.src[0].bypass << (kFastLanes * packed_lane);
      out.grant_src2_byp |= slot.src[1].bypass << (kFastLanes * packed_lane);
      const unsigned fp_class = (q.i2f & pick) ? kI2fClass : 0;
      grant_fp_cls1h_set(out.grant_fp_cls1h, p, fp_class);
      grant_wb_cls1h_set(out.grant_wb_cls1h, p, fp_class | ((q.mul & pick) ? kMulClass : 0));
      if (fp_class && uop.dest_en() && uop.dest_fp()) out.grant_fpw |= lane_bit;
      if ((fp_class >> 4) & in.fp_free1_cls) out.grant_fp_f1 |= lane_bit;
    }
    out.cand_valid = t.candidates;
    // <<< END OF YOUR PHASE 0 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_1(const In_1& in, const Q& q, Tmp& t, Out_1& out) {
    // >>> YOUR PHASE 1 OUTPUTS: write exactly these 1 outputs:
    //   grant_valid
    //   inputs that become readable at this phase (5):
    //     enq enq_valid gate_ok slow_exu_preg slow_exu_valid
    out.grant_valid = t.candidates & in.gate_ok;
    for (unsigned ports = out.grant_valid; ports; ports &= ports - 1) {
      t.granted |= t.pick[__builtin_ctz(ports)];
    }
    // <<< END OF YOUR PHASE 1 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_next(const In& in, const Q& q, const Tmp& t, D& d) {
    // >>> YOUR NEXT STATE: d == q on entry; write only the registers that change (arrays: d.a.at(i) = v); read q, not d
    using namespace isu_iq_q5_v;
    // Invalid slots never expose their payload and are overwritten on reuse.
    if (!in.rst_n || in.flush_all) {
      d.valid = d.waiting[0] = d.waiting[1] = d.parked = 0;
      d.used = 0;
      d.ready_num = kDispatch;
      return;
    }

    // Retire speculative issues unless their load lane cancelled. A branch
    // flush's occupancy count excludes this cycle's enqueues and grants.
    uint32_t survivors = q.valid;
    uint32_t retired = 0;
    for (uint32_t slots = q.parked; slots; slots &= slots - 1) {
      const unsigned i = __builtin_ctz(slots);
      if (!(q.slots[i].spec_rr & in.cancel_valid)) retired |= first(slots);
    }
    survivors &= ~retired;
    if (in.flush_br) {
      for (uint32_t slots = survivors; slots; slots &= slots - 1) {
        const auto& uop = q.slots[__builtin_ctz(slots)].uop;
        if (killed(in, {uop.w, 0})) survivors &= ~first(slots);
      }
    }

    d.valid = survivors;
    d.parked = 0;
    d.waiting[0] = t.waiting[0] & survivors;
    d.waiting[1] = t.waiting[1] & survivors;
    unsigned freed_by_grant = 0;
    for (uint32_t slots = survivors; slots; slots &= slots - 1) {
      const unsigned i = __builtin_ctz(slots);
      const uint32_t bit = first(slots);
      const auto& slot = q.slots[i];
      if (t.granted & bit) {
        if (!slot.spec_t1) {
          ++freed_by_grant;
          d.valid &= ~bit;
          continue;
        }
        d.parked |= bit;
        d.slots.at(i).spec_rr = slot.spec_t1;
      }

      const isu_uop_t uop{slot.uop.w, 0};
      unsigned spec = 0;
      for (unsigned s = 0; s < 2; ++s) {
        const bool was_waiting = t.waiting[s] & bit;
        const auto& old = slot.src[s];
        if (was_waiting) {
          const unsigned preg = s == 0 ? uop.src1_preg() : uop.src2_preg();
          const bool enabled = s == 0 ? uop.src1_en() : uop.src2_en();
          bool wait = true;
          const auto src = wake_source(in, preg, enabled, wait);
          if (!wait) d.waiting[s] &= ~bit;
          if (old.bypass != src.bypass || old.mul_bypass != src.mul_bypass) d.slots.at(i).src[s] = src;
          if (enabled) spec |= match_tags<kLoadLanes, 9>(in.lsu_l1_wake_preg, in.lsu_l1_wake_valid, preg);
        } else if (old.bypass) {
          d.slots.at(i).src[s] = {};
        }
      }
      if (t.granted & bit) spec = 0;
      if (slot.spec_t1 != spec) d.slots.at(i).spec_t1 = spec;
    }
    d.waiting[0] &= d.valid;
    d.waiting[1] &= d.valid;

    // Allocate from registered empties, not from slots freed by this edge.
    uint32_t free = ~q.valid;
    for (unsigned lanes = in.enq_valid; lanes && free; lanes &= lanes - 1) {
      const unsigned i = __builtin_ctz(free);
      const uint32_t bit = first(free);
      free &= free - 1;
      const auto incoming = enq(in.enq, __builtin_ctz(lanes));
      const auto uop = incoming.uop();
      if (killed(in, uop)) continue;

      d.valid |= bit;
      set_slot_bit(d.alu, bit, is_alu(uop.op()));
      set_slot_bit(d.mul, bit, uop.op() == uop_op_e::UOP_MUL);
      set_slot_bit(d.i2f, bit, uop.op() == uop_op_e::UOP_I2F);
      set_slot_bit(d.needs_pc, bit, uop.src1_is_pc());
      auto& slot = d.slots.at(i);
      store_uop(slot.uop, uop);
      unsigned spec = 0;
      for (unsigned s = 0; s < 2; ++s) {
        const unsigned preg = s == 0 ? uop.src1_preg() : uop.src2_preg();
        const bool enabled = s == 0 ? uop.src1_en() : uop.src2_en();
        bool wait = enabled && (s == 0 ? incoming.src1_busy() : incoming.src2_busy());
        slot.src[s] = enabled ? wake_source(in, preg, true, wait) : Q::Source{};
        if (wait) d.waiting[s] |= bit;
        if (enabled) spec |= match_tags<kLoadLanes, 9>(in.lsu_l1_wake_preg, in.lsu_l1_wake_valid, preg);
      }
      slot.spec_t1 = spec;
    }

    // The counter counts requests (even those that could not allocate), and
    // wraps at the RTL's six-bit occupancy width before capacity is capped.
    constexpr unsigned kCountMask = 2 * kSlots - 1;
    d.used = in.flush_br ? __builtin_popcount(survivors)
        : (q.used + __builtin_popcount(in.enq_valid) - __builtin_popcount(retired) - freed_by_grant) & kCountMask;
    const unsigned capacity = (kSlots - d.used) & kCountMask;
    d.ready_num = capacity < kDispatch ? capacity : kDispatch;
    // <<< END OF YOUR NEXT STATE
  }
  // one cycle as the composed tile runs it (the unit check uses this): in/out/q/d/t are the members below
  In in; Out out; Q q, d; Tmp t;
  void cycle() {
    t = Tmp{}; ph_state(q, t, out);
    ph_0(in, q, t, out);
    ph_1(in, q, t, out);
    { llmcpp::DArrSync s_; d = q; }
    ph_next(in, q, t, d);
  }
  void seq() { llmcpp::DArrSync s_; q = d; }
  // >>> OPTIONAL care rule: payload outputs compared only while their valid is set (never valids/readies/control)
  // static void care(const Out& ref, Care& c) { if (!ref.x_valid) c.x_bits_y = false; }
  // <<< END OF OPTIONAL care rule
};
static_assert(std::is_same_v<isu_iq_q5::In, isu_iq_q5_In> && std::is_same_v<isu_iq_q5::Out, isu_iq_q5_Out> && isu_iq_q5::kFrameV3, "isu_iq_q5: the generated frame was changed");
