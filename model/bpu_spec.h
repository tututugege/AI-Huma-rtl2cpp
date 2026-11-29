// bpu_spec model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module bpu_spec, cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/bpu_spec_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/bpu_spec_ports.h"
#include "gen/bpu_spec_views.h"   // named views of the packed ports (tools/port_views.py)
struct bpu_spec {
  using In = bpu_spec_In; using Out = bpu_spec_Out; using Care = bpu_spec_Care; using Out_S = bpu_spec_Out_S;
  static constexpr bool kFrameV3 = true;
  struct Q {
      // >>> YOUR REGISTERS: small registers as plain fields (default 0); every array as llmcpp::DArr<Elem, N> (read q.a[i], write d.a.at(i) = v)
    static constexpr int kFoldBits = bpu_spec_v::EX_FH_K * bpu_spec_v::EX_TN * bpu_spec_v::EX_FH_W;
    using Folds = llmcpp::BV<kFoldBits>;
    struct RasEntry {
      uint64_t addr{};
      uint8_t next{};
    };
    struct RasPointers {
      uint8_t read{}, write{}, count{};
    };

    llmcpp::BV<bpu_spec_v::HR_BITS> ring;
    uint8_t head{};
    Folds spec_folds;
    llmcpp::BV<bpu_spec_v::ARCH_SR_W> arch_history;
    Folds arch_folds;

    RasPointers ras;
    llmcpp::DArr<RasEntry, bpu_spec_v::RASQ_N> spec_stack;
    uint8_t arch_top{}, arch_count{};
    llmcpp::DArr<uint64_t, bpu_spec_v::RAS_DEPTH> arch_stack;
      // <<< END OF YOUR REGISTERS
  };
  using D = Q;
  struct Tmp {
      // >>> YOUR PER-CYCLE VALUES: reset every cycle before ph_state; written by a phase, read by later phases / ph_next
      // <<< END OF YOUR PER-CYCLE VALUES
  };
    // >>> YOUR HELPERS: static functions shared by the phases
  static constexpr unsigned kRingMask = bpu_spec_v::HR_BITS - 1;
  static constexpr unsigned kQueueMask = bpu_spec_v::RASQ_N - 1;
  static constexpr unsigned kArchStackMask = bpu_spec_v::RAS_DEPTH - 1;
  static constexpr int kHistoryLengths[bpu_spec_v::EX_TN] = {5, 11, 22, 44, 89, 178};
  static constexpr int kFoldLengths[bpu_spec_v::EX_FH_K] = {12, 11, 10};
  static constexpr unsigned kFoldTail = Q::kFoldBits % 64;
  static constexpr uint64_t kFoldTailMask = (1ull << kFoldTail) - 1;
  static constexpr unsigned kRasPush = 1, kRasPop = 2;
  static constexpr unsigned kSlotShift = 1;

  static unsigned reverse_symbol(unsigned symbol) {
    return ((symbol & 1) << 2) | (symbol & 2) | ((symbol >> 2) & 1);
  }

  static unsigned history_symbol(uint64_t pc, uint64_t target) {
    const uint64_t slot = pc >> kSlotShift;
    uint32_t mix = slot ^ (target >> kSlotShift) ^ (slot >> 7);
    // XOR the 3-bit chunks of the 32-bit hash into one symbol.
    mix ^= mix >> 24;
    mix ^= mix >> 12;
    mix ^= mix >> 6;
    mix ^= mix >> 3;
    return mix & 7;
  }

  static unsigned rotate_fold(unsigned x, unsigned shift, unsigned width) {
    return shift ? ((x << shift) | (x >> (width - shift))) & ((1u << width) - 1) : x;
  }

  static unsigned fold_batch(unsigned bits, unsigned width) {
    // At most 24 incoming/outgoing bits, so at most three chunks contribute.
    return (bits ^ (bits >> width) ^ (bits >> (2 * width))) & ((1u << width) - 1);
  }

  template<int Kind, int Table>
  static void update_fold(Q::Folds& folds, unsigned nbits, unsigned incoming, unsigned outgoing) {
    using namespace bpu_spec_v;
    constexpr unsigned width = kFoldLengths[Kind];
    constexpr unsigned offset = (Kind * EX_TN + Table) * EX_FH_W;
    const unsigned old = pv_get(folds.w, offset, EX_FH_W);
    const unsigned removed = rotate_fold(fold_batch(outgoing, width), kHistoryLengths[Table] % width, width);
    const unsigned next = rotate_fold(old, nbits % width, width) ^ fold_batch(incoming, width) ^ removed;
    pv_put(folds.w, offset, EX_FH_W, next);
  }

  // Specialize the table number so folded fields use constant word offsets.
  template<int Table = 0, class Outgoing>
  static inline __attribute__((always_inline)) void update_folds(Q::Folds& folds, unsigned nbits, unsigned incoming, const Outgoing& get_outgoing) {
    const unsigned outgoing = get_outgoing(kHistoryLengths[Table]);
    update_fold<0, Table>(folds, nbits, incoming, outgoing);
    update_fold<1, Table>(folds, nbits, incoming, outgoing);
    update_fold<2, Table>(folds, nbits, incoming, outgoing);
    if constexpr (Table + 1 < bpu_spec_v::EX_TN)
      update_folds<Table + 1>(folds, nbits, incoming, get_outgoing);
  }

  static void push_arch_history(const Q& q, D& d, unsigned nbits, unsigned incoming) {
    using namespace bpu_spec_v;
    // The newest bit is at position zero in the architectural history.
    uint64_t carry = incoming;
    for (int word = 0; word < (ARCH_SR_W + 63) / 64; ++word) {
      const uint64_t old = q.arch_history.w[word];
      d.arch_history.w[word] = (old << nbits) | carry;
      carry = old >> (64 - nbits);
    }
    d.arch_history.w[ARCH_SR_W / 64] &= (1ull << (ARCH_SR_W % 64)) - 1;
    update_folds(d.arch_folds, nbits, incoming, [&](unsigned length) {
      // A long batch can evict some of its own oldest bits from a short history.
      return nbits <= length
          ? pv_get(q.arch_history.w, length - nbits, nbits)
          : (pv_get(q.arch_history.w, 0, length) << (nbits - length)) | (incoming >> length);
    });
  }

  static void restore_arch_history(const Q& q, D& d) {
    using namespace bpu_spec_v;
    d.head = 0;
    d.spec_folds = q.arch_folds;
    // The ring runs in the opposite direction from the architectural shift register.
    for (int word = 0; word < HR_BITS / 64; ++word)
      d.ring.w[HR_BITS / 64 - 1 - word] = __builtin_bitreverse64(q.arch_history.w[word]);
  }

  static void restore_history(const llmcpp::BV<Q::kFoldBits + bpu_spec_v::HR_PTR_W>& packed, D& d) {
    const auto ck = bpu_spec_v::h_ck(packed);
    d.head = ck.head();
    // Copy the fold payload in word-sized slices; its top word also holds the head.
    for (int word = 0; word < Q::kFoldBits / 64; ++word) d.spec_folds.w[word] = packed.w[word];
    d.spec_folds.w[Q::kFoldBits / 64] = packed.w[Q::kFoldBits / 64] & kFoldTailMask;
  }

  static void push_spec_history(const Q& q, D& d, unsigned symbol) {
    using namespace bpu_spec_v;
    const unsigned head = d.head;
    const unsigned incoming = reverse_symbol(symbol);
    update_folds(d.spec_folds, HSYM_W, incoming, [&](unsigned length) {
      const unsigned base = (head - length) & kRingMask;
      const unsigned word = base / 64, bit = base % 64;
      unsigned outgoing = q.ring.w[word] >> bit;
      if (bit > 64 - HSYM_W)
        outgoing |= q.ring.w[(word + 1) % (HR_BITS / 64)] << (64 - bit);
      return reverse_symbol(outgoing);
    });
    // The symbol’s low bit is oldest. A push may cross a word or ring boundary.
    for (unsigned i = 0; i < HSYM_W; ++i) {
      const unsigned bit = (head + i) & kRingMask;
      pv_put(d.ring.w, bit, 1, symbol >> i);
    }
    d.head = (head + HSYM_W) & kRingMask;
  }

  static void commit_branches(const In& in, const Q& q, D& d) {
    using namespace bpu_spec_v;
    unsigned top = q.arch_top, count = q.arch_count;
    unsigned incoming = 0, nbits = 0;
    const uint64_t types = in.br_type;
    // Packed masks index lane zero at bit zero; the unpacked payload arrays
    // instead put lane zero in the high bits (handled by the named views).
    for (unsigned pending = in.upd_valid; pending; pending &= pending - 1) {
      const unsigned lane = __builtin_ctz(pending);
      const unsigned mask = 1u << lane;
      const unsigned type = br_type(types, lane);
      if (type == BR_NONCTL) continue;
      const uint64_t pc = base_pc(in.base_pc, lane);
      if (in.actual_dir & mask) {
        incoming = (incoming << HSYM_W) | reverse_symbol(history_symbol(pc, target(in.target, lane)));
        nbits += HSYM_W;
      }
      // RAS actions don't depend on the direction bit. The hardware prefix
      // computes the same pointer/count as applying these operations in order.
      if (type == BR_CALL || type == BR_ICALL) {
        top = (top + 1) & kArchStackMask;
        if (count < RAS_DEPTH) ++count;
        d.arch_stack.at(top) = pc + ((in.upd_is_rvc & mask) ? 2 : 4);
      } else if (type == BR_RET && count) {
        top = (top - 1) & kArchStackMask;
        --count;
      }
    }
    d.arch_top = top;
    d.arch_count = count;
    if (nbits) push_arch_history(q, d, nbits, incoming);
  }

  static void restore_arch_ras(const Q& q, D& d) {
    using namespace bpu_spec_v;
    const unsigned count = q.arch_count;
    const unsigned oldest = (q.arch_top - count + 1) & kArchStackMask;
    d.ras.read = count ? count - 1 : 0;
    d.ras.write = count;
    d.ras.count = count;
    // Even slots above the count are copied: an empty top or later checkpoint
    // may expose stale addresses. The upper half of the queue is untouched.
    for (unsigned i = 0; i < RAS_DEPTH; ++i) {
      auto& entry = d.spec_stack.at(i);
      entry.addr = q.arch_stack[(oldest + i) & kArchStackMask];
      entry.next = i ? i - 1 : 0;
    }
  }

  static void restore_ras(bpu_spec_v::ras_ck_t ck, D& d) {
    d.ras.read = ck.tosr();
    d.ras.write = ck.tosw();
    d.ras.count = ck.cnt();
  }

  static void apply_ras_op(const Q& q, D& d, unsigned op, uint64_t value, bool from_arch = false) {
    auto& ras = d.ras;
    if (op == kRasPush) {
      auto& entry = d.spec_stack.at(ras.write);
      entry.addr = value;
      entry.next = ras.read;
      ras.read = ras.write;
      ras.write = (ras.write + 1) & kQueueMask;
      if (ras.count < bpu_spec_v::RAS_DEPTH) ++ras.count;
    } else if (op == kRasPop && ras.count) {
      // On an architectural restore, the restored top has a linear link.
      ras.read = from_arch ? (ras.read ? ras.read - 1 : 0) : q.spec_stack[ras.read].next;
      --ras.count;
    }
  }

  static void reset(D& d) {
    d.head = 0;
    d.ring = {};
    d.spec_folds = {};
    d.arch_history = {};
    d.arch_folds = {};
    d.ras = {};
    d.arch_top = 0;
    d.arch_count = 0;
    for (int i = 0; i < bpu_spec_v::RAS_DEPTH; ++i) d.arch_stack.at(i) = 0;
    for (int i = 0; i < bpu_spec_v::RASQ_N; ++i) d.spec_stack.at(i) = {};
  }
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 4 outputs:
    //   spec_ck spec_ex_fh spec_ras_nonempty spec_ras_top
    using namespace bpu_spec_v;
    const uint64_t top = q.spec_stack[q.ras.read].addr;
    out.spec_ras_nonempty = q.ras.count != 0;
    out.spec_ras_top = top;
    out.spec_ex_fh = q.spec_folds;

    out.spec_ck = {};
    const auto ck = spec_ck_w(out.spec_ck);
    ck.r().top(top);
    ck.r().tosr(q.ras.read);
    ck.r().tosw(q.ras.write);
    ck.r().cnt(q.ras.count);
    const auto hist = ck.h();
    for (int word = 0; word < Q::kFoldBits / 64; ++word)
      pv_put(hist.w, hist.o + 64 * word, 64, q.spec_folds.w[word]);
    pv_put(hist.w, hist.o + 64 * (Q::kFoldBits / 64), kFoldTail, q.spec_folds.w[Q::kFoldBits / 64]);
    hist.head(q.head);
    // <<< END OF YOUR STATE OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_next(const In& in, const Q& q, const Tmp& t, D& d) {
    // >>> YOUR NEXT STATE: d == q on entry; write only the registers that change (arrays: d.a.at(i) = v); read q, not d
    using namespace bpu_spec_v;
    if (!in.rst_n) {
      reset(d);
      return;
    }
    if (in.upd_valid) commit_branches(in, q, d);

    if (in.refetch) {
      if (in.hr_mode == M_CK) {
        restore_history(in.hr_ck, d);
        if (in.hr_push_n) push_spec_history(q, d, in.hr_push_bits);
      } else {
        restore_arch_history(q, d);
      }
      const bool from_arch = in.rr_mode == M_ARCH;
      if (from_arch) restore_arch_ras(q, d);
      else if (in.rr_mode == M_CK) restore_ras(rr_ck(in.rr_ck), d);
      apply_ras_op(q, d, in.rr_op, in.rr_val, from_arch);
    } else if (in.issue) {
      if (in.g0_h_en) push_spec_history(q, d, in.g0_h_bits);
      apply_ras_op(q, d, in.g0_r_op, in.g0_r_val);
    } else {
      if (in.h_mode == M_CK) restore_history(in.h_ck, d);
      if (in.h_mode && in.h_push_en) push_spec_history(q, d, in.h_push_bits);
      if (in.r_mode == M_CK) restore_ras(r_ck(in.r_ck), d);
      apply_ras_op(q, d, in.r_op, in.r_val);
    }
    // <<< END OF YOUR NEXT STATE
  }
  // one cycle as the composed tile runs it (the unit check uses this): in/out/q/d/t are the members below
  In in; Out out; Q q, d; Tmp t;
  void cycle() {
    t = Tmp{}; ph_state(q, t, out);
    { llmcpp::DArrSync s_; d = q; }
    ph_next(in, q, t, d);
  }
  void seq() { llmcpp::DArrSync s_; q = d; }
  // >>> OPTIONAL care rule: payload outputs compared only while their valid is set (never valids/readies/control)
  // static void care(const Out& ref, Care& c) { if (!ref.x_valid) c.x_bits_y = false; }
  // <<< END OF OPTIONAL care rule
};
static_assert(std::is_same_v<bpu_spec::In, bpu_spec_In> && std::is_same_v<bpu_spec::Out, bpu_spec_Out> && bpu_spec::kFrameV3, "bpu_spec: the generated frame was changed");
