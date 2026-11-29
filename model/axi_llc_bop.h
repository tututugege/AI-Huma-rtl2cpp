// axi_llc_bop model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module axi_llc_bop, cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/axi_llc_bop_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/axi_llc_bop_ports.h"
#include "gen/axi_llc_bop_views.h"   // named views of the packed ports (tools/port_views.py)
struct axi_llc_bop {
  using In = axi_llc_bop_In; using Out = axi_llc_bop_Out; using Care = axi_llc_bop_Care; using Out_S = axi_llc_bop_Out_S;
  using In_0 = axi_llc_bop_In_0; using Out_0 = axi_llc_bop_Out_0;
  using In_1 = axi_llc_bop_In_1; using Out_1 = axi_llc_bop_Out_1;
  static constexpr bool kFrameV3 = true;
  struct Q {
      // >>> YOUR REGISTERS: small registers as plain fields (default 0); every array as llmcpp::DArr<Elem, N> (read q.a[i], write d.a.at(i) = v)
      // Recent requests: hashed tags, with validity reset independently.
      llmcpp::DArr<uint32_t, axi_llc_bop_v::BOP_RR_SZ> rr_tags;
      llmcpp::BV<axi_llc_bop_v::BOP_RR_SZ> rr_valid;

      llmcpp::DArr<uint8_t, axi_llc_bop_v::BOP_OFFS> scores;
      uint32_t scored_offsets{};
      uint8_t test_index{}, rounds{}, best_offset{};
      bool prefetch_on{};

      llmcpp::DArr<uint32_t, axi_llc_bop_v::BOP_Q> queue_lines;
      uint8_t queue_head{}, queue_count{};
      // <<< END OF YOUR REGISTERS
  };
  using D = Q;
  struct Tmp {
      // >>> YOUR PER-CYCLE VALUES: reset every cycle before ph_state; written by a phase, read by later phases / ph_next
      uint32_t launch_addr{};
      bool pop_bop{};
      // <<< END OF YOUR PER-CYCLE VALUES
  };
    // >>> YOUR HELPERS: static functions shared by the phases
    static constexpr unsigned kLineShift = 6;
    static constexpr unsigned kQueueSize = axi_llc_bop_v::BOP_Q;
    static constexpr uint8_t kOffsets[axi_llc_bop_v::BOP_OFFS] = {
        1, 2, 3, 4, 5, 6, 8, 9, 10, 12, 15, 16, 18,
        20, 24, 25, 27, 30, 32, 36, 40, 45, 48, 50, 54, 60
    };

    static unsigned rr_index(uint32_t line) {
      return (line ^ (line >> axi_llc_bop_v::BOP_RR_BITS)) & (axi_llc_bop_v::BOP_RR_SZ - 1);
    }

    // One trigger tests one offset. Return the offset to use for this
    // trigger's candidate (zero when prefetching is disabled).
    static unsigned train(const Q& q, D& d, bool hit) {
      const unsigned test_bit = 1u << q.test_index;
      const unsigned score = (q.scored_offsets & test_bit) ? q.scores[q.test_index] : 0;
      const unsigned updated_score = score + hit;
      const bool last_test = q.test_index == axi_llc_bop_v::BOP_OFFS - 1;
      const bool score_limit = updated_score == axi_llc_bop_v::BOP_SCORE_MAX;
      const bool round_limit = last_test && q.rounds + 1 == axi_llc_bop_v::BOP_ROUNDS;
      if (score_limit || round_limit) {
        unsigned winner = q.test_index;
        unsigned winning_score = updated_score;
        // No stored score can have reached the limit, so only the round
        // timeout needs a search. Ignore scores cleared by a phase reset.
        if (!score_limit) {
          for (unsigned remaining = q.scored_offsets & ~test_bit; remaining; remaining &= remaining - 1) {
            const unsigned index = __builtin_ctz(remaining);
            const unsigned other_score = q.scores[index];
            if (other_score > winning_score || (other_score == winning_score && index < winner)) {
              winner = index;
              winning_score = other_score;
            }
          }
        }
        d.scored_offsets = 0;
        d.test_index = 0;
        d.rounds = 0;
        const bool enable = winning_score > axi_llc_bop_v::BOP_BAD;
        d.prefetch_on = enable;
        if (!enable) return 0;
        d.best_offset = kOffsets[winner];
        return kOffsets[winner];
      }

      if (hit) {
        d.scores.at(q.test_index) = updated_score;
        d.scored_offsets = q.scored_offsets | test_bit;
      }
      d.test_index = last_test ? 0 : q.test_index + 1;
      if (last_test) d.rounds = q.rounds + 1;
      return q.prefetch_on ? q.best_offset : 0;
    }

    static void update_queue(const Q& q, D& d, bool pop, bool push, uint32_t line) {
      if (!pop && !push) return;
      unsigned head = q.queue_head;
      unsigned count = q.queue_count;
      if (pop) {
        head = (head + 1) % kQueueSize;
        --count;
      }
      if (push) {
        // A candidate matching only the just-popped head may be enqueued.
        for (unsigned i = 0; i < count; ++i) {
          if (q.queue_lines[(head + i) % kQueueSize] == line) {
            push = false;
            break;
          }
        }
      }
      if (push) {
        d.queue_lines.at((head + count) % kQueueSize) = line;
        if (count == kQueueSize) head = (head + 1) % kQueueSize;
        else ++count;
      }
      d.queue_head = head;
      d.queue_count = count;
    }
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 0 outputs:
    //   (none)
    // <<< END OF YOUR STATE OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_0(const In_0& in, const Q& q, Tmp& t, Out_0& out) {
    // >>> YOUR PHASE 0 OUTPUTS: write exactly these 1 outputs:
    //   p_addr
    //   inputs that become readable at this phase (6):
    //     bingo_q_empty bingo_q_head fill_line fill_pf rst_n trig_line
    // When both queues are empty, the address still carries Bingo's head.
    const uint32_t line = q.queue_count ? q.queue_lines[q.queue_head] : in.bingo_q_head;
    t.launch_addr = line << kLineShift;
    out.p_addr = t.launch_addr;
    // <<< END OF YOUR PHASE 0 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_1(const In_1& in, const Q& q, Tmp& t, Out_1& out) {
    // >>> YOUR PHASE 1 OUTPUTS: write exactly these 2 outputs:
    //   bingo_pop p_launch
    //   inputs that become readable at this phase (7):
    //     fill_v lk_free_pf ml_line_d ml_vld_d pf_alloc_ok_d pf_allow trig_v
    const bool ready = in.lk_free_pf && in.pf_allow && in.pf_alloc_ok_d;
    t.pop_bop = ready && q.queue_count != 0;
    out.bingo_pop = ready && q.queue_count == 0 && !in.bingo_q_empty;
    out.p_launch = t.pop_bop || out.bingo_pop;
    if (!out.p_launch) return;

    // Packed MSHR slot i occupies bits [32*i +: 32]. A hit cancels
    // the launch but does not cancel the pop from either queue.
    for (unsigned valid = in.ml_vld_d; valid; valid &= valid - 1) {
      const unsigned slot = __builtin_ctz(valid);
      const uint32_t addr = in.ml_line_d.w[slot / 2] >> (32 * (slot % 2));
      if (addr == t.launch_addr) {
        out.p_launch = false;
        break;
      }
    }
    // <<< END OF YOUR PHASE 1 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_next(const In& in, const Q& q, const Tmp& t, D& d) {
    // >>> YOUR NEXT STATE: d == q on entry; write only the registers that change (arrays: d.a.at(i) = v); read q, not d
    if (!in.rst_n) {
      // Invalid tags, unscored offsets, and entries outside the FIFO count
      // are all unobservable. Clear their metadata, not their storage.
      d.rr_valid = {};
      d.scored_offsets = 0;
      d.test_index = 0;
      d.rounds = 0;
      d.best_offset = 1;
      d.prefetch_on = true;
      d.queue_head = 0;
      d.queue_count = 0;
      return;
    }

    const bool write_rr = in.fill_v && (in.fill_pf || !q.prefetch_on);
    uint32_t fill_tag = 0;
    unsigned fill_index = 0;
    if (write_rr) {
      fill_tag = in.fill_line - (in.fill_pf ? q.best_offset : 0);
      fill_index = rr_index(fill_tag);
      d.rr_tags.at(fill_index) = fill_tag;
      d.rr_valid.w[fill_index / 64] = q.rr_valid.w[fill_index / 64] | (1ull << (fill_index % 64));
    }

    bool push = false;
    uint32_t candidate = 0;
    if (in.trig_v) {
      const uint32_t probe_tag = in.trig_line - kOffsets[q.test_index];
      const unsigned probe_index = rr_index(probe_tag);
      // A same-slot fill replaces the old tag for this lookup, even if
      // the new tag misses.
      const bool hit = (write_rr && fill_index == probe_index)
          ? fill_tag == probe_tag
          : q.rr_valid.bit(probe_index) && q.rr_tags[probe_index] == probe_tag;
      const unsigned offset = train(q, d, hit);
      candidate = in.trig_line + offset;
      // A 4 KiB page holds 64 lines. Compare before truncating the sum.
      push = offset != 0 && (candidate >> kLineShift) == (in.trig_line >> kLineShift);
    }
    update_queue(q, d, t.pop_bop, push, candidate);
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
static_assert(std::is_same_v<axi_llc_bop::In, axi_llc_bop_In> && std::is_same_v<axi_llc_bop::Out, axi_llc_bop_Out> && axi_llc_bop::kFrameV3, "axi_llc_bop: the generated frame was changed");
