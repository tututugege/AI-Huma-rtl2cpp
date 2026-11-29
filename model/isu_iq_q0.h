// isu_iq_q0 model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module isu_iq, cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/isu_iq_q0_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/isu_iq_q0_ports.h"
#include "gen/isu_iq_q0_views.h"   // named views of the packed ports (tools/port_views.py)
struct isu_iq_q0 {
  using In = isu_iq_q0_In; using Out = isu_iq_q0_Out; using Care = isu_iq_q0_Care; using Out_S = isu_iq_q0_Out_S;
  using In_0 = isu_iq_q0_In_0; using Out_0 = isu_iq_q0_Out_0;
  static constexpr bool kFrameV3 = true;
  struct Q {
      // >>> YOUR REGISTERS: small registers as plain fields (default 0); every array as llmcpp::DArr<Elem, N> (read q.a[i], write d.a.at(i) = v)
      struct Entry {
        llmcpp::BV<isu_iq_q0_v::UW> uop;
        uint8_t bypass1{}, bypass2{};
        uint8_t mul_bypass1{}, mul_bypass2{};
        // The load-port mask is held in T1, or in RR when the rr bit is set.
        uint8_t spec{};
      };
      llmcpp::DArr<Entry, isu_iq_q0_v::SIZE> entries;
      uint32_t valid{}, wait1{}, wait2{}, rr{}, transient{};
      uint32_t alu{}, side_alu{}, csr{}, mul{}, div_word{}, div_long{};
      uint8_t used{}, ready_num{};
      // <<< END OF YOUR REGISTERS
  };
  using D = Q;
  struct Tmp {
      // >>> YOUR PER-CYCLE VALUES: reset every cycle before ph_state; written by a phase, read by later phases / ph_next
      uint32_t wait1{}, wait2{};
      uint32_t granted{}, freed{};
      // <<< END OF YOUR PER-CYCLE VALUES
  };
    // >>> YOUR HELPERS: static functions shared by the phases
    static constexpr unsigned kSlots = isu_iq_q0_v::SIZE;
    static constexpr unsigned kLanes = isu_iq_q0_v::DW;
    static constexpr unsigned kPorts = isu_iq_q0_v::NP;
    static constexpr unsigned kUopBits = isu_iq_q0_v::UW;
    static constexpr unsigned kIntTags = isu_iq_q0_v::PRF_NUM;
    static constexpr unsigned kIntTagMask = (1u << isu_iq_q0_v::INT_W) - 1;
    static constexpr unsigned kMulLanes = 0b0101;  // Slow EXU lanes for the two multipliers.
    // Integer ALU capability is the common part of physical ports 0, 1, and 4.
    static constexpr unsigned kAluOps = isu_iq_q0_v::PCAP &
        ~((1u << isu_iq_q0_v::uop_op_e::UOP_MUL) | (1u << isu_iq_q0_v::uop_op_e::UOP_CSR));

    struct TagBus {
      unsigned valid;
      uint64_t tags;
      unsigned lanes;
      unsigned width;

      unsigned matches(unsigned tag) const {
        unsigned hits = 0;
        const unsigned mask = (1u << width) - 1;
        for (unsigned bits = valid; bits; bits &= bits - 1) {
          const unsigned lane = __builtin_ctz(bits);
          if (((tags >> ((lanes - 1 - lane) * width)) & mask) == tag)
            hits |= 1u << lane;
        }
        return hits;
      }
    };

    struct WakeBuses {
      TagBus fast, slow_exu, load;
      const llmcpp::BV<kIntTags>& slow_int;

      bool slow_ready(unsigned tag) const {
        return tag < kIntTags && slow_int.bit(tag);
      }
    };

    struct SourceWake {
      unsigned bypass, mul_bypass;
      bool waiting;
    };

    static inline SourceWake wake_source(const WakeBuses& wake, unsigned tag,
                                         bool forward, bool waiting) {
      // The EXU compares only the low integer-tag bits; the slow map uses the full tag.
      const unsigned fast = (forward || waiting) ? wake.fast.matches(tag & kIntTagMask) : 0;
      const unsigned slow = forward ? wake.slow_exu.matches(tag & kIntTagMask) : 0;
      return {forward ? fast | slow : 0, slow & kMulLanes,
              waiting && !fast && !wake.slow_ready(tag)};
    }

    static inline bool branch_kills(const In& in, const isu_iq_q0_v::isu_uop_t& uop) {
      if (!in.flush_br) return false;
      return uop.rob_flag() == in.flush_rob_flag ? uop.rob_idx() > in.flush_rob_idx
                                                : uop.rob_idx() < in.flush_rob_idx;
    }

    static inline void store_uop(Q::Entry& entry, const isu_iq_q0_v::isu_uop_t& uop) {
      using namespace isu_iq_q0_v;
      entry.uop.w[0] = pv_get(uop.w, uop.o, 64);
      entry.uop.w[1] = pv_get(uop.w, uop.o + 64, 64);
      entry.uop.w[2] = pv_get(uop.w, uop.o + 128, kUopBits - 128);
      const isu_uop_t_w stored{entry.uop.w, 0};
      // These fields are tied low by the queue-0 store specialization.
      stored.src3_preg(0);
      stored.src3_en(0);
      stored.dest_fp(0);
      stored.src1_fp(0);
      stored.src2_fp(0);
      stored.is_atomic(0);
      stored.stq_idx(0);
      stored.stq_flag(0);
      stored.ldq_idx(0);
    }

    static inline void write_grant(Out_0& out, unsigned port, const Q::Entry& entry) {
      using namespace isu_iq_q0_v;
      const auto dst = grant_uop_w(out.grant_uop, port);
      pv_put(dst.w, dst.o, 64, entry.uop.w[0]);
      pv_put(dst.w, dst.o + 64, 64, entry.uop.w[1]);
      pv_put(dst.w, dst.o + 128, kUopBits - 128, entry.uop.w[2]);
      // Unpacked port arrays place port 0 in the most-significant field.
      const unsigned packed_port = kPorts - 1 - port;
      out.grant_src1_byp |= entry.bypass1 << (packed_port * ALU_NUM);
      out.grant_src2_byp |= entry.bypass2 << (packed_port * ALU_NUM);
      out.grant_spec_mask |= entry.spec << (packed_port * LSU_LDU_COUNT);
    }
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 4 outputs:
    //   grant_fp_cls1h grant_fp_f1 grant_fpw ready_num
    out.grant_fp_cls1h = 0;
    out.grant_fpw = 0;
    out.grant_fp_f1 = (1u << kPorts) - 1;
    out.ready_num = q.ready_num;
    // <<< END OF YOUR STATE OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_0(const In_0& in, const Q& q, Tmp& t, Out_0& out) {
    // >>> YOUR PHASE 0 OUTPUTS: write exactly these 7 outputs:
    //   cand_valid grant_spec_mask grant_src1_byp grant_src2_byp grant_uop grant_valid grant_wb_cls1h
    //   inputs that become readable at this phase (18):
    //     cancel_preg cancel_valid cls_free enq enq_valid fast_cancel_preg_chk fast_cancel_raw fast_cancel_valid_chk
    //     flush_all flush_br flush_rob_flag flush_rob_idx fp_free1_cls gate_ok issue_block rst_n slow_exu_preg
    //     slow_exu_valid
    using namespace isu_iq_q0_v;
    out.cand_valid = 0;
    out.grant_valid = 0;
    out.grant_uop = {};
    out.grant_src1_byp = 0;
    out.grant_src2_byp = 0;
    out.grant_spec_mask = 0;
    out.grant_wb_cls1h = 0;

    t.wait1 = q.wait1;
    t.wait2 = q.wait2;
    const TagBus cancel{in.cancel_valid, in.cancel_preg, CANCEL_N, PRF_IDX_WIDTH};
    const unsigned fast_cancel = in.fast_cancel_raw;
    // Fast cancellation only reaches slots with a previous-cycle bypass.
    const uint32_t check = cancel.valid ? q.valid : (fast_cancel ? q.transient : 0);
    for (uint32_t bits = check & ~(q.wait1 & q.wait2); bits; bits &= bits - 1) {
      const unsigned i = __builtin_ctz(bits);
      const uint32_t slot = 1u << i;
      const auto& entry = q.entries[i];
      const isu_uop_t uop{entry.uop.w, 0};
      if (!(q.wait1 & slot) && uop.src1_en() &&
          ((entry.bypass1 & ~entry.mul_bypass1 & fast_cancel) || cancel.matches(uop.src1_preg())))
        t.wait1 |= slot;
      if (!(q.wait2 & slot) && uop.src2_en() &&
          ((entry.bypass2 & ~entry.mul_bypass2 & fast_cancel) || cancel.matches(uop.src2_preg())))
        t.wait2 |= slot;
    }

    uint32_t ready = q.valid & ~(q.rr | t.wait1 | t.wait2);
    if (!ready) return;
    // Ports 0 and 1 have pre-select completion gates. Port 4 just takes ALU work.
    const auto free0 = cls_free(in.cls_free, 0);
    const auto free1 = cls_free(in.cls_free, 1);
    const uint32_t eligible[kPorts] = {
      q.mul | ((free0 & 1) ? (q.alu | q.csr) : 0),
      ((free1 & 1) ? q.side_alu : 0) |
      ((free1 & 4) ? q.div_word : 0) | ((free1 & 8) ? q.div_long : 0),
      q.side_alu
    };
    for (unsigned port = 0; port < kPorts; ++port) {
      const uint32_t choices = ready & eligible[port];
      if (!choices) continue;
      const unsigned i = __builtin_ctz(choices);
      const uint32_t slot = 1u << i;
      const auto& entry = q.entries[i];
      // A selection consumes the slot for later ports even if it is not granted.
      ready &= ~slot;
      write_grant(out, port, entry);
      if (port == 0 && (q.mul & slot)) grant_wb_cls1h_set(out.grant_wb_cls1h, port, 2);
      if (in.issue_block) continue;
      const unsigned port_bit = 1u << port;
      out.cand_valid |= port_bit;
      if (!(in.gate_ok & port_bit)) continue;
      out.grant_valid |= port_bit;
      t.granted |= slot;
      if (!entry.spec) t.freed |= slot;
    }
    // <<< END OF YOUR PHASE 0 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_next(const In& in, const Q& q, const Tmp& t, D& d) {
    // >>> YOUR NEXT STATE: d == q on entry; write only the registers that change (arrays: d.a.at(i) = v); read q, not d
    using namespace isu_iq_q0_v;
    if (!in.rst_n || in.flush_all) {
      d.valid = d.wait1 = d.wait2 = d.rr = d.transient = 0;
      d.used = 0;
      d.ready_num = kLanes;
      return;
    }

    // RR entries retire one cycle after issue unless one of their load lanes cancelled.
    uint32_t retired = q.rr;
    if (in.cancel_valid) {
      for (uint32_t bits = q.rr; bits; bits &= bits - 1) {
        const unsigned i = __builtin_ctz(bits);
        if (q.entries[i].spec & in.cancel_valid) retired &= ~(1u << i);
      }
    }
    uint32_t survivors = q.valid & ~retired;
    if (in.flush_br) {
      for (uint32_t bits = survivors; bits; bits &= bits - 1) {
        const unsigned i = __builtin_ctz(bits);
        const isu_uop_t uop{q.entries[i].uop.w, 0};
        if (branch_kills(in, uop)) survivors &= ~(1u << i);
      }
      // RTL's redirect count uses old survivors, before this cycle's grants and writes.
      d.used = __builtin_popcount(survivors);
    } else {
      const unsigned used = q.used + __builtin_popcount(in.enq_valid) -
                            __builtin_popcount(retired) - __builtin_popcount(t.freed);
      d.used = used & ((1u << CW) - 1);
    }
    const unsigned free_count = (kSlots - d.used) & ((1u << CW) - 1);
    d.ready_num = free_count < kLanes ? free_count : kLanes;

    survivors &= ~t.freed;
    d.valid = survivors;
    d.rr = (t.granted & ~t.freed) & survivors;
    d.wait1 = t.wait1 & survivors;
    d.wait2 = t.wait2 & survivors;
    d.transient = 0;

    const WakeBuses wake{
      {in.fast_valid, in.fast_preg, FAST_UNITS, INT_W},
      {in.slow_exu_valid, in.slow_exu_preg, 4, INT_W},
      {in.lsu_l1_wake_valid, in.lsu_l1_wake_preg, LSU_LDU_COUNT, PRF_IDX_WIDTH},
      in.woken_slow_int
    };
    // Already-ready slots with no transient data need no wakeup work or writes.
    for (uint32_t bits = survivors & (d.wait1 | d.wait2 | q.transient); bits; bits &= bits - 1) {
      const unsigned i = __builtin_ctz(bits);
      const uint32_t slot = 1u << i;
      const auto& entry = q.entries[i];
      const isu_uop_t uop{entry.uop.w, 0};
      const bool waiting1 = d.wait1 & slot;
      const bool waiting2 = d.wait2 & slot;
      const unsigned tag1 = uop.src1_preg(), tag2 = uop.src2_preg();
      const auto s1 = wake_source(wake, tag1, waiting1 && tag1, waiting1);
      const auto s2 = wake_source(wake, tag2, waiting2 && tag2, waiting2);
      if (!s1.waiting) d.wait1 &= ~slot;
      if (!s2.waiting) d.wait2 &= ~slot;
      // A newly parked entry moves its T1 mask into RR; otherwise T1 is a fresh wake mask.
      const unsigned spec = (d.rr & slot) ? entry.spec :
          ((waiting1 ? wake.load.matches(tag1) : 0) | (waiting2 ? wake.load.matches(tag2) : 0));
      if (s1.bypass || s2.bypass || spec) d.transient |= slot;
      if (s1.bypass != entry.bypass1 || s2.bypass != entry.bypass2 ||
          s1.mul_bypass != entry.mul_bypass1 || s2.mul_bypass != entry.mul_bypass2 || spec != entry.spec) {
        auto& updated = d.entries.at(i);
        updated.bypass1 = s1.bypass;
        updated.bypass2 = s2.bypass;
        updated.mul_bypass1 = s1.mul_bypass;
        updated.mul_bypass2 = s2.mul_bypass;
        updated.spec = spec;
      }
    }

    // Enqueue sees the old free mask: slots freed this edge cannot be reused yet.
    uint32_t free_slots = ~q.valid;
    for (unsigned lanes = in.enq_valid; lanes && free_slots; lanes &= lanes - 1) {
      const unsigned lane = __builtin_ctz(lanes);
      const unsigned i = __builtin_ctz(free_slots);
      free_slots &= free_slots - 1;
      const auto request = enq(in.enq, lane);
      const auto uop = request.uop();
      if (branch_kills(in, uop)) continue;

      const uint32_t slot = 1u << i;
      d.valid |= slot;
      const unsigned op = uop.op();
      const bool alu = (kAluOps >> op) & 1;
      const bool side_ok = !uop.src1_is_pc();
      const bool div = side_ok && op == uop_op_e::UOP_DIV;
      d.alu = (d.alu & ~slot) | (alu ? slot : 0);
      d.side_alu = (d.side_alu & ~slot) | (alu && side_ok ? slot : 0);
      d.csr = (d.csr & ~slot) | (op == uop_op_e::UOP_CSR ? slot : 0);
      d.mul = (d.mul & ~slot) | (op == uop_op_e::UOP_MUL ? slot : 0);
      d.div_word = (d.div_word & ~slot) | (div && uop.is_word() ? slot : 0);
      d.div_long = (d.div_long & ~slot) | (div && !uop.is_word() ? slot : 0);

      const unsigned tag1 = uop.src1_preg(), tag2 = uop.src2_preg();
      const bool enabled1 = uop.src1_en(), enabled2 = uop.src2_en();
      const auto s1 = wake_source(wake, tag1, enabled1 && tag1, enabled1 && request.src1_busy());
      const auto s2 = wake_source(wake, tag2, enabled2 && tag2, enabled2 && request.src2_busy());
      const unsigned spec = (enabled1 ? wake.load.matches(tag1) : 0) |
                            (enabled2 ? wake.load.matches(tag2) : 0);
      if (s1.waiting) d.wait1 |= slot;
      if (s2.waiting) d.wait2 |= slot;
      if (s1.bypass || s2.bypass || spec) d.transient |= slot;
      auto& entry = d.entries.at(i);
      store_uop(entry, uop);
      entry.bypass1 = s1.bypass;
      entry.bypass2 = s2.bypass;
      entry.mul_bypass1 = s1.mul_bypass;
      entry.mul_bypass2 = s2.mul_bypass;
      entry.spec = spec;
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
static_assert(std::is_same_v<isu_iq_q0::In, isu_iq_q0_In> && std::is_same_v<isu_iq_q0::Out, isu_iq_q0_Out> && isu_iq_q0::kFrameV3, "isu_iq_q0: the generated frame was changed");
