// lp_l2 model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module lp_l2, cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/lp_l2_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/lp_l2_ports.h"
#include "gen/lp_l2_views.h"   // named views of the packed ports (tools/port_views.py)
struct lp_l2 {
  using In = lp_l2_In; using Out = lp_l2_Out; using Care = lp_l2_Care; using Out_S = lp_l2_Out_S;
  using In_0 = lp_l2_In_0; using Out_0 = lp_l2_Out_0;
  using In_1 = lp_l2_In_1; using Out_1 = lp_l2_Out_1;
  static constexpr bool kFrameV3 = true;
  struct Q {
      // >>> YOUR REGISTERS: small registers as plain fields (default 0); every array as llmcpp::DArr<Elem, N> (read q.a[i], write d.a.at(i) = v)
    // The only sequential state is the packed L2b pipeline register.
    llmcpp::BV<488> pl2b{};
      // <<< END OF YOUR REGISTERS
  };
  using D = Q;
  struct Tmp {
      // >>> YOUR PER-CYCLE VALUES: reset every cycle before ph_state; written by a phase, read by later phases / ph_next
    uint64_t dec_a{};
    unsigned page_faults{}, b_ready{}, stage_l2b{};
    uint8_t candidate[lp_l2_v::NLD]{};
      // <<< END OF YOUR PER-CYCLE VALUES
  };
    // >>> YOUR HELPERS: static functions shared by the phases
    enum class Relation { Disjoint, Covered, Partial };

    static unsigned byte_width(unsigned func3) {
      return 1u << (func3 & 3);
    }

    static bool page_overlap(unsigned load_offset, unsigned load_width,
                             unsigned store_offset, unsigned store_width) {
      // Page-offset comparisons do not wrap at the end of the page.
      return store_offset < load_offset + load_width &&
             load_offset < store_offset + store_width;
    }

    struct LoadRange {
      unsigned addr, block_after, block_before, width;
    };

    static Relation physical_relation(const LoadRange& load, unsigned store_addr,
                                      unsigned store_width) {
      // Use the supplied neighbors, but don't compare across physical address wrap.
      const unsigned load_block = load.addr >> lp_l2_v::OW;
      const unsigned store_block = store_addr >> lp_l2_v::OW;
      const bool same = store_block == load_block;
      const bool after = store_block == load.block_after && load_block != (0xffffffffu >> lp_l2_v::OW);
      const bool before = store_block == load.block_before && load_block != 0;
      const int load_byte = load.addr & 7;
      const int store_byte = store_addr & 7;
      const int delta = store_byte - load_byte;
      const int lw = load.width, sw = store_width;
      if ((same && delta <= 0 && delta + sw >= lw) ||
          (before && delta - 8 + sw >= lw)) return Relation::Covered;
      if ((same && delta > -sw && delta < lw) ||
          (after && delta + 8 < lw) || (before && delta - 8 > -sw)) return Relation::Partial;
      return Relation::Disjoint;
    }

    struct CamResult {
      int candidate = -1;
      bool unknown = false;
    };

    static CamResult search_stores(const In_0& in, const lp_l2_v::lp_pl12_t& load, bool enabled) {
      using namespace lp_l2_v;
      CamResult result;
      const bool speculate = load.spec_ok();
      // With speculation off, an unknown store is itself a hit, never a passed store.
      if (!in.count_q || (!enabled && !speculate)) return result;

      constexpr unsigned ring_mask = SQ - 1;
      constexpr unsigned counter_mask = (1u << CNTW) - 1;
      const unsigned head = in.head_q;
      const unsigned snapshot = (load.snap_flag() << SQW) | load.snap_idx();
      const unsigned distance = (snapshot - ((in.head_flag_q << SQW) | head)) & counter_mask;
      const unsigned older = distance < in.count_q ? distance : in.count_q;
      const unsigned end = (head + older) & counter_mask;
      // Collapse the RTL's high and low masks into one ring window. For a count
      // beyond queue capacity, the masks cover at most one traversal of the ring.
      if (end <= head) return result;
      const unsigned length = end - head < SQ ? end - head : SQ;

      const unsigned addr = load.paddr(), after = load.paddr_p1(), before = load.paddr_m1();
      const LoadRange range{addr, after, before, byte_width(load.func3())};
      const unsigned load_offset = load.voff();
      for (unsigned cursor = head + length; cursor != head;) {
        const unsigned index = --cursor & ring_mask;
        const auto store = sq(in.sq, index);
        if (store.suppress()) continue;
        if (!store.va_v()) {
          if (!speculate) {
            result.candidate = index;
            break;
          }
          result.unknown = true;
          if (!enabled) break;
          continue;
        }
        const unsigned store_width = byte_width(store.func3());
        const bool hit = store.pa_v()
            ? physical_relation(range, store.paddr(), store_width) != Relation::Disjoint
            : page_overlap(load_offset, range.width, store.vaddr() & 0xfff, store_width);
        if (hit) {
          result.candidate = index;
          break;
        }
      }
      return result;
    }

    static uint64_t extract_forwarded(uint64_t data, unsigned offset, unsigned func3) {
      const uint64_t shifted = data >> (8 * offset);
      const unsigned bytes = byte_width(func3);
      if (bytes == 8) return shifted;
      const unsigned bits = 8 * bytes;
      const uint64_t value = shifted & ((1ull << bits) - 1);
      const uint64_t sign = (func3 & 4) ? 0 : (1ull << (bits - 1));
      return (value ^ sign) - sign;
    }

    static uint64_t confirm(const lp_l2_v::lp_pl2b_t& load, const lp_l2_v::lp_stq_t& store,
                            bool alive, unsigned store_addr) {
      using namespace lp_l2_v::lp_conf_t;
      if (!alive || store.suppress()) return CF_REPLAY;
      if (!store.va_v()) return CF_NOADDR;
      const unsigned lw = byte_width(load.func3()), sw = byte_width(store.func3());
      if (!store.pa_v()) {
        return page_overlap(load.voff(), lw, store.vaddr() & 0xfff, sw) ? CF_NOADDR : CF_REPLAY;
      }
      const unsigned addr = load.paddr(), after = load.paddr_p1(), before = load.paddr_m1();
      const auto relation = physical_relation({addr, after, before, lw}, store_addr, sw);
      if (relation == Relation::Disjoint) return CF_REPLAY;
      if (relation == Relation::Partial) return CF_HOLD;
      if (!store.data_v()) return CF_DATA;
      return store.lrsc() && !store.sc_pass() ? CF_HOLD : CF_FWD;
    }

    static void park(const lp_l2_v::lp_l2dec_t_w& dec, unsigned cause,
                     unsigned blocker = 0, unsigned wait = 0) {
      dec.act(lp_l2_v::lp_l2act_t::L2_PARK);
      dec.cause(cause);
      dec.blk(blocker);
      dec.wait_c(wait);
    }
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 1 outputs:
    //   pl2b_q
    out.pl2b_q = q.pl2b;
    // <<< END OF YOUR STATE OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_0(const In_0& in, const Q& q, Tmp& t, Out_0& out) {
    // >>> YOUR PHASE 0 OUTPUTS: write exactly these 4 outputs:
    //   cam_en cam_unk dec_b fwd_data
    //   inputs that become readable at this phase (7):
    //     alive_w count_q head_flag_q head_q pl12 rst_n sq
    using namespace lp_l2_v;
    using namespace lp_l2act_t;
    using namespace lp_rc_t;
    using namespace lp_conf_t;

    out.cam_en = out.cam_unk = 0;
    out.dec_b = 0;
    for (unsigned p = 0; p < NLD; ++p) {
      const unsigned lane = 1u << p;

      const auto load_b = pl2b_q(q.pl2b, p);
      const unsigned blocker = load_b.cand();
      const auto store = sq(in.sq, blocker);
      const unsigned store_addr = store.paddr();
      const unsigned offset = (load_b.paddr() - store_addr) & ((1u << OW) - 1);
      // The data mux isn't gated by the pipeline valid or confirmation result.
      fwd_data_set(out.fwd_data, p, extract_forwarded(store.data(), offset, load_b.func3()));
      if (load_b.v()) {
        const auto dec = dec_b_w(out.dec_b, p);
        switch (confirm(load_b, store, (in.alive_w >> blocker) & 1, store_addr)) {
          case CF_REPLAY: dec.act(L2_RDY); break;
          case CF_NOADDR: park(dec, RC_ADDR, blocker); break;
          case CF_HOLD:   park(dec, RC_HOLD, blocker); break;
          case CF_DATA:   park(dec, RC_DATA, blocker, offset); break;
          default:
            dec.act(L2_WBD);
            t.b_ready |= lane;
            break;
        }
      }

      const auto load_a = pl12(in.pl12, p);
      const bool enabled = load_a.v() && load_a.tlb() == PL12_TLB_HIT && !load_a.mmio();
      const auto cam = search_stores(in, load_a, enabled);
      if (cam.unknown) out.cam_unk |= lane;
      if (enabled) out.cam_en |= lane;
      if (!load_a.v()) continue;

      const auto dec = dec_a_w(t.dec_a, p);
      if (load_a.tlb() == PL12_TLB_PF) {
        dec.act(L2_WBD);
        t.page_faults |= lane;
      } else if (load_a.tlb() == PL12_TLB_MISS) {
        park(dec, RC_TLB);
      } else if (load_a.mmio()) {
        dec.act(L2_MMW);
      } else if (enabled && cam.candidate >= 0) {
        t.stage_l2b |= lane;
        t.candidate[p] = cam.candidate;
      } else if (load_a.dcblk()) {
        park(dec, RC_DC);  // REPLAY_CONFLICT retries with no wait count.
      } else {
        dec.act(load_a.bloom() ? L2_RDY : L2_DCW);
      }
    }
    // <<< END OF YOUR PHASE 0 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_1(const In_1& in, const Q& q, Tmp& t, Out_1& out) {
    // >>> YOUR PHASE 1 OUTPUTS: write exactly these 2 outputs:
    //   dec_a wbd_l2b
    //   inputs that become readable at this phase (1):
    //     l2_ok
    using namespace lp_l2_v;
    out.dec_a = t.dec_a;
    out.wbd_l2b = 0;
    for (unsigned ready = t.b_ready; ready; ready &= ready - 1) {
      const unsigned p = __builtin_ctz(ready);
      if (!(in.l2_ok >> pl2b_q(q.pl2b, p).ldq() & 1)) continue;
      out.wbd_l2b |= 1u << p;
      if (t.page_faults >> p & 1) dec_a_w(out.dec_a, p).act(lp_l2act_t::L2_WBP);
    }
    // <<< END OF YOUR PHASE 1 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_next(const In& in, const Q& q, const Tmp& t, D& d) {
    // >>> YOUR NEXT STATE: d == q on entry; write only the registers that change (arrays: d.a.at(i) = v); read q, not d
    using namespace lp_l2_v;
    d.pl2b = {};
    if (!in.rst_n) return;
    for (unsigned staged = t.stage_l2b; staged; staged &= staged - 1) {
      const unsigned p = __builtin_ctz(staged);
      const auto load = pl12(in.pl12, p);
      const auto reg = pl2b_q_w(d.pl2b, p);
      // A killed load still latches the candidate payload, with valid cleared.
      reg.v(in.l2_ok >> load.ldq() & 1);
      reg.ldq(load.ldq());
      reg.epoch(load.epoch());
      reg.cand(t.candidate[p]);
      reg.paddr(load.paddr());
      reg.paddr_p1(load.paddr_p1());
      reg.paddr_m1(load.paddr_m1());
      reg.voff(load.voff());
      reg.func3(load.func3());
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
static_assert(std::is_same_v<lp_l2::In, lp_l2_In> && std::is_same_v<lp_l2::Out, lp_l2_Out> && lp_l2::kFrameV3, "lp_l2: the generated frame was changed");
