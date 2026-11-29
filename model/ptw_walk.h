// ptw_walk model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module ptw_walk, cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/ptw_walk_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/ptw_walk_ports.h"
#include "gen/ptw_walk_views.h"   // named views of the packed ports (tools/port_views.py)
struct ptw_walk {
  using In = ptw_walk_In; using Out = ptw_walk_Out; using Care = ptw_walk_Care; using Out_S = ptw_walk_Out_S;
  using In_0 = ptw_walk_In_0; using Out_0 = ptw_walk_Out_0;
  static constexpr bool kFrameV3 = true;
  struct Q {
      // >>> YOUR REGISTERS: small registers as plain fields (default 0); every array as llmcpp::DArr<Elem, N> (read q.a[i], write d.a.at(i) = v)
      static constexpr unsigned kSets = ptw_walk_v::PT_STLB_SETS;
      static constexpr unsigned kWays = ptw_walk_v::PT_STLB_WAYS;
      static constexpr unsigned kSuperpages = ptw_walk_v::PT_SP_N;
      static constexpr unsigned kPointers = ptw_walk_v::PT_PWC_N;

      struct Tag { uint32_t vpn, root; };
      struct Translation { uint32_t ppn; uint8_t perm, level; };
      struct Entry { Tag tag; Translation data; };
      struct SetMeta { uint8_t valid, plru; };

      // Client masks use unpacked port order: client 0 is the high bit.
      uint8_t pending{}, inflight{}, client_resp_valid{}, client_resp_fault{};
      uint64_t client_resp_vpn{}, client_resp_leaf_ppn{};
      uint16_t client_resp_leaf_perm{};
      uint8_t client_resp_leaf_level{};
      llmcpp::DArr<uint32_t, ptw_walk_v::PT_NCLIENT> root;

      uint8_t state{}, owner{}, preferred{}, req_id{}, level{};
      uint32_t next_ppn{};

      llmcpp::DArr<Entry, kSets * kWays> stlb;
      llmcpp::DArr<SetMeta, kSets> stlb_meta;
      llmcpp::DArr<Entry, kSuperpages> superpage;
      llmcpp::DArr<Entry, kPointers> pointer;
      unsigned superpage_valid{}, pointer_valid{};
      uint8_t superpage_rr{}, pointer_rr{};
      unsigned read_set{}, sweep_set{};
      bool stlb_used{};
      // <<< END OF YOUR REGISTERS
  };
  using D = Q;
  struct Tmp {
      // >>> YOUR PER-CYCLE VALUES: reset every cycle before ph_state; written by a phase, read by later phases / ph_next
      unsigned latch{};
      uint32_t read_vpn{}, read_root{};
      // <<< END OF YOUR PER-CYCLE VALUES
  };
    // >>> YOUR HELPERS: static functions shared by the phases
    static constexpr unsigned kClients = 3;
    static constexpr unsigned kTop = ptw_walk_v::PT_LEVELS - 1;
    static constexpr unsigned kPart = ptw_walk_v::PT_VPN_PART_W;
    static constexpr unsigned kPteShift = ptw_walk_v::PT_PTE_SHIFT;
    static constexpr uint32_t kPpnMask = (1u << ptw_walk_v::PT_PPN_W) - 1;
    static constexpr unsigned kGlobal = 1u << 5;

    static bool issuing(unsigned state) {
      using namespace ptw_walk_v::ptw_state_e;
      return state == PW_FIRST_REQ || state == PW_NEXT_REQ;
    }

    static unsigned client_bit(unsigned client) { return 2u >> client; }
    static unsigned request_mask(unsigned valid) {
      // req_valid is a packed vector in RTL, unlike the other client ports.
      return ((valid & 1u) << 1) | (valid >> 1);
    }

    template <class Inputs>
    static Q::Tag client_tag(const Inputs& in, const Q& q, unsigned latch, unsigned client) {
      if (latch & client_bit(client)) {
        const uint32_t vpn = ptw_walk_v::client_req_vpn(in.client_req_vpn, client);
        const uint32_t root = ptw_walk_v::client_req_root_ppn(in.client_req_root_ppn, client);
        return {vpn, root & kPpnMask};
      }
      const uint32_t vpn = ptw_walk_v::client_resp_vpn(q.client_resp_vpn, client);
      return {vpn, q.root[client]};
    }

    static unsigned vpn_part(uint32_t vpn, unsigned level) {
      return (vpn >> (level * kPart)) & ((1u << kPart) - 1);
    }
    static unsigned stlb_set(uint32_t vpn) {
      return (vpn ^ (vpn >> kPart)) & (Q::kSets - 1);
    }
    static unsigned plru_touch(unsigned plru, unsigned way) {
      // Point both nodes on the accessed path away from the accessed way.
      const unsigned half = way >> 1;
      const unsigned child = 1 + half;
      return (plru & ~(1u | (1u << child))) | (half ^ 1u) | (((way & 1u) ^ 1u) << child);
    }
    static unsigned plru_victim(unsigned plru) {
      const unsigned half = plru & 1u;
      return (half << 1) | ((plru >> (1 + half)) & 1u);
    }

    enum class PteKind { Fault, Leaf, Pointer };
    static PteKind classify(uint64_t pte, unsigned level, uint32_t ppn, unsigned perm) {
      const bool valid = perm & 1u;
      const bool read = perm & 2u;
      const bool write = perm & 4u;
      const bool exec = perm & 8u;
      if (!valid || (write && !read) || (pte >> 54)) return PteKind::Fault;
      if (read || exec) {
        const unsigned alignment = 1u << (kPart * level);
        return (ppn & (alignment - 1)) ? PteKind::Fault : PteKind::Leaf;
      }
      return level ? PteKind::Pointer : PteKind::Fault;
    }

    static bool matches(const Q::Entry& entry, const Q::Tag& tag, unsigned level) {
      const unsigned shift = level * kPart;
      return (entry.tag.root == tag.root || (entry.data.perm & kGlobal)) &&
             (entry.tag.vpn >> shift) == (tag.vpn >> shift);
    }

    enum class Hit { Miss, Leaf, Pointer };
    static Hit lookup(const Q& q, D& d, const Q::Tag& tag, bool sfence, Q::Translation& data) {
      const unsigned set = stlb_set(tag.vpn);
      const auto& meta = q.stlb_meta[set];
      // The read row cannot change between selection and lookup: the walker
      // has no SRAM write in either state, even if lookup is stalled.
      for (unsigned ways = meta.valid; ways; ways &= ways - 1) {
        const unsigned way = __builtin_ctz(ways);
        const auto& entry = q.stlb[q.read_set * Q::kWays + way];
        if (!matches(entry, tag, 0)) continue;
        data = entry.data;
        if (!sfence) d.stlb_meta.at(set).plru = plru_touch(meta.plru, way);
        return Hit::Leaf;
      }
      for (unsigned slots = q.superpage_valid; slots; slots &= slots - 1) {
        const auto& entry = q.superpage[__builtin_ctz(slots)];
        if (!matches(entry, tag, entry.data.level)) continue;
        data = entry.data;
        return Hit::Leaf;
      }
      // A middle-level pointer wins over a top-level one, regardless of slot.
      const Q::Entry* top = nullptr;
      for (unsigned slots = q.pointer_valid; slots; slots &= slots - 1) {
        const auto& entry = q.pointer[__builtin_ctz(slots)];
        if (!matches(entry, tag, entry.data.level)) continue;
        if (entry.data.level == 1) {
          data = entry.data;
          return Hit::Pointer;
        }
        if (!top) top = &entry;
      }
      if (!top) return Hit::Miss;
      data = top->data;
      return Hit::Pointer;
    }

    template <int N>
    static void refill_cam(const llmcpp::DArr<Q::Entry, N>& entries,
                           llmcpp::DArr<Q::Entry, N>& next_entries, unsigned valid,
                           unsigned rr, unsigned& next_valid, uint8_t& next_rr,
                           const Q::Tag& tag, const Q::Translation& data) {
      unsigned slot = N;
      for (unsigned slots = valid; slots; slots &= slots - 1) {
        const unsigned i = __builtin_ctz(slots);
        const auto& entry = entries[i];
        if (entry.data.level == data.level && matches(entry, tag, data.level)) {
          slot = i;
          break;
        }
      }
      if (slot == N) {
        const unsigned empty = ((1u << N) - 1) & ~valid;
        slot = empty ? __builtin_ctz(empty) : rr;
        if (!empty) next_rr = (rr + 1) & (N - 1);
      }
      next_entries.at(slot) = {tag, data};
      next_valid = valid | (1u << slot);
    }

    static void refill_leaf(const Q& q, D& d, const Q::Tag& tag, const Q::Translation& data) {
      if (data.level) {
        refill_cam(q.superpage, d.superpage, q.superpage_valid, q.superpage_rr,
                   d.superpage_valid, d.superpage_rr, tag, data);
        return;
      }
      const unsigned set = stlb_set(tag.vpn);
      const auto& meta = q.stlb_meta[set];
      const unsigned empty = ((1u << Q::kWays) - 1) & ~meta.valid;
      const unsigned way = empty ? __builtin_ctz(empty) : plru_victim(meta.plru);
      d.stlb.at(set * Q::kWays + way) = {tag, data};
      auto& next_meta = d.stlb_meta.at(set);
      next_meta.valid = meta.valid | (1u << way);
      next_meta.plru = plru_touch(meta.plru, way);
      d.stlb_used = true;
    }

    static void invalidate_caches(const Q& q, D& d) {
      if (q.stlb_used) {
        for (unsigned set = 0; set < Q::kSets; ++set) {
          if (q.stlb_meta[set].valid) d.stlb_meta.at(set) = {};
        }
        d.stlb_used = false;
      }
      d.superpage_valid = d.pointer_valid = 0;
      d.superpage_rr = d.pointer_rr = 0;
    }

    static void reset(const Q& q, D& d) {
      d.pending = d.inflight = d.client_resp_valid = d.client_resp_fault = 0;
      d.client_resp_vpn = d.client_resp_leaf_ppn = 0;
      d.client_resp_leaf_perm = d.client_resp_leaf_level = 0;
      for (unsigned c = 0; c < ptw_walk_v::PT_NCLIENT; ++c) {
        if (q.root[c]) d.root.at(c) = 0;
      }
      d.state = ptw_walk_v::ptw_state_e::PW_IDLE;
      d.owner = d.preferred = d.req_id = d.level = 0;
      d.next_ppn = 0;
      invalidate_caches(q, d);
      // The SRAM sweeps one row in every bank on each reset edge.
      for (unsigned way = 0; way < Q::kWays; ++way) d.stlb.at(q.sweep_set * Q::kWays + way) = {};
      d.sweep_set = (q.sweep_set + 1) & (Q::kSets - 1);
    }
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 8 outputs:
    //   client_req_ready client_resp_fault client_resp_leaf_level client_resp_leaf_perm client_resp_leaf_ppn
    //   client_resp_valid client_resp_vpn issue_walk_read
    out.client_req_ready = kClients & ~(q.pending | q.inflight);
    out.client_resp_fault = q.client_resp_fault;
    out.client_resp_valid = q.client_resp_valid;
    out.client_resp_vpn = q.client_resp_vpn;
    out.client_resp_leaf_ppn = q.client_resp_leaf_ppn;
    out.client_resp_leaf_perm = q.client_resp_leaf_perm;
    out.client_resp_leaf_level = q.client_resp_leaf_level;
    out.issue_walk_read = issuing(q.state);
    // <<< END OF YOUR STATE OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_0(const In_0& in, const Q& q, Tmp& t, Out_0& out) {
    // >>> YOUR PHASE 0 OUTPUTS: write exactly these 1 outputs:
    //   walk_read_addr
    //   inputs that become readable at this phase (13):
    //     client_flush client_req_root_ppn client_req_valid client_req_vpn client_resp_consumed cpu_en event_data
    //     event_req_id event_valid grant_req_id rst_n sfence_flush wakeup_walk
    using namespace ptw_walk_v::ptw_state_e;
    t.latch = request_mask(in.client_req_valid) & ~(q.pending | q.inflight);
    out.walk_read_addr = 0;
    if (issuing(q.state)) {
      const auto tag = client_tag(in, q, t.latch, q.owner);
      t.read_vpn = tag.vpn;
      t.read_root = tag.root;
      const bool first = q.state == PW_FIRST_REQ;
      const uint32_t ppn = first ? tag.root : q.next_ppn;
      const unsigned level = first ? kTop : q.level;
      out.walk_read_addr = (ppn << (kPart + kPteShift)) | (vpn_part(tag.vpn, level) << kPteShift);
    }
    // <<< END OF YOUR PHASE 0 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_next(const In& in, const Q& q, const Tmp& t, D& d) {
    // >>> YOUR NEXT STATE: d == q on entry; write only the registers that change (arrays: d.a.at(i) = v); read q, not d
    using namespace ptw_walk_v::ptw_state_e;
    if (!in.rst_n) {
      reset(q, d);
      return;
    }
    if (!in.cpu_en) return;

    const unsigned pending = q.pending | t.latch;
    unsigned selected = 0;
    unsigned published = 0;
    unsigned owner = q.owner;
    unsigned state = q.state;
    const unsigned req_id = in.grant_valid ? in.grant_req_id : q.req_id;
    d.req_id = req_id;
    Q::Translation response{};
    bool fault = false;

    // Allocate a walker and launch the synchronous STLB read together.
    if (q.state == PW_IDLE && pending) {
      owner = (pending & client_bit(q.preferred)) ? q.preferred : (q.preferred ^ 1u);
      selected = client_bit(owner);
      state = PW_STLB_LK;
      d.owner = owner;
      d.preferred = owner ^ 1u;
      d.read_set = stlb_set(client_tag(in, q, t.latch, owner).vpn);
    } else if (q.state == PW_STLB_LK) {
      const auto tag = client_tag(in, q, t.latch, owner);
      switch (lookup(q, d, tag, in.sfence_flush, response)) {
        case Hit::Leaf:
          published = client_bit(owner);
          state = PW_IDLE;
          break;
        case Hit::Pointer:
          d.next_ppn = response.ppn;
          d.level = response.level - 1;
          state = PW_NEXT_REQ;
          break;
        case Hit::Miss:
          d.level = kTop;
          state = PW_FIRST_REQ;
          break;
      }
    } else {
      if (in.grant_valid && issuing(state)) {
        state = state == PW_FIRST_REQ ? PW_FIRST_WAIT : PW_NEXT_WAIT;
      }
      // A grant and its completion can arrive in the same cycle.
      const bool waiting = state == PW_FIRST_WAIT || state == PW_NEXT_WAIT;
      if (waiting && in.event_valid && in.event_req_id == req_id) {
        const unsigned level = state == PW_FIRST_WAIT ? kTop : q.level;
        const auto pte = in.event_data;
        const uint32_t ppn = (pte >> 10) & kPpnMask;
        const uint8_t perm = pte;
        const auto kind = classify(pte, level, ppn, perm);
        const uint8_t pte_level = level;
        if (kind == PteKind::Pointer) {
          d.next_ppn = ppn;
          d.level = level - 1;
          state = PW_NEXT_REQ;
        } else {
          published = client_bit(owner);
          fault = kind == PteKind::Fault;
          if (!fault) response = {ppn, perm, pte_level};
          state = PW_IDLE;
        }
        if (!in.sfence_flush && !fault) {
          const auto tag = issuing(q.state) ? Q::Tag{t.read_vpn, t.read_root} : client_tag(in, q, t.latch, owner);
          if (kind == PteKind::Leaf) {
            refill_leaf(q, d, tag, response);
          } else {
            // The PWC keys by root even when the pointer PTE has G set.
            refill_cam(q.pointer, d.pointer, q.pointer_valid, q.pointer_rr,
                       d.pointer_valid, d.pointer_rr, tag, {ppn, 0, pte_level});
          }
        }
      }
    }

    if (in.wakeup_walk) {
      if (state == PW_FIRST_WAIT) state = PW_FIRST_REQ;
      if (state == PW_NEXT_WAIT) state = PW_NEXT_REQ;
    }
    d.state = (in.client_flush & client_bit(owner)) ? PW_IDLE : state;
    if (in.sfence_flush) invalidate_caches(q, d);

    // Flush wins for handshake bits, but does not suppress payload writes.
    const unsigned keep = ~in.client_flush;
    d.pending = pending & ~selected & keep;
    d.inflight = (q.inflight | selected) & ~published & keep;
    d.client_resp_valid = (published | (q.client_resp_valid &
                           ~(in.client_resp_consumed | request_mask(in.client_req_valid)))) & keep;
    for (unsigned slots = t.latch; slots; slots &= slots - 1) {
      const unsigned client = 1 - __builtin_ctz(slots);
      const auto tag = client_tag(in, q, t.latch, client);
      ptw_walk_v::client_resp_vpn_set(d.client_resp_vpn, client, tag.vpn);
      d.root.at(client) = tag.root;
    }
    if (published) {
      const unsigned lane = 1 - owner;
      const unsigned perm_shift = lane * ptw_walk_v::PT_PERM_W;
      const unsigned level_shift = lane * ptw_walk_v::PT_LVL_W;
      d.client_resp_fault = (q.client_resp_fault & ~published) | (fault ? published : 0);
      ptw_walk_v::client_resp_leaf_ppn_set(d.client_resp_leaf_ppn, owner, response.ppn);
      d.client_resp_leaf_perm = (q.client_resp_leaf_perm & ~(0xffu << perm_shift)) | (response.perm << perm_shift);
      d.client_resp_leaf_level = (q.client_resp_leaf_level & ~(3u << level_shift)) | (response.level << level_shift);
    }
    // <<< END OF YOUR NEXT STATE
  }
  // one cycle as the composed tile runs it (the unit check uses this): in/out/q/d/t are the members below
  In in; Out out; Q q, d; Tmp t;
  void cycle() {
    t = Tmp{}; ph_state(q, t, out);
    ph_0(in, q, t, out);
    { llmcpp::DArrSync s_; d = q; }
    ph_next(in, q, t, d);
  }
  void seq() { llmcpp::DArrSync s_; q = d; }
  // >>> OPTIONAL care rule: payload outputs compared only while their valid is set (never valids/readies/control)
  // static void care(const Out& ref, Care& c) { if (!ref.x_valid) c.x_bits_y = false; }
  // <<< END OF OPTIONAL care rule
};
static_assert(std::is_same_v<ptw_walk::In, ptw_walk_In> && std::is_same_v<ptw_walk::Out, ptw_walk_Out> && ptw_walk::kFrameV3, "ptw_walk: the generated frame was changed");
