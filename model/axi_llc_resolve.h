// axi_llc_resolve model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module axi_llc_resolve, cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/axi_llc_resolve_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/axi_llc_resolve_ports.h"
#include "gen/axi_llc_resolve_views.h"   // named views of the packed ports (tools/port_views.py)
struct axi_llc_resolve {
  using In = axi_llc_resolve_In; using Out = axi_llc_resolve_Out; using Care = axi_llc_resolve_Care; using Out_S = axi_llc_resolve_Out_S;
  using In_0 = axi_llc_resolve_In_0; using Out_0 = axi_llc_resolve_Out_0;
  using In_1 = axi_llc_resolve_In_1; using Out_1 = axi_llc_resolve_Out_1;
  using In_2 = axi_llc_resolve_In_2; using Out_2 = axi_llc_resolve_Out_2;
  static constexpr bool kFrameV3 = true;
  struct Q {
      // >>> YOUR REGISTERS: small registers as plain fields (default 0); every array as llmcpp::DArr<Elem, N> (read q.a[i], write d.a.at(i) = v)
      // <<< END OF YOUR REGISTERS
  };
  using D = Q;
  struct Tmp {
      // >>> YOUR PER-CYCLE VALUES: reset every cycle before ph_state; written by a phase, read by later phases / ph_next
    using Line = llmcpp::BV<512>;
    Line selected_line, merged_line;
    unsigned hit_way, selected_way;
    uint32_t next_repl;
    bool hit, victim_valid, victim_dirty;
    bool hit_write, read_wants_response, write_can_pick, mshr_ok;
    bool miss_read, miss_prefetch, prefetch_finished;
    bool finished_without_response, write_line, replace_line;
      // <<< END OF YOUR PER-CYCLE VALUES
  };
    // >>> YOUR HELPERS: static functions shared by the phases
    using Line = Tmp::Line;
    static constexpr unsigned kWays = axi_llc_resolve_v::RB / 2;
    static constexpr unsigned kTagBits = axi_llc_resolve_v::TAGW;
    static constexpr unsigned kLineBytes = 64;
    static constexpr unsigned kLineShift = 6;
    static constexpr unsigned kTagShift = 32 - kTagBits;
    static constexpr unsigned kSetMask = (1u << (kTagShift - kLineShift)) - 1;
    static constexpr unsigned kWayMask = (1u << kWays) - 1;
    static constexpr uint32_t kRrpvLowBits = 0x55555555u;

    static unsigned tag_at(const In_0& in, unsigned way) {
      // lk_t is a packed vector: way zero starts at the least significant bit.
      return axi_llc_resolve_v::pv_get(in.lk_t.w, way * kTagBits, kTagBits);
    }

    static uint32_t spread_ways(uint32_t ways) {
      // Put way i at bit 2*i to align it with the low bit of its RRPV.
      ways = (ways | (ways << 8)) & 0x00ff00ffu;
      ways = (ways | (ways << 4)) & 0x0f0f0f0fu;
      ways = (ways | (ways << 2)) & 0x33333333u;
      return (ways | (ways << 1)) & kRrpvLowBits;
    }

    static unsigned pick_victim(const In_0& in, unsigned free_ways) {
      const unsigned invalid = kWayMask & ~in.lk_v;
      if (invalid) {
        // Only the first invalid way has priority; if reserved, use RRPV.
        const unsigned first = __builtin_ctz(invalid);
        if (free_ways & (1u << first)) return first;
      }
      if (!free_ways) return 0;
      uint32_t candidates = spread_ways(free_ways);
      const uint32_t high = candidates & (in.lk_repl >> 1);
      if (high) candidates = high;
      const uint32_t low = candidates & in.lk_repl;
      if (low) candidates = low;
      return __builtin_ctz(candidates) / 2;
    }

    static uint32_t update_repl(uint32_t row, bool hit, unsigned way) {
      const unsigned shift = 2 * way;
      const uint32_t way_mask = 3u << shift;
      if (hit) return row & ~way_mask;

      // Age all ways, even reserved ones, until the set maximum is 3.
      const uint32_t high = (row >> 1) & kRrpvLowBits;
      const uint32_t low = row & kRrpvLowBits;
      const unsigned max_rrpv = high ? ((high & low) ? 3 : 2) : (low ? 1 : 0);
      // No two-bit lane overflows, so one packed add ages the entire set.
      const uint32_t aged = row + (3 - max_rrpv) * kRrpvLowBits;
      return (aged & ~way_mask) | (2u << shift);
    }

    static void read_response(Line& response, const Line& line, unsigned offset) {
      // Responses start at the containing 32-bit word, not the addressed byte.
      constexpr unsigned kWords = kLineBytes / 8;
      const unsigned first = offset / 8;
      if (offset & 4) {
        for (unsigned i = 0; i < kWords; ++i) {
          const unsigned src = i + first;
          const uint64_t low = src < kWords ? line.w[src] >> 32 : 0;
          const uint64_t high = src + 1 < kWords ? line.w[src + 1] << 32 : 0;
          response.w[i] = low | high;
        }
      } else {
        for (unsigned i = 0; i < kWords; ++i) {
          const unsigned src = i + first;
          response.w[i] = src < kWords ? line.w[src] : 0;
        }
      }
    }

    static void merge_write(Line& merged, const Line& base, const In_1& in,
                            unsigned offset) {
      const unsigned count = in.wsize + 1u;
      const unsigned room = kLineBytes - offset;
      const unsigned limit = count < room ? count : room;
      uint64_t bytes = in.wstrb;
      if (limit < kLineBytes) bytes &= (1ull << limit) - 1;
      if (bytes == ~0ull) {
        merged = in.wdata;
        return;
      }
      merged = base;
      for (; bytes; bytes &= bytes - 1) {
        const unsigned src = __builtin_ctzll(bytes);
        const unsigned dst = offset + src;
        const uint64_t value = (in.wdata.w[src / 8] >> (8 * (src % 8))) & 0xff;
        const unsigned shift = 8 * (dst % 8);
        auto& word = merged.w[dst / 8];
        word = (word & ~(0xffull << shift)) | (value << shift);
      }
    }
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 0 outputs:
    //   (none)
    // <<< END OF YOUR STATE OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_0(const In_0& in, const Q& q, Tmp& t, Out_0& out) {
    // >>> YOUR PHASE 0 OUTPUTS: write exactly these 11 outputs:
    //   alloc_is_pf alloc_vdirty bingo_evict_reg bop_trig_line enq_data enq_v pick_way vict_addr vict_data vu_go
    //   vu_way
    //   inputs that become readable at this phase (18):
    //     act bypass is_pf is_write laddr lk_d lk_line lk_master lk_pf lk_repl lk_t lk_v mshr_free mshr_line_hit
    //     pf_alloc_ok_q reserved tbl_busy2 vwb_busy2
    const unsigned tag = in.laddr >> kTagShift;
    t.hit = false;
    t.hit_way = 0;
    for (unsigned valid = in.lk_v; valid; valid &= valid - 1) {
      const unsigned way = __builtin_ctz(valid);
      if (tag_at(in, way) == tag) {
        t.hit_way = way;
        t.hit = true;
        break;
      }
    }
    const unsigned free_ways = kWayMask & ~in.reserved;
    const unsigned victim_way = pick_victim(in, free_ways);
    t.selected_way = t.hit ? t.hit_way : victim_way;
    t.victim_valid = (in.lk_v >> victim_way) & 1;
    t.victim_dirty = t.victim_valid && ((in.lk_d >> victim_way) & 1);
    t.next_repl = update_repl(in.lk_repl, t.hit, t.selected_way);

    // Victim metadata always comes from the picked way; its data port uses
    // the shared line mux, which prefers the hit way even on an idle lookup.
    const unsigned set = (in.laddr >> kLineShift) & kSetMask;
    out.vict_addr = (tag_at(in, victim_way) << kTagShift) | (set << kLineShift);
    constexpr unsigned kWords = kLineBytes / 8;
    for (unsigned i = 0; i < kWords; ++i) {
      t.selected_line.w[i] = in.lk_line.w[t.selected_way * kWords + i];
    }
    out.vict_data = t.selected_line;
    read_response(out.enq_data, t.selected_line, in.laddr & (kLineBytes - 1));
    out.pick_way = victim_way;
    out.vu_way = t.hit_way;
    out.alloc_vdirty = t.victim_dirty;
    out.bingo_evict_reg = out.vict_addr >> 12;
    out.bop_trig_line = in.laddr >> kLineShift;

    const bool active_hit = in.act && t.hit;
    const bool active_miss = in.act && !t.hit;
    const bool read_hit = active_hit && !in.is_write;
    const bool read_miss = active_miss && !in.is_write;
    const bool prefetch_miss = read_miss && in.is_pf;
    t.mshr_ok = in.mshr_free && !in.mshr_line_hit;
    t.hit_write = active_hit && in.is_write && !in.tbl_busy2;
    t.read_wants_response = read_hit && !in.is_pf && (in.bypass || !in.tbl_busy2);
    t.write_can_pick = active_miss && in.is_write && !in.bypass && free_ways;
    t.miss_read = read_miss && !in.is_pf && t.mshr_ok && free_ways;
    const bool prefetch_can_allocate = t.mshr_ok && in.pf_alloc_ok_q;
    t.miss_prefetch = prefetch_miss && prefetch_can_allocate && free_ways;
    t.prefetch_finished = (read_hit && in.is_pf) || t.miss_prefetch ||
                          (prefetch_miss && !prefetch_can_allocate);
    out.enq_v = t.read_wants_response;
    out.vu_go = t.hit_write && !in.bypass;
    out.alloc_is_pf = t.miss_prefetch;
    // <<< END OF YOUR PHASE 0 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_1(const In_1& in, const Q& q, Tmp& t, Out_1& out) {
    // >>> YOUR PHASE 1 OUTPUTS: write exactly these 7 outputs:
    //   alloc_go bingo_evict cdone_set cpend_set cpend_vwait forw_go vu_data
    //   inputs that become readable at this phase (3):
    //     wdata wsize wstrb
    const unsigned offset = in.laddr & (kLineBytes - 1);
    merge_write(t.merged_line, t.selected_line, in, offset);
    out.vu_data = t.merged_line;

    bool direct_write = false;
    bool forward_write = false;
    bool partial_write = false;
    if (t.write_can_pick) {
      const bool full_write = offset == 0 && in.wsize == kLineBytes - 1 && in.wstrb == ~0ull;
      if (!full_write) partial_write = t.mshr_ok;
      else if (t.victim_dirty) forward_write = !in.vwb_busy2;
      else direct_write = !in.tbl_busy2;
    }
    const bool bypass_write = in.act && !t.hit && in.is_write && in.bypass;
    t.write_line = t.hit_write || direct_write;
    const bool write_done = t.write_line || bypass_write;
    const bool write_pending = forward_write || partial_write;
    t.finished_without_response = write_done || write_pending || t.miss_read || t.prefetch_finished;
    t.replace_line = direct_write || write_pending || (t.miss_read && !in.bypass) || t.miss_prefetch;

    out.cdone_set = write_done;
    out.cpend_set = write_pending;
    out.cpend_vwait = forward_write;
    out.forw_go = forward_write;
    out.alloc_go = t.miss_read || t.miss_prefetch || partial_write;
    out.bingo_evict = t.replace_line && t.victim_valid;
    // <<< END OF YOUR PHASE 1 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_2(const In_2& in, const Q& q, Tmp& t, Out_2& out) {
    // >>> YOUR PHASE 2 OUTPUTS: write exactly these 5 outputs:
    //   bop_trig bop_trig_pf done retry tw
    //   inputs that become readable at this phase (1):
    //     acc_a
    const bool read_done = t.read_wants_response && in.acc_a;
    const bool cache_read_hit = read_done && !in.bypass;
    const bool clear_prefetch = cache_read_hit && ((in.lk_pf >> t.hit_way) & 1);
    const bool demand_read_miss = in.act && !t.hit && !in.is_write && !in.is_pf && !in.bypass;
    out.done = t.finished_without_response || read_done;
    out.retry = in.act && !out.done;
    out.bop_trig_pf = in.lk_master == 1 && clear_prefetch;
    out.bop_trig = in.lk_master == 1 && (clear_prefetch || demand_read_miss);

    out.tw = {};
    const auto tw = axi_llc_resolve_v::tw_w(out.tw);
    tw.line_en(t.write_line);
    tw.repl_en(cache_read_hit || (t.hit_write && !in.bypass) || (t.replace_line && !in.tbl_busy2));
    tw.pf_clr(clear_prefetch);
    tw.set((in.laddr >> kLineShift) & kSetMask);
    tw.way(t.selected_way);
    tw.tag(in.laddr >> kTagShift);
    tw.dirty(!in.bypass || !t.hit || ((in.lk_d >> t.hit_way) & 1));
    tw.repl(t.next_repl);
    const Line& data = t.hit ? t.merged_line : in.wdata;
    // The data field is the only wide field not exposed by the named writer.
    constexpr unsigned kDataBit = 48;
    for (unsigned i = 0; i < kLineBytes / 8; ++i) {
      axi_llc_resolve_v::pv_put(tw.w, kDataBit + 64 * i, 64, data.w[i]);
    }
    // <<< END OF YOUR PHASE 2 OUTPUTS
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
    ph_1(in, q, t, out);
    ph_2(in, q, t, out);
    { llmcpp::DArrSync s_; d = q; }
    ph_next(in, q, t, d);
  }
  void seq() { llmcpp::DArrSync s_; q = d; }
  // >>> OPTIONAL care rule: payload outputs compared only while their valid is set (never valids/readies/control)
  // static void care(const Out& ref, Care& c) { if (!ref.x_valid) c.x_bits_y = false; }
  // <<< END OF OPTIONAL care rule
};
static_assert(std::is_same_v<axi_llc_resolve::In, axi_llc_resolve_In> && std::is_same_v<axi_llc_resolve::Out, axi_llc_resolve_Out> && axi_llc_resolve::kFrameV3, "axi_llc_resolve: the generated frame was changed");
