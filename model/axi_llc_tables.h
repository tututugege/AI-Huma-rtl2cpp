// axi_llc_tables model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module axi_llc_tables, cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/axi_llc_tables_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/axi_llc_tables_ports.h"
#include "gen/axi_llc_tables_views.h"   // named views of the packed ports (tools/port_views.py)
struct axi_llc_tables {
  using In = axi_llc_tables_In; using Out = axi_llc_tables_Out; using Care = axi_llc_tables_Care; using Out_S = axi_llc_tables_Out_S;
  static constexpr bool kFrameV3 = true;
  struct Q {
      // >>> YOUR REGISTERS: small registers as plain fields (default 0); every array as llmcpp::DArr<Elem, N> (read q.a[i], write d.a.at(i) = v)
      static constexpr int Sets = axi_llc_tables_v::SETS;
      static constexpr int Ways = axi_llc_tables_v::WAYS;
      static constexpr int LineBits = axi_llc_tables_v::WIDTH;
      static constexpr int LineWords = LineBits / 64;
      static constexpr int TagBits = axi_llc_tables_v::TAGW;
      static constexpr int GroupWays = 4;
      static constexpr int GroupsPerSet = Ways / GroupWays;
      struct WayGroup {
        llmcpp::BV<GroupWays * LineBits> lines{};
        llmcpp::BV<GroupWays * TagBits> tags{};
      };
      struct Metadata {
        uint16_t valid{}, dirty{}, prefetch{};
        uint32_t replacement{};
      };

      // Pack neighboring ways to reduce dirty-array bookkeeping on idle cycles.
      llmcpp::DArr<WayGroup, Sets * GroupsPerSet> data;
      llmcpp::DArr<Metadata, Sets> metadata;
      // The SRAM outputs only change on a read, even when reset is asserted.
      llmcpp::DArr<Out_S, 1> read_latch;
      uint16_t set_p1{}, set_p2{}, sweep_set{};
      uint8_t read_pipe{};
      // <<< END OF YOUR REGISTERS
  };
  using D = Q;
  struct Tmp {
      // >>> YOUR PER-CYCLE VALUES: reset every cycle before ph_state; written by a phase, read by later phases / ph_next
      // <<< END OF YOUR PER-CYCLE VALUES
  };
    // >>> YOUR HELPERS: static functions shared by the phases
    static inline int group_index(int set, int way) {
      return set * Q::GroupsPerSet + way / Q::GroupWays;
    }

    static inline void pack_way(Out_S& result, int way, const uint64_t* line, uint16_t tag) {
      for (int word = 0; word < Q::LineWords; ++word) {
        result.lk_line.w[way * Q::LineWords + word] = line[word];
      }
      axi_llc_tables_v::pv_put(result.lk_t.w, way * Q::TagBits, Q::TagBits, tag);
    }

    static inline void latch_read(const Q& q, D& d, const Q::Metadata& meta,
                                  int forwarded_way = -1,
                                  const llmcpp::BV<Q::LineBits>* forwarded = nullptr,
                                  uint16_t forwarded_tag = 0) {
      auto& result = d.read_latch.at(0);
      result.lk_v = meta.valid;
      result.lk_d = meta.dirty;
      result.lk_pf = meta.prefetch;
      result.lk_repl = meta.replacement;
      result.lk_t = {};
      result.lk_line = {};
      // A way without a line write since its set was swept reads as zero.
      for (unsigned ways = meta.valid; ways; ways &= ways - 1) {
        const int way = __builtin_ctz(ways);
        if (way == forwarded_way) {
          pack_way(result, way, forwarded->w, forwarded_tag);
        } else {
          const auto& group = q.data[group_index(q.set_p2, way)];
          const int lane = way % Q::GroupWays;
          const auto tag = axi_llc_tables_v::pv_get(group.tags.w, lane * Q::TagBits, Q::TagBits);
          pack_way(result, way, group.lines.w + lane * Q::LineWords, tag);
        }
      }
    }
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 7 outputs:
    //   lk_d lk_line lk_ok lk_pf lk_repl lk_t lk_v
    out = q.read_latch[0];
    out.lk_ok = q.read_pipe >> 2;
    // <<< END OF YOUR STATE OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_next(const In& in, const Q& q, const Tmp& t, D& d) {
    // >>> YOUR NEXT STATE: d == q on entry; write only the registers that change (arrays: d.a.at(i) = v); read q, not d
    namespace v = axi_llc_tables_v;
    d.set_p1 = in.rd_set;
    d.set_p2 = q.set_p1;
    if (!in.rst_n) {
      d.read_pipe = 0;
      d.metadata.at(q.sweep_set) = {};
      d.sweep_set = (q.sweep_set + 1) & (Q::Sets - 1);
      return;
    }

    d.read_pipe = ((q.read_pipe << 1) | in.rd_req) & 7;
    const bool read = q.read_pipe & 2;
    const auto tw = v::tw(in.tw);
    const bool write_line = tw.line_en();
    const bool write_repl = tw.repl_en();
    const bool clear_pf = tw.pf_clr();
    const bool write = write_line || write_repl || clear_pf;
    const int set = tw.set();
    const bool forward = read && write && q.set_p2 == set;
    if (read && !forward) latch_read(q, d, q.metadata[q.set_p2]);
    if (!write) return;

    const int way = tw.way();
    const unsigned mask = 1u << way;
    auto meta = q.metadata[set];
    if (write_repl) meta.replacement = tw.repl();
    if (write_line) {
      meta.valid |= mask;
      meta.dirty = (meta.dirty & ~mask) | (tw.dirty() ? mask : 0);
    }
    if (write_line || clear_pf) {
      meta.prefetch = (meta.prefetch & ~mask) | (write_line && tw.pf() ? mask : 0);
    }
    d.metadata.at(set) = meta;

    if (write_line) {
      const int index = group_index(set, way);
      const int lane = way % Q::GroupWays;
      const uint16_t tag = tw.tag();
      auto tags = q.data[index].tags;
      v::pv_put(tags.w, lane * Q::TagBits, Q::TagBits, tag);
      auto& group = d.data.at(index);
      group.tags = tags;

      llmcpp::BV<Q::LineBits> line;
      constexpr int WriteDataOffset = v::RB + 2 + Q::TagBits; // above repl, pf, dirty, tag
      for (int word = 0; word < Q::LineWords; ++word) {
        const auto bits = v::pv_get(tw.w, tw.o + WriteDataOffset + 64 * word, 64);
        line.w[word] = bits;
        group.lines.w[lane * Q::LineWords + word] = bits;
      }
      if (forward) latch_read(q, d, meta, way, &line, tag);
    } else if (forward) {
      latch_read(q, d, meta);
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
static_assert(std::is_same_v<axi_llc_tables::In, axi_llc_tables_In> && std::is_same_v<axi_llc_tables::Out, axi_llc_tables_Out> && axi_llc_tables::kFrameV3, "axi_llc_tables: the generated frame was changed");
