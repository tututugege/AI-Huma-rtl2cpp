// fp_div_unit model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module fp_div_unit, cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/fp_div_unit_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/fp_div_unit_ports.h"
#include "gen/fp_div_unit_views.h"   // named views of the packed ports (tools/port_views.py)
struct fp_div_unit {
  using In = fp_div_unit_In; using Out = fp_div_unit_Out; using Care = fp_div_unit_Care; using Out_S = fp_div_unit_Out_S;
  using In_0 = fp_div_unit_In_0; using Out_0 = fp_div_unit_Out_0;
  static constexpr bool kFrameV3 = true;
  struct Q {
      // >>> YOUR REGISTERS: small registers as plain fields (default 0); every array as llmcpp::DArr<Elem, N> (read q.a[i], write d.a.at(i) = v)
      struct Work {
        uint64_t remainder{};
        uint64_t divisor_or_root{};
        uint64_t quotient_or_root_bit{};
        int16_t exponent{};
        uint8_t steps_left{};  // Groups of three restoring bits.
        uint8_t rounding_mode{};
        bool is_double{};
        bool is_sqrt{};
        bool sign{};
      } work;

      // The rounded partial result stays visible when the datapath stops.
      // The RTL's zeroed datapath rounds to boxed +1.0f at reset.
      uint64_t result = 0xffff'ffff'3f80'0000ull;
      uint16_t dest_preg{};
      uint8_t rob_idx{};
      uint8_t flags{};
      uint8_t countdown{};  // 0: idle, 1: completing, >1: iterating.
      bool rob_flag{};
      bool dest_en{};
      bool illegal{};
      // <<< END OF YOUR REGISTERS
  };
  using D = Q;
  struct Tmp {
      // >>> YOUR PER-CYCLE VALUES: reset every cycle before ph_state; written by a phase, read by later phases / ph_next
      bool live{};
      // <<< END OF YOUR PER-CYCLE VALUES
  };
    // >>> YOUR HELPERS: static functions shared by the phases
    static constexpr unsigned kDiv = 0x03;
    static constexpr unsigned kSqrt = 0x0b;
    static constexpr uint64_t kBox = 0xffff'ffff'0000'0000ull;
    static constexpr uint64_t kRootOne = 1ull << 54;

    static constexpr uint64_t low_mask(unsigned bits) { return (1ull << bits) - 1; }
    static constexpr int fraction_bits(bool is_double) { return is_double ? 52 : 23; }
    static constexpr int exponent_max(bool is_double) { return is_double ? 2047 : 255; }

    static uint64_t pack(bool is_double, bool sign, uint64_t magnitude) {
      const uint64_t sign_bit = sign;
      return is_double ? (sign_bit << 63) | magnitude
                       : kBox | (sign_bit << 31) | magnitude;
    }

    struct Operand {
      enum Kind { Finite, Zero, Infinity, QuietNaN, SignalingNaN };
      uint64_t significand;
      int exponent;
      Kind kind;
      bool sign;
      bool nan() const { return kind == QuietNaN || kind == SignalingNaN; }
    };

    static Operand unpack(uint64_t bits, bool is_double) {
      if (!is_double && (bits & kBox) != kBox)
        bits = fp_div_unit_v::CANON_NAN32;
      const int width = fraction_bits(is_double);
      const int max_exp = exponent_max(is_double);
      const int bias = max_exp / 2;
      const bool sign = (bits >> (is_double ? 63 : 31)) & 1;
      const int exponent = (bits >> width) & max_exp;
      const uint64_t fraction = bits & low_mask(width);
      if (exponent == max_exp) {
        const auto kind = !fraction ? Operand::Infinity :
            (fraction >> (width - 1)) ? Operand::QuietNaN : Operand::SignalingNaN;
        return {0, 0, kind, sign};
      }

      // Widen both formats to a normalized 53-bit significand.
      const uint64_t wide = fraction << (52 - width);
      if (exponent) return {wide | (1ull << 52), exponent - bias, Operand::Finite, sign};
      if (!wide) return {0, 0, Operand::Zero, sign};
      const int shift = __builtin_clzll(wide) - 11;
      return {wide << shift, 1 - bias - shift, Operand::Finite, sign};
    }

    static bool round_increment(const Q::Work& w, uint64_t sig) {
      const bool guard = sig & 2;
      const bool inexact = sig & 3;
      switch (w.rounding_mode) {
        case 0: return guard && (sig & 5);  // Nearest, ties to even.
        case 2: return w.sign && inexact;
        case 3: return !w.sign && inexact;
        case 4: return guard;              // Nearest, ties away from zero.
        default: return false;            // Toward zero.
      }
    }

    static void round_partial(const Q::Work& w, D& d) {
      using namespace fp_div_unit_v;
      // Align the visible partial significand as [leading bit, fraction, guard, sticky].
      const uint64_t digits = w.is_sqrt ? w.divisor_or_root : w.quotient_or_root_bit;
      const unsigned sticky_bits = w.is_double ? 1 : w.is_sqrt ? 30 : 3;
      const uint64_t sig = ((digits >> sticky_bits) << 1) |
          (w.remainder != 0 || (digits & low_mask(sticky_bits)) != 0);
      const int width = fraction_bits(w.is_double);
      const uint64_t fraction_mask = low_mask(width);
      const int max_exp = exponent_max(w.is_double);
      int biased_exp = w.exponent + max_exp / 2;
      uint64_t magnitude;
      if (biased_exp > 0) {
        const uint64_t rounded = ((sig >> 2) & fraction_mask) + round_increment(w, sig);
        biased_exp += rounded >> width;
        if (biased_exp >= max_exp) {
          const bool max_finite = w.rounding_mode == 1 ||
              (w.rounding_mode == 2 && !w.sign) || (w.rounding_mode == 3 && w.sign);
          const uint64_t inf_exp = max_exp;
          magnitude = (inf_exp << width) - max_finite;
          d.flags = (1u << FLG_OF) | (1u << FLG_NX);
        } else {
          const uint64_t exp_field = biased_exp;
          magnitude = (exp_field << width) | (rounded & fraction_mask);
          d.flags = (sig & 3) ? 1u << FLG_NX : 0;
        }
      } else {
        const int shift = 1 - biased_exp;
        // Jam all discarded bits into sticky, including a shift past the leading bit.
        const uint64_t sub = shift >= width + 3 ? 1 :
            (sig >> shift) | ((sig & low_mask(shift)) != 0);
        magnitude = ((sub >> 2) & fraction_mask) + round_increment(w, sub);
        // RTL tininess test uses rounding at the unshifted precision.
        const bool tiny = !(biased_exp == 0 && ((sig >> 2) & fraction_mask) == fraction_mask &&
                            round_increment(w, sig));
        d.flags = (sub & 3) ? ((1u << FLG_NX) | (tiny ? 1u << FLG_UF : 0)) : 0;
      }
      d.result = pack(w.is_double, w.sign, magnitude);
    }

    static uint8_t latency(unsigned func7) {
      // The scheduler uses func7, independently of the arithmetic decode from imm.
      const bool is_double = func7 & 1;
      return (func7 >> 2) == kSqrt ? (is_double ? 23 : 13) : (is_double ? 19 : 11);
    }

    static void start_datapath(const In& in, D& d) {
      using namespace fp_div_unit_v;
      const unsigned fmt = (in.imm >> 5) & 3;
      const unsigned op = (in.imm >> 7) & 31;
      const unsigned rm = in.func3 == 7 ? in.frm : in.func3;
      const bool is_double = fmt == 1;
      const bool is_sqrt = op == kSqrt;
      const bool valid_op = op == kDiv || (is_sqrt && (in.imm & 31) == 0);
      const bool illegal = fmt > 1 || rm > 4 || !valid_op;
      d.illegal = illegal;
      d.flags = 0;
      d.work.steps_left = 0;
      if (illegal) {
        d.result = 0;
        return;
      }

      const auto a = unpack(in.fsrc1, is_double);
      const uint64_t nan = is_double ? CANON_NAN64 : kBox | CANON_NAN32;
      const uint64_t inf_exp = exponent_max(is_double);
      const uint64_t infinity = inf_exp << fraction_bits(is_double);
      Q::Work w;
      w.is_double = is_double;
      w.is_sqrt = is_sqrt;
      w.rounding_mode = rm;
      w.steps_left = is_double ? 18 : 9;
      if (is_sqrt) {
        if (a.nan() || (a.sign && a.kind != Operand::Zero)) {
          d.result = nan;
          if (!a.nan() || a.kind == Operand::SignalingNaN) d.flags = 1u << FLG_NV;
          return;
        }
        if (a.kind != Operand::Finite) {
          d.result = pack(is_double, a.sign, a.kind == Operand::Infinity ? infinity : 0);
          return;
        }

        // Use an even exponent and seed the root at 1.0 in Q54 fixed point.
        const int odd = a.exponent & 1;
        w.exponent = (a.exponent - odd) / 2;
        w.remainder = (a.significand << (2 + odd)) - kRootOne;
        w.divisor_or_root = kRootOne;
        w.quotient_or_root_bit = kRootOne >> 1;
      } else {
        const auto b = unpack(in.fsrc2, is_double);
        const bool sign = a.sign != b.sign;
        const bool invalid_pair = a.kind == b.kind &&
            (a.kind == Operand::Zero || a.kind == Operand::Infinity);
        if (a.nan() || b.nan() || invalid_pair) {
          d.result = nan;
          if (invalid_pair || a.kind == Operand::SignalingNaN || b.kind == Operand::SignalingNaN)
            d.flags = 1u << FLG_NV;
          return;
        }
        if (a.kind == Operand::Infinity || b.kind == Operand::Zero) {
          d.result = pack(is_double, sign, infinity);
          if (a.kind != Operand::Infinity) d.flags = 1u << FLG_DZ;
          return;
        }
        if (a.kind == Operand::Zero || b.kind == Operand::Infinity) {
          d.result = pack(is_double, sign, 0);
          return;
        }

        // Normalize the quotient to [1, 2) and subtract its leading digit.
        const bool shift = a.significand < b.significand;
        w.sign = sign;
        w.exponent = a.exponent - b.exponent - shift;
        w.remainder = (a.significand << shift) - b.significand;
        w.divisor_or_root = b.significand;
        w.quotient_or_root_bit = 1;
      }
      d.work = w;
      round_partial(w, d);
    }

    static void advance_datapath(const Q::Work& current, D& d) {
      auto w = current;
      if (w.is_sqrt) {
        // Trial subtract the cost of setting the next root bit.
        for (int i = 0; i < 3; ++i) {
          w.remainder <<= 1;
          const uint64_t bit = w.quotient_or_root_bit;
          const uint64_t trial = (w.divisor_or_root << 1) | bit;
          if (w.remainder >= trial) {
            w.remainder -= trial;
            w.divisor_or_root |= bit;
          }
          w.quotient_or_root_bit >>= 1;
        }
      } else {
        for (int i = 0; i < 3; ++i) {
          w.remainder <<= 1;
          const bool digit = w.remainder >= w.divisor_or_root;
          if (digit) w.remainder -= w.divisor_or_root;
          w.quotient_or_root_bit = (w.quotient_or_root_bit << 1) | digit;
        }
      }
      --w.steps_left;
      d.work = w;
      round_partial(w, d);
    }
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 7 outputs:
    //   done_dest_en done_dest_preg done_rob_flag done_rob_idx fflags fresult illegal
    out.done_dest_en = q.dest_en;
    out.done_dest_preg = q.dest_preg;
    out.done_rob_flag = q.rob_flag;
    out.done_rob_idx = q.rob_idx;
    out.fflags = q.flags;
    out.fresult = q.result;
    out.illegal = q.illegal;
    // <<< END OF YOUR STATE OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_0(const In_0& in, const Q& q, Tmp& t, Out_0& out) {
    // >>> YOUR PHASE 0 OUTPUTS: write exactly these 1 outputs:
    //   complete
    //   inputs that become readable at this phase (18):
    //     dest_en dest_preg en flush_all flush_br flush_rob_flag flush_rob_idx frm fsrc1 fsrc2 fsrc3 func3 func7 imm
    //     rob_flag rob_idx rst_n src1_rdata
    t.live = q.countdown != 0 && !in.flush_all;
    if (t.live && in.flush_br) {
      const bool younger = q.rob_flag == in.flush_rob_flag ? q.rob_idx > in.flush_rob_idx
                                                          : q.rob_idx < in.flush_rob_idx;
      t.live = !younger;
    }
    out.complete = t.live && q.countdown == 1;
    // <<< END OF YOUR PHASE 0 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_next(const In& in, const Q& q, const Tmp& t, D& d) {
    // >>> YOUR NEXT STATE: d == q on entry; write only the registers that change (arrays: d.a.at(i) = v); read q, not d
    if (!in.rst_n) {
      d = Q{};
    } else if (t.live) {
      d.countdown = q.countdown - 1;
      if (q.countdown > 1 && q.work.steps_left) advance_datapath(q.work, d);
    } else if (in.en) {
      // A flush may kill the old operation and accept a new one on the same edge.
      d.countdown = latency(in.func7);
      d.rob_idx = in.rob_idx;
      d.rob_flag = in.rob_flag;
      d.dest_preg = in.dest_preg;
      d.dest_en = in.dest_en;
      start_datapath(in, d);
    } else if (q.countdown) {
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
static_assert(std::is_same_v<fp_div_unit::In, fp_div_unit_In> && std::is_same_v<fp_div_unit::Out, fp_div_unit_Out> && fp_div_unit::kFrameV3, "fp_div_unit: the generated frame was changed");
