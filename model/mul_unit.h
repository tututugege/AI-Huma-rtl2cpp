// mul_unit model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module mul_unit, cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/mul_unit_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/mul_unit_ports.h"
#include "gen/mul_unit_views.h"   // named views of the packed ports (tools/port_views.py)
struct mul_unit {
  using In = mul_unit_In; using Out = mul_unit_Out; using Care = mul_unit_Care; using Out_S = mul_unit_Out_S;
  using In_0 = mul_unit_In_0; using Out_0 = mul_unit_Out_0;
  static constexpr bool kFrameV3 = true;
  struct Q {
      // >>> YOUR REGISTERS: small registers as plain fields (default 0); every array as llmcpp::DArr<Elem, N> (read q.a[i], write d.a.at(i) = v)
    struct Uop {
      bool valid{};
      uint8_t rob_flag{};
      uint8_t rob_idx{};
      uint8_t dest_en{};
      uint16_t dest_preg{};
    };
    Uop issued{}, done{};

    uint64_t src1{}, src2{};
    uint8_t func3{};
    bool is_word{};
    uint64_t result{};
      // <<< END OF YOUR REGISTERS
  };
  using D = Q;
  struct Tmp {
      // >>> YOUR PER-CYCLE VALUES: reset every cycle before ph_state; written by a phase, read by later phases / ph_next
    bool issued_survives{};
      // <<< END OF YOUR PER-CYCLE VALUES
  };
    // >>> YOUR HELPERS: static functions shared by the phases
    static inline bool survives(const Q::Uop& uop, const In_0& in) {
      if (!uop.valid || in.flush_all) return false;
      if (!in.flush_br) return true;
      // Across a ROB wrap, a lower index is younger instead of an older one.
      return uop.rob_flag == in.flush_rob_flag ? uop.rob_idx <= in.flush_rob_idx
                                              : uop.rob_idx >= in.flush_rob_idx;
    }

    static inline uint64_t multiply(const Q& q) {
      if (q.is_word) {
        const uint32_t low_word = q.src1 * q.src2;
        constexpr uint64_t sign_bit = 1ull << (mul_unit_v::HW - 1);
        return (low_word ^ sign_bit) - sign_bit;
      }
      if (q.func3 == 0) return q.src1 * q.src2;

      const llmcpp::u128 lhs = q.src1;
      uint64_t high = (lhs * q.src2) >> mul_unit_v::W;
      // A negative signed operand has value unsigned_operand - 2^64.
      // Apply the corrections directly to the high half, modulo 2^64.
      if (q.func3 != 3 && (q.src1 >> (mul_unit_v::W - 1))) high -= q.src2;
      if (q.func3 == 1 && (q.src2 >> (mul_unit_v::W - 1))) high -= q.src1;
      return high;
    }
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 5 outputs:
    //   done_dest_en done_dest_preg done_rob_flag done_rob_idx result
    out.done_dest_en = q.done.dest_en;
    out.done_dest_preg = q.done.dest_preg;
    out.done_rob_flag = q.done.rob_flag;
    out.done_rob_idx = q.done.rob_idx;
    out.result = q.result;
    // <<< END OF YOUR STATE OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_0(const In_0& in, const Q& q, Tmp& t, Out_0& out) {
    // >>> YOUR PHASE 0 OUTPUTS: write exactly these 1 outputs:
    //   complete
    //   inputs that become readable at this phase (14):
    //     dest_en dest_preg en flush_all flush_br flush_rob_flag flush_rob_idx func3 is_word rob_flag rob_idx rst_n
    //     src1_rdata src2_rdata
    out.complete = survives(q.done, in);
    t.issued_survives = survives(q.issued, in);
    // <<< END OF YOUR PHASE 0 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_next(const In& in, const Q& q, const Tmp& t, D& d) {
    // >>> YOUR NEXT STATE: d == q on entry; write only the registers that change (arrays: d.a.at(i) = v); read q, not d
    // The multiplier has no reset or enable, including when no uop survives.
    d.result = multiply(q);
    d.src1 = in.src1_rdata;
    d.src2 = in.src2_rdata;
    d.func3 = in.func3;
    d.is_word = in.is_word;

    if (!in.rst_n) {
      d.issued = {};
      d.done = {};
      return;
    }
    // Flushes affect in-flight validity, not payloads or the new issue.
    d.done = q.issued;
    d.done.valid = t.issued_survives;
    d.issued.valid = in.en;
    d.issued.rob_flag = in.rob_flag;
    d.issued.rob_idx = in.rob_idx;
    d.issued.dest_en = in.dest_en;
    d.issued.dest_preg = in.dest_preg;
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
static_assert(std::is_same_v<mul_unit::In, mul_unit_In> && std::is_same_v<mul_unit::Out, mul_unit_Out> && mul_unit::kFrameV3, "mul_unit: the generated frame was changed");
