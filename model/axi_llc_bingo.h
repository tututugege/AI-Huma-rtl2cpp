// axi_llc_bingo model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module axi_llc_bingo, cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/axi_llc_bingo_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/axi_llc_bingo_ports.h"
#include "gen/axi_llc_bingo_views.h"   // named views of the packed ports (tools/port_views.py)
struct axi_llc_bingo {
  using In = axi_llc_bingo_In; using Out = axi_llc_bingo_Out; using Care = axi_llc_bingo_Care; using Out_S = axi_llc_bingo_Out_S;
  static constexpr bool kFrameV3 = true;
  struct Q {
      // >>> YOUR REGISTERS: small registers as plain fields (default 0); every array as llmcpp::DArr<Elem, N> (read q.a[i], write d.a.at(i) = v)
    static constexpr unsigned FtSize = axi_llc_bingo_v::BINGO_FT_N;
    static constexpr unsigned AgtSize = axi_llc_bingo_v::BINGO_AGT_N;
    static constexpr unsigned CommitSize = axi_llc_bingo_v::BINGO_CMTQ_N;
    static constexpr unsigned QueueSize = axi_llc_bingo_v::BINGO_Q;
    static constexpr unsigned LongSets = axi_llc_bingo_v::BINGO_PHTL_SETS;
    static constexpr unsigned ShortSets = axi_llc_bingo_v::BINGO_PHTS_SETS;
    static constexpr unsigned Ways = axi_llc_bingo_v::BINGO_PHT_WAYS;

    // A key packs the trigger PC hash above its six-bit region offset.
    struct FilterEntry { uint32_t region{}, key{}; };
    struct Footprint { uint64_t lines{}; uint32_t key{}; };
    struct AccumEntry { Footprint pattern; uint32_t region{}; };
    llmcpp::DArr<FilterEntry, FtSize> ft;
    llmcpp::DArr<AccumEntry, AgtSize> agt;
    uint32_t ft_valid{}, agt_valid{}, agt_plru{};
    uint8_t ft_tail{};

    bool pending{};
    FilterEntry trigger;
    llmcpp::DArr<Footprint, CommitSize> commits;
    uint8_t commit_head{}, commit_count{};

    // Two bit planes hold 64 independent two-bit saturating counters.
    struct HistoryWay { uint64_t low{}, high{}; uint16_t tag{}; };
    struct HistorySet { uint8_t valid{}, plru{}; };
    llmcpp::DArr<HistorySet, LongSets + ShortSets> history_sets;
    llmcpp::DArr<HistoryWay, (LongSets + ShortSets) * Ways> history_ways;
    bool history_written{};
    enum HistoryOp : uint8_t {
      Idle = axi_llc_bingo_v::axi_llc_bingo_pht_fsm_t::ST_IDLE,
      Predict = axi_llc_bingo_v::axi_llc_bingo_pht_fsm_t::ST_PRED,
      Commit = axi_llc_bingo_v::axi_llc_bingo_pht_fsm_t::ST_CMT
    };
    HistoryOp history_op{};
    uint32_t history_key{}, predict_region{};
    uint64_t commit_lines{};

    uint16_t sent{}, useful{};
    uint8_t probe{}, emit_left{}, emit_offset{};
    bool throttled{};
    uint32_t emit_region{};
    uint64_t emit_lines{};
    llmcpp::DArr<uint32_t, QueueSize> queue;
    uint8_t queue_head{}, queue_count{};
      // <<< END OF YOUR REGISTERS
  };
  using D = Q;
  struct Tmp {
      // >>> YOUR PER-CYCLE VALUES: reset every cycle before ph_state; written by a phase, read by later phases / ph_next
      // <<< END OF YOUR PER-CYCLE VALUES
  };
    // >>> YOUR HELPERS: static functions shared by the phases
  static constexpr unsigned OffsetMask = 63;

  static uint64_t line_bit(unsigned offset) { return 1ull << offset; }

  static uint64_t rotate_right(uint64_t lines, unsigned offset) {
    return (lines >> offset) | (lines << ((64 - offset) & OffsetMask));
  }

  // A PLRU bit points toward the less recently used child. These helpers
  // serve both the 32-entry accumulation table and the four history ways.
  template <int Levels>
  static unsigned touch(unsigned tree, unsigned entry) {
    unsigned node = 0;
    for (int level = Levels - 1; level >= 0; --level) {
      const unsigned right = (entry >> level) & 1;
      const unsigned bit = 1u << node;
      tree = right ? (tree & ~bit) : (tree | bit);
      node = 2 * node + 1 + right;
    }
    return tree;
  }

  template <int Levels>
  static unsigned victim(unsigned tree) {
    unsigned node = 0;
    for (int level = 0; level < Levels; ++level) {
      node = 2 * node + 1 + ((tree >> node) & 1);
    }
    return node - ((1u << Levels) - 1);
  }

  template <class Entries>
  static int find_region(const Entries& entries, uint32_t live, unsigned region) {
    for (; live; live &= live - 1) {
      const int i = __builtin_ctz(live);
      if (entries[i].region == region) return i;
    }
    return -1;
  }

  static void enqueue_commit(const Q::Footprint& pattern, D& d,
                             unsigned head, unsigned& count) {
    const unsigned offset = pattern.key & OffsetMask;
    if (count == Q::CommitSize || !(pattern.lines & ~line_bit(offset))) return;
    d.commits.at((head + count) & (Q::CommitSize - 1)) = pattern;
    ++count;
  }

  static void train(const In& in, const Q& q, D& d, bool consume, bool pop) {
    if (consume) d.pending = false;
    const unsigned head = (q.commit_head + pop) & (Q::CommitSize - 1);
    unsigned count = q.commit_count - pop;
    if (pop) d.commit_head = head;

    // Eviction invalidates the slot before the same-cycle trigger lookup.
    const int evicted = in.evict_v ? find_region(q.agt, q.agt_valid, in.evict_reg) : -1;
    uint32_t live = q.agt_valid;
    if (evicted >= 0) {
      live &= ~(1u << evicted);
      enqueue_commit(q.agt[evicted].pattern, d, head, count);
    }

    if (in.trig_v) {
      const unsigned region = in.trig_line >> 6;
      const unsigned offset = in.trig_line & OffsetMask;
      const int active = find_region(q.agt, live, region);
      if (active >= 0) {
        const uint64_t lines = q.agt[active].pattern.lines;
        if (!(lines & line_bit(offset))) d.agt.at(active).pattern.lines = lines | line_bit(offset);
        d.agt_plru = touch<5>(q.agt_plru, active);
      } else {
        const int filtered = find_region(q.ft, q.ft_valid, region);
        if (filtered < 0) {
          const unsigned key = (in.trig_pch << 6) | offset;
          d.ft.at(q.ft_tail) = {region, key};
          d.ft_valid = q.ft_valid | (1u << q.ft_tail);
          d.ft_tail = (q.ft_tail + 1) & (Q::FtSize - 1);
          d.trigger = {region, key};
          d.pending = true;
        } else {
          const unsigned key = q.ft[filtered].key;
          const unsigned first = key & OffsetMask;
          if (offset != first) {
            const unsigned slot = live == UINT32_MAX ? victim<5>(q.agt_plru) : __builtin_ctz(~live);
            if (live & (1u << slot)) enqueue_commit(q.agt[slot].pattern, d, head, count);
            d.agt.at(slot) = {{line_bit(first) | line_bit(offset), key}, region};
            live |= 1u << slot;
            d.agt_plru = touch<5>(q.agt_plru, slot);
            d.ft_valid = q.ft_valid & ~(1u << filtered);
          }
        }
      }
    }
    d.agt_valid = live;
    d.commit_count = count;
  }

  static unsigned long_set(unsigned key) { return (key ^ (key >> 8)) & 255; }
  static unsigned short_set(unsigned key) {
    // Hash PC[6:0] with PC[11:8]; PC[7] participates only in the tag.
    const unsigned pc = key >> 6;
    return Q::LongSets + ((pc & 127) ^ (pc >> 8));
  }

  static int find_tag(const Q& q, unsigned set, unsigned tag) {
    for (unsigned live = q.history_sets[set].valid; live; live &= live - 1) {
      const int way = __builtin_ctz(live);
      if (q.history_ways[set * Q::Ways + way].tag == tag) return way;
    }
    return -1;
  }

  static void learn(const Q& q, D& d, unsigned set, unsigned tag, uint64_t lines) {
    const auto& meta = q.history_sets[set];
    const unsigned free = meta.valid ^ ((1u << Q::Ways) - 1);
    const int hit = find_tag(q, set, tag);
    const unsigned way = hit >= 0 ? hit : (free ? __builtin_ctz(free) : victim<2>(meta.plru));
    const unsigned index = set * Q::Ways + way;
    auto& dst = d.history_ways.at(index);
    if (hit < 0) {
      dst.tag = tag;
      dst.low = 0;
      dst.high = lines;
    } else {
      const auto& old = q.history_ways[index];
      // Increment observed lines, decrement absent ones; neither wraps at saturation.
      dst.low = old.low ^ ((lines & ~(old.low & old.high)) | (~lines & (old.low | old.high)));
      dst.high = old.high ^ ((lines & old.low & ~old.high) | (~lines & ~old.low & old.high));
    }
    auto& next_meta = d.history_sets.at(set);
    next_meta.valid = meta.valid | (1u << way);
    next_meta.plru = touch<2>(meta.plru, way);
  }

  static uint64_t predict(const Q& q, D& d, unsigned key) {
    unsigned set = long_set(key);
    int way = find_tag(q, set, key >> 8);
    const bool relative = way < 0;
    if (relative) {
      set = short_set(key);
      way = find_tag(q, set, key >> 13);
      if (way < 0) return 0;
    }
    d.history_sets.at(set).plru = touch<2>(q.history_sets[set].plru, way);
    const auto& entry = q.history_ways[set * Q::Ways + way];
    const uint64_t lines = entry.low | entry.high;
    if (__builtin_popcountll(lines) >= axi_llc_bingo_v::BINGO_MAXDENSE) return 0;
    const unsigned offset = key & OffsetMask;
    const uint64_t absolute = relative ? rotate_right(lines, (64 - offset) & OffsetMask) : lines;
    return absolute & ~line_bit(offset);
  }

  // Issue and execute are separate cycles. No other write can occur between
  // them, so the issued key also identifies the registered SRAM read data.
  static uint64_t step_history(const Q& q, D& d, bool consume, bool pop) {
    switch (q.history_op) {
      case Q::Predict:
        d.history_op = Q::Idle;
        return predict(q, d, q.history_key);
      case Q::Commit: {
        const unsigned key = q.history_key;
        learn(q, d, long_set(key), key >> 8, q.commit_lines);
        learn(q, d, short_set(key), key >> 13, rotate_right(q.commit_lines, key & OffsetMask));
        d.history_written = true;
        d.history_op = Q::Idle;
        break;
      }
      case Q::Idle:
        if (consume) {
          d.history_key = q.trigger.key;
          d.predict_region = q.trigger.region;
          d.history_op = Q::Predict;
        } else if (pop) {
          const auto& entry = q.commits[q.commit_head];
          d.history_key = entry.key;
          d.commit_lines = entry.lines;
          d.history_op = Q::Commit;
        }
        break;
    }
    return 0;
  }

  static constexpr unsigned QueueMask = Q::QueueSize - 1;
  static constexpr unsigned CountMask = 2 * Q::QueueSize - 1;

  static void step_queue(const In& in, const Q& q, D& d, bool push, unsigned line) {
    if (!in.pop_head && !push && in.rst_n) return;
    unsigned head = q.queue_head;
    unsigned count = q.queue_count;
    const unsigned tail = (head + QueueMask) & QueueMask;
    if (in.pop_head) {
      // The RTL shifts all entries, not just the live ones, and repeats the
      // physical last entry. The repeat preserves the head payload when empty.
      d.queue.at(head) = q.queue[tail];
      head = (head + 1) & QueueMask;
      count = (count - 1) & CountMask;
    }
    if (push) {
      for (unsigned i = 0; i < count && i < Q::QueueSize; ++i) {
        const unsigned slot = (head + i) & QueueMask;
        const unsigned old_slot = in.pop_head && i == QueueMask ? tail : slot;
        if (q.queue[old_slot] == line) {
          push = false;
          break;
        }
      }
      if (push) {
        if (count == Q::QueueSize) {
          d.queue.at(head) = line;
          head = (head + 1) & QueueMask;
        } else {
          d.queue.at((head + count) & QueueMask) = line;
          count = (count + 1) & CountMask;
        }
      }
    }
    d.queue_head = head;
    d.queue_count = in.rst_n ? count : 0;
  }

  static void step_emitter(const In& in, const Q& q, D& d, uint64_t prediction) {
    // An older burst can enqueue on the same edge that a prediction replaces it.
    const bool push = q.emit_left && q.emit_lines;
    unsigned line = 0;
    if (push) {
      const unsigned start = (q.emit_offset + 1) & OffsetMask;
      const unsigned pick = (start + __builtin_ctzll(rotate_right(q.emit_lines, start))) & OffsetMask;
      line = (q.emit_region << 6) | pick;
      d.emit_lines = q.emit_lines & ~line_bit(pick);
      d.emit_left = q.emit_left - 1;
    }
    step_queue(in, q, d, push, line);

    if (prediction) {
      if (q.throttled) d.probe = (q.probe + 1) & 7;
      if (!q.throttled || !q.probe) {
        d.emit_region = q.predict_region;
        d.emit_offset = q.history_key & OffsetMask;
        d.emit_lines = prediction;
        d.emit_left = q.throttled ? axi_llc_bingo_v::BINGO_THR_DEG : axi_llc_bingo_v::BINGO_DEG;
      }
    }
  }

  static void step_accuracy(const In& in, const Q& q, D& d) {
    const bool hit_prefetch = in.trig_v && in.trig_pf;
    if (!in.pf_sent && !hit_prefetch) return;
    const unsigned sent = q.sent + in.pf_sent;
    const unsigned useful = (q.useful + hit_prefetch) & 511;
    if (sent >= axi_llc_bingo_v::BINGO_TWIN) {
      d.throttled = useful < axi_llc_bingo_v::BINGO_TMIN;
      d.sent = 0;
      d.useful = 0;
    } else {
      d.sent = sent;
      d.useful = useful;
    }
  }

  static void reset(const Q& q, D& d) {
    d.ft_valid = d.agt_valid = d.agt_plru = 0;
    d.ft_tail = 0;
    d.pending = false;
    d.commit_count = 0;
    d.history_op = Q::Idle;
    // Reset invalidates every way immediately. Swept SRAM words are never
    // read while invalid, and allocation fully overwrites them before use.
    if (q.history_written) {
      for (unsigned set = 0; set < Q::LongSets + Q::ShortSets; ++set) {
        if (q.history_sets[set].valid) d.history_sets.at(set) = {};
      }
      d.history_written = false;
    }
    d.sent = d.useful = 0;
    d.probe = d.emit_left = 0;
    d.throttled = false;
  }
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 2 outputs:
    //   q_empty q_head_line
    out.q_empty = q.queue_count == 0;
    out.q_head_line = q.queue[q.queue_head];
    // <<< END OF YOUR STATE OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_next(const In& in, const Q& q, const Tmp& t, D& d) {
    // >>> YOUR NEXT STATE: d == q on entry; write only the registers that change (arrays: d.a.at(i) = v); read q, not d
    if (!in.rst_n) {
      // PFQ storage is not reset: its last pop or push still takes effect.
      step_emitter(in, q, d, 0);
      reset(q, d);
      return;
    }

    const bool idle = q.history_op == Q::Idle;
    const bool consume = idle && q.pending;
    const bool pop = idle && !q.pending && q.commit_count;
    const uint64_t prediction = step_history(q, d, consume, pop);
    if (consume || pop || in.evict_v || in.trig_v) train(in, q, d, consume, pop);
    step_emitter(in, q, d, prediction);
    step_accuracy(in, q, d);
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
static_assert(std::is_same_v<axi_llc_bingo::In, axi_llc_bingo_In> && std::is_same_v<axi_llc_bingo::Out, axi_llc_bingo_Out> && axi_llc_bingo::kFrameV3, "axi_llc_bingo: the generated frame was changed");
