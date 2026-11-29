// lp_drain model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module lp_drain, cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/lp_drain_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/lp_drain_ports.h"
#include "gen/lp_drain_views.h"   // named views of the packed ports (tools/port_views.py)
struct lp_drain {
  using In = lp_drain_In; using Out = lp_drain_Out; using Care = lp_drain_Care; using Out_S = lp_drain_Out_S;
  using In_0 = lp_drain_In_0; using Out_0 = lp_drain_Out_0;
  using In_1 = lp_drain_In_1; using Out_1 = lp_drain_Out_1;
  using In_2 = lp_drain_In_2; using Out_2 = lp_drain_Out_2;
  static constexpr bool kFrameV3 = true;
  struct Q {
      // >>> YOUR REGISTERS: small registers as plain fields (default 0); every array as llmcpp::DArr<Elem, N> (read q.a[i], write d.a.at(i) = v)
    struct Lane {
      uint64_t data{};  // aligned to the addressed word
      uint32_t addr{};
      uint16_t strb{};
      uint8_t stq{};
    };
    struct Entry {
      Lane leader, follower;
    };
    llmcpp::DArr<Entry, lp_drain_v::NWB> entry;
    unsigned valid{}, sent{}, paired{};
    // One NWB-bit mask of older slots per entry, packed into a scalar.
    unsigned older{};
      // <<< END OF YOUR REGISTERS
  };
  using D = Q;
  struct Tmp {
      // >>> YOUR PER-CYCLE VALUES: reset every cycle before ph_state; written by a phase, read by later phases / ph_next
    uint64_t head_bit{};
    bool head_mmio{};
    uint8_t leader[lp_drain_v::NWB]{}, follower[lp_drain_v::NWB]{};
    unsigned allocated{}, paired{};
    unsigned hit{}, replay{}, free_ports{}, issued{};
      // <<< END OF YOUR PER-CYCLE VALUES
  };
    // >>> YOUR HELPERS: static functions shared by the phases
  static constexpr unsigned kSlots = lp_drain_v::NWB;
  static constexpr unsigned kSlotMask = (1u << kSlots) - 1;
  static constexpr unsigned kCacheLineBits = 6;
  static constexpr unsigned kStoreSizeMask = 3;
  static constexpr unsigned kBytesPerWord = lp_drain_v::SW;
  static constexpr unsigned kWordOffsetBits = lp_drain_v::OW;
  static constexpr unsigned kWordByteMask = (1u << kBytesPerWord) - 1;
  static constexpr unsigned kPortMask = (1u << lp_drain_v::NDR) - 1;

  static Q::Lane prepare_lane(const In& in, unsigned stq) {
    const auto store = lp_drain_v::sq(in.sq, stq);
    const uint32_t addr = store.paddr();
    const unsigned size = store.func3() & kStoreSizeMask;
    const unsigned bytes = 1u << size;
    const unsigned offset = bytes == kBytesPerWord ? 0 : addr & (kBytesPerWord - 1);
    const unsigned data_mask_shift = lp_drain_v::XLEN_BITS - bytes * 8;
    const uint64_t data = (store.data() & (~0ull >> data_mask_shift)) << (offset * 8);
    const uint16_t strb = (((1u << bytes) - 1) << offset) & ((1u << lp_drain_v::DST_STRB_W) - 1);
    const uint8_t id = stq;
    return {data, addr, strb, id};
  }

  static bool overlaps(const Q::Lane& a, const Q::Lane& b) {
    return ((a.addr ^ b.addr) >> kWordOffsetBits) == 0 && (a.strb & b.strb) != 0;
  }

  static bool blocked(const Q& q, unsigned slot, unsigned older) {
    const auto& e = q.entry[slot];
    const bool paired = q.paired & (1u << slot);
    for (; older; older &= older - 1) {
      const unsigned o = __builtin_ctz(older);
      const auto& prev = q.entry[o];
      const bool prev_paired = q.paired & (1u << o);
      if (overlaps(e.leader, prev.leader) ||
          (prev_paired && overlaps(e.leader, prev.follower)) ||
          (paired && overlaps(e.follower, prev.leader)) ||
          (paired && prev_paired && overlaps(e.follower, prev.follower))) return true;
    }
    return false;
  }

  static void write_l2(Out_2& out, unsigned port, const Q::Lane& lane) {
    // The generated single-field setter is only for widths up to 64 bits.
    constexpr unsigned kWordInLineBits = kCacheLineBits - kWordOffsetBits;
    constexpr unsigned kWordInLineMask = (1u << kWordInLineBits) - 1;
    constexpr unsigned kDataBits = lp_drain_v::XLEN_BITS;
    const unsigned bit = (lp_drain_v::NST - 1 - port) * lp_drain_v::DST_L2_W;
    const unsigned word = (lane.addr >> kWordOffsetBits) & kWordInLineMask;
    const unsigned meta = ((lane.strb & kWordByteMask) << kWordInLineBits) | word;
    lp_drain_v::pv_put(out.req_l2.w, bit, kDataBits, lane.data);
    lp_drain_v::pv_put(out.req_l2.w, bit + kDataBits, lp_drain_v::DST_L2_W - kDataBits, meta);
  }

  // Constant slot offsets let the compiler extract commit bits directly
  // from the packed STQ. Gather into a mask before walking insertion picks.
  template <unsigned First = 0, unsigned Count = lp_drain_v::SQ>
  static inline __attribute__((always_inline)) uint64_t committed_mask(const In_0& in) {
    if constexpr (Count == 1) {
      return lp_drain_v::sq(in.sq, First).cmt() << First;
    } else {
      return committed_mask<First, Count / 2>(in) |
             committed_mask<First + Count / 2, Count / 2>(in);
    }
  }
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 0 outputs:
    //   (none)
    // <<< END OF YOUR STATE OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_0(const In_0& in, const Q& q, Tmp& t, Out_0& out) {
    // >>> YOUR PHASE 0 OUTPUTS: write exactly these 4 outputs:
    //   st_addr st_func3 st_wdata wb_mark
    //   inputs that become readable at this phase (4):
    //     head_q rst_n sq wbi_v
    const auto head = lp_drain_v::sq(in.sq, in.head_q);
    t.head_bit = 1ull << in.head_q;
    t.head_mmio = head.mmio();
    out.st_addr = head.paddr();
    out.st_func3 = head.func3();
    out.st_wdata = head.data();
    out.wb_mark = 0;

    // Visit unhandled, committed STQ slots in head-relative order. Stores
    // count toward the insertion limit even if they need no buffer entry.
    uint64_t remaining = committed_mask(in) & ~in.wbi_v;
    uint64_t high = remaining & (~0ull << in.head_q);
    unsigned free = kSlotMask & ~q.valid;
    unsigned open_slot = kSlots;
    uint32_t open_line = 0;
    for (unsigned count = 0; remaining && count < lp_drain_v::NINS; ++count) {
      const unsigned j = __builtin_ctzll(high ? high : remaining);
      const uint64_t bit = 1ull << j;
      high &= ~bit;
      remaining &= ~bit;
      const auto store = lp_drain_v::sq(in.sq, j);
      if (!store.mmio() && !store.done()) {
        const uint32_t line = store.paddr() >> kCacheLineBits;
        const bool mergeable = !store.lrsc();
        if (open_slot != kSlots && mergeable && open_line == line) {
          t.follower[open_slot] = j;
          t.paired |= 1u << open_slot;
          open_slot = kSlots;
        } else if (free) {
          const unsigned slot = __builtin_ctz(free);
          free &= free - 1;
          t.allocated |= 1u << slot;
          t.leader[slot] = j;
          open_slot = mergeable ? slot : kSlots;
          open_line = line;
        } else {
          break;
        }
      }
      out.wb_mark |= bit;
    }
    // <<< END OF YOUR PHASE 0 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_1(const In_1& in, const Q& q, Tmp& t, Out_1& out) {
    // >>> YOUR PHASE 1 OUTPUTS: write exactly these 2 outputs:
    //   dr_mmio st_set
    //   inputs that become readable at this phase (6):
    //     d_elig dcs_replay dcs_req_id dcs_valid retry_busy unc_busy
    out.st_set = t.head_mmio && !in.unc_busy && (in.d_elig & t.head_bit);
    out.dr_mmio = out.st_set ? t.head_bit : 0;
    t.free_ports = kPortMask & ~in.retry_busy;

    // Only leaders that were already in flight can consume a response.
    const unsigned in_flight = q.valid & q.sent;
    const uint64_t replay_codes = in.dcs_replay;

    for (unsigned ports = in_flight ? in.dcs_valid : 0; ports; ports &= ports - 1) {
      const unsigned port = __builtin_ctz(ports);
      const auto id = lp_drain_v::dcs_req_id(in.dcs_req_id, port);
      unsigned matches = 0;
      for (unsigned pending = in_flight; pending; pending &= pending - 1) {
        const unsigned slot = __builtin_ctz(pending);
        if (q.entry[slot].leader.stq == id) matches |= 1u << slot;
      }
      if (lp_drain_v::dcs_replay(replay_codes, port) == lp_drain_v::REPLAY_HIT)
        t.hit |= matches;
      else
        t.replay |= matches;
    }
    // <<< END OF YOUR PHASE 1 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_2(const In_2& in, const Q& q, Tmp& t, Out_2& out) {
    // >>> YOUR PHASE 2 OUTPUTS: write exactly these 9 outputs:
    //   dr_fol dr_ml dr_pick req_addr req_data req_id req_l2 req_strb req_valid
    //   inputs that become readable at this phase (1):
    //     d_rdy
    out.dr_fol = out.dr_pick = 0;
    out.dr_ml = {};
    out.req_addr = 0;
    out.req_data = {};
    out.req_id = out.req_strb = out.req_valid = 0;
    out.req_l2 = {};

    const unsigned waiting = q.valid & ~q.sent;
    if (!waiting || !t.free_ports || !in.d_rdy) return;

    unsigned candidates = 0;
    for (unsigned p = waiting; p; p &= p - 1) {
      const unsigned slot = __builtin_ctz(p);
      const unsigned bit = 1u << slot;
      const auto& e = q.entry[slot];
      uint64_t needed = 1ull << e.leader.stq;
      if (q.paired & bit) needed |= 1ull << e.follower.stq;
      if ((in.d_rdy & needed) != needed) continue;
      const unsigned older = (q.older >> (slot * kSlots)) & q.valid;
      if (!older || !blocked(q, slot, older)) candidates |= bit;
    }

    // Rank by age to assign free ports, but emit in slot order: if two
    // followers name the same STQ slot, the higher buffer slot wins dr_ml.
    const unsigned first_port = __builtin_ctz(t.free_ports);
    const unsigned port_count = __builtin_popcount(t.free_ports);
    for (unsigned p = candidates; p; p &= p - 1) {
      const unsigned slot = __builtin_ctz(p);
      const unsigned older = (q.older >> (slot * kSlots)) & candidates;
      const unsigned rank = __builtin_popcount(older);
      if (rank >= port_count) continue;
      const unsigned port = first_port + rank;  // There are only two drain ports.
      const unsigned packed_port = lp_drain_v::NST - 1 - port;
      const auto& e = q.entry[slot];
      const auto& lead = e.leader;
      t.issued |= 1u << slot;
      out.dr_pick |= 1ull << lead.stq;
      out.req_valid |= 1u << port;
      const llmcpp::u128 addr = lead.addr;
      out.req_addr |= addr << (packed_port * 32);
      lp_drain_v::req_data_set(out.req_data, port, lead.data);
      const uint32_t strb = lead.strb;
      out.req_strb |= strb << (packed_port * lp_drain_v::DST_STRB_W);
      const uint32_t id = lead.stq;
      out.req_id |= id << (packed_port * lp_drain_v::SQW);
      if (q.paired & (1u << slot)) {
        const auto& follow = e.follower;
        const uint64_t bit = 1ull << follow.stq;
        out.dr_pick |= bit;
        out.dr_fol |= bit;
        lp_drain_v::dr_ml_set(out.dr_ml, follow.stq, lead.stq);
        write_l2(out, port, follow);
      }
    }
    // <<< END OF YOUR PHASE 2 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_next(const In& in, const Q& q, const Tmp& t, D& d) {
    // >>> YOUR NEXT STATE: d == q on entry; write only the registers that change (arrays: d.a.at(i) = v); read q, not d
    d.valid = in.rst_n ? (q.valid & ~t.hit) | t.allocated : 0;
    d.sent = in.rst_n ? (t.issued | (q.sent & ~t.replay)) & ~t.allocated : 0;
    if (!t.allocated) return;
    d.paired = (q.paired & ~t.allocated) | t.paired;

    // Reusing a slot removes its old age relations. Each freshly allocated
    // entry is younger than all previously valid entries and earlier allocs.
    unsigned age = q.older;
    unsigned prior = q.valid;
    constexpr unsigned kAllRows = 0x1111;  // bit 0 of each four-bit age row
    for (unsigned p = t.allocated; p; p &= p - 1) {
      const unsigned slot = __builtin_ctz(p);
      const unsigned bit = 1u << slot;
      const unsigned row = slot * kSlots;
      age &= ~((kAllRows << slot) | (kSlotMask << row));
      age |= prior << row;
      prior |= bit;

      auto& e = d.entry.at(slot);
      e.leader = prepare_lane(in, t.leader[slot]);
      if (t.paired & bit) e.follower = prepare_lane(in, t.follower[slot]);
    }
    d.older = age;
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
static_assert(std::is_same_v<lp_drain::In, lp_drain_In> && std::is_same_v<lp_drain::Out, lp_drain_Out> && lp_drain::kFrameV3, "lp_drain: the generated frame was changed");
