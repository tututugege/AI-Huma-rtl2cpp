// core_front_glue model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module core_front__glue (the module core_front with its child units cut out; their ports are the child__port fields), cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/core_front_glue_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/core_front_glue_ports.h"
#include "gen/core_front_glue_views.h"   // named views of the packed ports (tools/port_views.py)
struct core_front_glue {
  using In = core_front_glue_In; using Out = core_front_glue_Out; using Care = core_front_glue_Care; using Out_S = core_front_glue_Out_S;
  using In_0 = core_front_glue_In_0; using Out_0 = core_front_glue_Out_0;
  using In_1 = core_front_glue_In_1; using Out_1 = core_front_glue_Out_1;
  using In_2 = core_front_glue_In_2; using Out_2 = core_front_glue_Out_2;
  static constexpr bool kFrameV3 = true;
  struct Q {
      // >>> YOUR REGISTERS: small registers as plain fields (default 0); every array as llmcpp::DArr<Elem, N> (read q.a[i], write d.a.at(i) = v)
    struct Steering {
      uint64_t refetch_address{}, rf_pc{};
      uint16_t rf_blk{};
      uint8_t rf_type{};
      bool refetch{}, rf_valid{}, rf_is_rvc{}, itlb_flush{}, fence_i{}, stall{};
    } steering;

    // These bundles are replaced as a unit, so retain their wire packing.
    struct PredictorUpdate {
      llmcpp::BV<512> base_pc{}, target{};
      llmcpp::u128 blk_id{};
      uint64_t br_type{}, pcpn{};
      uint8_t valid{}, is_rvc{}, actual_dir{}, pred_dir{}, alt_pred{};
    } update;

    struct FetchBundle {
      llmcpp::BV<512> inst{};
      uint16_t valid{}, page_fault_inst{}, pf_inst_hi{};
      uint8_t ftq_idx{};
    } hold;
      // <<< END OF YOUR REGISTERS
  };
  using D = Q;
  struct Tmp {
      // >>> YOUR PER-CYCLE VALUES: reset every cycle before ph_state; written by a phase, read by later phases / ph_next
    bool can_read{};
      // <<< END OF YOUR PER-CYCLE VALUES
  };
    // >>> YOUR HELPERS: static functions shared by the phases
  // Equal fetch widths make core_front2back a whole-bundle bypass or hold.
  static_assert(core_front_glue_v::FETCH_WIDTH == core_front_glue_v::BACKEND_FETCH_WIDTH);

  static constexpr llmcpp::BV<512> reset_instructions() {
    llmcpp::BV<512> inst{};
    constexpr uint64_t nop = core_front_glue_v::INST_NOP_WORD;
    for (auto& word : inst.w) word = (nop << 32) | nop;
    return inst;
  }

  static uint8_t branch_class(bool jal, bool jalr, bool branch, bool link, bool ret) {
    using namespace core_front_glue_v;
    if (link) return jalr ? BR_ICALL : BR_CALL;
    if (ret) return BR_RET;
    if (jalr) return BR_IDIRECT;
    if (jal) return BR_JAL;
    return branch ? BR_DIRECT : BR_NONCTL;
  }

  static inline __attribute__((always_inline)) void update_predictor(const In& in, unsigned valid, Q::PredictorUpdate& update) {
    using namespace core_front_glue_v;
    using namespace inst_type_e;
    update.valid = valid;
    update.alt_pred = valid & in.ftq_commit_info_resp_alt_pred;
    update.actual_dir = valid & in.rob_commit_uop_br_taken;

    // The FTQ sends unpacked arrays (lane 0 at the MSB), while the
    // predictor consumes direction and RVC as bitmasks (lane 0 at the LSB).
    static_assert(COMMIT_WIDTH == 8);
    update.is_rvc = valid & __builtin_bitreverse8(in.ftq_commit_info_resp_is_rvc);
    update.pred_dir = valid & __builtin_bitreverse8(in.ftq_commit_info_resp_pred_taken);
    const unsigned rvc_lanes = update.is_rvc;
    for (unsigned lanes = valid; lanes; lanes &= lanes - 1) {
      const unsigned lane = __builtin_ctz(lanes);
      const unsigned bit = 1u << lane;
      const auto type = rob_commit_uop_type(in.rob_commit_uop_type, lane);
      const bool jal = type == INST_JAL;
      const bool jalr = type == INST_JALR;
      const bool branch = type == INST_BR;
      const bool link = (jal || jalr) && (in.rob_commit_uop_dest_en & bit)
                        && rob_commit_uop_dest_areg(in.rob_commit_uop_dest_areg, lane) == 1;
      const auto pc = ftq_commit_info_resp_pc(in.ftq_commit_info_resp_pc, lane);
      const bool rvc = rvc_lanes & bit;
      const auto target = (jal || jalr || branch)
                          ? out_commit_entry_uop_diag_val(in.out_commit_entry_uop_diag_val, lane)
                          : pc + (rvc ? 2 : 4);
      update.actual_dir |= (jal || jalr) ? bit : 0;
      u_front__base_pc_set(update.base_pc, lane, pc);
      u_front__target_set(update.target, lane, target);
      u_front__br_type_set(update.br_type, lane,
                           branch_class(jal, jalr, branch, link, in.commit_extra_is_ret & bit));
      u_front__pcpn_set(update.pcpn, lane, ftq_commit_info_resp_pcpn<uint64_t>(in.ftq_commit_info_resp_pcpn, lane));
      u_front__blk_id_set(update.blk_id, lane, ftq_commit_info_resp_blk_id(in.ftq_commit_info_resp_blk_id, lane));
    }
  }
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 20 outputs:
    //   u_front__actual_dir u_front__alt_pred u_front__base_pc u_front__be_refetch u_front__be_refetch_address
    //   u_front__be_rf_blk u_front__be_rf_is_rvc u_front__be_rf_pc u_front__be_rf_type u_front__be_rf_valid
    //   u_front__blk_id u_front__br_type u_front__fence_i u_front__fifo_read_enable u_front__itlb_flush
    //   u_front__pcpn u_front__pred_dir u_front__target u_front__upd_is_rvc u_front__upd_valid
    const auto& steer = q.steering;
    t.can_read = !steer.stall || steer.refetch;
    out.u_front__fifo_read_enable = t.can_read;
    out.u_front__be_refetch = steer.refetch;
    out.u_front__be_refetch_address = steer.refetch_address;
    out.u_front__be_rf_valid = steer.rf_valid;
    out.u_front__be_rf_blk = steer.rf_blk;
    out.u_front__be_rf_type = steer.rf_type;
    out.u_front__be_rf_pc = steer.rf_pc;
    out.u_front__be_rf_is_rvc = steer.rf_is_rvc;
    out.u_front__itlb_flush = steer.itlb_flush;
    out.u_front__fence_i = steer.fence_i;

    const auto& upd = q.update;
    out.u_front__upd_valid = upd.valid;
    out.u_front__upd_is_rvc = upd.is_rvc;
    out.u_front__actual_dir = upd.actual_dir;
    out.u_front__pred_dir = upd.pred_dir;
    out.u_front__alt_pred = upd.alt_pred;
    out.u_front__base_pc = upd.base_pc;
    out.u_front__target = upd.target;
    out.u_front__br_type = upd.br_type;
    out.u_front__pcpn = upd.pcpn;
    out.u_front__blk_id = upd.blk_id;
    // <<< END OF YOUR STATE OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_0(const In_0& in, const Q& q, Tmp& t, Out_0& out) {
    // >>> YOUR PHASE 0 OUTPUTS: write exactly these 4 outputs:
    //   u_front__csr_status_mstatus_mpp u_front__csr_status_mstatus_mprv u_front__csr_status_mstatus_mxr
    //   u_front__csr_status_mstatus_sum
    //   inputs that become readable at this phase (35):
    //     commit_extra_is_ret csr_status_mstatus csr_status_privilege csr_status_satp dc_resp_data dc_resp_miss
    //     dc_resp_retry dc_resp_valid ftq2fe ftq_commit_info_resp_alt_pred ftq_commit_info_resp_blk_id
    //     ftq_commit_info_resp_is_rvc ftq_commit_info_resp_pc ftq_commit_info_resp_pcpn
    //     ftq_commit_info_resp_pred_taken mem_req_accepted mem_req_accepted_id mem_req_ready mem_resp_id
    //     mem_resp_valid out_commit_entry_uop_diag_val out_redirect_pc out_rf_blk out_rf_is_rvc out_rf_pc
    //     out_rf_type rob_bcast_fence rob_bcast_fence_i rob_commit_uop_br_taken rob_commit_uop_dest_areg
    //     rob_commit_uop_dest_en rob_commit_uop_type rst_n u_front__commit_tq_free u_front__commit_upd_free
    const auto mstatus = in.csr_status_mstatus;
    out.u_front__csr_status_mstatus_mpp = (mstatus >> 11) & 3;
    out.u_front__csr_status_mstatus_mprv = (mstatus >> 17) & 1;
    out.u_front__csr_status_mstatus_sum = (mstatus >> 18) & 1;
    out.u_front__csr_status_mstatus_mxr = (mstatus >> 19) & 1;
    // <<< END OF YOUR PHASE 0 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_1(const In_1& in, const Q& q, Tmp& t, Out_1& out) {
    // >>> YOUR PHASE 1 OUTPUTS: write exactly these 4 outputs:
    //   front2ftq_ftq_idx front2ftq_inst front2ftq_page_fault_inst front2ftq_pf_inst_hi
    //   inputs that become readable at this phase (14):
    //     itlb_walk_req_ready itlb_walk_resp_fault itlb_walk_resp_leaf_level itlb_walk_resp_leaf_perm
    //     itlb_walk_resp_leaf_ppn itlb_walk_resp_valid itlb_walk_resp_vpn mem_resp_data rob_bcast_interrupt
    //     rob_commit_valid u_front__out_ftq_idx u_front__out_instructions u_front__out_page_fault_inst
    //     u_front__out_pf_inst_hi
    out.front2ftq_ftq_idx = t.can_read ? in.u_front__out_ftq_idx : q.hold.ftq_idx;
    out.front2ftq_inst = t.can_read ? in.u_front__out_instructions : q.hold.inst;
    out.front2ftq_page_fault_inst = t.can_read ? in.u_front__out_page_fault_inst : q.hold.page_fault_inst;
    out.front2ftq_pf_inst_hi = t.can_read ? in.u_front__out_pf_inst_hi : q.hold.pf_inst_hi;
    // <<< END OF YOUR PHASE 1 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_2(const In_2& in, const Q& q, Tmp& t, Out_2& out) {
    // >>> YOUR PHASE 2 OUTPUTS: write exactly these 1 outputs:
    //   front2ftq_valid
    //   inputs that become readable at this phase (7):
    //     out_mispred out_rf_valid u_front__fe2ftq_pd u_front__fe2ftq_s0 u_front__fe2ftq_s2 u_front__out_lane_valid
    //     u_front__ptw_walk_flush
    out.front2ftq_valid = t.can_read ? in.u_front__out_lane_valid : q.hold.valid;
    // <<< END OF YOUR PHASE 2 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_next(const In& in, const Q& q, const Tmp& t, D& d) {
    // >>> YOUR NEXT STATE: d == q on entry; write only the registers that change (arrays: d.a.at(i) = v); read q, not d
    if (!in.rst_n) {
      d.steering = {};
      if (q.update.valid) d.update = {};
      d.hold = {reset_instructions(), 0, 0, 0, 0};
      return;
    }

    // Redirect payload is sampled even when the corresponding valid is low.
    auto& steer = d.steering;
    steer.refetch = in.out_mispred;
    steer.refetch_address = in.out_redirect_pc;
    steer.rf_valid = in.out_rf_valid;
    steer.rf_blk = in.out_rf_blk;
    steer.rf_type = in.out_rf_type;
    steer.rf_pc = in.out_rf_pc;
    steer.rf_is_rvc = in.out_rf_is_rvc;
    steer.itlb_flush = in.rob_bcast_fence;
    steer.fence_i = in.rob_bcast_fence_i;
    steer.stall = in.out_stall;

    if (t.can_read) {
      d.hold = {in.u_front__out_instructions, in.u_front__out_lane_valid,
                in.u_front__out_page_fault_inst, in.u_front__out_pf_inst_hi, in.u_front__out_ftq_idx};
    }

    // An interrupt suppresses training. Invalid lanes must have zero payloads.
    const unsigned valid = in.rob_bcast_interrupt ? 0 : in.rob_commit_valid;
    if (valid || q.update.valid) d.update = {};
    if (valid) update_predictor(in, valid, d.update);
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
static_assert(std::is_same_v<core_front_glue::In, core_front_glue_In> && std::is_same_v<core_front_glue::Out, core_front_glue_Out> && core_front_glue::kFrameV3, "core_front_glue: the generated frame was changed");
