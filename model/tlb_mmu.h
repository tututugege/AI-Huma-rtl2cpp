// tlb_mmu model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module tlb_mmu, cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/tlb_mmu_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/tlb_mmu_ports.h"
#include "gen/tlb_mmu_views.h"   // named views of the packed ports (tools/port_views.py)
struct tlb_mmu {
  using In = tlb_mmu_In; using Out = tlb_mmu_Out; using Care = tlb_mmu_Care; using Out_S = tlb_mmu_Out_S;
  using In_0 = tlb_mmu_In_0; using Out_0 = tlb_mmu_Out_0;
  using In_1 = tlb_mmu_In_1; using Out_1 = tlb_mmu_Out_1;
  static constexpr bool kFrameV3 = true;
  struct Q {
      // >>> YOUR REGISTERS: small registers as plain fields (default 0); every array as llmcpp::DArr<Elem, N> (read q.a[i], write d.a.at(i) = v)
    struct Walk {
      uint64_t satp{};
      uint32_t vpn{};
      uint8_t privilege{};
      bool active{}, sent{}, store{}, sum{}, mxr{};
    } walk;

    struct Entry {
      uint32_t vpn{}, vpn_mask{}, ppn{};
      uint16_t asid{};
      uint8_t level{}, perm{};
    };
    llmcpp::DArr<Entry, tlb_mmu_v::DTLB_ENTRIES> entries;
    uint64_t valid{};
    unsigned replacement{};
    uint32_t prefetch_vpn{};
    bool prefetch_valid{};
      // <<< END OF YOUR REGISTERS
  };
  using D = Q;
  struct Tmp {
      // >>> YOUR PER-CYCLE VALUES: reset every cycle before ph_state; written by a phase, read by later phases / ph_next
    Q::Walk walk;
    Q::Entry refill;
    bool fence{}, flush{}, prefetch_drop{}, refill_valid{};
      // <<< END OF YOUR PER-CYCLE VALUES
  };
    // >>> YOUR HELPERS: static functions shared by the phases
  static constexpr uint32_t kVpnMask = (1u << tlb_mmu_v::VPN_W) - 1;
  static constexpr uint32_t kWordMask = (1u << 29) - 1;
  static constexpr unsigned kPageOffset = 12;
  static constexpr unsigned kVpnPart = 9;
  static constexpr uint32_t kPageMask = (1u << kPageOffset) - 1;

  static inline uint16_t satp_asid(uint64_t satp) { return satp >> 44; }

  static inline bool permission_ok(unsigned perm, bool store, unsigned privilege, bool sum, bool mxr) {
    // The PTW has already handled PTE validity; the DTLB checks access and privilege.
    constexpr unsigned read = 1u << 1, write = 1u << 2, execute = 1u << 3;
    constexpr unsigned user = 1u << 4, accessed = 1u << 6, dirty = 1u << 7;
    if (store ? ((perm & (write | dirty)) != (write | dirty))
              : !(perm & (read | (mxr ? execute : 0)))) return false;
    if (privilege == 0 && !(perm & user)) return false;
    if (privilege == 1 && (perm & user) && !sum) return false;
    return perm & accessed;
  }

  static inline bool matches(const Q::Entry& entry, uint32_t vpn, uint16_t asid) {
    return !((entry.vpn ^ vpn) & entry.vpn_mask) &&
           ((entry.perm & (1u << tlb_mmu_v::PERM_G)) || entry.asid == asid);
  }

  static inline const Q::Entry* lookup(const Q& q, uint32_t vpn, uint16_t asid) {
    for (uint64_t pending = q.valid; pending; pending &= pending - 1) {
      const auto& entry = q.entries[__builtin_ctzll(pending)];
      if (matches(entry, vpn, asid)) return &entry;
    }
    return nullptr;
  }

  static inline void write_addresses(Out_1& out, unsigned lane, uint32_t address,
                                     uint32_t word, uint32_t word_mask) {
    tlb_mmu_v::resp_paddr_set(out.resp_paddr, lane, address);
    tlb_mmu_v::resp_paddr_p1_set(out.resp_paddr_p1, lane, (word + 1) & word_mask);
    tlb_mmu_v::resp_paddr_m1_set(out.resp_paddr_m1, lane, (word - 1) & word_mask);
  }

  static inline void write_translated(Out_1& out, unsigned lane, uint32_t va, const Q::Entry* entry) {
    if (!entry) {
      // An unmatched lookup supplies an all-zero translation, including both adjacent PPNs.
      const uint32_t offset = va & kPageMask;
      write_addresses(out, lane, offset, offset >> 3, kPageMask >> 3);
      return;
    }
    const unsigned level = entry->level;
    const uint32_t mask = (1u << (kPageOffset + kVpnPart * (level == 3 ? 2 : level))) - 1;
    const uint32_t base = entry->ppn << kPageOffset;
    const uint32_t address = (base & ~mask) | (va & mask);
    // Levels 0–2 are contiguous across the page edge. The RTL's level-3 adjacent mux
    // defaults to 4 KiB, while its main address still preserves 30 virtual bits.
    const uint32_t adjacent_base = level == 3 ? base | (va & kPageMask) : address;
    write_addresses(out, lane, address, adjacent_base >> 3, kWordMask);
  }

  static inline void write_bare(const In_1& in, Out_1& out) {
    using namespace tlb_mmu_v;
    if (in.req_vaddr == llmcpp::BV<LANES * XLEN_BITS>{}) {
      // Idle AGUs commonly all drive zero. Their adjacent addresses still wrap.
      for (unsigned lane = 0; lane < LANES; ++lane) {
        resp_paddr_p1_set(out.resp_paddr_p1, lane, 1);
        resp_paddr_m1_set(out.resp_paddr_m1, lane, kWordMask);
      }
      return;
    }
    for (unsigned lane = 0; lane < LANES; ++lane) {
      const uint64_t va = req_vaddr(in.req_vaddr, lane);
      const uint32_t address = (va >> 32) ? 0x7fff'ffffu : va;
      write_addresses(out, lane, address, address >> 3, kWordMask);
    }
  }
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 0 outputs:
    //   (none)
    // <<< END OF YOUR STATE OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_0(const In_0& in, const Q& q, Tmp& t, Out_0& out) {
    // >>> YOUR PHASE 0 OUTPUTS: write exactly these 1 outputs:
    //   ptw_walk_flush
    //   inputs that become readable at this phase (6):
    //     csr_status_privilege csr_status_satp dec_bcast_mispred rob_bcast_fence rob_bcast_flush rst_n
    t.fence = in.rob_bcast_fence;
    t.flush = t.fence || in.rob_bcast_flush || in.dec_bcast_mispred;
    out.ptw_walk_flush = t.flush;
    // <<< END OF YOUR PHASE 0 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_1(const In_1& in, const Q& q, Tmp& t, Out_1& out) {
    // >>> YOUR PHASE 1 OUTPUTS: write exactly these 11 outputs:
    //   ptw_walk_req_root_ppn ptw_walk_req_valid ptw_walk_req_vpn ptw_walk_resp_consumed resp_paddr resp_paddr_m1
    //   resp_paddr_p1 resp_result resp_valid walk_next_v walk_next_vpn
    //   inputs that become readable at this phase (15):
    //     csr_status_mstatus_mpp csr_status_mstatus_mprv csr_status_mstatus_mxr csr_status_mstatus_sum
    //     ptw_walk_req_ready ptw_walk_resp_fault ptw_walk_resp_leaf_level ptw_walk_resp_leaf_perm
    //     ptw_walk_resp_leaf_ppn ptw_walk_resp_valid ptw_walk_resp_vpn req_entry_idx req_is_store req_vaddr
    //     req_valid
    using namespace tlb_mmu_v;
    const auto& saved = q.walk;
    const uint64_t satp = in.csr_status_satp;
    const uint8_t privilege = in.csr_status_mstatus_mprv ? in.csr_status_mstatus_mpp : in.csr_status_privilege;
    const bool bare = privilege == 3 || (satp >> 60) != 8;
    const unsigned live = t.flush ? 0 : in.req_valid;
    const bool sum = in.csr_status_mstatus_sum, mxr = in.csr_status_mstatus_mxr;
    out.resp_valid = live;
    out.resp_paddr = {};
    out.resp_paddr_p1 = {};
    out.resp_paddr_m1 = {};
    out.ptw_walk_req_valid = 0;

    const bool response = in.ptw_walk_resp_valid;
    const bool fault = in.ptw_walk_resp_fault;
    const uint32_t response_vpn = in.ptw_walk_resp_vpn;
    const unsigned perm = in.ptw_walk_resp_leaf_perm, level = in.ptw_walk_resp_leaf_level;
    const auto make_refill = [&](uint32_t vpn, uint16_t asid) {
      t.refill = {vpn, kVpnMask & (kVpnMask << (kVpnPart * level)),
                  in.ptw_walk_resp_leaf_ppn, asid, in.ptw_walk_resp_leaf_level, in.ptw_walk_resp_leaf_perm};
      t.refill_valid = true;
    };

    // A completed walk can refill without any live request, using its saved permissions.
    // Cancel consumes matching faults too; a fence leaves the PTW response unconsumed.
    const bool done = saved.active && saved.sent && response && response_vpn == saved.vpn;
    const bool usable = done && !fault && permission_ok(perm, saved.store, saved.privilege, saved.sum, saved.mxr);
    if (usable) make_refill(saved.vpn, satp_asid(saved.satp));
    t.prefetch_drop = !t.flush && done && !usable && q.prefetch_valid && saved.vpn == q.prefetch_vpn;
    bool consumed = !t.fence && (t.flush ? done : usable || t.prefetch_drop);
    if (saved.active && !consumed) t.walk = saved;

    unsigned results = 0;
    if (bare) {
      write_bare(in, out);
      for (unsigned lane = 0; lane < LANES; ++lane) {
        results = (results << 2) | ((live & (1u << lane)) ? RES_HIT : RES_MISS);
      }
    } else {
      const uint16_t asid = satp_asid(satp);
      // Only the first eligible lane services the old walk. A newly allocated walk
      // cannot consume a response until a later cycle, even if its request is sent now.
      bool service_old = t.walk.active && t.walk.satp == satp;
      for (unsigned lane = 0; lane < LANES; ++lane) {
        const uint64_t va = req_vaddr(in.req_vaddr, lane);
        const uint32_t vpn = (va >> kPageOffset) & kVpnMask;
        const Q::Entry* entry = t.refill_valid && matches(t.refill, vpn, asid) ? &t.refill : lookup(q, vpn, asid);
        unsigned result = RES_MISS;
        if (live & (1u << lane)) {
          const bool store = in.req_is_store & (1u << lane);
          const uint64_t sign_bits = va >> (VPN_W + kPageOffset - 1);
          if (sign_bits != 0 && sign_bits != (~0ull >> (VPN_W + kPageOffset - 1))) {
            result = RES_FAULT;
          } else if (entry) {
            result = permission_ok(entry->perm, store, privilege, sum, mxr) ? RES_HIT : RES_FAULT;
          } else if (!t.walk.active) {
            const bool sent = in.ptw_walk_req_ready;
            t.walk = {satp, vpn, privilege, true, sent, store, sum, mxr};
            out.ptw_walk_req_valid = t.walk.sent;
          } else if (service_old && t.walk.vpn == vpn) {
            service_old = false;
            if (!t.walk.sent) {
              t.walk.sent = in.ptw_walk_req_ready;
              out.ptw_walk_req_valid = t.walk.sent;
            } else if (response && !consumed) {
              consumed = true;
              if (response_vpn == vpn) {
                const bool hit = !fault && permission_ok(perm, store, privilege, sum, mxr);
                result = hit ? RES_HIT : RES_FAULT;
                // Even a faulting retirement returns the PTW address payload, but
                // only a successful retirement forwards the refill to later lanes.
                make_refill(vpn, asid);
                entry = &t.refill;
                t.refill_valid = hit;
                t.walk = {};
              }
            }
          }
        }
        write_translated(out, lane, va, entry);
        results = (results << 2) | result;
      }
    }
    out.resp_result = results;
    out.ptw_walk_resp_consumed = consumed;
    out.ptw_walk_req_vpn = t.walk.vpn;
    out.ptw_walk_req_root_ppn = t.walk.satp & ((1u << 22) - 1);
    if (t.flush && t.walk.active) t.walk = {};
    out.walk_next_v = t.walk.active;
    out.walk_next_vpn = t.walk.vpn;
    // <<< END OF YOUR PHASE 1 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_next(const In& in, const Q& q, const Tmp& t, D& d) {
    // >>> YOUR NEXT STATE: d == q on entry; write only the registers that change (arrays: d.a.at(i) = v); read q, not d
    if (!in.rst_n || t.fence) {
      d.valid = 0;
      d.replacement = 0;
    } else if (t.refill_valid) {
      d.entries.at(q.replacement) = t.refill;
      d.valid = q.valid | (1ull << q.replacement);
      d.replacement = (q.replacement + 1) & (tlb_mmu_v::DTLB_ENTRIES - 1);
    }
    if (!in.rst_n) {
      d.walk = {};
      d.prefetch_valid = false;
      d.prefetch_vpn = 0;
    } else {
      if (q.walk.active || t.walk.active) d.walk = t.walk;
      if (in.pf_page_set) {
        d.prefetch_valid = true;
        d.prefetch_vpn = in.pf_page_vpn;
      } else if (t.prefetch_drop) {
        d.prefetch_valid = false;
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
static_assert(std::is_same_v<tlb_mmu::In, tlb_mmu_In> && std::is_same_v<tlb_mmu::Out, tlb_mmu_Out> && tlb_mmu::kFrameV3, "tlb_mmu: the generated frame was changed");
