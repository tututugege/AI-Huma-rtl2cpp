// dcache_s1 model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module dcache_s1, cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/dcache_s1_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/dcache_s1_ports.h"
#include "gen/dcache_s1_views.h"   // named views of the packed ports (tools/port_views.py)
struct dcache_s1 {
  using In = dcache_s1_In; using Out = dcache_s1_Out; using Care = dcache_s1_Care; using Out_S = dcache_s1_Out_S;
  using In_0 = dcache_s1_In_0; using Out_0 = dcache_s1_Out_0;
  using In_1 = dcache_s1_In_1; using Out_1 = dcache_s1_Out_1;
  static constexpr bool kFrameV3 = true;
  struct Q {
      // >>> YOUR REGISTERS: small registers as plain fields (default 0); every array as llmcpp::DArr<Elem, N> (read q.a[i], write d.a.at(i) = v)
      struct Retry {
        uint32_t addr{}, id{}, pc{};
        uint64_t va{}, data{}, second_data{};
        uint8_t strb{}, second_strb{}, second_word{};
      };

      // The S1/S2 pipeline latch uses port layout so state outputs need no repacking.
      Out_S stage{};
      llmcpp::DArr<Retry, dcache_s1_v::NSLOT> retry;
      // <<< END OF YOUR REGISTERS
  };
  using D = Q;
  struct Tmp {
      // >>> YOUR PER-CYCLE VALUES: reset every cycle before ph_state; written by a phase, read by later phases / ph_next
      uint32_t addr[dcache_s1_v::NSLOT]{};
      uint32_t fill_line{};
      unsigned fill_banks{}, retry_issue{};
      unsigned real{}, pending{}, fresh_retry{}, replayed{}, prefetch{};
      bool fill_hold{}, fill_snap{};
      // <<< END OF YOUR PER-CYCLE VALUES
  };
    // >>> YOUR HELPERS: static functions shared by the phases
    static constexpr unsigned load_mask = (1u << dcache_s1_v::NLD) - 1;
    static constexpr unsigned slot_mask = (1u << dcache_s1_v::NSLOT) - 1;
    static constexpr unsigned store_mask = slot_mask ^ load_mask;
    static constexpr unsigned set_mask = (1u << dcache_s1_v::SET_W) - 1;
    static constexpr unsigned bank_mask = (1u << dcache_s1_v::BANK_W) - 1;
    static constexpr uint32_t prefetch_id = 1u << 31;

    static void merge_word(uint64_t& word, uint64_t data, unsigned strb) {
      for (; strb; strb &= strb - 1) {
        const unsigned shift = 8 * __builtin_ctz(strb);
        const uint64_t byte = 0xffull << shift;
        word = (word & ~byte) | (data & byte);
      }
    }

    static void grant_banks(const Tmp& t, unsigned ports, unsigned& banks, unsigned& granted) {
      for (; ports; ports &= ports - 1) {
        const unsigned i = __builtin_ctz(ports);
        const unsigned bank = 1u << ((t.addr[i] >> dcache_s1_v::OFF_W) & bank_mask);
        if (!(banks & bank)) granted |= 1u << i;
        banks |= bank;
      }
    }
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 21 outputs:
    //   icache_req_s2 retry_busy retry_issue s2f_data s2f_dirty s2f_id s2f_line s2f_pf s2f_valid slot_addr slot_data
    //   slot_id slot_l2 slot_pc slot_perf_replay slot_pf slot_pf_llc slot_replayed slot_strb slot_va slot_valid
    using namespace dcache_s1_v;
    out = q.stage;
    unsigned issuable = q.stage.slot_valid & q.stage.slot_replayed & ~q.stage.retry_busy;
    for (unsigned p = issuable; p; p &= p - 1) {
      const unsigned i = __builtin_ctz(p);
      if (slot_id(q.stage.slot_id, i) & prefetch_id) issuable &= ~(1u << i);
    }
    out.retry_issue = t.retry_issue = issuable;
    // <<< END OF YOUR STATE OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_0(const In_0& in, const Q& q, Tmp& t, Out_0& out) {
    // >>> YOUR PHASE 0 OUTPUTS: write exactly these 3 outputs:
    //   s1_fs_en s1_fs_set same_fill
    //   inputs that become readable at this phase (17):
    //     blocked fr_data fr_dirty fr_id fr_line fr_pf fr_valid mrg_data mrg_en mrg_l2 mrg_strb mrg_word
    //     pf_head_line pf_head_llc pf_head_valid rst_n s2_fill_valid
    const bool same = q.stage.s2f_valid && in.fr_valid && q.stage.s2f_line == in.fr_line;
    t.fill_hold = same && !in.s2_fill_valid;
    t.fill_snap = in.fr_valid && !same;
    t.fill_line = t.fill_hold ? q.stage.s2f_line : t.fill_snap ? in.fr_line : 0;
    const bool active = t.fill_hold || t.fill_snap;
    t.fill_banks = active ? 1u << (t.fill_line & bank_mask) : 0;
    out.same_fill = same;
    out.s1_fs_en = active;
    out.s1_fs_set = t.fill_line & set_mask;
    // <<< END OF YOUR PHASE 0 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_1(const In_1& in, const Q& q, Tmp& t, Out_1& out) {
    // >>> YOUR PHASE 1 OUTPUTS: write exactly these 3 outputs:
    //   pf_taken s1_rd_en s1_rd_set
    //   inputs that become readable at this phase (13):
    //     icache_req ld_req_addr ld_req_id ld_req_pc ld_req_replay ld_req_va ld_req_valid st_req_addr st_req_data
    //     st_req_id st_req_l2 st_req_strb st_req_valid
    using namespace dcache_s1_v;
    t.real = in.ld_req_valid | (in.st_req_valid << NLD);
    const unsigned available = slot_mask & ~(t.real | in.blocked);
    t.pending = available & q.stage.retry_busy;
    t.fresh_retry = available & t.retry_issue;
    const unsigned retries = t.pending | t.fresh_retry;
    const unsigned requests = t.real | retries;

    // Even a disabled read emits its set, using the previous slot address if idle.
    out.s1_rd_set = 0;
    for (unsigned i = 0; i < NSLOT; ++i) {
      const unsigned bit = 1u << i;
      if (t.real & bit)
        t.addr[i] = i < NLD ? ld_req_addr(in.ld_req_addr, i) : st_req_addr(in.st_req_addr, i - NLD);
      else if (t.pending & bit)
        t.addr[i] = q.retry[i].addr;
      else
        t.addr[i] = slot_addr(q.stage.slot_addr, i);
      s1_rd_set_set(out.s1_rd_set, i, (t.addr[i] >> OFF_W) & set_mask);
    }

    unsigned banks = t.fill_banks;
    unsigned granted = 0;
    grant_banks(t, retries & load_mask, banks, granted);
    grant_banks(t, t.real & load_mask, banks, granted);
    grant_banks(t, retries & store_mask, banks, granted);
    grant_banks(t, t.real & store_mask, banks, granted);
    t.replayed = requests & ~granted;

    const unsigned idle_loads = load_mask & ~requests;
    if (in.pf_head_valid && idle_loads && !(banks & (1u << (in.pf_head_line & bank_mask)))) {
      const unsigned i = __builtin_ctz(idle_loads);
      t.prefetch = 1u << i;
      s1_rd_set_set(out.s1_rd_set, i, in.pf_head_line & set_mask);
    }
    out.pf_taken = t.prefetch != 0;
    out.s1_rd_en = granted | t.prefetch;
    // <<< END OF YOUR PHASE 1 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_next(const In& in, const Q& q, const Tmp& t, D& d) {
    // >>> YOUR NEXT STATE: d == q on entry; write only the registers that change (arrays: d.a.at(i) = v); read q, not d
    using namespace dcache_s1_v;
    const unsigned park = t.retry_issue & ~t.fresh_retry;
    auto& stage = d.stage;
    stage.retry_busy = in.rst_n ? (q.stage.retry_busy & ~t.pending) | park : 0;
    stage.slot_valid = in.rst_n ? t.real | t.pending | t.fresh_retry | t.prefetch : 0;
    stage.slot_replayed = in.rst_n ? t.replayed : 0;
    stage.icache_req_s2 = in.rst_n ? in.icache_req : 0;
    stage.s2f_valid = in.rst_n && (t.fill_hold || t.fill_snap);
    if (in.rst_n) stage.slot_pf = t.prefetch;

    const uint64_t old_strb = q.stage.slot_strb;
    // Capture the old slot before a new LSU request can replace its payload.
    for (unsigned p = park; p; p &= p - 1) {
      const unsigned i = __builtin_ctz(p);
      auto& retry = d.retry.at(i);
      retry.addr = slot_addr(q.stage.slot_addr, i);
      retry.id = slot_id(q.stage.slot_id, i);
      if (i < NLD) {
        retry.pc = slot_pc(q.stage.slot_pc, i);
        retry.va = slot_va(q.stage.slot_va, i);
      } else {
        const unsigned s = i - NLD;
        const auto second = slot_l2(q.stage.slot_l2, s);
        retry.data = slot_data(q.stage.slot_data, s);
        retry.strb = slot_strb(old_strb, s);
        retry.second_data = second.data();
        retry.second_strb = second.strb();
        retry.second_word = second.word();
      }
    }

    // Idle slots and immediate retries retain their payload. LSU replay flags
    // are an unpacked port (unlike the masks), so use the element view.
    stage.slot_pf_llc = in.pf_head_llc ? load_mask : 0;
    stage.slot_perf_replay = load_mask;
    const uint64_t replay_flags = in.ld_req_replay;
    const uint64_t request_strb = in.st_req_strb;
    uint64_t next_strb = old_strb;
    for (unsigned p = t.real; p; p &= p - 1) {
      const unsigned i = __builtin_ctz(p);
      slot_addr_set(stage.slot_addr, i, t.addr[i]);
      if (i < NLD) {
        slot_id_set(stage.slot_id, i, ld_req_id(in.ld_req_id, i));
        slot_pc_set(stage.slot_pc, i, ld_req_pc(in.ld_req_pc, i));
        slot_va_set(stage.slot_va, i, ld_req_va(in.ld_req_va, i));
        if (!ld_req_replay(replay_flags, i)) stage.slot_perf_replay &= ~(1u << i);
      } else {
        const unsigned s = i - NLD;
        slot_id_set(stage.slot_id, i, st_req_id(in.st_req_id, s));
        slot_data_set(stage.slot_data, s, st_req_data(in.st_req_data, s));
        slot_strb_set(next_strb, s, st_req_strb(request_strb, s));
        const auto src = st_req_l2(in.st_req_l2, s);
        const auto dst = slot_l2_w(stage.slot_l2, s);
        dst.data(src.data());
        dst.word(src.word());
        dst.strb(src.strb());
      }
    }
    for (unsigned p = t.pending; p; p &= p - 1) {
      const unsigned i = __builtin_ctz(p);
      const auto& retry = q.retry[i];
      slot_addr_set(stage.slot_addr, i, t.addr[i]);
      slot_id_set(stage.slot_id, i, retry.id);
      if (i < NLD) {
        slot_pc_set(stage.slot_pc, i, retry.pc);
        slot_va_set(stage.slot_va, i, retry.va);
      } else {
        const unsigned s = i - NLD;
        slot_data_set(stage.slot_data, s, retry.data);
        slot_strb_set(next_strb, s, retry.strb);
        const auto dst = slot_l2_w(stage.slot_l2, s);
        dst.data(retry.second_data);
        dst.word(retry.second_word);
        dst.strb(retry.second_strb);
      }
    }
    stage.slot_strb = next_strb;
    if (t.prefetch) {
      const unsigned i = __builtin_ctz(t.prefetch);
      slot_addr_set(stage.slot_addr, i, in.pf_head_line << OFF_W);
      slot_id_set(stage.slot_id, i, prefetch_id);
    }

    // Reset gates the valid bit only, not the fill payload or store merges.
    if (!t.fill_hold) {
      stage.s2f_line = t.fill_line;
      stage.s2f_id = t.fill_snap ? in.fr_id : 0;
      stage.s2f_dirty = t.fill_snap && in.fr_dirty;
      stage.s2f_pf = t.fill_snap && in.fr_pf;
      stage.s2f_data = t.fill_snap ? in.fr_data : llmcpp::BV<LINE_BITS>{};
    }
    if ((t.fill_hold || t.fill_snap) && in.mrg_en) {
      stage.s2f_dirty = 1;
      const uint64_t words = in.mrg_word;
      const uint64_t strobes = in.mrg_strb;
      for (unsigned p = in.mrg_en; p; p &= p - 1) {
        const unsigned s = __builtin_ctz(p);
        merge_word(stage.s2f_data.w[mrg_word(words, s)],
                   mrg_data(in.mrg_data, s), mrg_strb(strobes, s));
        const auto second = mrg_l2(in.mrg_l2, s);
        merge_word(stage.s2f_data.w[second.word()], second.data(), second.strb());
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
static_assert(std::is_same_v<dcache_s1::In, dcache_s1_In> && std::is_same_v<dcache_s1::Out, dcache_s1_Out> && dcache_s1::kFrameV3, "dcache_s1: the generated frame was changed");
