// icache_arr model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module icache_arr, cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/icache_arr_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/icache_arr_ports.h"
#include "gen/icache_arr_views.h"   // named views of the packed ports (tools/port_views.py)
struct icache_arr {
  using In = icache_arr_In; using Out = icache_arr_Out; using Care = icache_arr_Care; using Out_S = icache_arr_Out_S;
  using In_0 = icache_arr_In_0; using Out_0 = icache_arr_Out_0;
  using In_1 = icache_arr_In_1; using Out_1 = icache_arr_Out_1;
  static constexpr bool kFrameV3 = true;
  struct Q {
      // >>> YOUR REGISTERS: small registers as plain fields (default 0); every array as llmcpp::DArr<Elem, N> (read q.a[i], write d.a.at(i) = v)
    static constexpr unsigned kSets = icache_arr_v::IC_SETS;
    static constexpr unsigned kWays = icache_arr_v::IC_WAYS;
    static constexpr unsigned kSetsPerValidWord = 64 / kWays;
    static constexpr unsigned kDepth = icache_arr_v::DATA_DEPTH;
    using Line = llmcpp::BV<icache_arr_v::IC_LINE_W>;
    using Half = llmcpp::BV<icache_arr_v::HALF_W>;

    // Tags are adjacent by set. Data uses the RTL's {way, set} order for the reset sweep.
    llmcpp::DArr<uint32_t, kDepth> tags;
    llmcpp::DArr<Line, kDepth> data;
    Half lo_read{}, hi_read{};
    unsigned sweep_address{};

    // One validity nibble per set. Clearing the group mask invalidates all nibbles.
    llmcpp::DArr<uint64_t, kSets / kSetsPerValidWord> valid_words;
    unsigned valid_groups{};
    llmcpp::DArr<uint8_t, kSets> rrpv;
    bool rrpv_updated{};
      // <<< END OF YOUR REGISTERS
  };
  using D = Q;
  struct Tmp {
      // >>> YOUR PER-CYCLE VALUES: reset every cycle before ph_state; written by a phase, read by later phases / ph_next
    unsigned a_way{}, b_way{};
    bool prefetch_fill{};
    unsigned prefetch_way{};
      // <<< END OF YOUR PER-CYCLE VALUES
  };
    // >>> YOUR HELPERS: static functions shared by the phases
    static constexpr unsigned kWays = Q::kWays;
    static constexpr unsigned kSetMask = Q::kSets - 1;
    static constexpr unsigned kWayMask = (1u << kWays) - 1;
    static constexpr unsigned kNoWay = kWays;
    static constexpr unsigned kMaxRrpv = 3;
    static constexpr unsigned kInsertRrpv = 2;
    static constexpr unsigned kCounterLowBits = 0x55; // One bit at the base of each packed counter.

    static unsigned next_set(unsigned set) { return (set + 1) & kSetMask; }
    static unsigned tag_slot(unsigned set, unsigned way) { return set * kWays + way; }
    static unsigned data_slot(unsigned set, unsigned way) { return way * Q::kSets + set; }
    static unsigned valid_group(unsigned set) { return set / Q::kSetsPerValidWord; }
    static unsigned valid_shift(unsigned set) { return (set % Q::kSetsPerValidWord) * kWays; }

    static uint64_t valid_word(const Q& q, unsigned group) {
      return (q.valid_groups & (1u << group)) ? q.valid_words[group] : 0;
    }

    static unsigned valid_ways(const Q& q, unsigned set) {
      return (valid_word(q, valid_group(set)) >> valid_shift(set)) & kWayMask;
    }

    static unsigned matching_way(const Q& q, unsigned set, uint32_t tag, unsigned ways) {
      for (; ways; ways &= ways - 1) {
        const unsigned way = __builtin_ctz(ways);
        if (q.tags[tag_slot(set, way)] == tag) return way;
      }
      return kNoWay;
    }

    static unsigned way_or_zero(unsigned way) { return way == kNoWay ? 0 : way; }

    static unsigned rrpv_at(unsigned row, unsigned way) {
      return (row >> (2 * way)) & kMaxRrpv;
    }

    // Pick the oldest way, breaking ties by the lowest way number.
    static unsigned victim(unsigned row) {
      unsigned oldest = 0;
      for (unsigned way = 1; way < kWays; ++way) {
        if (rrpv_at(row, way) > rrpv_at(row, oldest)) oldest = way;
      }
      return oldest;
    }

    static unsigned set_rrpv(unsigned row, unsigned way, unsigned value) {
      const unsigned shift = 2 * way;
      return (row & ~(kMaxRrpv << shift)) | (value << shift);
    }

    static unsigned fill_rrpv(unsigned row, unsigned way) {
      // Age the set just enough to make its oldest entry evictable.
      const unsigned age = kMaxRrpv - rrpv_at(row, victim(row));
      // The age is added to all four 2-bit counters; none can overflow.
      return set_rrpv(row + age * kCounterLowBits, way, kInsertRrpv);
    }

    static void read_half(Q::Half& half, const Q::Line& line, unsigned offset) {
      constexpr unsigned kHalfWords = icache_arr_v::HALF_W / 64;
      for (unsigned word = 0; word < kHalfWords; ++word) half.w[word] = line.w[offset + word];
    }
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 2 outputs:
    //   hi_rdata lo_rdata
    out.lo_rdata = q.lo_read;
    out.hi_rdata = q.hi_read;
    // <<< END OF YOUR STATE OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_0(const In_0& in, const Q& q, Tmp& t, Out_0& out) {
    // >>> YOUR PHASE 0 OUTPUTS: write exactly these 3 outputs:
    //   first_invalid has_invalid repl_way
    //   inputs that become readable at this phase (15):
    //     data_rd_en fdip_peek_index fdip_w_index fdip_w_line fdip_w_tag fdip_we inv_all rd_b_need rd_en rd_index
    //     rd_pc_hi rst_n w_index w_tag we
    const unsigned invalid = kWayMask ^ valid_ways(q, in.rd_index);
    out.first_invalid = invalid ? __builtin_ctz(invalid) : 0;
    out.has_invalid = in.rd_en && invalid;
    out.repl_way = victim(q.rrpv[in.rd_index]);

    // Demand fills own the write port. Prefetches also suppress duplicate lines.
    if (in.fdip_we && !in.we && !in.inv_all) {
      const unsigned set = in.fdip_w_index;
      const unsigned valid = valid_ways(q, set);
      if (matching_way(q, set, in.fdip_w_tag, valid) == kNoWay) {
        const unsigned free = kWayMask ^ valid;
        t.prefetch_fill = true;
        t.prefetch_way = free ? __builtin_ctz(free) : victim(q.rrpv[set]);
      }
    }
    // <<< END OF YOUR PHASE 0 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_1(const In_1& in, const Q& q, Tmp& t, Out_1& out) {
    // >>> YOUR PHASE 1 OUTPUTS: write exactly these 3 outputs:
    //   b_hit fdip_peek_hit hit
    //   inputs that become readable at this phase (5):
    //     cmp_tag cmp_valid fdip_peek_tag w_line w_way
    const bool compare = in.rd_en && in.cmp_valid;
    const unsigned set = in.rd_index;
    t.a_way = compare ? matching_way(q, set, in.cmp_tag, valid_ways(q, set)) : kNoWay;
    out.hit = t.a_way != kNoWay;

    // The second-line address uses a raw tag match, even with compare disabled.
    const bool report_b = compare && in.rd_b_need;
    const bool read_b = in.rd_b_need && in.rd_pc_hi && in.data_rd_en &&
                        in.rst_n && !in.we && !t.prefetch_fill;
    const unsigned b_set = next_set(set);
    t.b_way = (report_b || read_b)
                ? matching_way(q, b_set, in.cmp_tag, valid_ways(q, b_set)) : kNoWay;
    out.b_hit = report_b && t.b_way != kNoWay;

    const unsigned peek = in.fdip_peek_index;
    out.fdip_peek_hit = matching_way(q, peek, in.fdip_peek_tag, valid_ways(q, peek)) != kNoWay;
    // <<< END OF YOUR PHASE 1 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_next(const In& in, const Q& q, const Tmp& t, D& d) {
    // >>> YOUR NEXT STATE: d == q on entry; write only the registers that change (arrays: d.a.at(i) = v); read q, not d
    const bool fill = in.we || t.prefetch_fill;
    if (fill) {
      const unsigned set = in.we ? in.w_index : in.fdip_w_index;
      const unsigned way = in.we ? in.w_way : t.prefetch_way;
      d.tags.at(tag_slot(set, way)) = in.we ? in.w_tag : in.fdip_w_tag;
      if (in.rst_n && !in.inv_all) {
        const unsigned group = valid_group(set);
        d.valid_words.at(group) = valid_word(q, group) | (1ull << (valid_shift(set) + way));
        d.valid_groups |= 1u << group;
      }
      if (in.rst_n) d.data.at(data_slot(set, way)) = in.we ? in.w_line : in.fdip_w_line;
    }
    if (!in.rst_n || in.inv_all) d.valid_groups = 0;

    if (!in.rst_n) {
      if (q.rrpv_updated) {
        for (unsigned set = 0; set < Q::kSets; ++set) {
          if (q.rrpv[set]) d.rrpv.at(set) = 0;
        }
        d.rrpv_updated = false;
      }
      // The SRAM sweep overrides its ports and leaves both read latches unchanged.
      d.data.at(q.sweep_address) = {};
      d.sweep_address = (q.sweep_address + 1) & (Q::kDepth - 1);
    } else {
      // Demand fill > A hit > prefetch fill. Invalidation alone does not clear SRRIP.
      if (in.we) {
        d.rrpv.at(in.w_index) = fill_rrpv(q.rrpv[in.w_index], in.w_way);
        d.rrpv_updated = true;
      } else if (t.a_way != kNoWay) {
        const unsigned row = q.rrpv[in.rd_index];
        const unsigned updated = set_rrpv(row, t.a_way, 0);
        if (row != updated) d.rrpv.at(in.rd_index) = updated;
      } else if (t.prefetch_fill) {
        d.rrpv.at(in.fdip_w_index) = fill_rrpv(q.rrpv[in.fdip_w_index], t.prefetch_way);
        d.rrpv_updated = true;
      }

      if (!fill && in.data_rd_en) {
        const unsigned a_slot = data_slot(in.rd_index, way_or_zero(t.a_way));
        read_half(d.hi_read, q.data[a_slot], icache_arr_v::HALF_W / 64);
        if (!in.rd_pc_hi) {
          read_half(d.lo_read, q.data[a_slot], 0);
        } else if (in.rd_b_need) {
          const unsigned b_slot = data_slot(next_set(in.rd_index), way_or_zero(t.b_way));
          read_half(d.lo_read, q.data[b_slot], 0);
        }
      }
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
static_assert(std::is_same_v<icache_arr::In, icache_arr_In> && std::is_same_v<icache_arr::Out, icache_arr_Out> && icache_arr::kFrameV3, "icache_arr: the generated frame was changed");
