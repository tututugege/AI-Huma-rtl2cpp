// lp_l1 model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module lp_l1, cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/lp_l1_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/lp_l1_ports.h"
#include "gen/lp_l1_views.h"   // named views of the packed ports (tools/port_views.py)
struct lp_l1 {
  using In = lp_l1_In; using Out = lp_l1_Out; using Care = lp_l1_Care; using Out_S = lp_l1_Out_S;
  using In_0 = lp_l1_In_0; using Out_0 = lp_l1_Out_0;
  using In_1 = lp_l1_In_1; using Out_1 = lp_l1_Out_1;
  static constexpr bool kFrameV3 = true;
  struct Q {
      // >>> YOUR REGISTERS: small registers as plain fields (default 0); every array as llmcpp::DArr<Elem, N> (read q.a[i], write d.a.at(i) = v)
      // <<< END OF YOUR REGISTERS
  };
  using D = Q;
  struct Tmp {
      // >>> YOUR PER-CYCLE VALUES: reset every cycle before ph_state; written by a phase, read by later phases / ph_next
    uint32_t load_paddr[lp_l1_v::NLD]{};
    uint32_t prefetch_vpn[lp_l1_v::NLD]{};
    uint8_t load_port[lp_l1_v::NLD]{}, load_tag[lp_l1_v::NLD]{};
    uint8_t store_port[lp_l1_v::NST]{}, store_tag[lp_l1_v::NST]{};
    uint8_t load_translate{}, load_cached{}, load_mmio{}, store_valid{}, prefetch_ports{};
      // <<< END OF YOUR PER-CYCLE VALUES
  };
    // >>> YOUR HELPERS: static functions shared by the phases
    static constexpr unsigned load_mask = (1u << lp_l1_v::NLD) - 1;
    static constexpr unsigned store_mask = (1u << lp_l1_v::NST) - 1;
    static constexpr unsigned store_ports = ((1u << lp_l1_v::NPH) - 1) & ~((1u << lp_l1_v::NL) - 1);

    static constexpr unsigned store_phys(unsigned slot) {
      using namespace lp_l1_v;
      return slot < NS ? NLD + slot : NLD - 1 - (slot - NS);
    }

    static unsigned take_first(unsigned& mask) {
      const unsigned first = __builtin_ctz(mask);
      mask &= mask - 1;
      return first;
    }

    static bool is_mmio(uint32_t addr) {
      // Cacheable windows from ttg_cfg_pkg: on-chip RAM and DDR.
      return addr < 0x80000000u && (addr < 0x40000000u || addr >= 0x50000000u);
    }

    template<class Source>
    static void write_load_fields(lp_l1_v::lp_l1in_t_w slot, const Source& src,
                                  unsigned tag, uint64_t va) {
      slot.v(1);
      slot.ldq(tag);
      slot.vaddr(va);
      slot.func3(src.func3());
      slot.snap_idx(src.snap_idx());
      slot.snap_flag(src.snap_flag());
      slot.rob_idx(src.rob_idx());
      slot.rob_flag(src.rob_flag());
    }

    static void write_translation(lp_l1_v::lp_tl_t_w dst, uint32_t pa, bool mmio,
                                  bool hit, bool fault) {
      dst.hit(hit);
      dst.pf(fault);
      dst.paddr(pa);
      dst.mmio(mmio);
    }
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 0 outputs:
    //   (none)
    // <<< END OF YOUR STATE OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_0(const In_0& in, const Q& q, Tmp& t, Out_0& out) {
    // >>> YOUR PHASE 0 OUTPUTS: write exactly these 12 outputs:
    //   l1 mmu_req_idx mmu_req_st mmu_req_vaddr mmu_req_valid pf_xans_llc pf_xq_pop rp_cons s1_replay s1_stq s1_v
    //   srp_cons
    //   inputs that become readable at this phase (18):
    //     ag ag_acc ag_epoch ag_pc8 ag_wait_b pf_xq_llc pf_xq_v pf_xq_va rp_f rp_ldq rp_pipe rp_v sa sa_acc srp_ok
    //     srp_stq srp_v srp_vaddr
    using namespace lp_l1_v;
    out.l1 = {};
    out.mmu_req_vaddr = {};
    out.mmu_req_idx = 0;
    out.mmu_req_st = 0;
    out.mmu_req_valid = in.ag_acc;
    out.rp_cons = 0;
    out.s1_replay = 0;
    out.s1_stq = 0;
    out.pf_xans_llc = 0;
    out.pf_xq_pop = 0;

    const uint64_t epochs = in.ag_epoch, pc8s = in.ag_pc8, replay_tags = in.rp_ldq;
    const auto request = [&](unsigned port, unsigned tag, uint64_t va, bool store) {
      mmu_req_vaddr_set(out.mmu_req_vaddr, port, va);
      const unsigned shift = LQW * (NPH - 1 - port);
      constexpr unsigned tag_mask = (1u << LQW) - 1;
      out.mmu_req_idx = (out.mmu_req_idx & ~(tag_mask << shift)) | (tag << shift);
      const unsigned bit = 1u << port;
      out.mmu_req_st = (out.mmu_req_st & ~bit) | (store ? bit : 0);
    };

    // Occupancy selects request payloads; acceptance only sets the request-valid bits.
    unsigned load_occ = 0, store_occ = 0, occupied_ports = 0;
    for (unsigned k = 0; k < NST; ++k) {
      const auto src = sa(in.sa, k);
      const unsigned port = store_phys(k);
      if (src.occ()) {
        store_occ |= 1u << k;
        occupied_ports |= 1u << port;
        request(port, src.stq(), src.vaddr(), true);
      }
      if (in.sa_acc & (1u << k)) out.mmu_req_valid |= 1u << port;
    }
    for (unsigned k = 0; k < NLD; ++k) {
      const auto src = ag(in.ag, k);
      const unsigned bit = 1u << k;
      const bool occupied = src.occ();
      const bool accepted = in.ag_acc & bit;
      if (!occupied && !accepted) continue;
      const unsigned tag = src.ldq();
      const uint64_t va = src.vaddr();
      if (occupied) {
        load_occ |= bit;
        request(k, tag, va, false); // New loads have priority over new stores on a shared port.
      }
      if (accepted) {
        const auto slot = l1_w(out.l1, k);
        write_load_fields(slot, src, tag, va);
        slot.need_tlb(1);
        slot.lrsc(src.lr());
        slot.epoch(ag_epoch(epochs, k));
        slot.wait_b((in.ag_wait_b >> k) & 1);
        slot.dest(src.dest());
        slot.pc8(ag_pc8(pc8s, k));
        t.load_port[k] = k;
        t.load_tag[k] = tag;
        t.load_translate |= bit;
      }
    }

    // Replay priority is register order. Slot availability and port availability are independent.
    unsigned free_slots = load_mask & ~load_occ;
    unsigned free_ports = load_mask & ~(occupied_ports | load_occ);
    for (unsigned pending = in.rp_v; pending && free_slots;) {
      const unsigned r = take_first(pending);
      const unsigned replay_bit = 1u << r;
      if (!(in.rp_pipe & replay_bit)) {
        out.rp_cons |= replay_bit; // Stale replay is consumed without taking a slot.
        continue;
      }
      const auto src = rp_f(in.rp_f, r);
      const bool translate = !src.pa_v();
      if (translate && !free_ports) continue;
      out.rp_cons |= replay_bit;
      const unsigned k = take_first(free_slots);
      const unsigned port = translate ? take_first(free_ports) : 0;
      const unsigned tag = rp_ldq(replay_tags, r);
      const uint64_t va = src.vaddr();
      if (translate) {
        request(port, tag, va, false);
        out.mmu_req_valid |= 1u << port;
      }

      const unsigned bit = 1u << k;
      const auto slot = l1_w(out.l1, k);
      write_load_fields(slot, src, tag, va);
      slot.replay(1);
      slot.need_tlb(translate);
      slot.pa_v(!translate);
      const uint32_t pa = src.paddr();
      const bool mmio = src.mmio();
      slot.paddr_reg(pa);
      slot.mmio_reg(mmio);
      slot.lrsc(src.lrsc());
      slot.epoch(src.epoch());
      slot.second(src.second());
      slot.wait_b(src.wait_b());
      slot.dest(src.dest_preg());
      slot.no_l1_spec(src.no_l1_spec());
      slot.pc8(0);
      t.load_port[k] = port;
      t.load_tag[k] = tag;
      t.load_paddr[k] = pa;
      t.load_mmio |= mmio << k;
      t.load_cached |= (!translate) << k;
      t.load_translate = (t.load_translate & ~bit) | (translate ? bit : 0);
    }

    // Store replay can use a shared port left by load replays or a store-only port.
    const unsigned free_stores = store_mask & ~store_occ;
    const unsigned free_store_ports = store_ports & ~(occupied_ports | (load_mask & ~free_ports));
    out.srp_cons = in.srp_v && free_stores && free_store_ports;
    if (out.srp_cons) {
      const unsigned port = __builtin_ctz(free_store_ports);
      const unsigned tag = in.srp_stq;
      // The replay drives payload even when srp_ok keeps the request invalid.
      request(port, tag, in.srp_vaddr, true);
      if (in.srp_ok) {
        const unsigned k = __builtin_ctz(free_stores);
        out.s1_replay = 1u << k;
        t.store_port[k] = port;
        t.store_tag[k] = tag;
        out.s1_stq |= tag << (SQW * (NST - 1 - k));
        out.mmu_req_valid |= 1u << port;
        free_ports &= ~(1u << port);
      }
    }
    out.s1_v = in.sa_acc | out.s1_replay;
    t.store_valid = out.s1_v;
    for (unsigned fresh = in.sa_acc & ~out.s1_replay; fresh;) {
      const unsigned k = take_first(fresh);
      const unsigned tag = sa(in.sa, k).stq();
      t.store_tag[k] = tag;
      t.store_port[k] = store_phys(k);
      out.s1_stq |= tag << (SQW * (NST - 1 - k));
    }

    // Prefetches drain a contiguous queue prefix and override payloads on their ports.
    constexpr uint64_t va_sign = 1ull << 38;
    for (unsigned j = 0; free_ports && (in.pf_xq_v & (1u << j)); ++j) {
      const unsigned port = take_first(free_ports);
      const unsigned bit = 1u << port;
      const uint64_t va = pf_xq_va(in.pf_xq_va, j);
      request(port, 0, (va ^ va_sign) - va_sign, false);
      out.mmu_req_valid |= bit;
      out.pf_xans_llc |= ((in.pf_xq_llc >> j) & 1) << port;
      ++out.pf_xq_pop;
      t.prefetch_ports |= bit;
      t.prefetch_vpn[port] = va >> 12;
    }
    // <<< END OF YOUR PHASE 0 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_1(const In_1& in, const Q& q, Tmp& t, Out_1& out) {
    // >>> YOUR PHASE 1 OUTPUTS: write exactly these 16 outputs:
    //   dtlb_pf_page_set dtlb_pf_page_vpn l_hit l_mmio l_paddr l_paddr_m1 l_paddr_p1 l_tlb pf_any pf_xans_line
    //   pf_xans_v tl_l tl_s tl_s_m1 tl_s_miss tl_s_p1
    //   inputs that become readable at this phase (8):
    //     dtlb_walk_next_v dtlb_walk_next_vpn mmu_entry mmu_paddr mmu_paddr_m1 mmu_paddr_p1 mmu_result mmu_valid
    using namespace lp_l1_v;
    out.tl_l = {};
    out.l_tlb = 0;
    out.l_hit = 0;
    out.l_mmio = 0;
    out.l_paddr = out.l_paddr_m1 = out.l_paddr_p1 = 0;
    out.tl_s = out.tl_s_m1 = out.tl_s_p1 = 0;
    out.tl_s_miss = 0;
    out.pf_any = 0;

    const uint64_t results = in.mmu_result;

    if (!(t.load_translate | t.load_cached | t.store_valid)) {
      // With no active slots, all raw translation payloads come from port zero.
      const uint32_t pa = mmu_paddr(in.mmu_paddr, 0);
      const bool mmio = is_mmio(pa);
      const auto m1 = mmu_paddr_m1(in.mmu_paddr_m1, 0);
      const auto p1 = mmu_paddr_p1(in.mmu_paddr_p1, 0);
      out.l_hit = load_mask;
      constexpr uint32_t word_mask = (1u << 29) - 1;
      for (unsigned k = 0; k < NLD; ++k) {
        write_translation(tl_l_w(out.tl_l, k), pa, mmio, false, false);
        l_paddr_m1_set(out.l_paddr_m1, k, word_mask);
        l_paddr_p1_set(out.l_paddr_p1, k, 1);
      }
      for (unsigned k = 0; k < NST; ++k) {
        write_translation(tl_s_w(out.tl_s, k), pa, mmio, false, false);
        tl_s_m1_set(out.tl_s_m1, k, m1);
        tl_s_p1_set(out.tl_s_p1, k, p1);
      }
    } else {
      // Slots with no request still tap port zero for their raw translation payloads.
      const uint64_t entries = in.mmu_entry;
      const auto matches = [&](unsigned port, unsigned tag) {
        return (in.mmu_valid & (1u << port)) && mmu_entry(entries, port) == tag;
      };
      for (unsigned k = 0; k < NLD; ++k) {
        const unsigned port = t.load_port[k];
        const uint32_t pa = mmu_paddr(in.mmu_paddr, port);
        const bool mmio = is_mmio(pa);
        const unsigned packed_slot = NLD - 1 - k;
        bool hit = false, fault = false;
        if (t.load_translate & (1u << k)) {
          const auto result = mmu_result(results, port);
          const bool match = matches(port, t.load_tag[k]);
          hit = match && result == RES_HIT;
          fault = match && result == RES_FAULT;
          out.l_hit |= hit << packed_slot;
          const unsigned tlb = hit ? PL12_TLB_HIT : fault ? PL12_TLB_PF : PL12_TLB_MISS;
          out.l_tlb |= tlb << (2 * packed_slot);
          l_paddr_set(out.l_paddr, k, pa);
          l_paddr_m1_set(out.l_paddr_m1, k, mmu_paddr_m1(in.mmu_paddr_m1, port));
          l_paddr_p1_set(out.l_paddr_p1, k, mmu_paddr_p1(in.mmu_paddr_p1, port));
          out.l_mmio |= (hit && mmio) << packed_slot;
        } else {
          const uint32_t saved = t.load_paddr[k];
          out.l_hit |= 1u << packed_slot;
          l_paddr_set(out.l_paddr, k, saved);
          l_paddr_m1_set(out.l_paddr_m1, k, (saved >> 3) - 1u);
          l_paddr_p1_set(out.l_paddr_p1, k, (saved >> 3) + 1u);
          out.l_mmio |= ((t.load_mmio >> k) & 1) << packed_slot;
        }
        write_translation(tl_l_w(out.tl_l, k), pa, mmio, hit, fault);
        out.pf_any |= fault;
      }
      for (unsigned k = 0; k < NST; ++k) {
        const unsigned port = t.store_port[k];
        const uint32_t pa = mmu_paddr(in.mmu_paddr, port);
        const bool valid = t.store_valid & (1u << k);
        const bool match = valid && matches(port, t.store_tag[k]);
        const auto result = mmu_result(results, port);
        const bool hit = match && result == RES_HIT;
        const bool fault = match && result == RES_FAULT;
        write_translation(tl_s_w(out.tl_s, k), pa, is_mmio(pa), hit, fault);
        tl_s_m1_set(out.tl_s_m1, k, mmu_paddr_m1(in.mmu_paddr_m1, port));
        tl_s_p1_set(out.tl_s_p1, k, mmu_paddr_p1(in.mmu_paddr_p1, port));
        if (valid && !hit && !fault) out.tl_s_miss |= 1u << k;
        out.pf_any |= fault;
      }
    }

    out.pf_xans_line = 0;
    out.pf_xans_v = 0;
    out.dtlb_pf_page_set = 0;
    out.dtlb_pf_page_vpn = 0;
    for (unsigned k = 0; k < NLD; ++k)
      pf_xans_line_set(out.pf_xans_line, k, mmu_paddr(in.mmu_paddr, k) >> 6);
    for (unsigned pending = t.prefetch_ports & in.mmu_valid; pending;) {
      const unsigned port = take_first(pending);
      const auto result = mmu_result(results, port);
      if (result == RES_HIT) out.pf_xans_v |= 1u << port;
      if (result == RES_MISS && in.dtlb_walk_next_v && t.prefetch_vpn[port] == in.dtlb_walk_next_vpn) {
        out.dtlb_pf_page_set = 1;
        out.dtlb_pf_page_vpn = in.dtlb_walk_next_vpn;
      }
    }
    // <<< END OF YOUR PHASE 1 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_next(const In& in, const Q& q, const Tmp& t, D& d) {
    // >>> YOUR NEXT STATE: d == q on entry; write only the registers that change (arrays: d.a.at(i) = v); read q, not d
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
static_assert(std::is_same_v<lp_l1::In, lp_l1_In> && std::is_same_v<lp_l1::Out, lp_l1_Out> && lp_l1::kFrameV3, "lp_l1: the generated frame was changed");
