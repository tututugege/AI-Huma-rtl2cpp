// lsu_glue model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module lsu__glue (the module lsu with its child units cut out; their ports are the child__port fields), cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/lsu_glue_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/lsu_glue_ports.h"
#include "gen/lsu_glue_views.h"   // named views of the packed ports (tools/port_views.py)
struct lsu_glue {
  using In = lsu_glue_In; using Out = lsu_glue_Out; using Care = lsu_glue_Care; using Out_S = lsu_glue_Out_S;
  using In_0 = lsu_glue_In_0; using Out_0 = lsu_glue_Out_0;
  using In_1 = lsu_glue_In_1; using Out_1 = lsu_glue_Out_1;
  using In_2 = lsu_glue_In_2; using Out_2 = lsu_glue_Out_2;
  static constexpr bool kFrameV3 = true;
  struct Q {
      // >>> YOUR REGISTERS: small registers as plain fields (default 0); every array as llmcpp::DArr<Elem, N> (read q.a[i], write d.a.at(i) = v)
      // <<< END OF YOUR REGISTERS
  };
  using D = Q;
  struct Tmp {
      // >>> YOUR PER-CYCLE VALUES: reset every cycle before ph_state; written by a phase, read by later phases / ph_next
      // <<< END OF YOUR PER-CYCLE VALUES
  };
    // >>> YOUR HELPERS: static functions shared by the phases
    // Unpacked lane 0 occupies the high bit; packed vector lane 0 is bit 0.
    static inline uint8_t reverse_lanes(uint8_t bits, unsigned lanes) {
      if (lanes == 3) return ((bits & 1) << 2) | (bits & 2) | (bits >> 2);
      const unsigned pairs = ((bits & 5) << 1) | ((bits & 10) >> 1);
      return ((pairs & 3) << 2) | (pairs >> 2);
    }
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 0 outputs:
    //   (none)
    // <<< END OF YOUR STATE OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_0(const In_0& in, const Q& q, Tmp& t, Out_0& out) {
    // >>> YOUR PHASE 0 OUTPUTS: write exactly these 8 outputs:
    //   u_core__agl u_core__ags u_core__dcs_valid u_core__dis_ld u_core__dis_st u_core__ld_retry_busy u_core__sdw
    //   u_core__st_retry_busy
    //   inputs that become readable at this phase (72):
    //     dcache2lsu_load_retry_busy dcache2lsu_store_resps_req_id dcache2lsu_store_resps_valid
    //     dcache2lsu_store_retry_busy dec_bcast_mispred dec_bcast_redirect_rob_flag dec_bcast_redirect_rob_idx
    //     dis2lsu_alloc_req dis2lsu_ldq_alloc_req dis2lsu_ldq_idx dis2lsu_ldq_mdp dis2lsu_ldq_pc
    //     dis2lsu_ldq_rob_flag dis2lsu_ldq_rob_idx dis2lsu_rob_flag dis2lsu_rob_idx exe2lsu_agu
    //     exe2lsu_sdu_req_uop_result exe2lsu_sdu_req_uop_rob_flag exe2lsu_sdu_req_uop_rob_idx
    //     exe2lsu_sdu_req_uop_stq_idx exe2lsu_sdu_req_valid peripheral_resp_is_mmio peripheral_resp_mmio_rdata
    //     peripheral_resp_ready pf_xq_llc pf_xq_v pf_xq_va rob_bcast_flush rob_bcast_head_incomplete_rob_idx
    //     rob_bcast_head_incomplete_valid rob_bcast_head_rob_idx rob_bcast_head_valid rob_commit_uop_amo_op
    //     rob_commit_uop_rob_flag rob_commit_uop_rob_idx rob_commit_uop_stq_idx rob_commit_uop_type rob_commit_valid
    //     rob_flush_now rst_n u_core__o_cn_preg u_core__o_cn_valid u_core__o_committed_store_pending
    //     u_core__o_ldq_alloc_idx u_core__o_ldq_alloc_valid u_core__o_ldq_free u_core__o_stq_free u_core__o_stq_tail
    //     u_core__o_stq_tail_flag u_core__per_addr u_core__per_func3 u_core__per_is_mmio u_core__per_wdata
    //     u_core__per_wen u_core__sta_pf u_core__sta_rob u_core__sta_rob_flag u_core__sta_vaddr u_core__sta_valid
    //     u_core__wb_defer u_core__wb_dest u_core__wb_dest_en u_core__wb_diag u_core__wb_flushp u_core__wb_isw
    //     u_core__wb_pf_load u_core__wb_pf_store u_core__wb_result u_core__wb_rob u_core__wb_rob_flag
    //     u_core__wb_valid
    using namespace lsu_glue_v;

    decltype(out.u_core__dis_ld) dispatch_loads{};
    decltype(out.u_core__dis_st) dispatch_stores{};
    decltype(out.u_core__sdw) store_data{};
    decltype(out.u_core__agl) load_addresses{};
    decltype(out.u_core__ags) store_addresses{};

    // Dispatch supplies both load- and store-queue allocation records.
    for (unsigned lane = 0; lane < NDIS; ++lane) {
      const auto load = u_core__dis_ld_w(dispatch_loads, lane);
      load.v((in.dis2lsu_ldq_alloc_req >> lane) & 1);
      load.ldq(dis2lsu_ldq_idx(in.dis2lsu_ldq_idx, lane));
      load.rob_idx(dis2lsu_ldq_rob_idx(in.dis2lsu_ldq_rob_idx, lane));
      load.rob_flag((in.dis2lsu_ldq_rob_flag >> lane) & 1);
      load.mdp(dis2lsu_ldq_mdp(in.dis2lsu_ldq_mdp, lane));
      load.pc(dis2lsu_ldq_pc(in.dis2lsu_ldq_pc, lane));
      load.wait_b(0);

      const auto store = u_core__dis_st_w(dispatch_stores, lane);
      store.v((in.dis2lsu_alloc_req >> lane) & 1);
      store.rob_idx(dis2lsu_rob_idx(in.dis2lsu_rob_idx, lane));
      store.rob_flag((in.dis2lsu_rob_flag >> lane) & 1);
      store.func3(0);
    }

    const uint64_t sdw_stq = in.exe2lsu_sdu_req_uop_stq_idx;
    const uint64_t sdw_rob = in.exe2lsu_sdu_req_uop_rob_idx;
    for (unsigned lane = 0; lane < NSD; ++lane) {
      const auto write = u_core__sdw_w(store_data, lane);
      write.v((in.exe2lsu_sdu_req_valid >> lane) & 1);
      write.stq(exe2lsu_sdu_req_uop_stq_idx(sdw_stq, lane));
      write.rob_idx(exe2lsu_sdu_req_uop_rob_idx(sdw_rob, lane));
      write.rob_flag((in.exe2lsu_sdu_req_uop_rob_flag >> lane) & 1);
      write.data(exe2lsu_sdu_req_uop_result(in.exe2lsu_sdu_req_uop_result, lane));
    }

    // Only occupancy and validity are gated by op type; payloads are always wired.
    for (unsigned lane = 0; lane < NLD; ++lane) {
      const auto agu = exe2lsu_agu(in.exe2lsu_agu, lane);
      const auto load = u_core__agl_w(load_addresses, lane);
      const bool is_load = agu.op() == uop_op_e::UOP_LOAD;
      load.v(is_load && agu.valid());
      load.occ(is_load && agu.raw());
      load.ldq(agu.ldq_idx());
      load.rob_idx(agu.rob_idx());
      load.rob_flag(agu.rob_flag());
      load.vaddr(agu.result());
      load.dest(agu.dest_preg());
      load.func3(agu.func3());
      load.snap_idx(agu.stq_idx());
      load.snap_flag(agu.stq_flag());
      load.lr(agu.is_atomic() && agu.amo_op() == AMO_LR);
    }

    // Store-address lanes use the dedicated AGUs, then the shared AGUs in reverse.
    constexpr unsigned dedicated_stores = NST - LSU_AGU_SHARED;
    for (unsigned lane = 0; lane < NST; ++lane) {
      const unsigned source = lane < dedicated_stores ? NLD + lane
                                                      : NLD - 1 - (lane - dedicated_stores);
      const auto agu = exe2lsu_agu(in.exe2lsu_agu, source);
      const auto store = u_core__ags_w(store_addresses, lane);
      const bool is_store = agu.op() == uop_op_e::UOP_STA;
      store.v(is_store && agu.valid());
      store.occ(is_store && agu.raw());
      store.stq(agu.stq_idx());
      store.rob_idx(agu.rob_idx());
      store.rob_flag(agu.rob_flag());
      store.vaddr(agu.result());
      store.dest(agu.dest_preg());
      store.func3(agu.func3());
      store.sc(agu.is_atomic() && agu.amo_op() == AMO_SC);
    }

    out.u_core__dis_ld = dispatch_loads;
    out.u_core__dis_st = dispatch_stores;
    out.u_core__sdw = store_data;
    out.u_core__agl = load_addresses;
    out.u_core__ags = store_addresses;

    out.u_core__dcs_valid = reverse_lanes(in.dcache2lsu_store_resps_valid, NST);
    out.u_core__ld_retry_busy = reverse_lanes(in.dcache2lsu_load_retry_busy, NLD);
    out.u_core__st_retry_busy = reverse_lanes(in.dcache2lsu_store_retry_busy, NST);
    // <<< END OF YOUR PHASE 0 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_1(const In_1& in, const Q& q, Tmp& t, Out_1& out) {
    // >>> YOUR PHASE 1 OUTPUTS: write exactly these 1 outputs:
    //   u_core__dcl_valid
    //   inputs that become readable at this phase (2):
    //     dcache2lsu_load_resps_req_id dcache2lsu_load_resps_valid
    out.u_core__dcl_valid = reverse_lanes(in.dcache2lsu_load_resps_valid, lsu_glue_v::NLD);
    // <<< END OF YOUR PHASE 1 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_2(const In_2& in, const Q& q, Tmp& t, Out_2& out) {
    // >>> YOUR PHASE 2 OUTPUTS: write exactly these 3 outputs:
    //   lsu2dcache_load_ports_replay lsu2dcache_load_ports_valid lsu2dcache_store_ports_valid
    //   inputs that become readable at this phase (37):
    //     dcache2lsu_load_resps_data dcache2lsu_load_resps_replay dcache2lsu_mshr_fill dcache2lsu_mshr_fill_line
    //     dcache2lsu_store_resps_replay dtlb_walk_next_v dtlb_walk_next_vpn mmu2lsu_resp_entry_idx
    //     mmu2lsu_resp_paddr mmu2lsu_resp_paddr_m1 mmu2lsu_resp_paddr_p1 mmu2lsu_resp_result mmu2lsu_resp_valid
    //     u_core__dcl_req_addr u_core__dcl_req_id_o u_core__dcl_req_pc u_core__dcl_req_replay u_core__dcl_req_va
    //     u_core__dcl_req_valid u_core__dcs_req_addr u_core__dcs_req_data u_core__dcs_req_id_o u_core__dcs_req_l2
    //     u_core__dcs_req_strb u_core__dcs_req_valid u_core__dtlb_pf_page_set u_core__dtlb_pf_page_vpn
    //     u_core__mmu_req_idx u_core__mmu_req_st u_core__mmu_req_vaddr u_core__mmu_req_valid u_core__o_wk_preg
    //     u_core__o_wk_valid u_core__pf_xans_line u_core__pf_xans_llc u_core__pf_xans_v u_core__pf_xq_pop
    out.lsu2dcache_load_ports_replay = reverse_lanes(in.u_core__dcl_req_replay, lsu_glue_v::NLD);
    out.lsu2dcache_load_ports_valid = reverse_lanes(in.u_core__dcl_req_valid, lsu_glue_v::NLD);
    out.lsu2dcache_store_ports_valid = reverse_lanes(in.u_core__dcs_req_valid, lsu_glue_v::NST);
    // <<< END OF YOUR PHASE 2 OUTPUTS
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
    ph_2(in, q, t, out);
    { llmcpp::DArrSync s_; d = q; }
    ph_next(in, q, t, d);
  }
  void seq() { llmcpp::DArrSync s_; q = d; }
  // >>> OPTIONAL care rule: payload outputs compared only while their valid is set (never valids/readies/control)
  // static void care(const Out& ref, Care& c) { if (!ref.x_valid) c.x_bits_y = false; }
  // <<< END OF OPTIONAL care rule
};
static_assert(std::is_same_v<lsu_glue::In, lsu_glue_In> && std::is_same_v<lsu_glue::Out, lsu_glue_Out> && lsu_glue::kFrameV3, "lsu_glue: the generated frame was changed");
