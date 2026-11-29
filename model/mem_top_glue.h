// mem_top_glue model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module mem_top__glue (the module mem_top with its child units cut out; their ports are the child__port fields), cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/mem_top_glue_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/mem_top_glue_ports.h"
#include "gen/mem_top_glue_views.h"   // named views of the packed ports (tools/port_views.py)
struct mem_top_glue {
  using In = mem_top_glue_In; using Out = mem_top_glue_Out; using Care = mem_top_glue_Care; using Out_S = mem_top_glue_Out_S;
  using In_0 = mem_top_glue_In_0; using Out_0 = mem_top_glue_Out_0;
  using In_1 = mem_top_glue_In_1; using Out_1 = mem_top_glue_Out_1;
  using In_2 = mem_top_glue_In_2; using Out_2 = mem_top_glue_Out_2;
  using In_3 = mem_top_glue_In_3; using Out_3 = mem_top_glue_Out_3;
  static constexpr bool kFrameV3 = true;
  struct Q {
      // >>> YOUR REGISTERS: small registers as plain fields (default 0); every array as llmcpp::DArr<Elem, N> (read q.a[i], write d.a.at(i) = v)
    // I-cache sees the previous CPU tick's probe response from the route block.
    uint32_t probe_data = 0;
    bool probe_valid = false;
    bool probe_retry = false;
    bool probe_miss = false;
      // <<< END OF YOUR REGISTERS
  };
  using D = Q;
  struct Tmp {
      // >>> YOUR PER-CYCLE VALUES: reset every cycle before ph_state; written by a phase, read by later phases / ph_next
      // <<< END OF YOUR PER-CYCLE VALUES
  };
    // >>> YOUR HELPERS: static functions shared by the phases
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 11 outputs:
    //   dc_resp_data dc_resp_miss dc_resp_retry dc_resp_valid phase0 u_axi__phase0 u_axi__phase_last
    //   u_dcache__cpu_phase0 u_periph_wrap__phase0 u_ptw__cpu_en u_route__cpu_en
    static_assert(mem_top_glue_v::TICKS == 1, "Memory must run at the CPU clock");
    out.phase0 = out.u_axi__phase0 = out.u_axi__phase_last = 1;
    out.u_dcache__cpu_phase0 = out.u_periph_wrap__phase0 = 1;
    out.u_ptw__cpu_en = out.u_route__cpu_en = 1;

    out.dc_resp_data = q.probe_data;
    out.dc_resp_valid = q.probe_valid;
    out.dc_resp_retry = q.probe_retry;
    out.dc_resp_miss = q.probe_miss;
    // <<< END OF YOUR STATE OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_0(const In_0& in, const Q& q, Tmp& t, Out_0& out) {
    // >>> YOUR PHASE 0 OUTPUTS: write exactly these 15 outputs:
    //   dtlb_walk_req_ready dtlb_walk_resp_fault dtlb_walk_resp_leaf_level dtlb_walk_resp_leaf_perm
    //   dtlb_walk_resp_leaf_ppn dtlb_walk_resp_valid dtlb_walk_resp_vpn itlb_walk_req_ready itlb_walk_resp_fault
    //   itlb_walk_resp_leaf_level itlb_walk_resp_leaf_perm itlb_walk_resp_leaf_ppn itlb_walk_resp_valid
    //   itlb_walk_resp_vpn u_dcache__mshr_resp_id
    //   inputs that become readable at this phase (116):
    //     d_arready d_awready d_bid d_bresp d_bvalid d_rdata d_rid d_rvalid d_wready dtlb_walk_flush env_modeled
    //     env_rdata mmio_arready mmio_awready mmio_bid mmio_bresp mmio_bvalid mmio_rdata mmio_rid mmio_rlast
    //     mmio_rresp mmio_rvalid mmio_wready peripheral_req_is_mmio peripheral_req_mmio_addr
    //     peripheral_req_mmio_func3 peripheral_req_mmio_wdata peripheral_req_wen rob_bcast_fence rst_n u_axi__d_arid
    //     u_axi__d_bready u_axi__d_rready u_axi__d_wdata u_axi__d_wlast u_axi__d_wstrb u_axi__d_wvalid
    //     u_axi__mem_req_accepted u_axi__mem_req_accepted_id u_axi__mem_req_ready u_axi__mem_resp_data
    //     u_axi__mem_resp_id u_axi__mem_resp_valid u_axi__mshr_resp_data u_axi__mshr_resp_id u_axi__mshr_resp_valid
    //     u_axi__pa_rd_accepted u_axi__pa_rd_resp_data u_axi__pa_rd_resp_valid u_axi__pa_wr_accepted
    //     u_axi__pa_wr_resp_valid u_axi__wb_resp_valid u_dcache__ld_resp_id u_dcache__ld_resp_valid
    //     u_dcache__ld_retry_busy u_dcache__pf_xq_llc u_dcache__pf_xq_v u_dcache__pf_xq_va u_dcache__st_resp_id
    //     u_dcache__st_resp_valid u_dcache__st_retry_busy u_periph_wrap__env_rd_addr u_periph_wrap__env_rd_func3
    //     u_periph_wrap__mmio_araddr u_periph_wrap__mmio_arburst u_periph_wrap__mmio_arcache
    //     u_periph_wrap__mmio_arid u_periph_wrap__mmio_arlen u_periph_wrap__mmio_arlock u_periph_wrap__mmio_arprot
    //     u_periph_wrap__mmio_arqos u_periph_wrap__mmio_arregion u_periph_wrap__mmio_arsize
    //     u_periph_wrap__mmio_arvalid u_periph_wrap__mmio_awaddr u_periph_wrap__mmio_awburst
    //     u_periph_wrap__mmio_awcache u_periph_wrap__mmio_awid u_periph_wrap__mmio_awlen u_periph_wrap__mmio_awlock
    //     u_periph_wrap__mmio_awprot u_periph_wrap__mmio_awqos u_periph_wrap__mmio_awregion
    //     u_periph_wrap__mmio_awsize u_periph_wrap__mmio_awvalid u_periph_wrap__mmio_bready
    //     u_periph_wrap__mmio_rready u_periph_wrap__mmio_wdata u_periph_wrap__mmio_wlast u_periph_wrap__mmio_wstrb
    //     u_periph_wrap__mmio_wvalid u_periph_wrap__pa_rd_addr u_periph_wrap__pa_rd_resp_ready
    //     u_periph_wrap__pa_rd_size u_periph_wrap__pa_rd_valid u_periph_wrap__pa_wr_addr
    //     u_periph_wrap__pa_wr_resp_ready u_periph_wrap__pa_wr_size u_periph_wrap__pa_wr_valid
    //     u_periph_wrap__pa_wr_wdata u_periph_wrap__pa_wr_wstrb u_periph_wrap__peripheral_resp_is_mmio
    //     u_periph_wrap__peripheral_resp_mmio_rdata u_periph_wrap__peripheral_resp_ready u_ptw__client_req_ready
    //     u_ptw__client_resp_fault u_ptw__client_resp_leaf_level u_ptw__client_resp_leaf_perm
    //     u_ptw__client_resp_leaf_ppn u_ptw__client_resp_valid u_ptw__client_resp_vpn u_ptw__issue_walk_read
    //     u_route__lsu_resp_store_req_id u_route__lsu_resp_store_valid u_route__ptw_event_req_id
    //     u_route__ptw_grant_req_id
    using namespace mem_top_glue_v;
    constexpr unsigned dtlb = 0, itlb = 1;
    out.dtlb_walk_req_ready = u_ptw__client_req_ready<uint64_t>(in.u_ptw__client_req_ready, dtlb);
    out.dtlb_walk_resp_valid = u_ptw__client_resp_valid<uint64_t>(in.u_ptw__client_resp_valid, dtlb);
    out.dtlb_walk_resp_fault = u_ptw__client_resp_fault<uint64_t>(in.u_ptw__client_resp_fault, dtlb);
    out.dtlb_walk_resp_vpn = u_ptw__client_resp_vpn(in.u_ptw__client_resp_vpn, dtlb);
    out.dtlb_walk_resp_leaf_ppn = u_ptw__client_resp_leaf_ppn(in.u_ptw__client_resp_leaf_ppn, dtlb);
    out.dtlb_walk_resp_leaf_perm = u_ptw__client_resp_leaf_perm<uint64_t>(in.u_ptw__client_resp_leaf_perm, dtlb);
    out.dtlb_walk_resp_leaf_level = u_ptw__client_resp_leaf_level<uint64_t>(in.u_ptw__client_resp_leaf_level, dtlb);

    out.itlb_walk_req_ready = u_ptw__client_req_ready<uint64_t>(in.u_ptw__client_req_ready, itlb);
    out.itlb_walk_resp_valid = u_ptw__client_resp_valid<uint64_t>(in.u_ptw__client_resp_valid, itlb);
    out.itlb_walk_resp_fault = u_ptw__client_resp_fault<uint64_t>(in.u_ptw__client_resp_fault, itlb);
    out.itlb_walk_resp_vpn = u_ptw__client_resp_vpn(in.u_ptw__client_resp_vpn, itlb);
    out.itlb_walk_resp_leaf_ppn = u_ptw__client_resp_leaf_ppn(in.u_ptw__client_resp_leaf_ppn, itlb);
    out.itlb_walk_resp_leaf_perm = u_ptw__client_resp_leaf_perm<uint64_t>(in.u_ptw__client_resp_leaf_perm, itlb);
    out.itlb_walk_resp_leaf_level = u_ptw__client_resp_leaf_level<uint64_t>(in.u_ptw__client_resp_leaf_level, itlb);

    out.u_dcache__mshr_resp_id = in.u_axi__mshr_resp_id;
    // <<< END OF YOUR PHASE 0 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_1(const In_1& in, const Q& q, Tmp& t, Out_1& out) {
    // >>> YOUR PHASE 1 OUTPUTS: write exactly these 2 outputs:
    //   u_dcache__mshr_req_accepted_id u_ptw__client_flush
    //   inputs that become readable at this phase (10):
    //     itlb_walk_flush u_axi__d_araddr u_axi__d_arlen u_axi__d_awid u_axi__mshr_req_accepted
    //     u_axi__mshr_req_accepted_id u_axi__wb_req_accepted u_periph_wrap__env_rd_en u_route__lsu_resp_load_req_id
    //     u_route__lsu_resp_load_valid
    out.u_dcache__mshr_req_accepted_id = in.u_axi__mshr_req_accepted_id;
    // Flush is an unpacked PTW port: client 0 (DTLB) occupies the high bit.
    out.u_ptw__client_flush = (in.dtlb_walk_flush << 1) | in.itlb_walk_flush;
    // <<< END OF YOUR PHASE 1 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_2(const In_2& in, const Q& q, Tmp& t, Out_2& out) {
    // >>> YOUR PHASE 2 OUTPUTS: write exactly these 6 outputs:
    //   u_ptw__client_req_root_ppn u_ptw__client_req_valid u_ptw__client_req_vpn u_ptw__client_resp_consumed
    //   u_route__dcache_resp_load3_retry u_route__dcache_resp_mshr_fill_line
    //   inputs that become readable at this phase (27):
    //     dtlb_walk_req_root_ppn dtlb_walk_req_valid dtlb_walk_req_vpn dtlb_walk_resp_consumed
    //     itlb_walk_req_root_ppn itlb_walk_req_valid itlb_walk_req_vpn itlb_walk_resp_consumed
    //     lsu2dcache_load_ports_pc lsu2dcache_load_ports_req_id lsu2dcache_load_ports_va pf_xans_llc pf_xq_pop
    //     u_axi__d_awaddr u_axi__d_awlen u_dcache__ld_resp_data u_dcache__ld_resp_replay u_dcache__ld_resp_retry
    //     u_dcache__mshr_fill u_dcache__mshr_fill_addr u_dcache__mshr_resp_ready u_dcache__st_resp_replay
    //     u_dcache__wb_req_addr u_dcache__wb_req_data u_dcache__wb_req_valid u_route__lsu_resp_mshr_fill
    //     u_route__lsu_resp_store_replay
    using namespace mem_top_glue_v;
    // Request-valid is an SV bit vector, unlike the other PTW client ports.
    out.u_ptw__client_req_valid = (in.itlb_walk_req_valid << 1) | in.dtlb_walk_req_valid;
    out.u_ptw__client_resp_consumed = (in.dtlb_walk_resp_consumed << 1) | in.itlb_walk_resp_consumed;
    out.u_ptw__client_req_vpn = (uint64_t{in.dtlb_walk_req_vpn} << PT_VPN_W) | in.itlb_walk_req_vpn;
    out.u_ptw__client_req_root_ppn = (uint64_t{in.dtlb_walk_req_root_ppn} << PT_PPN_IN_W) | in.itlb_walk_req_root_ppn;

    out.u_route__dcache_resp_load3_retry = u_dcache__ld_resp_retry<uint64_t>(in.u_dcache__ld_resp_retry, NLD_ - 1);
    constexpr unsigned line_bytes = DCACHE_WORD_NUM * 4;
    out.u_route__dcache_resp_mshr_fill_line = in.u_dcache__mshr_fill_addr / line_bytes;
    // <<< END OF YOUR PHASE 2 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_3(const In_3& in, const Q& q, Tmp& t, Out_3& out) {
    // >>> YOUR PHASE 3 OUTPUTS: write exactly these 5 outputs:
    //   u_dcache__icache_req u_dcache__ld_req_valid u_dcache__st_req_id u_dcache__st_req_strb u_dcache__st_req_valid
    //   inputs that become readable at this phase (50):
    //     dc_req_addr dc_req_valid lsu2dcache_load_ports_addr lsu2dcache_load_ports_replay
    //     lsu2dcache_load_ports_valid lsu2dcache_store_ports_addr lsu2dcache_store_ports_data
    //     lsu2dcache_store_ports_l2 lsu2dcache_store_ports_req_id lsu2dcache_store_ports_strb
    //     lsu2dcache_store_ports_valid mem_req_addr mem_req_bypass mem_req_id mem_req_total_size mem_req_valid
    //     mem_resp_ready pf_xans_line pf_xans_v u_axi__d_arvalid u_axi__d_awvalid u_dcache__mshr_req_addr
    //     u_dcache__mshr_req_id u_dcache__mshr_req_pc_hash u_dcache__mshr_req_valid u_ptw__walk_read_addr
    //     u_route__dcache_req_icache_probe u_route__dcache_req_load_addr u_route__dcache_req_load_pc
    //     u_route__dcache_req_load_replay u_route__dcache_req_load_req_id u_route__dcache_req_load_va
    //     u_route__dcache_req_load_valid u_route__dcache_req_store_addr u_route__dcache_req_store_data
    //     u_route__dcache_req_store_l2 u_route__dcache_req_store_req_id u_route__dcache_req_store_strb
    //     u_route__dcache_req_store_valid u_route__icache_resp_data u_route__icache_resp_miss
    //     u_route__icache_resp_retry u_route__icache_resp_valid u_route__lsu_resp_load_data
    //     u_route__lsu_resp_load_replay u_route__lsu_resp_mshr_fill_line u_route__ptw_event_data
    //     u_route__ptw_event_valid u_route__ptw_grant_valid u_route__ptw_wakeup_walk
    using namespace mem_top_glue_v;
    // The I-cache uses the last load lane; NLD_ means no probe.
    out.u_dcache__icache_req = in.u_route__dcache_req_icache_probe ? NLD_ - 1 : NLD_;
    out.u_dcache__ld_req_valid = in.u_route__dcache_req_load_valid;
    out.u_dcache__st_req_valid = in.u_route__dcache_req_store_valid;

    // Widen each store ID to 32 bits and drop the extra strobe bit per lane.
    out.u_dcache__st_req_id = 0;
    uint64_t store_strobes = 0;
    for (unsigned lane = 0; lane < NST_; ++lane) {
      u_dcache__st_req_id_set(out.u_dcache__st_req_id, lane,
                             u_route__dcache_req_store_req_id<uint64_t>(in.u_route__dcache_req_store_req_id, lane));
      u_dcache__st_req_strb_set(store_strobes, lane,
                               u_route__dcache_req_store_strb<uint64_t>(in.u_route__dcache_req_store_strb, lane));
    }
    out.u_dcache__st_req_strb = store_strobes;
    // <<< END OF YOUR PHASE 3 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_next(const In& in, const Q& q, const Tmp& t, D& d) {
    // >>> YOUR NEXT STATE: d == q on entry; write only the registers that change (arrays: d.a.at(i) = v); read q, not d
    // Capture the entire response on every CPU tick, even when it is invalid.
    d.probe_data = in.rst_n ? in.u_route__icache_resp_data : 0;
    d.probe_valid = in.rst_n && in.u_route__icache_resp_valid;
    d.probe_retry = in.rst_n && in.u_route__icache_resp_retry;
    d.probe_miss = in.rst_n && in.u_route__icache_resp_miss;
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
static_assert(std::is_same_v<mem_top_glue::In, mem_top_glue_In> && std::is_same_v<mem_top_glue::Out, mem_top_glue_Out> && mem_top_glue::kFrameV3, "mem_top_glue: the generated frame was changed");
