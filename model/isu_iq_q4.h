// isu_iq_q4 model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module isu_iq, cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/isu_iq_q4_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/isu_iq_q4_ports.h"
#include "gen/isu_iq_q4_views.h"   // named views of the packed ports (tools/port_views.py)
struct isu_iq_q4 {
  using In = isu_iq_q4_In; using Out = isu_iq_q4_Out; using Care = isu_iq_q4_Care; using Out_S = isu_iq_q4_Out_S;
  using In_0 = isu_iq_q4_In_0; using Out_0 = isu_iq_q4_Out_0;
  using In_1 = isu_iq_q4_In_1; using Out_1 = isu_iq_q4_Out_1;
  static constexpr bool kFrameV3 = true;
  struct Q {
      // >>> YOUR REGISTERS: small registers as plain fields (default 0); every array as llmcpp::DArr<Elem, N> (read q.a[i], write d.a.at(i) = v)
      struct Entry {
        llmcpp::BV<138> uop{};
        uint16_t src[3]{};
        uint8_t enabled{}, rob_idx{}, rob_flag{}, fp_class{}, spec{};
        bool fp_write{};
      };
      llmcpp::DArr<Entry, 32> slot;
      uint32_t valid{}, wait1{}, wait2{}, wait3{};
      uint32_t fma{}, misc{}, divide{};
      // T1 and RR are disjoint; both refer to Entry::spec for the LSU lane mask.
      uint32_t spec_t1{}, spec_rr{};
      unsigned used{}, ready{};
      // <<< END OF YOUR REGISTERS
  };
  using D = Q;
  struct Tmp {
      // >>> YOUR PER-CYCLE VALUES: reset every cycle before ph_state; written by a phase, read by later phases / ph_next
      uint32_t cancel1{}, cancel2{}, cancel3{}, rr_retire{};
      uint32_t selected[3]{};
      uint32_t issued{}, freed{};
      unsigned candidates{};
      // <<< END OF YOUR PER-CYCLE VALUES
  };
    // >>> YOUR HELPERS: static functions shared by the phases
    static constexpr unsigned kPorts = 3, kDispatch = 4, kSlots = 32;
    static constexpr unsigned kLsuLanes = 4;
    static constexpr unsigned kUopBits = 138, kWbClasses = 11;
    static constexpr unsigned kFpClassBase = 4, kMiscClass = 9;

    static bool fp_woken(llmcpp::u128 wake, unsigned tag) {
      using namespace isu_iq_q4_v;
      const unsigned index = tag - FP_TAG_BASE;
      return index < FP_TAGS && ((wake >> index) & 1);
    }

    static bool younger(unsigned idx, unsigned flag, unsigned flush_idx, unsigned flush_flag) {
      return flag == flush_flag ? idx > flush_idx : idx < flush_idx;
    }

    static unsigned completion_class(unsigned op, unsigned func7) {
      using namespace isu_iq_q4_v::uop_op_e;
      switch (op) {
        case UOP_FDIV: {
          constexpr unsigned kSqrtFunct5 = 0x0b;
          const bool sqrt = (func7 >> 2) == kSqrtFunct5;
          return kFpClassBase + 2 * sqrt + (func7 & 1);
        }
        case UOP_FMA: return 8;
        case UOP_FMISC: return kMiscClass;
        case UOP_I2F: return 10;
        default: return 0;
      }
    }

    // Copy the packed payload in words, then remove the fields this queue doesn't store.
    static void store_uop(const isu_iq_q4_v::isu_uop_t& uop, llmcpp::BV<kUopBits>& packed) {
      using namespace isu_iq_q4_v;
      packed.w[0] = pv_get(uop.w, uop.o, 64);
      packed.w[1] = pv_get(uop.w, uop.o + 64, 64);
      packed.w[2] = pv_get(uop.w, uop.o + 128, kUopBits - 128);
      const isu_uop_t_w stored{packed.w, 0};
      stored.ftq_idx(0);
      stored.ftq_offset(0);
      stored.is_atomic(0);
      stored.src1_is_pc(0);
      stored.src2_is_imm(0);
      stored.is_word(0);
      stored.imm(uop.imm() & ((1u << 17) - 1));
      stored.csr_idx(0);
      stored.stq_idx(0);
      stored.stq_flag(0);
      stored.ldq_idx(0);
    }

    static unsigned matching_lanes(const Q::Entry& e, unsigned sources,
                                   unsigned lanes, const unsigned (&tags)[kLsuLanes]) {
      unsigned result = 0;
      for (; lanes; lanes &= lanes - 1) {
        const unsigned lane = __builtin_ctz(lanes);
        const unsigned tag = tags[lane];
        if (((sources & 1) && tag == e.src[0]) ||
            ((sources & 2) && tag == e.src[1]) ||
            ((sources & 4) && tag == e.src[2])) result |= 1u << lane;
      }
      return result;
    }
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 1 outputs:
    //   ready_num
    out.ready_num = q.ready;
    // <<< END OF YOUR STATE OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_0(const In_0& in, const Q& q, Tmp& t, Out_0& out) {
    // >>> YOUR PHASE 0 OUTPUTS: write exactly these 9 outputs:
    //   cand_valid grant_fp_cls1h grant_fp_f1 grant_fpw grant_spec_mask grant_src1_byp grant_src2_byp grant_uop
    //   grant_wb_cls1h
    //   inputs that become readable at this phase (13):
    //     cancel_preg cancel_valid cls_free fast_cancel_preg_chk fast_cancel_raw fast_cancel_valid_chk flush_all
    //     flush_br flush_rob_flag flush_rob_idx fp_free1_cls issue_block rst_n
    using namespace isu_iq_q4_v;
    if (in.cancel_valid) {
      for (unsigned lanes = in.cancel_valid; lanes; lanes &= lanes - 1) {
        const unsigned lane = __builtin_ctz(lanes);
        const unsigned tag = cancel_preg(in.cancel_preg, lane);
        for (uint32_t live = q.valid; live; live &= live - 1) {
          const unsigned i = __builtin_ctz(live);
          const uint32_t bit = 1u << i;
          const auto& e = q.slot[i];
          if ((e.enabled & 1) && e.src[0] == tag) t.cancel1 |= bit;
          if ((e.enabled & 2) && e.src[1] == tag) t.cancel2 |= bit;
          if ((e.enabled & 4) && e.src[2] == tag) t.cancel3 |= bit;
        }
      }
      for (uint32_t rr = q.spec_rr; rr; rr &= rr - 1) {
        const unsigned i = __builtin_ctz(rr);
        if (!(q.slot[i].spec & in.cancel_valid)) t.rr_retire |= 1u << i;
      }
    } else {
      t.rr_retire = q.spec_rr;
    }

    uint32_t ready = q.valid & ~(q.spec_rr | q.wait1 | q.wait2 | q.wait3 |
                                t.cancel1 | t.cancel2 | t.cancel3);
    out.cand_valid = out.grant_fp_f1 = out.grant_fpw = 0;
    out.grant_fp_cls1h = out.grant_spec_mask = 0;
    out.grant_src1_byp = out.grant_src2_byp = 0; // all sources are FP domain
    out.grant_uop = {};

    for (unsigned p = 0; p < kPorts && ready; ++p) {
      const bool last_port = p == kPorts - 1;
      const unsigned free = cls_free(in.cls_free, p);
      // MISC is shorter than either companion pipeline and can be blocked on all ports.
      uint32_t eligible = (free & (1u << kMiscClass)) ? ready & q.misc : 0;
      if (last_port) {
        constexpr unsigned kDivideClasses = 0xfu << kFpClassBase;
        uint32_t divides = ready & q.divide;
        if ((free & kDivideClasses) != kDivideClasses) {
          for (uint32_t scan = divides; scan; scan &= scan - 1) {
            const unsigned i = __builtin_ctz(scan);
            if (!(free & (1u << q.slot[i].fp_class))) divides &= ~(1u << i);
          }
        }
        eligible |= divides;
      } else {
        eligible |= ready & q.fma;
      }
      if (!eligible) continue;
      const unsigned i = __builtin_ctz(eligible);
      const uint32_t bit = 1u << i;
      ready &= ~bit;
      t.selected[p] = bit;
      t.candidates |= 1u << p;

      const auto& e = q.slot[i];
      const unsigned cls = 1u << e.fp_class;
      grant_fp_cls1h_set(out.grant_fp_cls1h, p, cls);
      if (q.spec_t1 & bit) out.grant_spec_mask |= e.spec << ((kPorts - 1 - p) * kLsuLanes);
      if (e.fp_write) out.grant_fpw |= 1u << p;
      if ((cls >> kFpClassBase) & in.fp_free1_cls) out.grant_fp_f1 |= 1u << p;
      const auto grant = grant_uop_w(out.grant_uop, p);
      pv_put(grant.w, grant.o, 64, e.uop.w[0]);
      pv_put(grant.w, grant.o + 64, 64, e.uop.w[1]);
      pv_put(grant.w, grant.o + 128, kUopBits - 128, e.uop.w[2]);
    }
    if (in.issue_block) t.candidates = 0;
    out.cand_valid = t.candidates;
    out.grant_wb_cls1h = out.grant_fp_cls1h;
    // <<< END OF YOUR PHASE 0 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_1(const In_1& in, const Q& q, Tmp& t, Out_1& out) {
    // >>> YOUR PHASE 1 OUTPUTS: write exactly these 1 outputs:
    //   grant_valid
    //   inputs that become readable at this phase (5):
    //     enq enq_valid gate_ok slow_exu_preg slow_exu_valid
    out.grant_valid = t.candidates & in.gate_ok;
    for (unsigned grants = out.grant_valid; grants; grants &= grants - 1) {
      t.issued |= t.selected[__builtin_ctz(grants)];
    }
    t.freed = t.issued & ~q.spec_t1;
    // <<< END OF YOUR PHASE 1 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_next(const In& in, const Q& q, const Tmp& t, D& d) {
    // >>> YOUR NEXT STATE: d == q on entry; write only the registers that change (arrays: d.a.at(i) = v); read q, not d
    using namespace isu_iq_q4_v;
    if (!in.rst_n || in.flush_all) {
      d.valid = d.wait1 = d.wait2 = d.wait3 = 0;
      d.spec_t1 = d.spec_rr = 0;
      d.used = 0;
      d.ready = kDispatch;
      return;
    }

    // Branch accounting uses old survivors, before normal issue and enqueue.
    uint32_t survivors = q.valid & ~t.rr_retire;
    if (in.flush_br) {
      for (uint32_t scan = survivors; scan; scan &= scan - 1) {
        const unsigned i = __builtin_ctz(scan);
        const auto& e = q.slot[i];
        if (younger(e.rob_idx, e.rob_flag, in.flush_rob_idx, in.flush_rob_flag)) {
          survivors &= ~(1u << i);
        }
      }
      d.used = __builtin_popcount(survivors);
    } else {
      // The RTL's six-bit counter counts dispatch requests, not allocations.
      constexpr unsigned kCountMask = 2 * kSlots - 1;
      d.used = (q.used + __builtin_popcount(in.enq_valid) -
                __builtin_popcount(t.rr_retire) - __builtin_popcount(t.freed)) & kCountMask;
    }
    const unsigned free_count = (kSlots - d.used) & (2 * kSlots - 1);
    d.ready = free_count < kDispatch ? free_count : kDispatch;

    d.valid = survivors & ~t.freed;
    d.spec_rr = d.valid & t.issued & q.spec_t1;
    d.spec_t1 = 0;
    d.wait1 = d.valid & (q.wait1 | t.cancel1);
    d.wait2 = d.valid & (q.wait2 | t.cancel2);
    d.wait3 = d.valid & (q.wait3 | t.cancel3);

    // LSU wakes mark a speculative T1 lane. Only the slow FP map clears waits.
    const unsigned wake_lanes = in.lsu_l1_wake_valid;
    unsigned wake_tags[kLsuLanes];
    for (unsigned lanes = wake_lanes; lanes; lanes &= lanes - 1) {
      const unsigned lane = __builtin_ctz(lanes);
      wake_tags[lane] = lsu_l1_wake_preg(in.lsu_l1_wake_preg, lane);
    }
    if (in.woken_slow_fp || wake_lanes) {
      for (uint32_t waits = d.wait1 | d.wait2 | d.wait3; waits; waits &= waits - 1) {
        const unsigned i = __builtin_ctz(waits);
        const uint32_t bit = 1u << i;
        const auto& e = q.slot[i];
        const bool w1 = d.wait1 & bit, w2 = d.wait2 & bit, w3 = d.wait3 & bit;
        if (w1 && fp_woken(in.woken_slow_fp, e.src[0])) d.wait1 &= ~bit;
        if (w2 && fp_woken(in.woken_slow_fp, e.src[1])) d.wait2 &= ~bit;
        if (w3 && fp_woken(in.woken_slow_fp, e.src[2])) d.wait3 &= ~bit;
        if (wake_lanes && !(d.spec_rr & bit)) {
          const unsigned sources = (w1 | (w2 << 1) | (w3 << 2)) & e.enabled;
          const unsigned spec = matching_lanes(e, sources, wake_lanes, wake_tags);
          if (spec) {
            d.spec_t1 |= bit;
            if (spec != e.spec) d.slot.at(i).spec = spec;
          }
        }
      }
    }

    // Dispatch allocates from slots free at the start of the cycle.
    for (uint32_t free = ~q.valid, req = in.enq_valid; free && req;
         free &= free - 1, req &= req - 1) {
      const unsigned lane = __builtin_ctz(req);
      const auto packet = enq(in.enq, lane);
      const auto uop = packet.uop();
      if (in.flush_br && younger(uop.rob_idx(), uop.rob_flag(),
                                in.flush_rob_idx, in.flush_rob_flag)) continue;
      const unsigned i = __builtin_ctz(free);
      const uint32_t bit = 1u << i;
      auto& e = d.slot.at(i);
      store_uop(uop, e.uop);
      e.rob_idx = uop.rob_idx();
      e.rob_flag = uop.rob_flag();
      e.src[0] = uop.src1_preg();
      e.src[1] = uop.src2_preg();
      e.src[2] = uop.src3_preg();
      e.enabled = uop.src1_en() | (uop.src2_en() << 1) | (uop.src3_en() << 2);
      const unsigned op = uop.op();
      e.fp_class = completion_class(op, uop.func7());
      e.fp_write = uop.dest_en() && uop.dest_fp();

      using namespace uop_op_e;
      d.fma = (d.fma & ~bit) | (op == UOP_FMA ? bit : 0);
      d.misc = (d.misc & ~bit) | (op == UOP_FMISC ? bit : 0);
      d.divide = (d.divide & ~bit) | (op == UOP_FDIV ? bit : 0);
      d.valid |= bit;
      if ((e.enabled & 1) && packet.src1_busy() && !fp_woken(in.woken_slow_fp, e.src[0])) d.wait1 |= bit;
      if ((e.enabled & 2) && packet.src2_busy() && !fp_woken(in.woken_slow_fp, e.src[1])) d.wait2 |= bit;
      if ((e.enabled & 4) && packet.src3_busy() && !fp_woken(in.woken_slow_fp, e.src[2])) d.wait3 |= bit;
      if (wake_lanes) {
        e.spec = matching_lanes(e, e.enabled, wake_lanes, wake_tags);
        if (e.spec) d.spec_t1 |= bit;
      }
    }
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
static_assert(std::is_same_v<isu_iq_q4::In, isu_iq_q4_In> && std::is_same_v<isu_iq_q4::Out, isu_iq_q4_Out> && isu_iq_q4::kFrameV3, "isu_iq_q4: the generated frame was changed");
