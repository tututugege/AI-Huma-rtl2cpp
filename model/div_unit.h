// div_unit model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module div_unit, cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/div_unit_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/div_unit_ports.h"
#include "gen/div_unit_views.h"   // named views of the packed ports (tools/port_views.py)
struct div_unit {
  using In = div_unit_In; using Out = div_unit_Out; using Care = div_unit_Care; using Out_S = div_unit_Out_S;
  using In_0 = div_unit_In_0; using Out_0 = div_unit_Out_0;
  static constexpr bool kFrameV3 = true;
  struct Q {
      // >>> YOUR REGISTERS: small registers as plain fields (default 0); every array as llmcpp::DArr<Elem, N> (read q.a[i], write d.a.at(i) = v)
    uint64_t remainder{};
    uint64_t quotient_shift{};  // Unprocessed dividend at the top, quotient bits at the bottom.
    uint64_t divisor{};         // Zero also marks an early-out with no work left.
    uint16_t dest_preg{};
    uint8_t rob_idx{};
    uint8_t countdown{};        // Zero is idle; one is the completion cycle.
    bool rob_flag{};
    bool dest_en{};
    bool select_remainder{};
    bool negate_result{};
    bool word{};
      // <<< END OF YOUR REGISTERS
  };
  using D = Q;
  struct Tmp {
      // >>> YOUR PER-CYCLE VALUES: reset every cycle before ph_state; written by a phase, read by later phases / ph_next
    uint64_t dividend_mag{};
    uint64_t divisor_mag{};
    uint8_t latency{};  // Remaining cycles immediately after acceptance; zero means no accept.
    bool negate_result{};
    bool early_out{};
    bool run{};
      // <<< END OF YOUR PER-CYCLE VALUES
  };
    // >>> YOUR HELPERS: static functions shared by the phases
  static constexpr unsigned kWordBits = div_unit_v::HW;
  static constexpr unsigned kBits = div_unit_v::XLEN_BITS;
  static constexpr unsigned kStepBits = 4;
  static constexpr uint64_t kWordMask = (1ull << kWordBits) - 1;
  static constexpr uint64_t kWordSign = 1ull << (kWordBits - 1);

  static void prepare_division(const In_0& in, Tmp& t) {
    const bool signed_op = !(in.func3 & 1);
    const unsigned sign_bit = (in.is_word ? kWordBits : kBits) - 1;
    const uint64_t mask = in.is_word ? kWordMask : ~0ull;
    const bool dividend_neg = signed_op && ((in.src1_rdata >> sign_bit) & 1);
    const bool divisor_neg = signed_op && ((in.src2_rdata >> sign_bit) & 1);
    t.dividend_mag = (dividend_neg ? -in.src1_rdata : in.src1_rdata) & mask;
    t.divisor_mag = (divisor_neg ? -in.src2_rdata : in.src2_rdata) & mask;
    t.negate_result = (in.func3 & 2) ? dividend_neg
                                    : (dividend_neg != divisor_neg && t.divisor_mag != 0);
    t.early_out = !t.divisor_mag || t.dividend_mag < t.divisor_mag;
    t.latency = 1;
    if (!t.early_out) {
      const unsigned msb_gap = __builtin_clzll(t.divisor_mag) - __builtin_clzll(t.dividend_mag);
      t.latency += msb_gap / kStepBits;
    }
  }

  static void divide_nibble(const Q& q, D& d) {
    uint64_t remainder = q.remainder;
    uint64_t quotient_shift = q.quotient_shift;
    // Four binary restoring steps produce the same nibble as the two RTL radix-4 stages.
    for (unsigned bit = 0; bit < kStepBits; ++bit) {
      const bool carry = remainder >> (kBits - 1);
      remainder = (remainder << 1) | (quotient_shift >> (kBits - 1));
      const bool subtract = carry || remainder >= q.divisor;
      if (subtract) remainder -= q.divisor;
      quotient_shift = (quotient_shift << 1) | subtract;
    }
    d.remainder = remainder;
    d.quotient_shift = quotient_shift;
  }

  static bool younger_than_flush(const In_0& in, const Q& q) {
    return q.rob_flag == in.flush_rob_flag ? q.rob_idx > in.flush_rob_idx
                                         : q.rob_idx < in.flush_rob_idx;
  }
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 6 outputs:
    //   done_dest_en done_dest_preg done_rob_flag done_rob_idx result wake_preg
    out.done_dest_en = q.dest_en;
    out.done_dest_preg = q.dest_preg;
    out.done_rob_flag = q.rob_flag;
    out.done_rob_idx = q.rob_idx;
    out.wake_preg = q.dest_preg;

    const uint64_t raw = q.select_remainder ? q.remainder : q.quotient_shift;
    const uint64_t corrected = q.negate_result ? -raw : raw;
    out.result = q.word ? (((corrected & kWordMask) ^ kWordSign) - kWordSign) : corrected;
    // <<< END OF YOUR STATE OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_0(const In_0& in, const Q& q, Tmp& t, Out_0& out) {
    // >>> YOUR PHASE 0 OUTPUTS: write exactly these 3 outputs:
    //   complete wake_valid wb_in2
    //   inputs that become readable at this phase (14):
    //     dest_en dest_preg en flush_all flush_br flush_rob_flag flush_rob_idx func3 is_word rob_flag rob_idx rst_n
    //     src1_rdata src2_rdata
    bool live = q.countdown != 0;
    if (live && (in.flush_all || (in.flush_br && younger_than_flush(in, q)))) {
      live = false;
    }
    if (live) {
      t.run = q.countdown > 1;
      out.complete = q.countdown == 1;
      out.wake_valid = q.countdown == 2 && q.dest_en;
      out.wb_in2 = q.countdown == 3;
    } else {
      out.complete = false;
      out.wake_valid = false;
      if (in.en) prepare_division(in, t);
      out.wb_in2 = t.latency == 1;
    }
    // <<< END OF YOUR PHASE 0 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_next(const In& in, const Q& q, const Tmp& t, D& d) {
    // >>> YOUR NEXT STATE: d == q on entry; write only the registers that change (arrays: d.a.at(i) = v); read q, not d
    if (!in.rst_n) {
      d = {};
    } else if (t.latency) {
      d.countdown = t.latency + 1;
      d.rob_idx = in.rob_idx;
      d.rob_flag = in.rob_flag;
      d.dest_preg = in.dest_preg;
      d.dest_en = in.dest_en;
      d.word = in.is_word;
      d.select_remainder = in.func3 & 2;
      d.negate_result = t.negate_result;

      if (t.early_out) {
        d.remainder = t.dividend_mag;
        d.quotient_shift = t.divisor_mag ? 0 : ~0ull;
        d.divisor = 0;
      } else {
        // Start with the dividend prefix in the remainder and align the
        // remaining nibbles at the top of the quotient shift register.
        const unsigned bits = t.latency * kStepBits;
        d.remainder = bits == kBits ? 0 : t.dividend_mag >> bits;
        d.quotient_shift = t.dividend_mag << (kBits - bits);
        d.divisor = t.divisor_mag;
      }
    } else if (t.run) {
      d.countdown = q.countdown - 1;
      if (q.divisor) divide_nibble(q, d);
    } else if (q.countdown) {
      // Completion or flush retires the control state, not the output payload.
      d.countdown = 0;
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
static_assert(std::is_same_v<div_unit::In, div_unit_In> && std::is_same_v<div_unit::Out, div_unit_Out> && div_unit::kFrameV3, "div_unit: the generated frame was changed");
