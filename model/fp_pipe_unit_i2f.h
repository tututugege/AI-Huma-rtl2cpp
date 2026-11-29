// fp_pipe_unit_i2f model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module fp_pipe_unit, cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/fp_pipe_unit_i2f_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/fp_pipe_unit_i2f_ports.h"
#include "gen/fp_pipe_unit_i2f_views.h"   // named views of the packed ports (tools/port_views.py)
struct fp_pipe_unit_i2f {
  using In = fp_pipe_unit_i2f_In; using Out = fp_pipe_unit_i2f_Out; using Care = fp_pipe_unit_i2f_Care; using Out_S = fp_pipe_unit_i2f_Out_S;
  using In_0 = fp_pipe_unit_i2f_In_0; using Out_0 = fp_pipe_unit_i2f_Out_0;
  static constexpr bool kFrameV3 = true;
  struct Q {
      // >>> YOUR REGISTERS: small registers as plain fields (default 0); every array as llmcpp::DArr<Elem, N> (read q.a[i], write d.a.at(i) = v)
      // LAT=2 leaves one registered stage between issue and completion.
      uint64_t fresult{};
      uint16_t dest_preg{};
      uint8_t rob_idx{};
      uint8_t fflags{};
      bool illegal{};
      bool dest_en{};
      bool rob_flag{};
      bool valid{};
      // <<< END OF YOUR REGISTERS
  };
  using D = Q;
  struct Tmp {
      // >>> YOUR PER-CYCLE VALUES: reset every cycle before ph_state; written by a phase, read by later phases / ph_next
      // <<< END OF YOUR PER-CYCLE VALUES
  };
    // >>> YOUR HELPERS: static functions shared by the phases
    static constexpr unsigned kConvertOp = 0x1a;
    static constexpr unsigned kMoveOp = 0x1e;
    static constexpr uint64_t kSingleBox = 0xffffffff00000000ull;
    enum Rounding : uint8_t {
      NearestEven = 0, TowardZero = 1, Down = 2, Up = 3, NearestAway = 4, Dynamic = 7
    };

    static inline bool round_up(unsigned rm, bool negative, bool odd,
                                bool guard, bool sticky) {
      switch (rm) {
        case Rounding::NearestEven: return guard && (sticky || odd);
        case Rounding::TowardZero: return false;
        case Rounding::Down: return negative && (guard || sticky);
        case Rounding::Up: return !negative && (guard || sticky);
        case Rounding::NearestAway: return guard;
        default: return false;
      }
    }

    template <unsigned FractionBits, unsigned ExponentBits>
    static inline void pack_float(uint64_t magnitude, bool negative, unsigned rm, D& d) {
      constexpr unsigned kDiscard = 63 - FractionBits;
      constexpr unsigned kBias = (1u << (ExponentBits - 1)) - 1;
      constexpr uint64_t kFractionMask = (1ull << FractionBits) - 1;
      constexpr uint64_t kBox = FractionBits == 23 ? kSingleBox : 0;
      if (magnitude == 0) {
        d.fresult = kBox;
        return;
      }

      const unsigned leading = __builtin_clzll(magnitude);
      const uint64_t normalized = magnitude << leading;
      const uint64_t significand = normalized >> kDiscard;
      const bool guard = (normalized >> (kDiscard - 1)) & 1;
      const bool sticky = normalized & ((1ull << (kDiscard - 1)) - 1);
      const uint64_t exponent = kBias + 63 - leading;
      const uint64_t sign_bit = negative ? 1ull << (FractionBits + ExponentBits) : 0;
      const uint64_t unrounded = (exponent << FractionBits) | (significand & kFractionMask);
      // Adding to the packed fraction naturally carries into the exponent.
      d.fresult = kBox | sign_bit | (unrounded + round_up(rm, negative, significand & 1, guard, sticky));
      d.fflags = (guard || sticky) << fp_pipe_unit_i2f_v::FLG_NX;
    }

    static inline void convert_integer(const In& in, bool is_double, unsigned rs2,
                                       unsigned rm, D& d) {
      const bool long_src = rs2 & 2;
      const bool signed_src = !(rs2 & 1);
      constexpr uint64_t kWordMask = 0xffffffffull;
      const uint64_t mask = long_src ? ~0ull : kWordMask;
      const uint64_t value = in.src1_rdata & mask;
      const bool negative = signed_src && (value >> (long_src ? 63 : 31));
      // Negate a word in 32 bits, and a long in 64 bits (including INT64_MIN).
      const uint64_t magnitude = negative ? (-value & mask) : value;
      if (is_double) pack_float<52, 11>(magnitude, negative, rm, d);
      else pack_float<23, 8>(magnitude, negative, rm, d);
    }

    static inline __attribute__((always_inline)) void execute(const In& in, D& d) {
      const unsigned op = (in.imm >> 7) & 31;
      const unsigned fmt = (in.imm >> 5) & 3;
      const unsigned rs2 = in.imm & 31;
      const bool is_double = fmt == 1;
      d.fflags = 0;
      if (op == kConvertOp && fmt <= 1 && rs2 <= 3) {
        const unsigned rm = in.func3 == Rounding::Dynamic ? in.frm : in.func3;
        if (rm <= Rounding::NearestAway) {
          d.illegal = false;
          convert_integer(in, is_double, rs2, rm, d);
          return;
        }
      }
      if (op == kMoveOp && fmt <= 1 && rs2 == 0 && in.func3 == 0) {
        d.illegal = false;
        d.fresult = is_double ? in.src1_rdata : kSingleBox | (in.src1_rdata & 0xffffffffull);
        return;
      }
      d.fresult = 0;
      d.illegal = true;
    }
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 7 outputs:
    //   done_dest_en done_dest_preg done_rob_flag done_rob_idx fflags fresult illegal
    out.done_dest_en = q.dest_en;
    out.done_dest_preg = q.dest_preg;
    out.done_rob_flag = q.rob_flag;
    out.done_rob_idx = q.rob_idx;
    out.fflags = q.fflags;
    out.fresult = q.fresult;
    out.illegal = q.illegal;
    // <<< END OF YOUR STATE OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_0(const In_0& in, const Q& q, Tmp& t, Out_0& out) {
    // >>> YOUR PHASE 0 OUTPUTS: write exactly these 1 outputs:
    //   complete
    //   inputs that become readable at this phase (17):
    //     dest_en dest_preg en flush_all flush_br flush_rob_flag flush_rob_idx frm fsrc1 fsrc2 fsrc3 func3 imm
    //     rob_flag rob_idx rst_n src1_rdata
    out.complete = q.valid && !in.flush_all &&
        !(in.flush_br && (q.rob_flag == in.flush_rob_flag ? q.rob_idx > in.flush_rob_idx
                                                         : q.rob_idx < in.flush_rob_idx));
    // <<< END OF YOUR PHASE 0 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_next(const In& in, const Q& q, const Tmp& t, D& d) {
    // >>> YOUR NEXT STATE: d == q on entry; write only the registers that change (arrays: d.a.at(i) = v); read q, not d
    if (!in.rst_n) {
      d = {};
      return;
    }
    d.valid = in.en;
    d.rob_idx = in.rob_idx;
    d.rob_flag = in.rob_flag;
    d.dest_preg = in.dest_preg;
    d.dest_en = in.dest_en;
    // The payload register has no enable or flush gate, unlike completion.
    execute(in, d);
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
static_assert(std::is_same_v<fp_pipe_unit_i2f::In, fp_pipe_unit_i2f_In> && std::is_same_v<fp_pipe_unit_i2f::Out, fp_pipe_unit_i2f_Out> && fp_pipe_unit_i2f::kFrameV3, "fp_pipe_unit_i2f: the generated frame was changed");
