// fp_pipe_unit_fma model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module fp_pipe_unit, cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/fp_pipe_unit_fma_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/fp_pipe_unit_fma_ports.h"
#include "gen/fp_pipe_unit_fma_views.h"   // named views of the packed ports (tools/port_views.py)
struct fp_pipe_unit_fma {
  using In = fp_pipe_unit_fma_In; using Out = fp_pipe_unit_fma_Out; using Care = fp_pipe_unit_fma_Care; using Out_S = fp_pipe_unit_fma_Out_S;
  using In_0 = fp_pipe_unit_fma_In_0; using Out_0 = fp_pipe_unit_fma_Out_0;
  static constexpr bool kFrameV3 = true;
  struct Q {
      // >>> YOUR REGISTERS: small registers as plain fields (default 0); every array as llmcpp::DArr<Elem, N> (read q.a[i], write d.a.at(i) = v)
    struct Tag {
      uint16_t dest_preg{};
      uint8_t rob_idx{};
      bool rob_flag{}, dest_en{};
    };
    struct Result {
      uint64_t value{};
      uint8_t flags{};
      bool illegal{};
    };

    // The metadata pipe is resettable; the arithmetic pipe runs every clock.
    Tag issue{}, transit{}, done{};
    unsigned valid{};
    // Zero-initialized RTL stages drain as boxed +0. The output stage
    // initially lacks its exact-zero bit, so it reports underflow/inexact.
    Result result_issue{0xffff'ffff'0000'0000ull}, result_transit{0xffff'ffff'0000'0000ull},
        result_done{0xffff'ffff'0000'0000ull,
                (1 << fp_pipe_unit_fma_v::FLG_UF) | (1 << fp_pipe_unit_fma_v::FLG_NX)};
      // <<< END OF YOUR REGISTERS
  };
  using D = Q;
  struct Tmp {
      // >>> YOUR PER-CYCLE VALUES: reset every cycle before ph_state; written by a phase, read by later phases / ph_next
    unsigned survivors{};
      // <<< END OF YOUR PER-CYCLE VALUES
  };
    // >>> YOUR HELPERS: static functions shared by the phases
  static constexpr unsigned kIssue = 1u, kTransit = 2u, kDone = 4u;
  static constexpr uint64_t kBox = 0xffff'ffff'0000'0000ull;
  static constexpr uint8_t kInexact = 1 << fp_pipe_unit_fma_v::FLG_NX;
  static constexpr uint8_t kUnderflow = 1 << fp_pipe_unit_fma_v::FLG_UF;
  static constexpr uint8_t kOverflow = 1 << fp_pipe_unit_fma_v::FLG_OF;
  static constexpr uint8_t kInvalid = 1 << fp_pipe_unit_fma_v::FLG_NV;

  static inline bool younger(const Q::Tag& tag, const In_0& in) {
    return tag.rob_flag == in.flush_rob_flag ? tag.rob_idx > in.flush_rob_idx
                                            : tag.rob_idx < in.flush_rob_idx;
  }

  enum Rounding : unsigned { NearestEven, TowardZero, Down, Up, NearestAway, Dynamic = 7 };
  enum class Kind { Zero, Finite, Infinity, QuietNaN, SignalingNaN };

  struct Format {
    int fraction_bits, exponent_max, bias;
    uint64_t box, canonical_nan;

    inline uint64_t fraction_mask() const { return (1ull << fraction_bits) - 1; }
    inline uint64_t pack(bool sign, int exponent, uint64_t fraction) const {
      const uint64_t sign_bit = sign;
      const uint64_t exp_bits = exponent;
      return box | (sign_bit << (fraction_bits + (box ? 8 : 11))) |
             (exp_bits << fraction_bits) | fraction;
    }
  };
  static constexpr Format kSingle{23, 255, 127, kBox, kBox | fp_pipe_unit_fma_v::CANON_NAN32};
  static constexpr Format kDouble{52, 2047, 1023, 0, fp_pipe_unit_fma_v::CANON_NAN64};

  struct Operand {
    // A finite nonzero operand has its leading one at bit 52, for either format.
    uint64_t significand;
    int exponent;
    bool sign;
    Kind kind;

    inline bool nan() const { return kind == Kind::QuietNaN || kind == Kind::SignalingNaN; }
  };

  static inline Operand unpack(uint64_t raw, const Format& fmt) {
    if (fmt.box && (raw & fmt.box) != fmt.box) return {0, 0, false, Kind::QuietNaN};
    const bool sign = (raw >> (fmt.box ? 31 : 63)) & 1;
    const int exp = (raw >> fmt.fraction_bits) & fmt.exponent_max;
    const uint64_t frac = raw & fmt.fraction_mask();
    if (exp == fmt.exponent_max) {
      if (!frac) return {0, 0, sign, Kind::Infinity};
      const bool quiet = frac >> (fmt.fraction_bits - 1);
      return {0, 0, sign, quiet ? Kind::QuietNaN : Kind::SignalingNaN};
    }
    if (exp) return {(frac << (52 - fmt.fraction_bits)) | (1ull << 52),
                     exp - fmt.bias, sign, Kind::Finite};
    if (!frac) return {0, 0, sign, Kind::Zero};
    const int shift = __builtin_clzll(frac) - 11;
    return {frac << shift, 1 - fmt.bias + 52 - fmt.fraction_bits - shift, sign, Kind::Finite};
  }

  static inline bool increment(unsigned rm, bool sign, uint64_t sig, bool guard, bool sticky) {
    switch (rm) {
      case NearestEven: return guard && (sticky || (sig & 1));
      case Down: return sign && (guard || sticky);
      case Up: return !sign && (guard || sticky);
      case NearestAway: return guard;
      default: return false;
    }
  }

  static constexpr int kAccumulatorBits = fp_pipe_unit_fma_v::AW;
  struct Magnitude {
    llmcpp::u128 lo;
    uint64_t hi;

    static inline Magnitude place(uint64_t sig, int shift) {
      const llmcpp::u128 wide = sig;
      if (shift > 64) return {wide << shift, sig >> (128 - shift)};
      return {wide << shift, 0};
    }
    inline bool zero() const { return !hi && !lo; }
    inline bool at_least(const Magnitude& other, bool other_tail) const {
      return hi != other.hi ? hi > other.hi : lo > other.lo || (lo == other.lo && !other_tail);
    }
    inline Magnitude add(const Magnitude& other) const {
      const llmcpp::u128 sum = lo + other.lo;
      return {sum, hi + other.hi + (sum < lo)};
    }
    inline Magnitude subtract(const Magnitude& other, bool other_tail) const {
      const bool borrow = lo < other.lo || (lo == other.lo && other_tail);
      return {lo - other.lo - other_tail, hi - other.hi - borrow};
    }
    inline int top_bit() const {
      if (hi) return 191 - __builtin_clzll(hi);
      const uint64_t mid = lo >> 64;
      if (mid) return 127 - __builtin_clzll(mid);
      const uint64_t low = lo;
      return 63 - __builtin_clzll(low);
    }
    // Low 64 bits of the value shifted right (negative shift means left).
    inline uint64_t extract(int shift) const {
      if (shift >= 128) return hi >> (shift - 128);
      if (shift >= 64) {
        const llmcpp::u128 upper = hi;
        return ((upper << 64) | (lo >> 64)) >> (shift - 64);
      }
      const uint64_t low = lo;
      return shift >= 0 ? lo >> shift : low << -shift;
    }
    inline bool any_below(int bit) const {
      if (bit <= 0) return false;
      if (bit >= 128) return lo || ((hi >> (bit - 128)) << (bit - 128)) != hi;
      return ((lo >> bit) << bit) != lo;
    }
  };

  struct Aligned {
    Magnitude product, addend;
    int top_exponent;
    bool product_sticky, addend_sticky;
  };

  static inline Aligned align(const Operand& a, const Operand& b, const Operand& c) {
    // Product bit 104 has weight 2^(a.exp + b.exp). Leave two bits
    // below the product at the low end and room for the addend above it.
    constexpr int kProductUnit = 106;
    constexpr int kTop = kAccumulatorBits - 1;
    constexpr int kAddendShift = kTop - 52;
    const int product_top = a.exponent + b.exponent + kTop - kProductUnit;
    const bool product_zero = a.kind == Kind::Zero || b.kind == Kind::Zero;
    if (product_zero || (c.kind != Kind::Zero && c.exponent >= product_top))
      return {{}, Magnitude::place(c.significand, kAddendShift), c.exponent, !product_zero, false};

    const llmcpp::u128 ma = a.significand;
    const Magnitude product{(ma * b.significand) << 2, 0};
    if (c.kind == Kind::Zero) return {product, {}, product_top, false, false};
    const int shift = kAddendShift - (product_top - c.exponent);
    if (shift >= 0) return {product, Magnitude::place(c.significand, shift), product_top, false, false};
    if (shift <= -53) return {product, {}, product_top, false, true};
    const uint64_t retained = c.significand >> -shift;
    return {product, {retained, 0}, product_top, false, (retained << -shift) != c.significand};
  }

  static inline Q::Result round_pack(Magnitude sum, int top_exponent, bool sign,
                                     bool extra_sticky, unsigned rm, const Format& fmt) {
    if (sum.zero()) return {fmt.pack(sign, 0, 0), 0, false};
    const int top = sum.top_bit();
    const int discarded = top - fmt.fraction_bits;
    const uint64_t sig_guard = sum.extract(discarded - 1);
    const uint64_t sig = sig_guard >> 1;
    const bool guard = sig_guard & 1;
    const bool sticky = extra_sticky || sum.any_below(discarded - 1);
    const int biased = top_exponent - (kAccumulatorBits - 1 - top) + fmt.bias;
    const uint64_t frac_mask = fmt.fraction_mask();
    const uint64_t implicit_one = frac_mask + 1;
    const bool inc = increment(rm, sign, sig, guard, sticky);

    if (biased > 0) {
      const uint64_t rounded = sig + inc;
      const int exponent = biased + (rounded == (implicit_one << 1));
      if (exponent >= fmt.exponent_max) {
        const bool saturate = rm == TowardZero || (rm == Down && !sign) || (rm == Up && sign);
        return {fmt.pack(sign, fmt.exponent_max - saturate, saturate ? frac_mask : 0),
                kOverflow | kInexact, false};
      }
      const uint8_t flags = (guard || sticky) ? kInexact : 0;
      return {fmt.pack(sign, exponent, rounded & frac_mask), flags, false};
    }

    // Shift to the subnormal grid with guard and sticky retained. The RTL
    // tests tininess using unbounded-exponent rounding at full precision.
    const int shift = 1 - biased;
    const uint64_t extended = (sig << 2) | (guard ? 2 : 0) | sticky;
    const uint64_t shifted = shift >= 64 ? 0 : extended >> shift;
    const bool sub_guard = shifted & 2;
    const bool sub_sticky = (shifted & 1) || shift >= 64 || (shifted << shift) != extended;
    const uint64_t sub_sig = shifted >> 2;
    const uint64_t rounded = sub_sig + increment(rm, sign, sub_sig, sub_guard, sub_sticky);
    const bool tiny = !(biased == 0 && sig + inc == (implicit_one << 1));
    const uint8_t flags = (sub_guard || sub_sticky) ? kInexact | (tiny ? kUnderflow : 0) : 0;
    return {fmt.pack(sign, rounded == implicit_one, rounded & frac_mask), flags, false};
  }

  enum Opcode : unsigned { MAdd = 0x10, MSub, NMSub, NMAdd, OpFP };
  enum FPFunction : unsigned { Add, Sub, Mul };

  static inline __attribute__((always_inline)) Q::Result evaluate(const In_0& in) {
    const unsigned op = (in.imm >> 12) & 31;
    if (op < MAdd || op > OpFP) return {0, 0, true};
    const unsigned fmt_code = (in.imm >> 5) & 3;
    const unsigned funct = (in.imm >> 7) & 31;
    const unsigned rm = in.func3 == Dynamic ? in.frm : in.func3;
    if (fmt_code > 1 || rm > NearestAway || (op == OpFP && funct > Mul))
      return {0, 0, true};

    return evaluate_legal(in, op, funct, rm, fmt_code ? kDouble : kSingle);
  }

  static inline Q::Result evaluate_legal(const In_0& in, unsigned op, unsigned funct,
                                         unsigned rm, const Format& fmt) {
    const bool fused = op != OpFP;
    const bool add_sub = !fused && funct != Mul;
    const bool multiply = !fused && funct == Mul;
    const Operand a = unpack(in.fsrc1, fmt);
    // Reduce add/sub to a*1 +/- b and multiply to a*b + signed zero.
    const Operand b = add_sub ? Operand{1ull << 52, 0, false, Kind::Finite} : unpack(in.fsrc2, fmt);
    const Operand c = multiply ? Operand{0, 0, false, Kind::Zero}
                               : unpack(add_sub ? in.fsrc2 : in.fsrc3, fmt);
    const bool product_sign = a.sign ^ b.sign ^ (op == NMSub || op == NMAdd);
    const bool addend_sign = multiply ? product_sign : c.sign ^ (op == MSub || op == NMAdd || (add_sub && funct == Sub));
    const bool subtract = product_sign != addend_sign;
    const bool product_zero = a.kind == Kind::Zero || b.kind == Kind::Zero;
    const bool any_mul_inf = a.kind == Kind::Infinity || b.kind == Kind::Infinity;
    const bool product_inf = any_mul_inf && !product_zero && !a.nan() && !b.nan();
    const bool invalid = (any_mul_inf && product_zero) || (product_inf && c.kind == Kind::Infinity && subtract) ||
                         a.kind == Kind::SignalingNaN || b.kind == Kind::SignalingNaN || c.kind == Kind::SignalingNaN;
    if (invalid || a.nan() || b.nan() || c.nan()) {
      const uint8_t flags = invalid ? kInvalid : 0;
      return {fmt.canonical_nan, flags, false};
    }
    if (product_inf || c.kind == Kind::Infinity)
      return {fmt.pack(product_inf ? product_sign : addend_sign, fmt.exponent_max, 0), 0, false};
    if (product_zero && c.kind == Kind::Zero)
      return {fmt.pack(subtract ? rm == Down : product_sign, 0, 0), 0, false};

    const Aligned terms = align(a, b, c);
    const bool sticky = terms.product_sticky || terms.addend_sticky;
    if (!subtract)
      return round_pack(terms.product.add(terms.addend), terms.top_exponent, product_sign, sticky, rm, fmt);

    // A truncated tail on the smaller operand borrows from the retained
    // magnitude before rounding, and still contributes to sticky.
    const bool addend_larger = !terms.product.at_least(terms.addend, terms.addend_sticky);
    const Magnitude difference = addend_larger ? terms.addend.subtract(terms.product, terms.product_sticky)
                                              : terms.product.subtract(terms.addend, terms.addend_sticky);
    const bool sign = difference.zero() ? rm == Down : (addend_larger ? addend_sign : product_sign);
    return round_pack(difference, terms.top_exponent, sign, sticky, rm, fmt);
  }
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 7 outputs:
    //   done_dest_en done_dest_preg done_rob_flag done_rob_idx fflags fresult illegal
    out.done_dest_en = q.done.dest_en;
    out.done_dest_preg = q.done.dest_preg;
    out.done_rob_flag = q.done.rob_flag;
    out.done_rob_idx = q.done.rob_idx;
    out.fflags = q.result_done.flags;
    out.fresult = q.result_done.value;
    out.illegal = q.result_done.illegal;
    // <<< END OF YOUR STATE OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_0(const In_0& in, const Q& q, Tmp& t, Out_0& out) {
    // >>> YOUR PHASE 0 OUTPUTS: write exactly these 1 outputs:
    //   complete
    //   inputs that become readable at this phase (17):
    //     dest_en dest_preg en flush_all flush_br flush_rob_flag flush_rob_idx frm fsrc1 fsrc2 fsrc3 func3 imm
    //     rob_flag rob_idx rst_n src1_rdata
    unsigned survivors = in.flush_all ? 0 : q.valid;
    if (in.flush_br && survivors) {
      if ((survivors & kIssue) && younger(q.issue, in)) survivors &= ~kIssue;
      if ((survivors & kTransit) && younger(q.transit, in)) survivors &= ~kTransit;
      if ((survivors & kDone) && younger(q.done, in)) survivors &= ~kDone;
    }
    t.survivors = survivors;
    out.complete = (survivors & kDone) != 0;
    // <<< END OF YOUR PHASE 0 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_next(const In& in, const Q& q, const Tmp& t, D& d) {
    // >>> YOUR NEXT STATE: d == q on entry; write only the registers that change (arrays: d.a.at(i) = v); read q, not d
    // Shift payloads regardless of validity: only the completion bit is killed.
    if (in.rst_n) {
      d.issue = {in.dest_preg, in.rob_idx, in.rob_flag != 0, in.dest_en != 0};
      d.transit = q.issue;
      d.done = q.transit;
      d.valid = ((t.survivors & (kIssue | kTransit)) << 1) | in.en;
    } else {
      d.issue = {};
      d.transit = {};
      d.done = {};
      d.valid = 0;
    }

    // Arithmetic has no enable or reset. Precompute the result and retain its latency.
    d.result_issue = evaluate(in);
    d.result_transit = q.result_issue;
    d.result_done = q.result_transit;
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
static_assert(std::is_same_v<fp_pipe_unit_fma::In, fp_pipe_unit_fma_In> && std::is_same_v<fp_pipe_unit_fma::Out, fp_pipe_unit_fma_Out> && fp_pipe_unit_fma::kFrameV3, "fp_pipe_unit_fma: the generated frame was changed");
