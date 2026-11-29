// back_top_glue model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module back_top__glue (the module back_top with its child units cut out; their ports are the child__port fields), cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/back_top_glue_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/back_top_glue_ports.h"
#include "gen/back_top_glue_views.h"   // named views of the packed ports (tools/port_views.py)
struct back_top_glue {
  using In = back_top_glue_In; using Out = back_top_glue_Out; using Care = back_top_glue_Care; using Out_S = back_top_glue_Out_S;
  using In_0 = back_top_glue_In_0; using Out_0 = back_top_glue_Out_0;
  using In_1 = back_top_glue_In_1; using Out_1 = back_top_glue_Out_1;
  using In_2 = back_top_glue_In_2; using Out_2 = back_top_glue_Out_2;
  static constexpr bool kFrameV3 = true;
  struct Q {
      // >>> YOUR REGISTERS: small registers as plain fields (default 0); every array as llmcpp::DArr<Elem, N> (read q.a[i], write d.a.at(i) = v)
      struct IssueLane {
        static constexpr unsigned UopBits = 138;
        llmcpp::BV<UopBits> uop{};  // Packed isu_uop_t, retained even when invalid.
        uint8_t src1_bypass{}, src2_bypass{}, spec_mask{};
      };
      llmcpp::DArr<IssueLane, back_top_glue_v::ISSUE_WIDTH> rr;
      uint32_t rr_valid{};

      struct BranchRedirect {
        uint64_t target{}, pc{};
        uint8_t rob_idx{}, ftq_idx{}, ftq_offset{};
        bool mispred{}, rob_flag{}, is_rvc{};
      } branch;
      uint64_t flush_target{};
      bool flush{}, fence{}, fence_i{};
      // <<< END OF YOUR REGISTERS
  };
  using D = Q;
  struct Tmp {
      // >>> YOUR PER-CYCLE VALUES: reset every cycle before ph_state; written by a phase, read by later phases / ph_next
      uint32_t rr_live{};
      // <<< END OF YOUR PER-CYCLE VALUES
  };
    // >>> YOUR HELPERS: static functions shared by the phases
  // An unpacked array puts lane 0 in the high bits, unlike a packed valid mask.
  static constexpr unsigned packed_slot(unsigned lane, unsigned count) {
    return count - 1 - lane;
  }

  static uint64_t fallthrough(uint64_t pc, bool is_rvc) {
    return pc + (is_rvc ? 2 : 4);
  }

  static bool younger_than_redirect(back_top_glue_v::isu_uop_t uop,
                                    const Q::BranchRedirect& branch) {
    if (uop.rob_flag() == branch.rob_flag) return uop.rob_idx() > branch.rob_idx;
    return uop.rob_idx() < branch.rob_idx;
  }

  // Assemble each aligned output word directly. A word may cross an internal
  // word boundary or the boundary between two adjacent issue lanes.
  template <unsigned Word = 0>
  static inline __attribute__((always_inline)) void pack_issue_uops(const Q& q, Out_S& out) {
    constexpr unsigned lanes = back_top_glue_v::ISSUE_WIDTH;
    constexpr unsigned width = Q::IssueLane::UopBits;
    constexpr unsigned lane = packed_slot(Word * 64 / width, lanes);
    constexpr unsigned offset = Word * 64 % width;
    constexpr unsigned word = offset / 64;
    constexpr unsigned shift = offset % 64;
    const auto& uop = q.rr[lane].uop;
    uint64_t bits = uop.w[word] >> shift;
    if constexpr (shift && word < (width - 1) / 64) bits |= uop.w[word + 1] << (64 - shift);
    if constexpr (lane && offset + 64 > width) bits |= q.rr[lane - 1].uop.w[0] << (width - offset);
    out.u_prf__iss2prf_uop.w[Word] = bits;
    if constexpr ((Word + 1) * 64 < lanes * width) pack_issue_uops<Word + 1>(q, out);
  }
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 42 outputs:
    //   out_redirect_pc out_rf_is_rvc out_rf_pc rob_bcast_fence rob_bcast_fence_i u_dis__dec_bcast_mispred
    //   u_dis__rob_bcast_flush u_dtlb__dec_bcast_mispred u_dtlb__rob_bcast_fence u_dtlb__rob_bcast_flush
    //   u_exu__dec_bcast_mispred u_exu__dec_bcast_redirect_rob_flag u_exu__dec_bcast_redirect_rob_idx
    //   u_exu__rob_bcast_flush u_ftq_ibuf__br_redirect_ftq_idx u_ftq_ibuf__br_redirect_ftq_offset
    //   u_ftq_ibuf__br_redirect_mispred u_ftq_ibuf__br_redirect_pc u_ftq_ibuf__rob_bcast_flush
    //   u_idu__dec_bcast_mispred u_idu__rob_bcast_flush u_isu__dec_bcast_mispred u_isu__dec_bcast_redirect_rob_flag
    //   u_isu__dec_bcast_redirect_rob_idx u_isu__rob_bcast_flush u_lsu__dec_bcast_mispred
    //   u_lsu__dec_bcast_redirect_rob_flag u_lsu__dec_bcast_redirect_rob_idx u_lsu__rob_bcast_flush
    //   u_prf__dec_bcast_mispred u_prf__dec_bcast_redirect_rob_flag u_prf__dec_bcast_redirect_rob_idx
    //   u_prf__iss2prf_src1_byp u_prf__iss2prf_src2_byp u_prf__iss2prf_uop u_prf__rob_bcast_flush
    //   u_ren__dec_bcast_mispred u_ren__dec_bcast_redirect_rob_idx u_ren__rob_bcast_flush u_rob__dec_bcast_mispred
    //   u_rob__dec_bcast_redirect_rob_idx u_rob__flush_pend
    using namespace back_top_glue_v;
    const auto& branch = q.branch;
    out.out_redirect_pc = q.flush ? q.flush_target : branch.target;
    out.out_rf_pc = branch.pc;
    out.out_rf_is_rvc = branch.is_rvc;
    out.rob_bcast_fence = out.u_dtlb__rob_bcast_fence = q.fence;
    out.rob_bcast_fence_i = q.fence_i;

    out.u_rob__flush_pend = out.u_dis__rob_bcast_flush = out.u_dtlb__rob_bcast_flush =
        out.u_exu__rob_bcast_flush = out.u_ftq_ibuf__rob_bcast_flush = out.u_idu__rob_bcast_flush =
        out.u_isu__rob_bcast_flush = out.u_lsu__rob_bcast_flush = out.u_prf__rob_bcast_flush =
        out.u_ren__rob_bcast_flush = q.flush;
    out.u_ftq_ibuf__br_redirect_mispred = out.u_dis__dec_bcast_mispred =
        out.u_dtlb__dec_bcast_mispred = out.u_exu__dec_bcast_mispred = out.u_idu__dec_bcast_mispred =
        out.u_isu__dec_bcast_mispred = out.u_lsu__dec_bcast_mispred = out.u_prf__dec_bcast_mispred =
        out.u_ren__dec_bcast_mispred = out.u_rob__dec_bcast_mispred = branch.mispred;
    out.u_exu__dec_bcast_redirect_rob_idx = out.u_isu__dec_bcast_redirect_rob_idx =
        out.u_lsu__dec_bcast_redirect_rob_idx = out.u_prf__dec_bcast_redirect_rob_idx =
        out.u_ren__dec_bcast_redirect_rob_idx = out.u_rob__dec_bcast_redirect_rob_idx = branch.rob_idx;
    out.u_exu__dec_bcast_redirect_rob_flag = out.u_isu__dec_bcast_redirect_rob_flag =
        out.u_lsu__dec_bcast_redirect_rob_flag = out.u_prf__dec_bcast_redirect_rob_flag = branch.rob_flag;
    out.u_ftq_ibuf__br_redirect_ftq_idx = branch.ftq_idx;
    out.u_ftq_ibuf__br_redirect_ftq_offset = branch.ftq_offset;
    out.u_ftq_ibuf__br_redirect_pc = branch.target;

    // Publish every payload, including lanes that are no longer valid.
    pack_issue_uops(q, out);
    llmcpp::u128 src1 = 0, src2 = 0;
    for (unsigned lane = 0; lane < ISSUE_WIDTH; ++lane) {
      const auto& rr = q.rr[lane];
      src1 = (src1 << ALU_NUM) | rr.src1_bypass;
      src2 = (src2 << ALU_NUM) | rr.src2_bypass;
    }
    out.u_prf__iss2prf_src1_byp = src1;
    out.u_prf__iss2prf_src2_byp = src2;

    t.rr_live = q.flush ? 0 : q.rr_valid;
    if (branch.mispred) {
      for (unsigned lanes = t.rr_live; lanes; lanes &= lanes - 1) {
        const unsigned lane = __builtin_ctz(lanes);
        if (younger_than_redirect({q.rr[lane].uop.w, 0}, branch)) t.rr_live &= ~(1u << lane);
      }
    }
    // <<< END OF YOUR STATE OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_0(const In_0& in, const Q& q, Tmp& t, Out_0& out) {
    // >>> YOUR PHASE 0 OUTPUTS: write exactly these 9 outputs:
    //   out_commit_entry_uop_diag_val u_dtlb__csr_status_mstatus_mpp u_dtlb__csr_status_mstatus_mprv
    //   u_dtlb__csr_status_mstatus_mxr u_dtlb__csr_status_mstatus_sum u_ftq_ibuf__ftq_dis_req_ftq_idx
    //   u_ftq_ibuf__ftq_dis_req_ftq_offset u_lsu__rob_commit_uop_amo_op u_prf__iss2prf_valid
    //   inputs that become readable at this phase (108):
    //     bpu_tq_free bpu_upd_free front_stall interrupt_inject_external_irq_pending
    //     interrupt_inject_external_irq_pending_valid interrupt_inject_software_irq_pending
    //     interrupt_inject_software_irq_pending_valid interrupt_inject_supervisor_external_irq_pending
    //     interrupt_inject_supervisor_external_irq_pending_valid interrupt_inject_timer_irq_pending
    //     interrupt_inject_timer_irq_pending_valid peripheral_resp_is_mmio peripheral_resp_mmio_rdata
    //     peripheral_resp_ready pf_xq_llc pf_xq_v pf_xq_va rst_n u_csr__csr2exe_frm u_csr__csr2rob_fs_off
    //     u_csr__csr2rob_interrupt_req u_csr__csr_status_mstatus u_csr__csr_status_privilege u_csr__csr_status_satp
    //     u_csr__csr_status_sstatus u_dis__pmu_slot_valid u_dtlb__ptw_walk_flush u_exu__exe2csr_idx
    //     u_exu__exe2csr_wcmd u_exu__exe2csr_wdata u_exu__exe2csr_we u_exu__exe2iss_div_wake_preg
    //     u_exu__exe2lsu_sdu_req_uop_rob_flag u_exu__exe2lsu_sdu_req_uop_rob_idx u_exu__exe2lsu_sdu_req_uop_stq_idx
    //     u_exu__exe2lsu_sdu_req_valid u_ftq_ibuf__ftq2fe u_ftq_ibuf__ftq_commit_info_resp_alt_pred
    //     u_ftq_ibuf__ftq_commit_info_resp_blk_id u_ftq_ibuf__ftq_commit_info_resp_is_rvc
    //     u_ftq_ibuf__ftq_commit_info_resp_next_pc u_ftq_ibuf__ftq_commit_info_resp_pc
    //     u_ftq_ibuf__ftq_commit_info_resp_pcpn u_ftq_ibuf__ftq_commit_info_resp_pred_taken u_ftq_ibuf__ftq_head_out
    //     u_ftq_ibuf__ftq_rob_pc_resp_is_rvc u_ftq_ibuf__ftq_rob_pc_resp_pc u_ftq_ibuf__out_rf_blk
    //     u_ftq_ibuf__out_rf_type u_isu__iss2dis_ready_num u_isu__iss_awake_cancel_preg u_lsu__lsu2dis_ldq_alloc_idx
    //     u_lsu__lsu2dis_ldq_alloc_valid u_lsu__lsu2dis_ldq_free u_lsu__lsu2dis_stq_free u_lsu__lsu2dis_stq_tail
    //     u_lsu__lsu2dis_stq_tail_flag u_lsu__lsu2exe_sta_wb_uop_diag_val u_lsu__lsu2exe_sta_wb_uop_page_fault_store
    //     u_lsu__lsu2exe_sta_wb_uop_result u_lsu__lsu2exe_sta_wb_uop_rob_flag u_lsu__lsu2exe_sta_wb_uop_rob_idx
    //     u_lsu__lsu2exe_sta_wb_valid u_lsu__lsu2iss_cancel_preg u_lsu__lsu2iss_cancel_valid
    //     u_lsu__lsu2rob_committed_store_pending u_lsu__peripheral_req_mmio_addr u_lsu__peripheral_req_mmio_func3
    //     u_lsu__peripheral_req_mmio_wdata u_prf__ftq_prf_pc_req_ftq_idx u_prf__ftq_prf_pc_req_ftq_offset
    //     u_prf__prf2exe_csr_idx u_prf__prf_awake_wake_preg u_prf__prf_awake_wake_valid u_ren__ren2dis_uop
    //     u_ren__ren2dis_valid u_ren__ren2rob_walking u_ren__ren_commit_dest_preg u_rob__commit_extra_is_ret
    //     u_rob__ftq_rob_pc_req_ftq_idx u_rob__ftq_rob_pc_req_ftq_offset u_rob__rob2dis_empty u_rob__rob2dis_enq_idx
    //     u_rob__rob2dis_free u_rob__rob2dis_ready u_rob__rob2dis_rob_flag u_rob__rob2dis_stall
    //     u_rob__rob_bcast_head_incomplete_rob_idx u_rob__rob_bcast_head_incomplete_valid
    //     u_rob__rob_bcast_head_rob_idx u_rob__rob_bcast_head_valid u_rob__rob_commit_uop_br_taken
    //     u_rob__rob_commit_uop_dest_areg u_rob__rob_commit_uop_dest_en u_rob__rob_commit_uop_dest_fp
    //     u_rob__rob_commit_uop_ftq_idx u_rob__rob_commit_uop_ftq_is_last u_rob__rob_commit_uop_ftq_offset
    //     u_rob__rob_commit_uop_func7 u_rob__rob_commit_uop_illegal_inst u_rob__rob_commit_uop_page_fault_inst
    //     u_rob__rob_commit_uop_page_fault_load u_rob__rob_commit_uop_page_fault_store
    //     u_rob__rob_commit_uop_rob_flag u_rob__rob_commit_uop_rob_idx u_rob__rob_commit_uop_stq_flag
    //     u_rob__rob_commit_uop_stq_idx u_rob__rob_commit_uop_type
    using namespace back_top_glue_v;
    using namespace inst_type_e;
    const uint64_t mstatus = in.u_csr__csr_status_mstatus;
    out.u_dtlb__csr_status_mstatus_mxr = (mstatus >> 19) & 1;
    out.u_dtlb__csr_status_mstatus_sum = (mstatus >> 18) & 1;
    out.u_dtlb__csr_status_mstatus_mprv = (mstatus >> 17) & 1;
    out.u_dtlb__csr_status_mstatus_mpp = (mstatus >> 11) & 3;

    uint64_t amo_ops = 0;
    for (unsigned lane = 0; lane < COMMIT_WIDTH; ++lane) {
      const unsigned slot = packed_slot(lane, COMMIT_WIDTH);
      const unsigned type = (in.u_rob__rob_commit_uop_type >> (slot * 5)) & 31;
      const bool taken = (in.u_rob__rob_commit_uop_br_taken >> lane) & 1;
      const bool taken_control = type == INST_JAL || type == INST_JALR || (type == INST_BR && taken);
      const bool is_rvc = (in.u_ftq_ibuf__ftq_commit_info_resp_is_rvc >> slot) & 1;
      out.out_commit_entry_uop_diag_val.w[slot] = taken_control
          ? in.u_ftq_ibuf__ftq_commit_info_resp_next_pc.w[slot]
          : fallthrough(in.u_ftq_ibuf__ftq_commit_info_resp_pc.w[slot], is_rvc);

      const uint64_t amo_op = (in.u_rob__rob_commit_uop_func7 >> (slot * 7 + 2)) & 31;
      amo_ops |= amo_op << (slot * 5);
    }
    out.u_lsu__rob_commit_uop_amo_op = amo_ops;

    uint64_t ftq_indices = 0;
    uint32_t ftq_offsets = 0;
    for (unsigned lane = 0; lane < DECODE_WIDTH; ++lane) {
      const auto uop = u_ren__ren2dis_uop(in.u_ren__ren2dis_uop, lane);
      ftq_indices = (ftq_indices << FTQ_IDX_WIDTH) | uop.ftq_idx();
      ftq_offsets = (ftq_offsets << FTQ_OFFSET_WIDTH) | uop.ftq_offset();
    }
    out.u_ftq_ibuf__ftq_dis_req_ftq_idx = ftq_indices;
    out.u_ftq_ibuf__ftq_dis_req_ftq_offset = ftq_offsets;

    // Load cancellation masks the PRF handoff, not the retained issue payload.
    const unsigned cancel = in.u_lsu__lsu2iss_cancel_valid;
    unsigned valid = t.rr_live;
    if (cancel) {
      for (unsigned lanes = valid; lanes; lanes &= lanes - 1) {
        const unsigned lane = __builtin_ctz(lanes);
        if (q.rr[lane].spec_mask & cancel) valid &= ~(1u << lane);
      }
    }
    out.u_prf__iss2prf_valid = valid;
    // <<< END OF YOUR PHASE 0 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_1(const In_1& in, const Q& q, Tmp& t, Out_1& out) {
    // >>> YOUR PHASE 1 OUTPUTS: write exactly these 4 outputs:
    //   out_mispred out_no_mispred out_rf_valid u_prf__lsu_byp_valid
    //   inputs that become readable at this phase (86):
    //     dcache2lsu_load_retry_busy dcache2lsu_store_resps_req_id dcache2lsu_store_resps_valid
    //     dcache2lsu_store_retry_busy front2ftq_ftq_idx front2ftq_inst front2ftq_page_fault_inst
    //     front2ftq_pf_inst_hi ptw_walk_req_ready ptw_walk_resp_fault ptw_walk_resp_leaf_level
    //     ptw_walk_resp_leaf_perm ptw_walk_resp_leaf_ppn ptw_walk_resp_valid ptw_walk_resp_vpn u_csr__csr2exe_rdata
    //     u_csr__csr2front_epc u_csr__csr2front_trap_pc u_dis__dis2iss_req_uop u_dis__dis2iss_req_valid
    //     u_dis__dis2lsu_alloc_req u_dis__dis2lsu_ldq_alloc_req u_dis__dis2lsu_ldq_idx u_dis__dis2lsu_ldq_mdp
    //     u_dis__dis2lsu_ldq_pc u_dis__dis2lsu_ldq_rob_flag u_dis__dis2lsu_ldq_rob_idx u_dis__dis2lsu_rob_flag
    //     u_dis__dis2lsu_rob_idx u_dis__dis2ren_ready u_dis__dis2rob_dis_fire u_dis__dis2rob_uop u_exu__exe2lsu_agu
    //     u_exu__exe2lsu_sdu_req_uop_result u_exu__exu2id_br_is_rvc u_exu__exu2id_br_pc u_exu__exu2id_ftq_idx
    //     u_exu__exu2id_ftq_offset u_exu__exu2id_mispred u_exu__exu2id_redirect_pc u_exu__exu2id_redirect_rob_flag
    //     u_exu__exu2id_redirect_rob_idx u_ftq_ibuf__ftq_commit_info_resp_valid u_ftq_ibuf__ftq_dis_resp_is_rvc
    //     u_ftq_ibuf__ftq_dis_resp_mdp u_ftq_ibuf__ftq_dis_resp_pc u_ftq_ibuf__ftq_prf_pc_resp_is_rvc
    //     u_ftq_ibuf__ftq_prf_pc_resp_next_pc u_ftq_ibuf__ftq_prf_pc_resp_pc u_ftq_ibuf__ftq_prf_pc_resp_pred_taken
    //     u_isu__iss_awake_cancel_valid u_lsu__lsu2exe_wb_uop_dest_en u_lsu__lsu2exe_wb_uop_dest_preg
    //     u_lsu__lsu2exe_wb_uop_diag_val u_lsu__lsu2exe_wb_uop_flush_pipe u_lsu__lsu2exe_wb_uop_is_w
    //     u_lsu__lsu2exe_wb_uop_page_fault_load u_lsu__lsu2exe_wb_uop_page_fault_store u_lsu__lsu2exe_wb_uop_result
    //     u_lsu__lsu2exe_wb_uop_rob_defer u_lsu__lsu2exe_wb_uop_rob_flag u_lsu__lsu2exe_wb_uop_rob_idx
    //     u_lsu__lsu2exe_wb_valid u_lsu__peripheral_req_is_mmio u_lsu__peripheral_req_wen u_prf__prf2exe_valid
    //     u_rob__rob2csr_commit u_rob__rob2csr_fflags u_rob__rob2csr_fs_dirty u_rob__rob2csr_interrupt_resp
    //     u_rob__rob_bcast_breakpoint u_rob__rob_bcast_ecall u_rob__rob_bcast_exception u_rob__rob_bcast_fence
    //     u_rob__rob_bcast_fence_i u_rob__rob_bcast_flush u_rob__rob_bcast_illegal_inst u_rob__rob_bcast_interrupt
    //     u_rob__rob_bcast_mret u_rob__rob_bcast_page_fault_inst u_rob__rob_bcast_page_fault_load
    //     u_rob__rob_bcast_page_fault_store u_rob__rob_bcast_pc u_rob__rob_bcast_sret u_rob__rob_bcast_trap_val
    //     u_rob__rob_commit_valid
    const bool repair = q.branch.mispred && !in.u_rob__rob_bcast_flush;
    const bool redirect = q.flush || repair;
    out.out_mispred = redirect;
    out.out_no_mispred = !redirect;
    out.out_rf_valid = repair && !q.flush;
    out.u_prf__lsu_byp_valid = in.u_lsu__lsu2exe_wb_valid & in.u_lsu__lsu2exe_wb_uop_dest_en;
    // <<< END OF YOUR PHASE 1 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_2(const In_2& in, const Q& q, Tmp& t, Out_2& out) {
    // >>> YOUR PHASE 2 OUTPUTS: write exactly these 1 outputs:
    //   out_stall
    //   inputs that become readable at this phase (41):
    //     dcache2lsu_load_resps_req_id dcache2lsu_load_resps_valid dcache2lsu_mshr_fill
    //     dcache2lsu_store_resps_replay fe2ftq_pd fe2ftq_s0 fe2ftq_s2 front2ftq_valid u_dtlb__ptw_walk_req_root_ppn
    //     u_dtlb__ptw_walk_req_valid u_dtlb__ptw_walk_req_vpn u_dtlb__ptw_walk_resp_consumed u_dtlb__resp_entry_idx
    //     u_dtlb__resp_paddr u_dtlb__resp_paddr_m1 u_dtlb__resp_paddr_p1 u_dtlb__resp_result u_dtlb__resp_valid
    //     u_dtlb__walk_next_v u_dtlb__walk_next_vpn u_exu__exe2iss_div_wake_valid u_exu__exe2iss_div_wb_in2
    //     u_exu__exe2prf u_exu__exu2rob u_ftq_ibuf__ftq2front_fire u_ftq_ibuf__ftq2front_ready
    //     u_ftq_ibuf__ibuf2idu_entry u_ftq_ibuf__ibuf2idu_valid u_lsu__lsu2dcache_load_ports_pc
    //     u_lsu__lsu2dcache_load_ports_req_id u_lsu__lsu2dcache_load_ports_va u_lsu__lsu2iss_wake_preg
    //     u_lsu__lsu2iss_wake_valid u_lsu__lsu2mmu_req_entry_idx u_lsu__lsu2mmu_req_is_store
    //     u_lsu__lsu2mmu_req_vaddr u_lsu__lsu2mmu_req_valid u_lsu__pf_xans_llc u_lsu__pf_xq_pop u_prf__prf2exe_uop
    //     u_ren__ren2dec_ready
    out.out_stall = !in.u_ftq_ibuf__ftq2front_ready;
    // <<< END OF YOUR PHASE 2 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_next(const In& in, const Q& q, const Tmp& t, D& d) {
    // >>> YOUR NEXT STATE: d == q on entry; write only the registers that change (arrays: d.a.at(i) = v); read q, not d
    using namespace back_top_glue_v;
    if (!in.rst_n) {
      d.branch = {};
      d.flush_target = 0;
      d.flush = d.fence = d.fence_i = false;
      d.rr_valid = 0;
      for (unsigned lane = 0; lane < ISSUE_WIDTH; ++lane) d.rr.at(lane) = {};
      return;
    }

    // The flush decision and its target cross the same register boundary.
    d.flush = in.u_rob__rob_bcast_flush;
    d.fence = in.u_rob__rob_bcast_fence;
    d.fence_i = in.u_rob__rob_bcast_fence_i;
    if (in.u_rob__rob_bcast_mret || in.u_rob__rob_bcast_sret) {
      d.flush_target = in.u_csr__csr2front_epc;
    } else if (in.u_rob__rob_bcast_exception) {
      d.flush_target = in.u_csr__csr2front_trap_pc;
    } else {
      d.flush_target = fallthrough(in.u_rob__rob_bcast_pc, in.u_ftq_ibuf__ftq_rob_pc_resp_is_rvc);
    }

    d.branch.mispred = in.u_exu__exu2id_mispred && !q.flush;
    d.branch.target = in.u_exu__exu2id_redirect_pc;
    d.branch.pc = in.u_exu__exu2id_br_pc;
    d.branch.rob_idx = in.u_exu__exu2id_redirect_rob_idx;
    d.branch.rob_flag = in.u_exu__exu2id_redirect_rob_flag;
    d.branch.ftq_idx = in.u_exu__exu2id_ftq_idx;
    d.branch.ftq_offset = in.u_exu__exu2id_ftq_offset;
    d.branch.is_rvc = in.u_exu__exu2id_br_is_rvc;

    const unsigned issued = q.flush ? 0 : in.u_isu__iss2prf_valid;
    unsigned accepted = issued;
    for (unsigned lanes = issued; lanes; lanes &= lanes - 1) {
      const unsigned lane = __builtin_ctz(lanes);
      const auto uop = u_isu__iss2prf_uop(in.u_isu__iss2prf_uop, lane);
      if (q.branch.mispred && younger_than_redirect(uop, q.branch)) {
        accepted &= ~(1u << lane);
        continue;
      }
      auto& rr = d.rr.at(lane);
      rr.uop.w[0] = pv_get(uop.w, uop.o, 64);
      rr.uop.w[1] = pv_get(uop.w, uop.o + 64, 64);
      rr.uop.w[2] = pv_get(uop.w, uop.o + 128, Q::IssueLane::UopBits - 128);
      const unsigned slot = packed_slot(lane, ISSUE_WIDTH);
      const unsigned bypass_mask = (1u << ALU_NUM) - 1;
      rr.src1_bypass = (in.u_isu__iss2prf_src1_byp >> (slot * ALU_NUM)) & bypass_mask;
      rr.src2_bypass = (in.u_isu__iss2prf_src2_byp >> (slot * ALU_NUM)) & bypass_mask;
      rr.spec_mask = (in.u_isu__iss2prf_spec_mask >> (slot * LSU_LDU_COUNT)) & ((1u << LSU_LDU_COUNT) - 1);
    }
    // A flush need not clear the spec masks: no lane can read its old mask after
    // rr_valid clears, and any subsequently accepted lane overwrites its mask.
    d.rr_valid = accepted;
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
static_assert(std::is_same_v<back_top_glue::In, back_top_glue_In> && std::is_same_v<back_top_glue::Out, back_top_glue_Out> && back_top_glue::kFrameV3, "back_top_glue: the generated frame was changed");
