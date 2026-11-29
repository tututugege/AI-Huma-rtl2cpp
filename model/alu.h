// alu model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module alu, cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/alu_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/alu_ports.h"
#include "gen/alu_views.h"   // named views of the packed ports (tools/port_views.py)
struct alu {
  using In = alu_In; using Out = alu_Out; using Care = alu_Care; using Out_S = alu_Out_S;
  using In_0 = alu_In_0; using Out_0 = alu_Out_0;
  static constexpr bool kFrameV3 = true;
  struct Q {
      // >>> YOUR REGISTERS: small registers as plain fields (default 0); every array as llmcpp::DArr<Elem, N> (read q.a[i], write d.a.at(i) = v)
      // <<< END OF YOUR REGISTERS
  };
  using D = Q;
  struct Tmp {
      // >>> YOUR PER-CYCLE VALUES: reset every cycle before ph_state; written by a phase, read by later phases / ph_next
      // <<< END OF YOUR PER-CYCLE VALUES
  };
    // >>> YOUR HELPERS: static functions shared by the phases
template <unsigned Bits>
static inline uint64_t sign_extend(uint64_t value) {
  constexpr uint64_t sign = 1ull << (Bits - 1);
  constexpr uint64_t mask = (1ull << Bits) - 1;
  return ((value & mask) ^ sign) - sign;
}

static inline bool signed_less(uint64_t a, uint64_t b) {
  constexpr uint64_t sign = 1ull << 63;
  return (a ^ sign) < (b ^ sign);
}

static inline uint64_t rotate(uint64_t a, unsigned amount, bool left, bool word) {
  // Duplicating the low word makes its low 32 result bits wrap at bit 31.
  if (word) {
    a &= 0xffffffffull;
    a |= a << 32;
  }
  const unsigned right = left ? (-amount & 63) : amount;
  return (a >> right) | (a << (-right & 63));
}

static inline uint64_t carryless(uint64_t a, uint64_t b, unsigned slice) {
  llmcpp::u128 product = 0;
  const llmcpp::u128 multiplicand = a;
  for (; b; b &= b - 1) product ^= multiplicand << __builtin_ctzll(b);
  return product >> slice;
}

static inline uint64_t unary(uint64_t a, unsigned selector, bool word) {
  const uint32_t low = a;
  switch (selector) {
    case 0:  // clz
      if (word) return low ? __builtin_clz(low) : 32;
      return a ? __builtin_clzll(a) : 64;
    case 1:  // ctz
      if (word) return low ? __builtin_ctz(low) : 32;
      return a ? __builtin_ctzll(a) : 64;
    case 2: return word ? __builtin_popcount(low) : __builtin_popcountll(a);
    case 4: return sign_extend<8>(a);
    case 5: return sign_extend<16>(a);
    default: return 0;
  }
}

static inline uint64_t or_combine_bytes(uint64_t a) {
  uint64_t result = 0;
  for (unsigned shift = 0; shift < 64; shift += 8) {
    const uint64_t byte_mask = 0xffull << shift;
    if (a & byte_mask) result |= byte_mask;
  }
  return result;
}

static inline uint64_t right_family(uint64_t a, uint64_t b, unsigned funct7,
                                    bool immediate, bool word) {
  using namespace alu_v;
  const unsigned amount = b & (word ? 31 : 63);
  switch (funct7) {
    case F7_ROT: return rotate(a, amount, false, word);
    case F7_BCLR: return (a >> amount) & 1;  // bext
    case F7_BINV:
      if (immediate) return (b & 31) == 24 ? __builtin_bswap64(a) : 0;
      break;
    case F7_BSET:
      if (immediate) return (b & 31) == 7 ? or_combine_bytes(a) : 0;
      break;
    case F7_MINMAX:
      if (!immediate) return a < b ? a : b;  // minu
      break;
  }

  // Immediate SRA recognizes bit 5, not just the register SRA encoding.
  if (immediate ? (funct7 & F7_ALT) != 0 : funct7 == F7_ALT) {
    const int64_t signed_a = word ? sign_extend<32>(a) : a;
    return signed_a >> amount;
  }
  return (word ? (a & 0xffffffffull) : a) >> amount;
}

static inline uint64_t execute(uint64_t a, uint64_t b, unsigned funct3,
                               unsigned funct7, bool immediate, bool word) {
  using namespace alu_v;
  // Add/sub uses bit 5 for register subtraction. Only add.uw bypasses
  // word-result sign extension in this group.
  if (funct3 == 0) {
    if (!immediate && word && funct7 == F7_PACK) return (a & 0xffffffffull) + b;
    const uint64_t sum = !immediate && (funct7 & F7_ALT) ? a - b : a + b;
    return word ? sign_extend<32>(sum) : sum;
  }

  // On immediate forms, funct7[0] is a shift amount bit rather than decode.
  if (immediate) funct7 &= ~1u;
  const unsigned amount = b & (word ? 31 : 63);
  const uint64_t low_word = a & 0xffffffffull;
  const bool alt_reg = !immediate && funct7 == F7_ALT;
  const bool minmax_reg = !immediate && funct7 == F7_MINMAX;
  const bool shadd_reg = !immediate && funct7 == F7_SHADD;
  const bool pack_reg = !immediate && funct7 == F7_PACK;

  // Most word forms truncate and sign-extend the result. The Zba .uw forms
  // instead zero-extend the input word and retain the full 64-bit result.
  uint64_t result = 0;
  switch (funct3) {
    case 1:  // left shift, rotate, single-bit operations, unary Zbb
      switch (funct7) {
        case F7_BASE: result = a << amount; break;
        case F7_PACK:
          if (word && immediate) return low_word << (b & 63);  // slli.uw
          break;
        case F7_ROT:
          result = immediate ? unary(a, b & 31, word) : rotate(a, amount, true, word);
          break;
        case F7_BCLR: result = a & ~(1ull << amount); break;
        case F7_BSET: result = a | (1ull << amount); break;
        case F7_BINV: result = a ^ (1ull << amount); break;
        case F7_MINMAX: result = carryless(a, b, 0); break;  // clmul
      }
      break;
    case 2:  // slt, sh1add, clmulr
      if (shadd_reg) return ((word ? low_word : a) << 1) + b;
      result = minmax_reg ? carryless(a, b, 63) : signed_less(a, b);
      break;
    case 3:  // sltu, clmulh
      result = minmax_reg ? carryless(a, b, 64) : a < b;
      break;
    case 4:  // xor, xnor, min, pack, sh2add
      if (shadd_reg) return ((word ? low_word : a) << 2) + b;
      if (minmax_reg) result = signed_less(a, b) ? a : b;
      else if (pack_reg) {
        result = word ? ((b & 0xffff) << 16) | (a & 0xffff) : (b << 32) | low_word;
      } else result = a ^ (alt_reg ? ~b : b);
      break;
    case 5:
      result = right_family(a, b, funct7, immediate, word);
      break;
    case 6:  // or, orn, max, sh3add
      if (shadd_reg) return ((word ? low_word : a) << 3) + b;
      result = minmax_reg ? (signed_less(a, b) ? b : a) : a | (alt_reg ? ~b : b);
      break;
    case 7:  // and, andn, maxu, packh
      if (minmax_reg) result = a < b ? b : a;
      else if (pack_reg) result = ((b & 0xff) << 8) | (a & 0xff);
      else result = a & (alt_reg ? ~b : b);
      break;
  }
  return word ? sign_extend<32>(result) : result;
}
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 0 outputs:
    //   (none)
    // <<< END OF YOUR STATE OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_0(const In_0& in, const Q& q, Tmp& t, Out_0& out) {
    // >>> YOUR PHASE 0 OUTPUTS: write exactly these 1 outputs:
    //   result
    //   inputs that become readable at this phase (10):
    //     func3 func7 imm is_word op pc src1_is_pc src1_rdata src2_is_imm src2_rdata
const uint64_t a = in.src1_is_pc ? in.pc : in.src1_rdata;
const bool immediate = in.src2_is_imm;
const uint64_t b = immediate ? sign_extend<32>(in.imm) : in.src2_rdata;
using namespace alu_v::uop_op_e;
if (in.op == UOP_ADD) {
  out.result = execute(a, b, in.func3, in.func7, immediate, in.is_word);
} else {
  // Non-ALU uops bypass word truncation; WFI disables the adder.
  out.result = in.op == UOP_WFI ? 0 : a + b;
}
    // <<< END OF YOUR PHASE 0 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_next(const In& in, const Q& q, const Tmp& t, D& d) {
    // >>> YOUR NEXT STATE: d == q on entry; write only the registers that change (arrays: d.a.at(i) = v); read q, not d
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
static_assert(std::is_same_v<alu::In, alu_In> && std::is_same_v<alu::Out, alu_Out> && alu::kFrameV3, "alu: the generated frame was changed");
