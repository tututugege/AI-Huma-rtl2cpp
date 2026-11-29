// icache_itlb model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module icache_itlb, cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/icache_itlb_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/icache_itlb_ports.h"
#include "gen/icache_itlb_views.h"   // named views of the packed ports (tools/port_views.py)
struct icache_itlb {
  using In = icache_itlb_In; using Out = icache_itlb_Out; using Care = icache_itlb_Care; using Out_S = icache_itlb_Out_S;
  using In_0 = icache_itlb_In_0; using Out_0 = icache_itlb_Out_0;
  using In_1 = icache_itlb_In_1; using Out_1 = icache_itlb_Out_1;
  static constexpr bool kFrameV3 = true;
  struct Q {
      // >>> YOUR REGISTERS: small registers as plain fields (default 0); every array as llmcpp::DArr<Elem, N> (read q.a[i], write d.a.at(i) = v)
    struct Entry {
      uint32_t vpn{};
      uint32_t ppn{};
      uint16_t asid{};
      uint8_t level{};
      uint8_t perm{};
    };
    struct Walk {
      uint64_t satp{};
      uint32_t vpn{};
      uint8_t privilege{};
      bool active{};
      bool sent{};
    };

    // Fully associative table, with round-robin refill and lowest-slot match priority.
    uint64_t valid{};
    unsigned replacement{};
    llmcpp::DArr<Entry, icache_itlb_v::ENTRIES> entries;
    Walk walk{};
      // <<< END OF YOUR REGISTERS
  };
  using D = Q;
  struct Tmp {
      // >>> YOUR PER-CYCLE VALUES: reset every cycle before ph_state; written by a phase, read by later phases / ph_next
    Q::Walk walk_end{};
    Q::Entry refill{};
    uint16_t asid{};
    bool bare{};
    bool flush{};
    bool early_consume{};
    bool refill_valid{};
    bool walk_changed{};
      // <<< END OF YOUR PER-CYCLE VALUES
  };
    // >>> YOUR HELPERS: static functions shared by the phases
  static constexpr unsigned PageOffsetBits = 12;
  static constexpr unsigned VpnPartBits = 9;
  static constexpr uint32_t VpnMask = (1u << icache_itlb_v::VPN_W) - 1;
  static constexpr uint32_t RootPpnMask = (1u << 22) - 1;
  static constexpr uint32_t OutOfRangePaddr = 0x7fff'ffff;
  static constexpr unsigned Sv39Mode = 8;
  static constexpr unsigned Machine = 3, Supervisor = 1, User = 0;
  static constexpr unsigned PermExecute = 1u << 3;
  static constexpr unsigned PermUser = 1u << 4;
  static constexpr unsigned PermAccessed = 1u << 6;
  static constexpr unsigned PermGlobal = 1u << icache_itlb_v::PERM_G;

  static uint16_t satp_asid(uint64_t satp) {
    return (satp >> 44) & ((1u << icache_itlb_v::ASID_W) - 1);
  }

  static uint32_t vpn_of(uint64_t va) {
    return (va >> PageOffsetBits) & VpnMask;
  }

  static bool canonical(uint64_t va) {
    constexpr unsigned SignBit = PageOffsetBits + icache_itlb_v::VPN_W - 1;
    const auto upper = va >> SignBit;
    return upper == 0 || upper == (~0ull >> SignBit);
  }

  static uint32_t identity_paddr(uint64_t va) {
    return (va >> 32) ? OutOfRangePaddr : va;
  }

  static bool fetch_permitted(uint8_t perm, uint8_t privilege) {
    // Fetch ignores SUM, MXR and MPRV. S-mode cannot execute a U-mode page.
    constexpr unsigned required = PermExecute | PermAccessed;
    const bool user_page = perm & PermUser;
    return (perm & required) == required &&
           (privilege != User || user_page) && (privilege != Supervisor || !user_page);
  }

  static bool matches(const Q::Entry& e, uint32_t vpn, uint16_t asid) {
    return ((e.vpn ^ vpn) >> (VpnPartBits * e.level)) == 0 &&
           (e.asid == asid || (e.perm & PermGlobal));
  }

  static const Q::Entry* lookup(const Q& q, uint32_t vpn, uint16_t asid) {
    for (uint64_t slots = q.valid; slots; slots &= slots - 1) {
      const auto& entry = q.entries[__builtin_ctzll(slots)];
      if (matches(entry, vpn, asid)) return &entry;
    }
    return nullptr;
  }

  static uint32_t translated_paddr(uint64_t va, const Q::Entry& e) {
    // Superpages take the low address bits from the VA. The RTL caps that
    // slice at 30 bits, even for the reserved (3) leaf-level encoding.
    const unsigned offset_bits = e.level >= 2 ? icache_itlb_v::VLOW_W
                                              : PageOffsetBits + VpnPartBits * e.level;
    const uint32_t offset_mask = (1u << offset_bits) - 1;
    return ((e.ppn << PageOffsetBits) & ~offset_mask) | (va & offset_mask);
  }

  static Q::Entry refill_entry(const In_0& in, uint32_t vpn, uint16_t asid) {
    return {vpn, in.ptw_resp_leaf_ppn, asid, in.ptw_resp_leaf_level, in.ptw_resp_leaf_perm};
  }
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 0 outputs:
    //   (none)
    // <<< END OF YOUR STATE OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_0(const In_0& in, const Q& q, Tmp& t, Out_0& out) {
    // >>> YOUR PHASE 0 OUTPUTS: write exactly these 1 outputs:
    //   ptw_flush
    //   inputs that become readable at this phase (18):
    //     csr_mpp csr_mprv csr_mxr csr_privilege csr_satp csr_sum itlb_flush mmu_req_vtag peek_fdip_vaddr
    //     ptw_req_ready ptw_resp_fault ptw_resp_leaf_level ptw_resp_leaf_perm ptw_resp_leaf_ppn ptw_resp_valid
    //     ptw_resp_vpn refetch rst_n
    t.flush = in.itlb_flush || in.refetch;
    out.ptw_flush = t.flush;
    t.bare = in.csr_privilege == Machine || (in.csr_satp >> 60) != Sv39Mode;
    t.asid = satp_asid(in.csr_satp);

    // A cancel can salvage a completed walk using the permissions captured
    // at issue. A fence takes precedence and consumes no response.
    const auto& walk = q.walk;
    if (in.refetch && !in.itlb_flush && walk.active && walk.sent &&
        in.ptw_resp_valid && in.ptw_resp_vpn == walk.vpn) {
      t.early_consume = true;
      if (!in.ptw_resp_fault && fetch_permitted(in.ptw_resp_leaf_perm, walk.privilege)) {
        t.refill_valid = true;
        t.refill = refill_entry(in, walk.vpn, satp_asid(walk.satp));
      }
    }
    // <<< END OF YOUR PHASE 0 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_1(const In_1& in, const Q& q, Tmp& t, Out_1& out) {
    // >>> YOUR PHASE 1 OUTPUTS: write exactly these 9 outputs:
    //   page_fault peek_fdip_ok peek_fdip_paddr ppn ppn_valid ptw_req_root_ppn ptw_req_valid ptw_req_vpn
    //   ptw_resp_consumed
    //   inputs that become readable at this phase (1):
    //     mmu_req_valid
    out.ppn_valid = 0;
    out.page_fault = 0;
    out.ppn = 0;
    out.ptw_req_valid = 0;
    out.ptw_resp_consumed = t.early_consume;

    // Fetch demand port: bypass, cached translation, or advance the single walk.
    const uint64_t va = in.mmu_req_vtag << PageOffsetBits;
    const uint32_t vpn = vpn_of(va);
    const auto privilege = in.csr_privilege;
    const Q::Entry* demand_entry = nullptr;
    bool demand_searched = false;
    if (in.mmu_req_valid && !t.flush) {
      if (t.bare) {
        out.ppn_valid = 1;
        out.ppn = identity_paddr(va) >> PageOffsetBits;
      } else if (!canonical(va)) {
        out.ppn_valid = 1;
        out.page_fault = 1;
      } else {
        demand_entry = lookup(q, vpn, t.asid);
        demand_searched = true;
        const auto& walk = q.walk;
        if (demand_entry) {
          out.ppn_valid = 1;
          out.page_fault = !fetch_permitted(demand_entry->perm, privilege);
          if (!out.page_fault) out.ppn = translated_paddr(va, *demand_entry) >> PageOffsetBits;
        } else if (!walk.active) {
          out.ptw_req_valid = in.ptw_req_ready;
          t.walk_end = {in.csr_satp, vpn, privilege, true, in.ptw_req_ready != 0};
          t.walk_changed = true;
        } else if (walk.vpn == vpn && walk.satp == in.csr_satp) {
          if (!walk.sent && in.ptw_req_ready) {
            out.ptw_req_valid = 1;
            t.walk_end = walk;
            t.walk_end.sent = true;
            t.walk_changed = true;
          } else if (walk.sent && in.ptw_resp_valid) {
            // Consume even a response for a different VPN, but only a match
            // retires this walk. Normal retirement uses the live privilege.
            out.ptw_resp_consumed = 1;
            if (in.ptw_resp_vpn == walk.vpn) {
              t.walk_changed = true;
              out.ppn_valid = 1;
              out.page_fault = in.ptw_resp_fault || !fetch_permitted(in.ptw_resp_leaf_perm, privilege);
              if (!out.page_fault) {
                t.refill_valid = true;
                t.refill = refill_entry(in, vpn, t.asid);
                out.ppn = translated_paddr(va, t.refill) >> PageOffsetBits;
              }
            }
          }
        }
      }
    }

    // Payload follows the combinational walk even when request valid is low.
    // Flush discards that walk at the edge, not at the payload outputs.
    const auto& payload_walk = (t.early_consume || t.walk_changed) ? t.walk_end : q.walk;
    out.ptw_req_vpn = payload_walk.vpn;
    out.ptw_req_root_ppn = payload_walk.satp & RootPpnMask;

    // FDIP peek does not advance a walk. It can see this cycle's refill and
    // even a table entry being invalidated by a fence at the upcoming edge.
    out.peek_fdip_ok = 0;
    out.peek_fdip_paddr = 0;
    const uint64_t peek_va = in.peek_fdip_vaddr;
    if (t.bare) {
      out.peek_fdip_ok = 1;
      out.peek_fdip_paddr = identity_paddr(peek_va);
    } else if (canonical(peek_va)) {
      const uint32_t peek_vpn = vpn_of(peek_va);
      const Q::Entry* entry;
      if (t.refill_valid && matches(t.refill, peek_vpn, t.asid)) entry = &t.refill;
      else if (demand_searched && peek_vpn == vpn) entry = demand_entry;
      else entry = lookup(q, peek_vpn, t.asid);
      if (entry && fetch_permitted(entry->perm, privilege)) {
        out.peek_fdip_ok = 1;
        out.peek_fdip_paddr = translated_paddr(peek_va, *entry);
      }
    }
    // <<< END OF YOUR PHASE 1 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_next(const In& in, const Q& q, const Tmp& t, D& d) {
    // >>> YOUR NEXT STATE: d == q on entry; write only the registers that change (arrays: d.a.at(i) = v); read q, not d
    if (!in.rst_n || t.flush) d.walk = {};
    else if (t.walk_changed) d.walk = t.walk_end;

    // A refill never survives a fence. Reset clears the valid mask, not
    // the payload RAM, whose write enable is independent of reset.
    if (t.refill_valid) d.entries.at(q.replacement) = t.refill;
    if (!in.rst_n || in.itlb_flush) {
      d.valid = 0;
      d.replacement = 0;
    } else if (t.refill_valid) {
      d.valid = q.valid | (1ull << q.replacement);
      d.replacement = (q.replacement + 1) & (icache_itlb_v::ENTRIES - 1);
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
static_assert(std::is_same_v<icache_itlb::In, icache_itlb_In> && std::is_same_v<icache_itlb::Out, icache_itlb_Out> && icache_itlb::kFrameV3, "icache_itlb: the generated frame was changed");
