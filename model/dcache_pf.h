// dcache_pf model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module dcache_pf, cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/dcache_pf_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/dcache_pf_ports.h"
#include "gen/dcache_pf_views.h"   // named views of the packed ports (tools/port_views.py)
struct dcache_pf {
  using In = dcache_pf_In; using Out = dcache_pf_Out; using Care = dcache_pf_Care; using Out_S = dcache_pf_Out_S;
  static constexpr bool kFrameV3 = true;
  struct Q {
      // >>> YOUR REGISTERS: small registers as plain fields (default 0); every array as llmcpp::DArr<Elem, N> (read q.a[i], write d.a.at(i) = v)
      struct Training {
        uint32_t pc, vline, pline;
        bool vaneg, miss;
      };
      struct History { uint32_t pc, vline, tick; };
      struct Demand { uint32_t pc, vline, pline, tick; };
      struct Timing { uint32_t pline, value; };
      struct Search { uint32_t pc, vline, tick, latency; };
      struct Delta { int8_t lines; uint8_t count, coverage, level; };
      struct PcEntry {
        uint32_t pc;
        uint16_t valid, trained;
        uint8_t samples, lru;
      };
      struct Candidate { int8_t lines; uint8_t priority; bool llc; };
      struct Answer { uint32_t pline; bool llc; };

      uint32_t tick{};
      llmcpp::DArr<uint32_t, dcache_pf_v::QD> requests;
      uint8_t req_head{}, req_count{}, req_llc{};
      llmcpp::DArr<Training, dcache_pf_v::TRNQ_N> training;
      uint8_t train_head{}, train_count{};

      llmcpp::DArr<History, dcache_pf_v::HSETS * dcache_pf_v::HWAYS> history;
      llmcpp::DArr<uint16_t, dcache_pf_v::HSETS> history_valid;
      llmcpp::DArr<uint8_t, dcache_pf_v::HSETS> history_next;
      llmcpp::DArr<Demand, dcache_pf_v::INFL_N> demand;
      llmcpp::DArr<Timing, dcache_pf_v::PFI_N> issued;
      llmcpp::DArr<Timing, dcache_pf_v::PFL_N> filled;
      uint16_t demand_valid{}, issued_valid{};
      uint64_t filled_valid{};
      uint8_t demand_next{}, issued_next{}, filled_next{};
      llmcpp::DArr<Search, dcache_pf_v::SRCHQ_N> searches;
      uint8_t search_head{}, search_count{};
      bool search_ready{};
      uint32_t search_pc{};
      uint16_t search_deltas{};
      llmcpp::DArr<int8_t, dcache_pf_v::HWAYS> search_lines;

      llmcpp::DArr<PcEntry, dcache_pf_v::DPCS> pcs;
      llmcpp::DArr<Delta, dcache_pf_v::DPCS * dcache_pf_v::DDELTAS> deltas;
      uint16_t pc_valid{};
      // A prepared table update is visible only after the following edge.
      bool update_ready{};
      uint8_t update_slot{}, update_old_lru{};
      PcEntry update_pc{};
      llmcpp::DArr<Delta, dcache_pf_v::DDELTAS> update_deltas;

      llmcpp::DArr<Candidate, dcache_pf_v::DDELTAS> burst;
      uint16_t burst_mask{};
      uint8_t burst_left{};
      uint32_t burst_vline{}, burst_page{};
      uint64_t burst_sign{};
      llmcpp::DArr<uint64_t, dcache_pf_v::XQN> xq;
      uint8_t xq_count{}, xq_llc{};
      uint8_t xq_payload{};  // Tracks stored VAs, including stale outputs beyond xq_count.
      llmcpp::DArr<Answer, dcache_pf_v::XAN> answers;
      uint8_t answer_head{}, answer_count{};
      // <<< END OF YOUR REGISTERS
  };
  using D = Q;
  struct Tmp {
      // >>> YOUR PER-CYCLE VALUES: reset every cycle before ph_state; written by a phase, read by later phases / ph_next
      // <<< END OF YOUR PER-CYCLE VALUES
  };
    // >>> YOUR HELPERS: static functions shared by the phases
    static constexpr unsigned kLaneMask = (1u << dcache_pf_v::NLD) - 1;
    static constexpr unsigned kDeltaMask = (1u << dcache_pf_v::DDELTAS) - 1;
    static constexpr unsigned kPcMask = (1u << dcache_pf_v::DPCS) - 1;
    static constexpr unsigned kTickMask = (1u << 20) - 1;
    static constexpr unsigned kHalfTickRange = 1u << 19;
    static constexpr unsigned kPageLines = 64;
    static constexpr unsigned kPageMask = kPageLines - 1;

    static inline int first(uint64_t bits) { return __builtin_ctzll(bits); }

    template<class Entry, int N>
    static inline int find_line(const llmcpp::DArr<Entry, N>& entries,
                                uint64_t valid, uint32_t line) {
      for (; valid; valid &= valid - 1) {
        const int i = first(valid);
        if (entries[i].pline == line) return i;
      }
      return -1;
    }

    static inline unsigned history_set(uint32_t pc) {
      return ((pc >> 1) ^ (pc >> 4) ^ (pc >> 7)) & (dcache_pf_v::HSETS - 1);
    }

    static inline unsigned latency(uint32_t now, uint32_t start) {
      const unsigned elapsed = (now - start) & kTickMask;
      return elapsed < 4095 ? elapsed : 4095;
    }

    static inline void enqueue_training(const In& in, const Q& q, D& d) {
      const unsigned pop = q.train_count != 0;
      const unsigned head = (q.train_head + pop) & (dcache_pf_v::TRNQ_N - 1);
      unsigned count = q.train_count - pop;
      unsigned lanes = in.acc_valid & (in.acc_miss | in.acc_pf_hit);
      for (int n = 0; n < 2 && lanes && count < dcache_pf_v::TRNQ_N; ++n, lanes &= lanes - 1) {
        const int lane = first(lanes);
        auto& entry = d.training.at((head + count++) & (dcache_pf_v::TRNQ_N - 1));
        const uint64_t vline = dcache_pf_v::acc_va(in.acc_va, lane) >> 6;
        entry.pc = dcache_pf_v::acc_pc(in.acc_pc, lane);
        entry.vline = vline;
        entry.pline = dcache_pf_v::acc_line(in.acc_line, lane);
        entry.vaneg = vline >> 32;
        entry.miss = (in.acc_miss >> lane) & 1;
      }
      d.train_head = head;
      d.train_count = count;
    }

    // Search the history as it stood before this cycle's training event.
    static inline void search_history(const Q::Search& search, const Q& q, D& d) {
      const unsigned set = history_set(search.pc);
      const unsigned base = set * dcache_pf_v::HWAYS;
      llmcpp::u128 seen = 0;
      unsigned unique = 0;
      for (unsigned ways = q.history_valid[set]; ways; ways &= ways - 1) {
        const int w = first(ways);
        const auto& entry = q.history[base + w];
        if (entry.pc != search.pc) continue;
        const unsigned age = (search.tick - entry.tick) & kTickMask;
        if (age >= kHalfTickRange || age < search.latency) continue;
        const uint32_t diff = search.vline - entry.vline;
        const uint32_t magnitude = diff < (1u << 31) ? diff : 0u - diff;
        if (!magnitude || magnitude >= kPageLines) continue;
        const int encoded = diff & 127;
        const llmcpp::u128 bit = llmcpp::u128{1} << encoded;
        if (seen & bit) continue;
        seen |= bit;
        unique |= 1u << w;
        d.search_lines.at(w) = encoded < 64 ? encoded : encoded - 128;
      }
      d.search_pc = search.pc;
      d.search_deltas = unique;
    }

    static inline void record_training(const Q::Training& train, const Q& q, D& d,
                                       unsigned demand_valid) {
      if (train.miss && find_line(q.demand, demand_valid, train.pline) < 0) {
        const int i = q.demand_next;
        d.demand.at(i) = {train.pc, train.vline, train.pline, q.tick};
        d.demand_valid = demand_valid | (1u << i);
        d.demand_next = (i + 1) & (dcache_pf_v::INFL_N - 1);
      }
      const unsigned set = history_set(train.pc);
      const unsigned base = set * dcache_pf_v::HWAYS;
      for (unsigned ways = q.history_valid[set]; ways; ways &= ways - 1) {
        const auto& entry = q.history[base + first(ways)];
        if (entry.pc == train.pc && entry.vline == train.vline) return;
      }
      const int way = q.history_next[set];
      d.history.at(base + way) = {train.pc, train.vline, q.tick};
      d.history_valid.at(set) = q.history_valid[set] | (1u << way);
      d.history_next.at(set) = (way + 1) & (dcache_pf_v::HWAYS - 1);
    }

    // Match fills and hits against old CAM contents; enqueue demand searches first.
    static inline void advance_history(const In& in, const Q& q, D& d) {
      const bool pop = q.search_count && !q.search_ready;
      if (pop) search_history(q.searches[q.search_head], q, d);
      d.search_ready = pop;
      const unsigned head = (q.search_head + pop) & (dcache_pf_v::SRCHQ_N - 1);
      unsigned count = q.search_count - pop;
      const auto enqueue = [&](uint32_t pc, uint32_t vline, uint32_t tick, unsigned delay) {
        if (count < dcache_pf_v::SRCHQ_N)
          d.searches.at((head + count++) & (dcache_pf_v::SRCHQ_N - 1)) = {pc, vline, tick, delay};
      };

      const auto& train = q.training[q.train_head];
      const int pf_read = q.train_count && !train.miss
          ? find_line(q.filled, q.filled_valid, train.pline) : -1;
      const int pf_fill = in.fill_valid && in.fill_is_pf
          ? find_line(q.issued, q.issued_valid, in.fill_line) : -1;
      unsigned issued_valid = q.issued_valid;
      if (in.head_taken && !(q.req_llc & (1u << q.req_head))) {
        const uint32_t line = q.requests[q.req_head];
        int i = find_line(q.issued, q.issued_valid, line);
        if (i < 0) {
          i = q.issued_next;
          d.issued_next = (i + 1) & (dcache_pf_v::PFI_N - 1);
          issued_valid |= 1u << i;
        }
        d.issued.at(i) = {line, q.tick};
      }
      uint64_t filled_valid = q.filled_valid;
      if (pf_fill >= 0) {
        issued_valid &= ~(1u << pf_fill);
        int i = find_line(q.filled, q.filled_valid, in.fill_line);
        if (i < 0) {
          i = q.filled_next;
          d.filled_next = (i + 1) & (dcache_pf_v::PFL_N - 1);
          filled_valid |= 1ull << i;
        }
        d.filled.at(i) = {in.fill_line, latency(q.tick, q.issued[pf_fill].value)};
      }
      d.issued_valid = issued_valid;

      unsigned demand_valid = q.demand_valid;
      if (in.fill_valid && !in.fill_is_pf) {
        const int i = find_line(q.demand, demand_valid, in.fill_line);
        if (i >= 0) {
          const auto& miss = q.demand[i];
          enqueue(miss.pc, miss.vline, miss.tick, latency(q.tick, miss.tick));
          demand_valid &= ~(1u << i);
        }
      }
      if (pf_read >= 0) {
        enqueue(train.pc, train.vline, q.tick, q.filled[pf_read].value);
        filled_valid &= ~(1ull << pf_read);
      }
      d.demand_valid = demand_valid;
      d.filled_valid = filled_valid;
      if (q.train_count) record_training(train, q, d, demand_valid);
      d.search_head = head;
      d.search_count = count;
    }

    static inline int find_pc(const Q& q, uint32_t pc) {
      for (unsigned pcs = q.pc_valid; pcs; pcs &= pcs - 1) {
        const int i = first(pcs);
        if (q.pcs[i].pc == pc) return i;
      }
      return -1;
    }

    // Reserve a PC and prepare its next row from the registered table. There is
    // no forwarding from a pending write, even if its PC matches this search.
    static inline void prepare_update(const Q& q, D& d) {
      const int hit = find_pc(q, q.search_pc);
      if (hit < 0 && !q.search_deltas) return;
      int slot = hit;
      if (slot < 0) {
        const unsigned vacant = kPcMask & ~q.pc_valid;
        if (vacant) {
          slot = first(vacant);
        } else {
          slot = 0;
          for (int i = 0; i < dcache_pf_v::DPCS; ++i) {
            if (q.pcs[i].lru == dcache_pf_v::DPCS - 1) {
              slot = i;
              break;
            }
          }
        }
      }
      const auto& pc = q.pcs[slot];
      const unsigned base = slot * dcache_pf_v::DDELTAS;
      const unsigned valid = hit >= 0 ? pc.valid : 0;
      unsigned unmatched = q.search_deltas;
      unsigned increment = 0;
      for (unsigned ways = valid; ways && unmatched; ways &= ways - 1) {
        const int m = first(ways);
        for (unsigned w = unmatched; w; w &= w - 1) {
          const int i = first(w);
          if (q.deltas[base + m].lines == q.search_lines[i]) {
            increment |= 1u << m;
            unmatched &= ~(1u << i);
            break;
          }
        }
      }

      // Empty slots win first. Otherwise replace the weakest untrained delta;
      // the first insertion itself can be the victim of the second insertion.
      int insert0 = -1, insert1 = -1;
      if (unmatched) {
        unsigned empty = kDeltaMask & ~valid;
        int weak = -1, second = -1;
        if (__builtin_popcount(empty) < 2) {
          int best_key = 32 * dcache_pf_v::DDELTAS, second_key = best_key;
          for (unsigned ways = valid & ~pc.trained; ways; ways &= ways - 1) {
            const int m = first(ways);
            const unsigned count = (q.deltas[base + m].count + ((increment >> m) & 1)) & 31;
            const int key = count * dcache_pf_v::DDELTAS + m;
            if (key < best_key) {
              second = weak;
              second_key = best_key;
              weak = m;
              best_key = key;
            } else if (key < second_key) {
              second = m;
              second_key = key;
            }
          }
        }
        insert0 = empty ? first(empty) : weak;
        if (insert0 >= 0 && (unmatched & (unmatched - 1))) {
          const int old = empty ? weak : second;
          if (empty) empty &= empty - 1;
          if (empty) {
            insert1 = first(empty);
          } else {
            insert1 = insert0;
            if (old >= 0) {
              const unsigned count = (q.deltas[base + old].count + ((increment >> old) & 1)) & 31;
              if (count < 1 || (count == 1 && old < insert0)) insert1 = old;
            }
          }
        }
      }

      const unsigned samples = (hit >= 0 ? pc.samples : 0) + 1;
      const bool close_round = samples == dcache_pf_v::ROUND;
      unsigned result = valid, trained = 0;
      if (insert0 >= 0) result |= 1u << insert0;
      if (insert1 >= 0) result |= 1u << insert1;
      for (unsigned ways = result; ways; ways &= ways - 1) {
        const int m = first(ways);
        auto& dest = d.update_deltas.at(m);
        if (m == insert1 || m == insert0) {
          const unsigned choices = m == insert1 ? unmatched & (unmatched - 1) : unmatched;
          dest = {q.search_lines[first(choices)], 1, 0, 0};
        } else {
          const auto& src = q.deltas[base + m];
          dest = src;
          dest.count = (src.count + ((increment >> m) & 1)) & 31;
        }
        if (close_round) {
          dest.level = dest.count >= dcache_pf_v::HI_COV ? 1 : dest.count >= dcache_pf_v::LO_COV ? 2 : 0;
          dest.coverage = dest.count;
          dest.count = 0;
        }
        if (dest.level) trained |= 1u << m;
      }
      d.update_slot = slot;
      d.update_old_lru = hit >= 0 ? pc.lru : dcache_pf_v::DPCS - 1;
      d.update_pc.pc = q.search_pc;
      d.update_pc.valid = result;
      d.update_pc.trained = trained;
      d.update_pc.lru = 0;
      d.update_pc.samples = close_round ? 0 : samples;
      d.update_ready = true;
    }

    static inline void commit_update(const Q& q, D& d) {
      const int slot = q.update_slot;
      const unsigned base = slot * dcache_pf_v::DDELTAS;
      d.pcs.at(slot) = q.update_pc;
      for (unsigned ways = q.update_pc.valid; ways; ways &= ways - 1) {
        const int m = first(ways);
        d.deltas.at(base + m) = q.update_deltas[m];
      }
      for (unsigned pcs = q.pc_valid & ~(1u << slot); pcs; pcs &= pcs - 1) {
        const int i = first(pcs);
        if (q.pcs[i].lru < q.update_old_lru) d.pcs.at(i).lru = q.pcs[i].lru + 1;
      }
      d.pc_valid = q.pc_valid | (1u << slot);
    }

    static inline bool start_burst(const Q& q, D& d) {
      if (!q.train_count) return false;
      const auto& train = q.training[q.train_head];
      const int hit = find_pc(q, train.pc);
      if (hit < 0 || !q.pcs[hit].trained) return false;
      d.burst_mask = q.pcs[hit].trained;
      d.burst_left = dcache_pf_v::DEG;
      d.burst_vline = train.vline;
      d.burst_page = train.pline & ~kPageMask;
      d.burst_sign = train.vaneg ? 1ull << 38 : 0;
      const unsigned base = hit * dcache_pf_v::DDELTAS;
      for (unsigned ways = q.pcs[hit].trained; ways; ways &= ways - 1) {
        const int m = first(ways);
        const auto& delta = q.deltas[base + m];
        auto& candidate = d.burst.at(m);
        candidate.lines = delta.lines;
        candidate.priority = delta.coverage + (delta.level == 1 ? 32 : 0);
        candidate.llc = delta.level == 2;
      }
      return true;
    }

    static inline void advance_xq(unsigned pop, bool cross_page, uint64_t va,
                                  bool llc, const Q& q, D& d) {
      if (!pop && !cross_page) return;
      unsigned count = q.xq_count > pop ? q.xq_count - pop : 0;
      if (cross_page) {
        for (unsigned i = 0; i < count; ++i) {
          if (q.xq[pop + i] == va) {
            cross_page = false;
            break;
          }
        }
      }
      // A full XQ evicts its oldest entry rather than dropping a new target.
      unsigned drop = pop;
      if (cross_page && count == dcache_pf_v::XQN) {
        ++drop;
        --count;
      }
      unsigned payload = q.xq_payload >> drop;
      unsigned targets = q.xq_llc >> drop;
      if (drop) {
        for (unsigned slots = payload; slots; slots &= slots - 1) {
          const int i = first(slots);
          d.xq.at(i) = q.xq[i + drop];
        }
      }
      if (cross_page) {
        d.xq.at(count) = va;
        const unsigned bit = 1u << count++;
        payload |= bit;
        targets = (targets & ~bit) | (llc ? bit : 0);
      }
      d.xq_payload = payload;
      d.xq_llc = targets;
      d.xq_count = count;
    }

    static inline void advance_requests(bool taken, bool push, const Q::Answer& answer,
                                        bool running, const Q& q, D& d) {
      const unsigned head = (q.req_head + taken) & (dcache_pf_v::QD - 1);
      // The count subtraction wraps in the RTL, even on a pop of an empty queue.
      unsigned count = (q.req_count - taken) & (2 * dcache_pf_v::QD - 1);
      if (push && count != dcache_pf_v::QD) {
        bool duplicate = false;
        for (unsigned i = 0; i < count && i < dcache_pf_v::QD; ++i) {
          if (q.requests[(head + i) & (dcache_pf_v::QD - 1)] == answer.pline) {
            duplicate = true;
            break;
          }
        }
        if (!duplicate) {
          const unsigned tail = (head + count) & (dcache_pf_v::QD - 1);
          const unsigned bit = 1u << tail;
          d.requests.at(tail) = answer.pline;
          d.req_llc = ((running ? q.req_llc : 0) & ~bit) | (answer.llc ? bit : 0);
          ++count;
        }
      }
      if (running) {
        d.req_head = head;
        d.req_count = count & (2 * dcache_pf_v::QD - 1);
      }
    }

    static inline void generate(const In& in, const Q& q, D& d) {
      Q::Answer offer{};
      unsigned count = q.answer_count;
      unsigned answers = in.pf_xans_v;
      const bool has_answer = count || answers;
      // Translations can bypass the answer FIFO straight into the request FIFO.
      if (count) {
        offer = q.answers[q.answer_head];
      } else if (answers) {
        const int i = first(answers);
        offer.pline = dcache_pf_v::pf_xans_line(in.pf_xans_line, i);
        offer.llc = (in.pf_xans_llc >> i) & 1;
        answers &= answers - 1;
        ++count;
      }
      if (in.rst_n && has_answer) {
        for (; answers && count < dcache_pf_v::XAN; answers &= answers - 1) {
          const int i = first(answers);
          auto& entry = d.answers.at((q.answer_head + count++) & (dcache_pf_v::XAN - 1));
          entry.pline = dcache_pf_v::pf_xans_line(in.pf_xans_line, i);
          entry.llc = (in.pf_xans_llc >> i) & 1;
        }
        d.answer_count = count - 1;
        d.answer_head = (q.answer_head + 1) & (dcache_pf_v::XAN - 1);
      }

      bool same_page_push = false, cross_page = false, cross_llc = false;
      uint64_t cross_va = 0;
      unsigned consumed = 0;
      if (q.burst_mask && q.burst_left) {
        int best = first(q.burst_mask);
        for (unsigned ways = q.burst_mask & (q.burst_mask - 1); ways; ways &= ways - 1) {
          const int m = first(ways);
          if (q.burst[m].priority > q.burst[best].priority) best = m;
        }
        const auto& candidate = q.burst[best];
        const uint32_t target = q.burst_vline + candidate.lines;
        cross_page = ((target ^ q.burst_vline) & ~kPageMask) != 0;
        if (cross_page) {
          cross_va = q.burst_sign | (uint64_t{target} << 6);
          cross_llc = candidate.llc;
        } else if (!has_answer) {
          same_page_push = true;
          offer = {q.burst_page | (target & kPageMask), candidate.llc};
        }
        if (cross_page || same_page_push) consumed = 1u << best;
      }
      advance_requests(in.head_taken, has_answer || same_page_push, offer, in.rst_n, q, d);
      if (!in.rst_n) return;
      advance_xq(in.pf_xq_pop, cross_page, cross_va, cross_llc, q, d);
      if (!start_burst(q, d) && consumed) {
        d.burst_mask = q.burst_mask & ~consumed;
        d.burst_left = q.burst_left - 1;
      }
    }
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 6 outputs:
    //   head_line head_llc head_valid pf_xq_llc pf_xq_v pf_xq_va
    out.head_line = q.requests[q.req_head];
    out.head_llc = (q.req_llc >> q.req_head) & 1;
    out.head_valid = q.req_count != 0;
    out.pf_xq_v = ((1u << q.xq_count) - 1u) & kLaneMask;
    out.pf_xq_llc = q.xq_llc & kLaneMask;
    out.pf_xq_va = {};
    for (unsigned lanes = q.xq_payload & kLaneMask; lanes; lanes &= lanes - 1) {
      const int i = first(lanes);
      dcache_pf_v::pf_xq_va_set(out.pf_xq_va, i, q.xq[i]);
    }
    // <<< END OF YOUR STATE OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_next(const In& in, const Q& q, const Tmp& t, D& d) {
    // >>> YOUR NEXT STATE: d == q on entry; write only the registers that change (arrays: d.a.at(i) = v); read q, not d
    if (!in.rst_n) {
      d.tick = 0;
      d.req_head = d.req_count = d.req_llc = 0;
      // A combinational push can still write a request payload on reset.
      if (q.answer_count || in.pf_xans_v || (q.burst_mask && q.burst_left)) generate(in, q, d);
      d.train_head = d.train_count = 0;
      for (int i = 0; i < dcache_pf_v::HSETS; ++i) {
        if (!q.history_valid[i]) continue;
        d.history_valid.at(i) = 0;
        d.history_next.at(i) = 0;
      }
      d.demand_valid = d.issued_valid = d.filled_valid = 0;
      d.demand_next = d.issued_next = d.filled_next = 0;
      d.search_head = d.search_count = 0;
      d.search_ready = d.update_ready = false;
      d.pc_valid = 0;
      d.burst_mask = d.burst_left = 0;
      d.xq_count = 0;
      d.answer_head = d.answer_count = 0;
      return;
    }

    d.tick = (q.tick + 1) & kTickMask;
    if (q.burst_mask || q.answer_count || q.train_count || in.head_taken || in.pf_xq_pop || in.pf_xans_v)
      generate(in, q, d);
    if (q.search_count || q.search_ready || q.train_count || in.head_taken || in.fill_valid)
      advance_history(in, q, d);
    if (q.train_count || (in.acc_valid & (in.acc_miss | in.acc_pf_hit))) enqueue_training(in, q, d);
    if (q.update_ready) {
      commit_update(q, d);
      d.update_ready = false;
    }
    if (q.search_ready) prepare_update(q, d);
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
static_assert(std::is_same_v<dcache_pf::In, dcache_pf_In> && std::is_same_v<dcache_pf::Out, dcache_pf_Out> && dcache_pf::kFrameV3, "dcache_pf: the generated frame was changed");
