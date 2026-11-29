// isu_wake_src model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module isu_wake_src, cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/isu_wake_src_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/isu_wake_src_ports.h"
#include "gen/isu_wake_src_views.h"   // named views of the packed ports (tools/port_views.py)
struct isu_wake_src {
  using In = isu_wake_src_In; using Out = isu_wake_src_Out; using Care = isu_wake_src_Care; using Out_S = isu_wake_src_Out_S;
  using In_0 = isu_wake_src_In_0; using Out_0 = isu_wake_src_Out_0;
  using In_1 = isu_wake_src_In_1; using Out_1 = isu_wake_src_Out_1;
  static constexpr bool kFrameV3 = true;
  struct Q {
      // >>> YOUR REGISTERS: small registers as plain fields (default 0); every array as llmcpp::DArr<Elem, N> (read q.a[i], write d.a.at(i) = v)
struct FpSlot {
  uint16_t rob{};
  uint8_t spec{};
  uint8_t count{};
};
struct FastSpec {
  uint16_t rob{};
  uint8_t spec{};
};
uint64_t fast_preg{};
unsigned fast_spec_valid{};
llmcpp::DArr<FastSpec, isu_wake_src_v::ALU_NUM> fast_spec;

llmcpp::BV<225> fp_preg{}; // Stored in output order, including invalid slots.
unsigned fp_busy{}, fp_ready{}, fp_fresh{};
llmcpp::DArr<FpSlot, isu_wake_src_v::FP_TOT_SLOTS> fp_slots;

// Two 32-bit lane records at entry; only destination and lane reach the output stage.
uint64_t mul_entry{};
unsigned mul_entry_valid{}, mul_ready{};
uint32_t mul_preg{};
unsigned mul_lane{};
      // <<< END OF YOUR REGISTERS
  };
  using D = Q;
  struct Tmp {
      // >>> YOUR PER-CYCLE VALUES: reset every cycle before ph_state; written by a phase, read by later phases / ph_next
uint64_t fast_preg{};
unsigned fast_granted{};
      // <<< END OF YOUR PER-CYCLE VALUES
  };
    // >>> YOUR HELPERS: static functions shared by the phases
// Physical ports, in capability-rank order (dis_pkg::issue_port_cap).
static constexpr unsigned fp_ports[] = {2, 3, 16, 17, 18};
static constexpr unsigned mul_ports[] = {0, 2};
static_assert(isu_wake_src_v::MUL_DEPTH == 2 && isu_wake_src_v::MUL_DELAYED);

// grant_uop is a packed SV vector: port 0 occupies the least significant bits.
// The generated views do not include the fields of this packed vector.
struct Grant {
  const uint64_t* words;
  unsigned base;
  uint64_t field(unsigned offset, unsigned width) const {
    return isu_wake_src_v::pv_get(words, base + offset, width);
  }
  unsigned op() const { return field(0, 5); }
  bool dest_en() const { return field(90, 1); }
  uint64_t preg() const { return field(129, isu_wake_src_v::PRF_IDX_WIDTH); }
  unsigned rob() const {
    using namespace isu_wake_src_v;
    return field(19, ROB_IDX_WIDTH) | (field(5, 1) << ROB_IDX_WIDTH);
  }
  unsigned func7() const { return field(71, 7); }
};
static inline Grant grant(const In_1& in, unsigned port) {
  constexpr unsigned uop_bits = 138;
  return {in.grant_uop.w, port * uop_bits};
}

static inline bool flushed(const In_0& in, unsigned rob) {
  using namespace isu_wake_src_v;
  if (in.flush_all) return true;
  if (!in.flush_br) return false;
  const unsigned idx = rob & ((1u << ROB_IDX_WIDTH) - 1);
  return (rob >> ROB_IDX_WIDTH) == in.flush_rob_flag ? idx > in.flush_rob_idx
                                                   : idx < in.flush_rob_idx;
}

// From ttg_cfg_pkg: first wake is latency cycles after grant, not completion.
static inline unsigned fp_latency(const Grant& uop) {
  using namespace isu_wake_src_v::uop_op_e;
  switch (uop.op()) {
    case UOP_FMA: return 4;
    case UOP_FMISC:
    case UOP_I2F: return 2;
    case UOP_FDIV: {
      const unsigned func = uop.func7();
      const bool is_double = func & 1;
      const bool is_sqrt = (func >> 2) == 0x0b;
      if (is_sqrt) return is_double ? 23 : 13;
      return is_double ? 19 : 11;
    }
    default: return 0; // Not an FP request.
  }
}

// A MUL entry retains cancellation metadata for just its first pipeline cycle.
struct MulEntry {
  static constexpr unsigned rob_bits = isu_wake_src_v::RPW;
  static constexpr unsigned preg_bits = isu_wake_src_v::PRF_IDX_WIDTH;
  static constexpr unsigned spec_bits = isu_wake_src_v::LSU_LDU_COUNT;
  static constexpr unsigned preg_shift = rob_bits;
  static constexpr unsigned spec_shift = preg_shift + preg_bits;
  static constexpr unsigned lane_shift = spec_shift + spec_bits;
  uint32_t bits;
  unsigned rob() const { return bits & ((1u << rob_bits) - 1); }
  unsigned preg() const { return (bits >> preg_shift) & ((1u << preg_bits) - 1); }
  unsigned spec() const { return (bits >> spec_shift) & ((1u << spec_bits) - 1); }
  unsigned lane() const { return bits >> lane_shift; }
  static uint64_t pack(unsigned lane, unsigned spec, const Grant& uop) {
    return (lane << lane_shift) | (spec << spec_shift) | (uop.preg() << preg_shift) | uop.rob();
  }
};
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 2 outputs:
    //   fast_cancel_preg fp_raw_preg
out.fast_cancel_preg = q.fast_preg;
out.fp_raw_preg = q.fp_preg;
    // <<< END OF YOUR STATE OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_0(const In_0& in, const Q& q, Tmp& t, Out_0& out) {
    // >>> YOUR PHASE 0 OUTPUTS: write exactly these 5 outputs:
    //   fast_cancel_raw fast_cancel_valid fp_raw_valid slow_exu_preg slow_exu_valid
    //   inputs that become readable at this phase (9):
    //     cn_port_mask exe_div_wake_preg flush_all flush_br flush_rob_flag flush_rob_idx prf_wake_preg
    //     prf_wake_valid rst_n
using namespace isu_wake_src_v;
out.fast_cancel_raw = 0;
out.fast_cancel_valid = 0;
if (in.cn_port_mask) {
  for (unsigned active = q.fast_spec_valid; active; active &= active - 1) {
    const unsigned lane = __builtin_ctz(active);
    const auto& spec = q.fast_spec[lane];
    if (!(spec.spec & in.cn_port_mask)) continue;
    out.fast_cancel_raw |= 1u << lane;
    if (!flushed(in, spec.rob)) out.fast_cancel_valid |= 1u << lane;
  }
}

// All FP latencies exceed one cycle. Their speculation mask has expired
// by the time they reach countdown zero, just like the last MUL stage.
out.fp_raw_valid = q.fp_ready;
out.slow_exu_valid = 0;
out.slow_exu_preg = 0;
for (unsigned ready = q.mul_ready; ready; ready &= ready - 1) {
  const unsigned slot = __builtin_ctz(ready);
  const unsigned lane = ((q.mul_lane >> slot) & 1) ? mul_ports[1] : mul_ports[0];
  out.slow_exu_valid |= 1u << lane;
  slow_exu_preg_set(out.slow_exu_preg, lane, q.mul_preg >> (slot * PRF_IDX_WIDTH));
}
    // <<< END OF YOUR PHASE 0 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_1(const In_1& in, const Q& q, Tmp& t, Out_1& out) {
    // >>> YOUR PHASE 1 OUTPUTS: write exactly these 2 outputs:
    //   wake_preg wake_valid
    //   inputs that become readable at this phase (5):
    //     cand_valid exe_div_wake_valid grant_spec_mask grant_uop grant_valid
using namespace isu_wake_src_v;
using namespace isu_wake_src_v::uop_op_e;
out.wake_preg = {};
out.wake_valid = (in.prf_wake_valid << LD_WAKE_BASE) | (q.mul_ready << MUL_WAKE_BASE)
               | (in.exe_div_wake_valid << DIV_WAKE_BASE);
const auto put_channels = [&](unsigned base, unsigned lanes, uint64_t packed) {
  pv_put(out.wake_preg.w, (WAKE_NUM - base - lanes) * PRF_IDX_WIDTH,
         lanes * PRF_IDX_WIDTH, packed);
};
put_channels(LD_WAKE_BASE, LSU_LOAD_WB_WIDTH, in.prf_wake_preg);
for (unsigned slot = 0; slot < MUL_UNITS; ++slot)
  wake_preg_set(out.wake_preg, MUL_WAKE_BASE + slot, q.mul_preg >> (slot * PRF_IDX_WIDTH));
wake_preg_set(out.wake_preg, DIV_WAKE_BASE, in.exe_div_wake_preg);

// The ALU fast channels are in physical port order (ports 0 through 5).
for (unsigned lane = 0; lane < ALU_NUM; ++lane) {
  const auto uop = grant(in, lane);
  fast_cancel_preg_set(t.fast_preg, lane, uop.preg());
  const unsigned bit = 1u << lane;
  if (!((in.cand_valid | in.grant_valid) & bit) || !uop.dest_en()) continue;
  const unsigned op = uop.op();
  if (op == UOP_MUL || op == UOP_DIV || op == UOP_I2F) continue;
  if (in.cand_valid & bit) out.wake_valid |= bit << FAST_WAKE_BASE;
  if (in.grant_valid & bit) t.fast_granted |= bit;
}
put_channels(FAST_WAKE_BASE, ALU_NUM, t.fast_preg);

// Compact up to eight FP wakeups, lowest raw slot first.
unsigned channel = FP_WAKE_BASE;
for (unsigned ready = q.fp_ready; ready && channel < FP_WAKE_BASE + FPW_CH; ready &= ready - 1) {
  wake_preg_set(out.wake_preg, channel, fp_raw_preg(q.fp_preg, __builtin_ctz(ready)));
  out.wake_valid |= 1u << channel++;
}
    // <<< END OF YOUR PHASE 1 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_next(const In& in, const Q& q, const Tmp& t, D& d) {
    // >>> YOUR NEXT STATE: d == q on entry; write only the registers that change (arrays: d.a.at(i) = v); read q, not d
using namespace isu_wake_src_v;
using namespace isu_wake_src_v::uop_op_e;
if (!in.rst_n) {
  // Metadata for invalid slots is never read.
  d.fast_preg = 0;
  d.fast_spec_valid = 0;
  d.fp_preg = {};
  d.fp_busy = d.fp_ready = d.fp_fresh = 0;
  d.mul_entry = 0;
  d.mul_entry_valid = d.mul_ready = d.mul_lane = d.mul_preg = 0;
  return;
}

d.fast_preg = t.fast_preg;
d.fast_spec_valid = 0;
for (unsigned fast = in.flush_all ? 0 : t.fast_granted; fast; fast &= fast - 1) {
  const unsigned lane = __builtin_ctz(fast);
  const unsigned spec = grant_spec_mask(in.grant_spec_mask, lane);
  if (!spec) continue;
  auto& entry = d.fast_spec.at(lane);
  entry.spec = spec;
  entry.rob = grant(in, lane).rob();
  d.fast_spec_valid |= 1u << lane;
}

// Advance the occupied FP countdowns. A killed slot cannot be reused until
// next cycle: allocation below is based on q.fp_busy, not d.fp_busy.
d.fp_busy = d.fp_ready = d.fp_fresh = 0;
for (unsigned busy = in.flush_all ? 0 : q.fp_busy; busy; busy &= busy - 1) {
  const unsigned slot = __builtin_ctz(busy);
  const unsigned bit = 1u << slot;
  const auto& entry = q.fp_slots[slot];
  if (((q.fp_fresh & bit) && (entry.spec & in.cn_port_mask)) || flushed(in, entry.rob)) continue;
  if (entry.count == 1) {
    d.fp_ready |= bit;
  } else {
    d.fp_busy |= bit;
    d.fp_slots.at(slot).count = entry.count - 1;
  }
}
for (unsigned group = 0; group < FP_REQ_UNITS; ++group) {
  constexpr unsigned slot_mask = (1u << FP_PORT_SLOTS) - 1;
  const unsigned base = group * FP_PORT_SLOTS;
  const unsigned free = ~(q.fp_busy >> base) & slot_mask;
  if (!free) continue;
  const unsigned port = fp_ports[group];
  const auto uop = grant(in, port);
  const uint64_t preg = uop.preg();
  // Every free slot samples the payload, even if no request can allocate.
  if (free == slot_mask) {
    constexpr unsigned group_bits = FP_PORT_SLOTS * PRF_IDX_WIDTH;
    constexpr uint64_t repeat = ((1ull << group_bits) - 1) / ((1ull << PRF_IDX_WIDTH) - 1);
    pv_put(d.fp_preg.w, (FP_REQ_UNITS - 1 - group) * group_bits, group_bits, preg * repeat);
  } else {
    for (unsigned slots = free; slots; slots &= slots - 1)
      fp_raw_preg_set(d.fp_preg, base + __builtin_ctz(slots), preg);
  }
  if (!(in.grant_valid & (1u << port)) || !uop.dest_en()) continue;
  const unsigned latency = fp_latency(uop);
  if (!latency || flushed(in, uop.rob())) continue;
  const unsigned slot = base + __builtin_ctz(free);
  auto& entry = d.fp_slots.at(slot);
  entry.rob = uop.rob();
  entry.spec = grant_spec_mask(in.grant_spec_mask, port);
  entry.count = latency - 1;
  d.fp_busy |= 1u << slot;
  if (entry.spec) d.fp_fresh |= 1u << slot;
}

// Shift the MUL payload even if cancellation or flush makes it invalid.
d.mul_preg = 0;
d.mul_lane = d.mul_ready = 0;
for (unsigned slot = 0; slot < MUL_UNITS; ++slot) {
  const uint32_t bits = q.mul_entry >> (32 * slot);
  const MulEntry entry{bits};
  d.mul_preg |= entry.preg() << (slot * PRF_IDX_WIDTH);
  d.mul_lane |= entry.lane() << slot;
  const unsigned bit = 1u << slot;
  if ((q.mul_entry_valid & bit) && !(entry.spec() & in.cn_port_mask) && !flushed(in, entry.rob()))
    d.mul_ready |= bit;
}

// Requests are packed into the lowest slots in rank order before flush filtering.
d.mul_entry = 0;
d.mul_entry_valid = 0;
unsigned slot = 0;
for (unsigned lane = 0; lane < MUL_UNITS; ++lane) {
  const unsigned port = mul_ports[lane];
  if (!(in.grant_valid & (1u << port))) continue;
  const auto uop = grant(in, port);
  if (uop.op() != UOP_MUL || !uop.dest_en()) continue;
  const unsigned spec = grant_spec_mask(in.grant_spec_mask, port);
  d.mul_entry |= MulEntry::pack(lane, spec, uop) << (32 * slot);
  if (!flushed(in, uop.rob())) d.mul_entry_valid |= 1u << slot;
  ++slot;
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
static_assert(std::is_same_v<isu_wake_src::In, isu_wake_src_In> && std::is_same_v<isu_wake_src::Out, isu_wake_src_Out> && isu_wake_src::kFrameV3, "isu_wake_src: the generated frame was changed");
