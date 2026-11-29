// fp_pipe_unit_fmisc model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module fp_pipe_unit, cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/fp_pipe_unit_fmisc_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/fp_pipe_unit_fmisc_ports.h"
#include "gen/fp_pipe_unit_fmisc_views.h"   // named views of the packed ports (tools/port_views.py)
struct fp_pipe_unit_fmisc {
  using In = fp_pipe_unit_fmisc_In; using Out = fp_pipe_unit_fmisc_Out; using Care = fp_pipe_unit_fmisc_Care; using Out_S = fp_pipe_unit_fmisc_Out_S;
  using In_0 = fp_pipe_unit_fmisc_In_0; using Out_0 = fp_pipe_unit_fmisc_Out_0;
  static constexpr bool kFrameV3 = true;
  struct Q {
      // >>> YOUR REGISTERS: small registers as plain fields (default 0); every array as llmcpp::DArr<Elem, N> (read q.a[i], write d.a.at(i) = v)
      // LAT=2: the accept cycle is followed by one registered stage.
      uint64_t result{};
      uint16_t dest_preg{};
      uint8_t rob_idx{};
      uint8_t flags{};
      bool rob_flag{};
      bool dest_en{};
      bool illegal{};
      bool valid{};
      // <<< END OF YOUR REGISTERS
  };
  using D = Q;
  struct Tmp {
      // >>> YOUR PER-CYCLE VALUES: reset every cycle before ph_state; written by a phase, read by later phases / ph_next
      // <<< END OF YOUR PER-CYCLE VALUES
  };
    // >>> YOUR HELPERS: static functions shared by the phases
    static constexpr unsigned kSingleFrac = 23, kDoubleFrac = 52;
    static constexpr uint64_t kSingleSign = 1ull << 31, kDoubleSign = 1ull << 63;
    static constexpr uint64_t kBox = 0xffffffff00000000ull;
    static constexpr uint64_t kSingleHidden = 1ull << kSingleFrac;
    static constexpr uint64_t kDoubleHidden = 1ull << kDoubleFrac;
    static constexpr int kBiasDelta = 1023 - 127;
    static constexpr unsigned kPrecisionDelta = kDoubleFrac - kSingleFrac;
    static constexpr uint8_t kInvalid = 1u << fp_pipe_unit_fmisc_v::FLG_NV;
    static constexpr uint8_t kOverflow = 1u << fp_pipe_unit_fmisc_v::FLG_OF;
    static constexpr uint8_t kUnderflow = 1u << fp_pipe_unit_fmisc_v::FLG_UF;
    static constexpr uint8_t kInexact = 1u << fp_pipe_unit_fmisc_v::FLG_NX;

    enum Funct5 { SignInject = 0x04, MinMax = 0x05, ConvertFormat = 0x08,
                  Compare = 0x14, ConvertToInt = 0x18, MoveClass = 0x1c };
    enum Rounding { NearestEven, TowardZero, TowardNegative, TowardPositive, NearestAway };

    struct Result {
      uint64_t bits = 0;
      uint8_t flags = 0;
      bool illegal = false;
    };

    static uint64_t unbox(uint64_t raw) {
      return (raw & kBox) == kBox ? raw & ~kBox : fp_pipe_unit_fmisc_v::CANON_NAN32;
    }

    static uint64_t sign_extend_word(uint64_t raw) {
      return ((raw & ~kBox) ^ kSingleSign) - kSingleSign;
    }

    static uint64_t canonical_nan(bool wide) {
      return wide ? fp_pipe_unit_fmisc_v::CANON_NAN64 : kBox | fp_pipe_unit_fmisc_v::CANON_NAN32;
    }

    struct Operand {
      uint64_t magnitude;
      unsigned frac_bits;
      unsigned max_exp;
      bool negative;

      int exp() const { return magnitude >> frac_bits; }
      uint64_t frac() const { return magnitude & ((1ull << frac_bits) - 1); }
      bool special() const { return exp() == max_exp; }
      bool nan() const { return special() && frac(); }
      bool snan() const { return nan() && !(frac() >> (frac_bits - 1)); }
    };

    static Operand unpack(uint64_t raw, bool wide) {
      if (wide) return {raw & (kDoubleSign - 1), kDoubleFrac, 2047, (raw & kDoubleSign) != 0};
      const uint64_t bits = unbox(raw);
      return {bits & (kSingleSign - 1), kSingleFrac, 255, (bits & kSingleSign) != 0};
    }

    static uint64_t pack(const Operand& a, bool wide) {
      const uint64_t sign = wide ? kDoubleSign : kSingleSign;
      return (wide ? 0 : kBox) | (a.negative ? sign : 0) | a.magnitude;
    }

    // Compare bit magnitudes in the common input format. For min/max, -0 sorts
    // before +0; the comparison instructions instead treat the zeros as equal.
    static bool ordered_less(const Operand& a, const Operand& b) {
      if (a.negative != b.negative) return a.negative;
      return a.negative ? a.magnitude > b.magnitude : a.magnitude < b.magnitude;
    }

    static uint64_t classify(const Operand& a) {
      if (a.nan()) return a.snan() ? 1u << 8 : 1u << 9;
      if (a.special()) return a.negative ? 1u << 0 : 1u << 7;
      if (!a.magnitude) return a.negative ? 1u << 3 : 1u << 4;
      if (!a.exp()) return a.negative ? 1u << 2 : 1u << 5;
      return a.negative ? 1u << 1 : 1u << 6;
    }

    struct Rounded {
      uint64_t magnitude;
      bool inexact;
    };

    // Shift a significand to the target precision and round discarded bits.
    // A nonpositive shift is exact; callers bound left shifts to fit in 64 bits.
    static Rounded round_shift(uint64_t sig, int shift, unsigned rm, bool negative) {
      if (shift <= 0) return {sig << -shift, false};
      const uint64_t kept = shift < 64 ? sig >> shift : 0;
      const uint64_t half = shift <= 64 ? 1ull << (shift - 1) : 0;
      const bool guard = (sig & half) != 0;
      // If the halfway bit is above bit 63, every significand bit is sticky.
      const bool sticky = (sig & (half - 1)) != 0;
      const bool inexact = guard || sticky;
      bool increment = false;
      switch (rm) {
        case NearestEven: increment = guard && (sticky || (kept & 1)); break;
        case TowardNegative: increment = negative && inexact; break;
        case TowardPositive: increment = !negative && inexact; break;
        case NearestAway: increment = guard; break;
      }
      return {kept + increment, inexact};
    }

    static Result widen_single(const Operand& a) {
      if (a.nan()) return {canonical_nan(true), a.snan() ? kInvalid : uint8_t{0}};
      const uint64_t sign = a.negative ? kDoubleSign : 0;
      if (a.special()) return {sign | (kDoubleSign - kDoubleHidden)};
      if (!a.magnitude) return {sign};

      uint64_t fraction = a.frac() << kPrecisionDelta;
      uint64_t exponent = a.exp() + kBiasDelta;
      if (!a.exp()) {
        // Move the leading one of a single subnormal into the hidden bit.
        const unsigned shift = __builtin_clzll(fraction) - (63 - kDoubleFrac);
        fraction = (fraction << shift) & (kDoubleHidden - 1);
        exponent -= shift - 1;
      }
      return {sign | (exponent << kDoubleFrac) | fraction};
    }

    static Result narrow_double(const Operand& a, unsigned rm) {
      if (a.nan()) return {canonical_nan(false), a.snan() ? kInvalid : uint8_t{0}};
      constexpr uint64_t kInfinity = 255 * kSingleHidden;
      const uint64_t sign = kBox | (a.negative ? kSingleSign : 0);
      if (a.special()) return {sign | kInfinity};
      if (!a.magnitude) return {sign};

      const int exponent = a.exp() - kBiasDelta;
      const uint64_t sig = a.frac() | (a.exp() ? kDoubleHidden : 0);
      if (exponent > 0) {
        const auto rounded = round_shift(sig, kPrecisionDelta, rm, a.negative);
        // The rounded significand includes its hidden bit, and a carry out
        // of that bit naturally increments the encoded exponent.
        const uint64_t bits = (exponent - 1) * kSingleHidden + rounded.magnitude;
        if (bits >= kInfinity) {
          const bool finite = rm == TowardZero || (rm == TowardNegative && !a.negative) ||
                              (rm == TowardPositive && a.negative);
          return {sign | (finite ? kInfinity - 1 : kInfinity), kOverflow | kInexact};
        }
        return {sign | bits, rounded.inexact ? kInexact : uint8_t{0}};
      }

      const int shift = kPrecisionDelta + 1;
      const auto rounded = round_shift(sig, shift - exponent, rm, a.negative);
      // Tininess is tested at single precision before clamping the exponent
      // to its representable range, not by inspecting the stored result.
      const bool tiny = exponent != 0 ||
                        round_shift(sig, kPrecisionDelta, rm, a.negative).magnitude < 2 * kSingleHidden;
      const uint8_t flags = rounded.inexact ? kInexact | (tiny ? kUnderflow : 0) : 0;
      return {sign | rounded.magnitude, flags};
    }

    static Result convert_to_int(const Operand& a, unsigned rs2, unsigned rm) {
      const bool word = rs2 < 2;
      const bool signed_result = !(rs2 & 1);
      const uint64_t sign_bit = word ? kSingleSign : kDoubleSign;
      const uint64_t max = signed_result ? sign_bit - 1 : (word ? ~kBox : ~0ull);
      const uint64_t min = signed_result ? sign_bit : 0;
      const auto finish = [word](uint64_t bits, uint8_t flags) -> Result {
        return {word ? sign_extend_word(bits) : bits, flags};
      };
      if (a.nan()) return finish(max, kInvalid);
      if (!a.magnitude) return {};
      const int bias = a.max_exp >> 1;
      const int exponent = (a.exp() ? a.exp() : 1) - bias;
      if (a.special() || exponent >= 64) return finish(a.negative ? min : max, kInvalid);

      const uint64_t sig = a.frac() | (a.exp() ? 1ull << a.frac_bits : 0);
      const int frac_bits = a.frac_bits;
      const auto rounded = round_shift(sig, frac_bits - exponent, rm, a.negative);
      const uint64_t limit = a.negative ? min : max;
      if (rounded.magnitude > limit) return finish(limit, kInvalid);
      return finish(a.negative ? 0 - rounded.magnitude : rounded.magnitude,
                    rounded.inexact ? kInexact : 0);
    }

    static __attribute__((noinline)) Result execute_supported(const In& in, unsigned op) {
      const unsigned fmt = (in.imm >> 5) & 3;
      const unsigned rs2 = in.imm & 31;
      const unsigned f3 = in.func3;
      const bool wide = fmt == 1;
      constexpr Result bad{0, 0, true};
      if (fmt > 1) return bad;

      switch (op) {
        case MoveClass:
          if (rs2 || f3 > 1) return bad;
          if (f3 == 0) return {wide ? in.fsrc1 : sign_extend_word(in.fsrc1)};
          return {classify(unpack(in.fsrc1, wide))};

        case SignInject: {
          if (f3 > 2) return bad;
          auto a = unpack(in.fsrc1, wide);
          const auto b = unpack(in.fsrc2, wide);
          a.negative = f3 == 2 ? a.negative != b.negative : b.negative != (f3 == 1);
          return {pack(a, wide)};
        }

        case Compare:
        case MinMax: {
          if (f3 > (op == Compare ? 2 : 1)) return bad;
          const auto a = unpack(in.fsrc1, wide);
          const auto b = unpack(in.fsrc2, wide);
          const bool a_nan = a.nan(), b_nan = b.nan();
          const uint8_t snan_flags = a.snan() || b.snan() ? kInvalid : 0;
          if (op == MinMax) {
            if (a_nan && b_nan) return {canonical_nan(wide), snan_flags};
            const bool pick_b = a_nan || (!b_nan && (f3 ? ordered_less(a, b) : ordered_less(b, a)));
            return {pack(pick_b ? b : a, wide), snan_flags};
          }
          if (a_nan || b_nan) return {0, f3 == 2 ? snan_flags : kInvalid};
          const bool equal = (!a.magnitude && !b.magnitude) ||
                             (a.magnitude == b.magnitude && a.negative == b.negative);
          if (equal) return {f3 != 1};
          return {f3 != 2 && ordered_less(a, b)};
        }

        case ConvertFormat:
        case ConvertToInt: {
          const unsigned rm = f3 == 7 ? in.frm : f3;
          if (rm > NearestAway) return bad;
          if (op == ConvertToInt) {
            if (rs2 > 3) return bad;
            return convert_to_int(unpack(in.fsrc1, wide), rs2, rm);
          }
          // For format conversion fmt names the destination, not the source.
          if (rs2 != !wide) return bad;
          return wide ? widen_single(unpack(in.fsrc1, false))
                      : narrow_double(unpack(in.fsrc1, true), rm);
        }

        default: return bad;
      }
    }

    static Result execute(const In& in) {
      constexpr unsigned supported = (1u << SignInject) | (1u << MinMax) |
                                     (1u << Compare) | (1u << MoveClass) |
                                     (1u << ConvertFormat) | (1u << ConvertToInt);
      const unsigned op = (in.imm >> 7) & 31;
      // Bubbles commonly have funct5=0. Don't unpack operands for unsupported ops.
      return ((supported >> op) & 1) ? execute_supported(in, op) : Result{0, 0, true};
    }

    static bool younger_than_flush(const In_0& in, const Q& q) {
      // Opposite wrap flags reverse the ROB index comparison.
      return q.rob_flag == in.flush_rob_flag ? q.rob_idx > in.flush_rob_idx
                                            : q.rob_idx < in.flush_rob_idx;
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
    //   inputs that become readable at this phase (17):
    //     dest_en dest_preg en flush_all flush_br flush_rob_flag flush_rob_idx frm fsrc1 fsrc2 fsrc3 func3 imm
    //     rob_flag rob_idx rst_n src1_rdata
    out.complete = q.valid && !in.flush_all &&
                   !(in.flush_br && younger_than_flush(in, q));
    // <<< END OF YOUR PHASE 0 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_next(const In& in, const Q& q, const Tmp& t, D& d) {
    // >>> YOUR NEXT STATE: d == q on entry; write only the registers that change (arrays: d.a.at(i) = v); read q, not d
    if (!in.rst_n) {
      d = {};
      return;
    }
    // Flushes only affect completion. Even a bubble overwrites the payload.
    const auto result = execute(in);
    d.result = result.bits;
    d.flags = result.flags;
    d.illegal = result.illegal;
    d.rob_idx = in.rob_idx;
    d.rob_flag = in.rob_flag;
    d.dest_preg = in.dest_preg;
    d.dest_en = in.dest_en;
    d.valid = in.en;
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
static_assert(std::is_same_v<fp_pipe_unit_fmisc::In, fp_pipe_unit_fmisc_In> && std::is_same_v<fp_pipe_unit_fmisc::Out, fp_pipe_unit_fmisc_Out> && fp_pipe_unit_fmisc::kFrameV3, "fp_pipe_unit_fmisc: the generated frame was changed");
