// dcache_mshr model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module dcache_mshr, cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/dcache_mshr_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/dcache_mshr_ports.h"
#include "gen/dcache_mshr_views.h"   // named views of the packed ports (tools/port_views.py)
struct dcache_mshr {
  using In = dcache_mshr_In; using Out = dcache_mshr_Out; using Care = dcache_mshr_Care; using Out_S = dcache_mshr_Out_S;
  using In_0 = dcache_mshr_In_0; using Out_0 = dcache_mshr_Out_0;
  using In_1 = dcache_mshr_In_1; using Out_1 = dcache_mshr_Out_1;
  static constexpr bool kFrameV3 = true;
  struct Q {
      // >>> YOUR REGISTERS: small registers as plain fields (default 0); every array as llmcpp::DArr<Elem, N> (read q.a[i], write d.a.at(i) = v)
    struct Miss {
      uint32_t line{};
      uint16_t pc_hash{};
    };
    struct StoreOverlay {
      llmcpp::BV<dcache_mshr_v::LINE_BITS> data{}, mask{};
      unsigned words{};  // words with at least one merged byte
    };
    llmcpp::DArr<Miss, dcache_mshr_v::MSHR_N> miss;
    llmcpp::DArr<StoreOverlay, dcache_mshr_v::MSHR_N> store;
    unsigned valid{}, issued{}, pf{}, nofill{}, dirty{};
    bool hold_valid{};
    uint8_t hold_id{};
    llmcpp::DArr<llmcpp::BV<dcache_mshr_v::LINE_BITS>, 1> hold_data;
      // <<< END OF YOUR REGISTERS
  };
  using D = Q;
  struct Tmp {
      // >>> YOUR PER-CYCLE VALUES: reset every cycle before ph_state; written by a phase, read by later phases / ph_next
    // Phase 0 leaves the surviving entries and any newly captured response.
    unsigned surviving{}, issued{}, pf{}, nofill{};
    bool take_hold{}, hold_valid{};

    // Phase 1 records allocations by request port and store merges by store port.
    struct Allocation {
      uint32_t line;
      uint16_t pc_hash;
      uint8_t id;
    };
    Allocation allocation[dcache_mshr_v::NSLOT];
    unsigned allocating_ports{}, allocated{}, store_entries{};
    unsigned store_target[dcache_mshr_v::NST];
      // <<< END OF YOUR PER-CYCLE VALUES
  };
    // >>> YOUR HELPERS: static functions shared by the phases
  static constexpr unsigned kEntries = (1u << dcache_mshr_v::MSHR_N) - 1;
  static constexpr unsigned kLineWords = dcache_mshr_v::LINE_BITS / dcache_mshr_v::DW;

  static unsigned matching_entries(const Q& q, unsigned entries, uint32_t line) {
    unsigned matches = 0;
    for (; entries; entries &= entries - 1) {
      const unsigned id = __builtin_ctz(entries);
      if (q.miss[id].line == line) matches |= 1u << id;
    }
    return matches;
  }

  static uint64_t byte_mask(unsigned strobe) {
    uint64_t mask = 0;
    for (; strobe; strobe &= strobe - 1)
      mask |= 0xffull << (8 * __builtin_ctz(strobe));
    return mask;
  }

  static uint64_t overlay(uint64_t base, uint64_t data, uint64_t mask) {
    return (base & ~mask) | (data & mask);
  }

  static void merge_stores(const In& in, const Q& q, const Tmp& t, D& d) {
    using namespace dcache_mshr_v;
    struct Write {
      unsigned targets, word;
      uint64_t data, mask;
    };
    Write writes[2 * NST];
    unsigned count = 0;
    for (unsigned port = 0; port < NST; ++port) {
      const unsigned targets = t.store_target[port];
      if (!targets) continue;
      if (const unsigned strobe = req_strb<uint64_t>(in.req_strb, port)) {
        const unsigned word = req_word<uint64_t>(in.req_word, port);
        writes[count++] = {targets, word, req_data(in.req_data, port),
                           byte_mask(strobe)};
      }
      const auto second = req_l2(in.req_l2, port);
      if (const unsigned strobe = second.strb()) {
        const unsigned word = second.word();
        writes[count++] = {targets, word, second.data(), byte_mask(strobe)};
      }
    }

    for (unsigned targets = t.store_entries; targets; targets &= targets - 1) {
      const unsigned id = __builtin_ctz(targets);
      const unsigned bit = 1u << id;
      const auto& old = q.store[id];
      const unsigned keep = (q.dirty & ~t.allocated & bit) ? old.words : 0;
      unsigned changed = 0;
      uint64_t data[kLineWords], mask[kLineWords];
      // Apply writes in port order, with each port's second word applied last.
      for (unsigned i = 0; i < count; ++i) {
        const auto& write = writes[i];
        if (!(write.targets & bit)) continue;
        const unsigned word = write.word;
        const unsigned word_bit = 1u << word;
        if (!(changed & word_bit)) {
          data[word] = (keep & word_bit) ? old.data.w[word] : 0;
          mask[word] = (keep & word_bit) ? old.mask.w[word] : 0;
          changed |= word_bit;
        }
        data[word] = overlay(data[word], write.data, write.mask);
        mask[word] |= write.mask;
      }
      if (changed || keep != old.words) {
        auto& next = d.store.at(id);
        next.words = keep | changed;
        for (; changed; changed &= changed - 1) {
          const unsigned word = __builtin_ctz(changed);
          next.data.w[word] = data[word];
          next.mask.w[word] = mask[word];
        }
      }
    }
  }
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 0 outputs:
    //   (none)
    // <<< END OF YOUR STATE OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_0(const In_0& in, const Q& q, Tmp& t, Out_0& out) {
    // >>> YOUR PHASE 0 OUTPUTS: write exactly these 10 outputs:
    //   ax_resp_ready find_hit fr_data fr_dirty fr_id fr_line fr_pf fr_valid free release_event
    //   inputs that become readable at this phase (18):
    //     ax_req_accepted ax_req_accepted_id ax_resp_data ax_resp_id ax_resp_valid fill_done fill_id find_en
    //     find_line find_pf req_data req_l2 req_line req_nofill req_pf req_strb req_word rst_n
    using namespace dcache_mshr_v;
    unsigned issued = q.issued;
    if (in.ax_req_accepted && in.ax_req_accepted_id < MSHR_N)
      issued |= q.valid & (1u << in.ax_req_accepted_id);

    unsigned response = 0;
    if (in.ax_resp_valid && !q.hold_valid && in.ax_resp_id < MSHR_N)
      response = q.valid & issued & (1u << in.ax_resp_id);
    const unsigned dropped = response & q.nofill;
    const unsigned live = q.valid & ~dropped;
    t.take_hold = (response & ~dropped) != 0;
    out.release_event = dropped != 0;
    out.free = MSHR_N - __builtin_popcount(live);

    unsigned promote = 0;
    unsigned hits = 0;
    for (unsigned ports = live ? in.find_en : 0; ports; ports &= ports - 1) {
      const unsigned port = __builtin_ctz(ports);
      const unsigned hit = matching_entries(q, live, find_line(in.find_line, port));
      if (!hit) continue;
      const unsigned bit = 1u << port;
      hits |= bit;
      if (!(in.find_pf & bit)) promote |= hit;
    }
    out.find_hit = hits;
    t.pf = q.pf & ~promote;
    t.nofill = q.nofill & ~promote;

    // The fill bus shows the retained ID and payload even when the hold is empty.
    const unsigned id = t.take_hold ? in.ax_resp_id : q.hold_id;
    const unsigned bit = 1u << id;
    const bool has_hold = q.hold_valid || t.take_hold;
    out.fr_valid = has_hold;
    out.fr_id = id;
    out.fr_pf = (t.pf & bit) != 0;
    out.fr_line = q.miss[id].line;
    out.fr_dirty = (q.dirty & bit) != 0;
    out.fr_data = t.take_hold ? in.ax_resp_data : q.hold_data[0];
    if (out.fr_dirty) {
      const auto& store = q.store[id];
      for (unsigned words = store.words; words; words &= words - 1) {
        const unsigned word = __builtin_ctz(words);
        out.fr_data.w[word] = overlay(out.fr_data.w[word], store.data.w[word], store.mask.w[word]);
      }
    }

    const bool done = in.fill_done && has_hold && in.fill_id == id && (q.valid & issued & bit);
    const unsigned released = dropped | (done ? bit : 0);
    t.surviving = q.valid & ~released;
    t.issued = issued & ~released;
    t.hold_valid = has_hold && !done;
    out.ax_resp_ready = in.ax_resp_valid ? response != 0 : !t.hold_valid;
    // <<< END OF YOUR PHASE 0 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_1(const In_1& in, const Q& q, Tmp& t, Out_1& out) {
    // >>> YOUR PHASE 1 OUTPUTS: write exactly these 4 outputs:
    //   ax_req_id ax_req_line ax_req_pc_hash ax_req_valid
    //   inputs that become readable at this phase (2):
    //     req_pc_hash req_valid
    using namespace dcache_mshr_v;
    unsigned empty = kEntries & ~t.surviving;
    for (unsigned ports = in.req_valid; ports; ports &= ports - 1) {
      const unsigned port = __builtin_ctz(ports);
      const unsigned port_bit = 1u << port;
      const uint32_t line = req_line(in.req_line, port);
      // Only entries surviving the release can match, not same-cycle allocations.
      unsigned target = matching_entries(q, t.surviving, line);
      if (target) {
        if (!(in.req_pf & port_bit)) {
          t.pf &= ~target;
          t.nofill &= ~target;
        }
      } else if (empty) {
        const unsigned id = __builtin_ctz(empty);
        target = 1u << id;
        empty &= empty - 1;
        t.allocated |= target;
        t.allocating_ports |= port_bit;
        auto& alloc = t.allocation[port];
        alloc.id = id;
        alloc.line = line;
        alloc.pc_hash = req_pc_hash(in.req_pc_hash, port);
        t.pf = (t.pf & ~target) | ((in.req_pf & port_bit) ? target : 0);
        t.nofill = (t.nofill & ~target) | ((in.req_nofill & port_bit) ? target : 0);
      }
      if (port >= NLD) {
        t.store_target[port - NLD] = target;
        t.store_entries |= target;
      }
    }
    t.issued &= ~t.allocated;

    const unsigned pending = (t.surviving | t.allocated) & ~t.issued;
    const unsigned demand = pending & ~t.pf;
    out.ax_req_valid = pending != 0;
    out.ax_req_id = 0;
    out.ax_req_line = 0;
    out.ax_req_pc_hash = 0;
    if (pending) {
      const unsigned id = __builtin_ctz(demand ? demand : pending);
      out.ax_req_id = id;
      if (t.allocated & (1u << id)) {
        for (unsigned ports = t.allocating_ports; ports; ports &= ports - 1) {
          const auto& alloc = t.allocation[__builtin_ctz(ports)];
          if (alloc.id != id) continue;
          out.ax_req_line = alloc.line;
          out.ax_req_pc_hash = alloc.pc_hash;
          break;
        }
      } else {
        out.ax_req_line = q.miss[id].line;
        out.ax_req_pc_hash = q.miss[id].pc_hash;
      }
    }
    // <<< END OF YOUR PHASE 1 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_next(const In& in, const Q& q, const Tmp& t, D& d) {
    // >>> YOUR NEXT STATE: d == q on entry; write only the registers that change (arrays: d.a.at(i) = v); read q, not d
    d.valid = in.rst_n ? t.surviving | t.allocated : 0;
    d.issued = in.rst_n ? t.issued : 0;
    d.pf = in.rst_n ? t.pf : 0;
    d.nofill = in.rst_n ? t.nofill : 0;
    d.hold_valid = in.rst_n && t.hold_valid;

    // Payload registers update independently of reset.
    if (t.take_hold) {
      d.hold_id = in.ax_resp_id;
      d.hold_data.at(0) = in.ax_resp_data;
    }
    for (unsigned ports = t.allocating_ports; ports; ports &= ports - 1) {
      const auto& alloc = t.allocation[__builtin_ctz(ports)];
      auto& miss = d.miss.at(alloc.id);
      miss.line = alloc.line;
      miss.pc_hash = alloc.pc_hash;
    }
    d.dirty = (q.dirty & ~t.allocated) | t.store_entries;
    if (t.store_entries) merge_stores(in, q, t, d);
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
static_assert(std::is_same_v<dcache_mshr::In, dcache_mshr_In> && std::is_same_v<dcache_mshr::Out, dcache_mshr_Out> && dcache_mshr::kFrameV3, "dcache_mshr: the generated frame was changed");
