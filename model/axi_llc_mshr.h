// axi_llc_mshr model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module axi_llc_mshr, cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/axi_llc_mshr_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/axi_llc_mshr_ports.h"
#include "gen/axi_llc_mshr_views.h"   // named views of the packed ports (tools/port_views.py)
struct axi_llc_mshr {
  using In = axi_llc_mshr_In; using Out = axi_llc_mshr_Out; using Care = axi_llc_mshr_Care; using Out_S = axi_llc_mshr_Out_S;
  using In_0 = axi_llc_mshr_In_0; using Out_0 = axi_llc_mshr_Out_0;
  using In_1 = axi_llc_mshr_In_1; using Out_1 = axi_llc_mshr_Out_1;
  using In_2 = axi_llc_mshr_In_2; using Out_2 = axi_llc_mshr_Out_2;
  using In_3 = axi_llc_mshr_In_3; using Out_3 = axi_llc_mshr_Out_3;
  static constexpr bool kFrameV3 = true;
  struct Q {
      // >>> YOUR REGISTERS: small registers as plain fields (default 0); every array as llmcpp::DArr<Elem, N> (read q.a[i], write d.a.at(i) = v)
      struct Request {
        uint32_t addr = 0;
        uint8_t way = 0, size = 0;
      };
      struct AddressPair {
        uint64_t miss_line = 0, hazard_line = 0, victim = 0;
      };
      // The hazard ports expose old payloads even for free slots. Keep their
      // addresses in port order (two slots per word), updating only on writes.
      llmcpp::DArr<AddressPair, axi_llc_mshr_v::NMSHR / 2> addresses;
      llmcpp::DArr<Request, axi_llc_mshr_v::NMSHR> request;
      llmcpp::DArr<llmcpp::BV<512>, axi_llc_mshr_v::NMSHR> refill_data, victim_data;
      uint64_t ids = 0;
      uint32_t masters = 0;
      unsigned valid = 0, bypass = 0, is_write = 0, prefetch = 0;
      unsigned issued = 0, refill_valid = 0, committed = 0;
      unsigned victim_dirty = 0, victim_done = 0;
      // <<< END OF YOUR REGISTERS
  };
  using D = Q;
  struct Tmp {
      // >>> YOUR PER-CYCLE VALUES: reset every cycle before ph_state; written by a phase, read by later phases / ph_next
      unsigned refill = 0, pending_issue = 0, response = 0, reservations = 0;
      unsigned victim_update = 0, done_s2 = 0;
      unsigned allocation = 0, issue = 0, bypass_free = 0, store_response = 0;
      unsigned victim_dirty = 0, victim_done = 0;
      unsigned valid = 0, bypass = 0, prefetch = 0, refill_valid = 0, committed = 0;
      // <<< END OF YOUR PER-CYCLE VALUES
  };
    // >>> YOUR HELPERS: static functions shared by the phases
    static constexpr int Slots = axi_llc_mshr_v::NMSHR;
    static constexpr unsigned AllSlots = (1u << Slots) - 1;
    static constexpr unsigned LineBytes = 64;

    static unsigned first(unsigned mask) { return mask & (0u - mask); }
    // The RTL's unselected one-hot encoder returns zero.
    static int index(unsigned onehot) { return onehot ? __builtin_ctz(onehot) : 0; }
    static uint32_t line_of(uint32_t addr) { return addr & ~(LineBytes - 1); }
    static unsigned set_of(uint32_t addr) {
      return (addr / LineBytes) & ((1u << axi_llc_mshr_v::SB) - 1);
    }
    static bool prefetch_room(unsigned valid, unsigned prefetch) {
      return Slots - __builtin_popcount(valid) > axi_llc_mshr_v::BOP_RES &&
             __builtin_popcount(valid & prefetch) < axi_llc_mshr_v::BOP_INF;
    }
    static unsigned master(const Q& q, int slot) { return (q.masters >> (2 * slot)) & 3; }
    static unsigned id(const Q& q, int slot) { return (q.ids >> (4 * slot)) & 15; }
    static uint32_t victim_addr(const Q& q, int slot) {
      return q.addresses[slot / 2].victim >> (32 * (slot % 2));
    }
    static void set_addr(uint64_t& pair, int slot, uint32_t addr) {
      axi_llc_mshr_v::pv_put(&pair, 32 * (slot % 2), 32, addr);
    }
    static unsigned victim_holders(unsigned valid, unsigned bypass, unsigned dirty,
                                   unsigned committed, unsigned ready) {
      return valid & ~bypass & dirty & ~committed & ready;
    }
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 23 outputs:
    //   cs_idx cs_v e_addr e_bypass e_id e_is_pf e_is_write e_master e_rcomm e_rdata e_way free_any_cur hz_id
    //   hz_is_pf hz_is_write hz_line hz_master hz_valid ml_line_cur ml_vld_cur pf_alloc_ok_q vh_addr_cur vh_cur
    t.refill = first(q.valid & q.refill_valid);
    const unsigned unissued = q.valid & ~q.issued;
    const unsigned demand = unissued & ~q.prefetch;
    t.pending_issue = first(demand ? demand : unissued);

    out.cs_idx = index(t.refill);
    out.cs_v = t.refill != 0;
    out.e_bypass = (q.bypass & t.refill) != 0;
    out.e_is_pf = (q.prefetch & t.refill) != 0;
    out.e_is_write = (q.is_write & t.refill) != 0;
    out.e_rcomm = (q.committed & t.refill) != 0;
    if (t.refill) {
      const int slot = out.cs_idx;
      out.e_addr = q.request[slot].addr;
      out.e_way = q.request[slot].way;
      out.e_id = id(q, slot);
      out.e_master = master(q, slot);
      out.e_rdata = q.refill_data[slot];
    } else {
      out.e_addr = 0;
      out.e_way = 0;
      out.e_id = 0;
      out.e_master = 0;
      out.e_rdata = {};
    }

    out.free_any_cur = q.valid != AllSlots;
    out.pf_alloc_ok_q = prefetch_room(q.valid, q.prefetch);
    out.hz_id = q.ids;
    out.hz_master = q.masters;
    out.hz_valid = q.valid;
    out.hz_is_pf = q.prefetch;
    out.hz_is_write = q.is_write;
    out.ml_vld_cur = q.valid & ~q.bypass;
    out.vh_cur = victim_holders(q.valid, q.bypass, q.victim_dirty, q.committed,
                                q.refill_valid | q.victim_done);
    for (int word = 0; word < Slots / 2; ++word) {
      const auto& pair = q.addresses[word];
      out.hz_line.w[word] = pair.hazard_line;
      out.ml_line_cur.w[word] = pair.miss_line;
      out.vh_addr_cur.w[word] = pair.victim;
    }
    // <<< END OF YOUR STATE OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_0(const In_0& in, const Q& q, Tmp& t, Out_0& out) {
    // >>> YOUR PHASE 0 OUTPUTS: write exactly these 7 outputs:
    //   bad_resp mrd_addr mrd_size resp_eid resp_master resp_want rsv_mask
    //   inputs that become readable at this phase (14):
    //     a_addr a_bypass a_id a_is_write a_master a_size lk_line lk_set mrr_data mrr_id mrr_v own_addr own_idx
    //     rst_n
    t.response = in.mrr_v ? q.valid & (1u << in.mrr_id) : 0;
    out.bad_resp = in.mrr_v && !t.response;
    out.resp_want = (t.response & q.bypass) != 0;
    out.resp_master = t.response ? master(q, in.mrr_id) : 0;
    out.resp_eid = t.response ? id(q, in.mrr_id) : 0;

    out.mrd_addr = in.a_addr;
    out.mrd_size = in.a_size;
    if (t.pending_issue) {
      const auto& req = q.request[index(t.pending_issue)];
      const bool bypass = (t.pending_issue & q.bypass) != 0;
      out.mrd_addr = bypass ? req.addr : line_of(req.addr);
      out.mrd_size = bypass ? req.size : LineBytes - 1;
    }

    unsigned ways = 0;
    for (unsigned p = q.valid & ~(q.bypass | q.committed); p; p &= p - 1) {
      const auto& req = q.request[index(p)];
      if (set_of(req.addr) == in.lk_set && line_of(req.addr) != in.lk_line) {
        t.reservations |= first(p);
        ways |= 1u << req.way;
      }
    }
    out.rsv_mask = ways;
    // <<< END OF YOUR PHASE 0 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_1(const In_1& in, const Q& q, Tmp& t, Out_1& out) {
    // >>> YOUR PHASE 1 OUTPUTS: write exactly these 1 outputs:
    //   vh_s2
    //   inputs that become readable at this phase (8):
    //     a_is_pf a_vaddr a_vdata a_vdirty a_way own_resp vu_go vu_way
    unsigned owner = 0;
    if (in.own_resp) {
      const unsigned dirty = q.valid & q.victim_dirty;
      const unsigned named = 1u << in.own_idx;
      // Prefer the named slot even if done; otherwise use the first unfinished match.
      if ((dirty & named) && victim_addr(q, in.own_idx) == in.own_addr) {
        owner = named;
      } else {
        for (unsigned p = dirty & ~q.victim_done; p; p &= p - 1) {
          if (victim_addr(q, index(p)) == in.own_addr) {
            owner = first(p);
            break;
          }
        }
      }
    }
    t.done_s2 = q.victim_done | owner;
    out.vh_s2 = victim_holders(q.valid, q.bypass, q.victim_dirty, q.committed,
                               q.refill_valid | t.done_s2);

    if (in.vu_go) {
      for (unsigned p = t.reservations & ~q.is_write; p; p &= p - 1) {
        if (q.request[index(p)].way == in.vu_way) t.victim_update |= first(p);
      }
    }
    // <<< END OF YOUR PHASE 1 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_2(const In_2& in, const Q& q, Tmp& t, Out_2& out) {
    // >>> YOUR PHASE 2 OUTPUTS: write exactly these 8 outputs:
    //   e_vaddr e_vdata e_vdirty e_vdone ml_line_d mrd_id mrd_v vh_addr_d
    //   inputs that become readable at this phase (3):
    //     alloc_go resp_acc vu_data
    t.allocation = in.alloc_go ? first(AllSlots & ~q.valid) : 0;
    const bool direct = in.alloc_go && in.a_bypass && !t.pending_issue;
    t.issue = direct ? t.allocation : t.pending_issue;
    out.mrd_v = t.pending_issue || direct;
    out.mrd_id = index(t.issue);
    t.bypass_free = in.resp_acc ? t.response & q.bypass : 0;
    t.store_response = t.response & ~t.bypass_free;

    t.victim_dirty = (q.victim_dirty & ~t.allocation) | t.victim_update |
                     (in.a_vdirty ? t.allocation : 0);
    // A fresh snapshot supersedes any write-back completion for the old one.
    t.victim_done = (t.done_s2 & ~(t.allocation | t.victim_update)) |
                    (in.a_vdirty ? 0 : t.allocation);
    for (int word = 0; word < Slots / 2; ++word) {
      const auto& pair = q.addresses[word];
      out.ml_line_d.w[word] = pair.miss_line;
      out.vh_addr_d.w[word] = pair.victim;
    }
    if (t.allocation) {
      const int slot = index(t.allocation);
      set_addr(out.ml_line_d.w[slot / 2], slot, line_of(in.a_addr));
      set_addr(out.vh_addr_d.w[slot / 2], slot, in.a_vaddr);
    }
    for (unsigned p = t.victim_update; p; p &= p - 1) {
      const int slot = index(p);
      set_addr(out.vh_addr_d.w[slot / 2], slot, in.lk_line);
    }

    out.e_vdirty = (t.refill & t.victim_dirty) != 0;
    out.e_vdone = (t.refill & t.victim_done) != 0;
    if (t.refill) {
      const int slot = index(t.refill);
      // The selected refill was valid at the start of the cycle, so it cannot be allocated.
      const bool updated = (t.refill & t.victim_update) != 0;
      out.e_vaddr = updated ? in.lk_line : victim_addr(q, slot);
      out.e_vdata = updated ? in.vu_data : q.victim_data[slot];
    } else {
      out.e_vaddr = 0;
      out.e_vdata = {};
    }
    // <<< END OF YOUR PHASE 2 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_3(const In_3& in, const Q& q, Tmp& t, Out_3& out) {
    // >>> YOUR PHASE 3 OUTPUTS: write exactly these 5 outputs:
    //   free_any_d has_master_d ml_vld_d pf_alloc_ok_d vh_d
    //   inputs that become readable at this phase (3):
    //     free_go mrd_ready rcomm_go
    const unsigned freed = t.bypass_free | (in.free_go ? t.refill : 0);
    t.valid = (q.valid & ~freed) | t.allocation;
    t.bypass = (q.bypass & ~t.allocation) | (in.a_bypass ? t.allocation : 0);
    t.prefetch = (q.prefetch & ~t.allocation) | (in.a_is_pf ? t.allocation : 0);
    t.refill_valid = (q.refill_valid | t.store_response) & ~t.allocation;
    // A stored response sets commit for bypass and clears it for a cached refill.
    const unsigned commit = in.rcomm_go ? t.refill : 0;
    t.committed = ((q.committed | commit) & ~(t.store_response | t.allocation)) |
                  (t.store_response & q.bypass);

    out.free_any_d = t.valid != AllSlots;
    out.pf_alloc_ok_d = prefetch_room(t.valid, t.prefetch);
    out.ml_vld_d = t.valid & ~t.bypass;
    out.vh_d = victim_holders(t.valid, t.bypass, t.victim_dirty, t.committed,
                              t.refill_valid | t.victim_done);
    const unsigned demand = t.valid & ~t.prefetch;
    unsigned masters = (demand & t.allocation) ? 1u << in.a_master : 0;
    for (unsigned p = demand & ~t.allocation; p; p &= p - 1) {
      masters |= 1u << master(q, index(p));
    }
    out.has_master_d = masters;
    // <<< END OF YOUR PHASE 3 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_next(const In& in, const Q& q, const Tmp& t, D& d) {
    // >>> YOUR NEXT STATE: d == q on entry; write only the registers that change (arrays: d.a.at(i) = v); read q, not d
    // Payload flops are not reset; an enabled write still takes effect on reset.
    if (t.allocation) {
      const int slot = index(t.allocation);
      auto& req = d.request.at(slot);
      req.addr = in.a_addr;
      req.way = in.a_way;
      req.size = in.a_size;
      auto& pair = d.addresses.at(slot / 2);
      const uint32_t line = line_of(in.a_addr);
      set_addr(pair.miss_line, slot, line);
      set_addr(pair.hazard_line, slot, in.a_bypass ? in.a_addr : line);
      set_addr(pair.victim, slot, in.a_vaddr);
      d.victim_data.at(slot) = in.a_vdata;
      const uint64_t new_id = in.a_is_pf ? 0 : in.a_id;
      const uint32_t new_master = in.a_master;
      d.ids = (q.ids & ~(15ull << (4 * slot))) | (new_id << (4 * slot));
      d.masters = (q.masters & ~(3u << (2 * slot))) | (new_master << (2 * slot));
      d.is_write = (q.is_write & ~t.allocation) | (in.a_is_write ? t.allocation : 0);
      d.bypass = t.bypass;
    }
    for (unsigned p = t.victim_update; p; p &= p - 1) {
      const int slot = index(p);
      set_addr(d.addresses.at(slot / 2).victim, slot, in.lk_line);
      d.victim_data.at(slot) = in.vu_data;
    }
    if (t.store_response) d.refill_data.at(in.mrr_id) = in.mrr_data;

    d.valid = in.rst_n ? t.valid : 0;
    d.prefetch = in.rst_n ? t.prefetch : 0;
    const unsigned issued = (q.issued & ~t.allocation) | (in.mrd_ready ? t.issue : 0);
    d.issued = in.rst_n ? issued : 0;
    d.refill_valid = in.rst_n ? t.refill_valid : 0;
    d.committed = in.rst_n ? t.committed : 0;
    d.victim_dirty = in.rst_n ? t.victim_dirty : 0;
    d.victim_done = in.rst_n ? t.victim_done : 0;
    // <<< END OF YOUR NEXT STATE
  }
  // one cycle as the composed tile runs it (the unit check uses this): in/out/q/d/t are the members below
  In in; Out out; Q q, d; Tmp t;
  void cycle() {
    t = Tmp{}; ph_state(q, t, out);
    ph_0(in, q, t, out);
    ph_1(in, q, t, out);
    ph_2(in, q, t, out);
    ph_3(in, q, t, out);
    { llmcpp::DArrSync s_; d = q; }
    ph_next(in, q, t, d);
  }
  void seq() { llmcpp::DArrSync s_; q = d; }
  // >>> OPTIONAL care rule: payload outputs compared only while their valid is set (never valids/readies/control)
  // static void care(const Out& ref, Care& c) { if (!ref.x_valid) c.x_bits_y = false; }
  // <<< END OF OPTIONAL care rule
};
static_assert(std::is_same_v<axi_llc_mshr::In, axi_llc_mshr_In> && std::is_same_v<axi_llc_mshr::Out, axi_llc_mshr_Out> && axi_llc_mshr::kFrameV3, "axi_llc_mshr: the generated frame was changed");
