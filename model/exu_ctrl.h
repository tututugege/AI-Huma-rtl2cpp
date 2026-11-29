// exu_ctrl model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module exu_ctrl, cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/exu_ctrl_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/exu_ctrl_ports.h"
#include "gen/exu_ctrl_views.h"   // named views of the packed ports (tools/port_views.py)
struct exu_ctrl {
  using In = exu_ctrl_In; using Out = exu_ctrl_Out; using Care = exu_ctrl_Care; using Out_S = exu_ctrl_Out_S;
  using In_0 = exu_ctrl_In_0; using Out_0 = exu_ctrl_Out_0;
  using In_1 = exu_ctrl_In_1; using Out_1 = exu_ctrl_Out_1;
  using In_2 = exu_ctrl_In_2; using Out_2 = exu_ctrl_Out_2;
  static constexpr bool kFrameV3 = true;
  struct Q {
      // >>> YOUR REGISTERS: small registers as plain fields (default 0); every array as llmcpp::DArr<Elem, N> (read q.a[i], write d.a.at(i) = v)
    // Payloads are retained across bubbles; valid records only this cycle's issue.
    llmcpp::DArr<llmcpp::BV<544>, exu_ctrl_v::ISSUE_WIDTH> slots;
    unsigned valid{};
    unsigned loaded{};  // Slots with a payload to clear on reset.
    uint16_t csr_idx{};
      // <<< END OF YOUR REGISTERS
  };
  using D = Q;
  struct Tmp {
      // >>> YOUR PER-CYCLE VALUES: reset every cycle before ph_state; written by a phase, read by later phases / ph_next
    unsigned live{};      // Issue slots surviving this cycle's flush/redirect.
    unsigned agu_raw{};   // Address requests before flush/redirect filtering.
    unsigned sdu_live{};
    unsigned bru_live{};
    bool csr_active{};
    bool csr_read{};
      // <<< END OF YOUR PER-CYCLE VALUES
  };
    // >>> YOUR HELPERS: static functions shared by the phases
    using Op = uint64_t;
    static constexpr int AguBase = exu_ctrl_v::ALU_NUM;
    static constexpr int mc_port[] = {0, 1, 2};
    static constexpr Op mc_op[] = {exu_ctrl_v::uop_op_e::UOP_MUL,
                                  exu_ctrl_v::uop_op_e::UOP_DIV,
                                  exu_ctrl_v::uop_op_e::UOP_MUL};
    static constexpr int FpBase = exu_ctrl_v::IQ_FP_PORT_BASE;
    // FU rank order is by issue port, then FU kind. Ports 2 and 3 each have I2F.
    static constexpr int fp_port[] = {2, 3, FpBase, FpBase, FpBase + 1, FpBase + 1, FpBase + 2, FpBase + 2};
    static constexpr Op fp_op[] = {
        exu_ctrl_v::uop_op_e::UOP_I2F, exu_ctrl_v::uop_op_e::UOP_I2F,
        exu_ctrl_v::uop_op_e::UOP_FMA, exu_ctrl_v::uop_op_e::UOP_FMISC,
        exu_ctrl_v::uop_op_e::UOP_FMA, exu_ctrl_v::uop_op_e::UOP_FMISC,
        exu_ctrl_v::uop_op_e::UOP_FDIV, exu_ctrl_v::uop_op_e::UOP_FMISC
    };
    static constexpr bool alu_op(unsigned op) {
        using namespace exu_ctrl_v::uop_op_e;
        // ttg_cfg_pkg::OP_MASK_ALU: integer arithmetic and system operations.
        constexpr unsigned ops = (1u << UOP_ADD) | (1u << UOP_FENCE) | (1u << UOP_ECALL)
            | (1u << UOP_EBREAK) | (1u << UOP_SFENCE_VMA) | (1u << UOP_FENCE_I)
            | (1u << UOP_MRET) | (1u << UOP_SRET) | (1u << UOP_WFI);
        return (ops >> op) & 1;
    }
    static constexpr unsigned RobSpan = 1u << exu_ctrl_v::ROB_IDX_WIDTH;

    static exu_ctrl_v::xc_inst_t slot(const Q& q, int port) {
        return {q.slots[port].w, 0};
    }

    static bool squashed(const In_0& in, unsigned idx, bool flag) {
        return in.rob_bcast_flush || (in.dec_bcast_mispred &&
            (flag == in.dec_bcast_redirect_rob_flag ? idx > in.dec_bcast_redirect_rob_idx
                                                  : idx < in.dec_bcast_redirect_rob_idx));
    }

    static bool bit(unsigned mask, int i) { return (mask >> i) & 1; }
    static bool csr_replace(unsigned func3) { return func3 == 1 || func3 == 5; }

    // Packed vectors use bit i for lane i; unpacked arrays put lane 0 at the top.
    template <int Count, int Width, class Port>
    static void pack_lane(Port& port, int i, uint64_t value) {
        port |= value << ((Count - 1 - i) * Width);
    }

    static bool branch_live(const Q& q, const Tmp& t, int i) {
        using namespace exu_ctrl_v;
        const int port = IQ_BR_PORT_BASE + i;
        if (!bit(t.live, port)) return false;
        const auto op = slot(q, port).op();
        return op == uop_op_e::UOP_JUMP || op == uop_op_e::UOP_BR;
    }

    struct Completion {
        uint64_t result{}, fresult{};
        unsigned dest_preg{}, dest_en{}, rob_idx{}, rob_flag{}, op{}, fflags{}, illegal{};
    };

    static void write_prf(exu_ctrl_v::xc_prf_wb_t_w lane, const Completion& c, bool valid) {
        lane.valid(valid);
        lane.dest_preg(c.dest_preg);
        lane.result(c.result);
        lane.fresult(c.fresult);
        lane.rob_idx(c.rob_idx);
        lane.rob_flag(c.rob_flag);
        lane.dest_en(c.dest_en);
        lane.op(c.op);
    }

    static void write_fu_completion(Out_2& out, int prf_lane, int rob_lane, const Completion& c) {
        using namespace exu_ctrl_v;
        write_prf(exe2prf_w(out.exe2prf, prf_lane), c, c.dest_en);
        const auto rob = exu2rob_w(out.exu2rob, rob_lane);
        rob.valid(1);
        rob.rob_idx(c.rob_idx);
        rob.op(c.op);
        rob.fflags(c.fflags);
        rob.illegal(c.illegal);
    }

    // A port's multi-FU mux is an OR of the completing candidates, not a priority mux.
    static void merge_mc(const In_2& in, Completion& c, int i) {
        using namespace exu_ctrl_v;
        c.result |= fu_mc_result(in.fu_mc_result, i);
        const uint64_t dest_pregs = in.fu_mc_dest_preg;
        const uint64_t rob_indices = in.fu_mc_rob_idx;
        c.dest_preg |= fu_mc_dest_preg(dest_pregs, i);
        c.dest_en |= bit(in.fu_mc_dest_en, i);
        c.rob_idx |= fu_mc_rob_idx(rob_indices, i);
        c.rob_flag |= bit(in.fu_mc_rob_flag, i);
        c.op |= mc_op[i];
    }

    static void merge_fp(const In_2& in, Completion& c, int i) {
        using namespace exu_ctrl_v;
        c.result |= fu_fp_result(in.fu_fp_result, i);
        c.fresult |= fu_fp_fresult(in.fu_fp_fresult, i);
        c.dest_preg |= fu_fp_dest_preg(in.fu_fp_dest_preg, i);
        c.dest_en |= bit(in.fu_fp_dest_en, i);
        c.rob_idx |= fu_fp_rob_idx(in.fu_fp_rob_idx, i);
        c.rob_flag |= bit(in.fu_fp_rob_flag, i);
        c.op |= fp_op[i];
        c.fflags |= fu_fp_fflags(in.fu_fp_fflags, i);
        c.illegal |= bit(in.fu_fp_illegal, i);
    }
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 51 outputs:
    //   exe2csr_wcmd exe2csr_wdata exe2lsu_sdu_req_uop_rob_flag exe2lsu_sdu_req_uop_rob_idx
    //   exe2lsu_sdu_req_uop_stq_idx exu2fu_agu_imm exu2fu_agu_src1_rdata exu2fu_alu_func3 exu2fu_alu_func7
    //   exu2fu_alu_imm exu2fu_alu_is_word exu2fu_alu_op exu2fu_alu_pc exu2fu_alu_src1_is_pc exu2fu_alu_src1_rdata
    //   exu2fu_alu_src2_is_imm exu2fu_alu_src2_rdata exu2fu_bru_ftq_is_rvc exu2fu_bru_ftq_next_pc
    //   exu2fu_bru_ftq_pred_taken exu2fu_bru_func3 exu2fu_bru_imm exu2fu_bru_op exu2fu_bru_pc exu2fu_bru_src1_en
    //   exu2fu_bru_src1_rdata exu2fu_bru_src2_rdata exu2fu_fp_dest_en exu2fu_fp_dest_preg exu2fu_fp_fsrc1
    //   exu2fu_fp_fsrc2 exu2fu_fp_fsrc3 exu2fu_fp_func3 exu2fu_fp_func7 exu2fu_fp_imm exu2fu_fp_rob_flag
    //   exu2fu_fp_rob_idx exu2fu_fp_src1_rdata exu2fu_mc_dest_en exu2fu_mc_dest_preg exu2fu_mc_func3
    //   exu2fu_mc_is_word exu2fu_mc_rob_flag exu2fu_mc_rob_idx exu2fu_mc_src1_rdata exu2fu_mc_src2_rdata
    //   exu2fu_sdu_amo_w exu2fu_sdu_func7 exu2fu_sdu_is_atomic exu2fu_sdu_src1_rdata exu2fu_sdu_src2_rdata
    using namespace exu_ctrl_v;
    out = {};
    if (!q.loaded) return;
    const auto csr = slot(q, CSR_PORT);
    out.exe2csr_wcmd = csr.func3() & 3;
    out.exe2csr_wdata = csr.src2_is_imm() ? csr.imm() : csr.src1_rdata();

    // Fan out the retained slot payloads even while their FUs are disabled.
    for (int i = 0; i < ALU_NUM; ++i) {
        const auto s = slot(q, IQ_ALU_PORT_BASE + i);
        pack_lane<ALU_NUM, UOP_TYPE_W>(out.exu2fu_alu_op, i, s.op());
        pack_lane<ALU_NUM, 3>(out.exu2fu_alu_func3, i, s.func3());
        pack_lane<ALU_NUM, 7>(out.exu2fu_alu_func7, i, s.func7());
        pack_lane<ALU_NUM, 1>(out.exu2fu_alu_src1_is_pc, i, s.src1_is_pc());
        pack_lane<ALU_NUM, 1>(out.exu2fu_alu_src2_is_imm, i, s.src2_is_imm());
        pack_lane<ALU_NUM, 1>(out.exu2fu_alu_is_word, i, s.is_word());
        exu2fu_alu_pc_set(out.exu2fu_alu_pc, i, s.pc());
        exu2fu_alu_imm_set(out.exu2fu_alu_imm, i, s.imm());
        exu2fu_alu_src1_rdata_set(out.exu2fu_alu_src1_rdata, i, s.src1_rdata());
        exu2fu_alu_src2_rdata_set(out.exu2fu_alu_src2_rdata, i, s.src2_rdata());
    }
    for (int i = 0; i < BRU_NUM; ++i) {
        const auto s = slot(q, IQ_BR_PORT_BASE + i);
        pack_lane<BRU_NUM, UOP_TYPE_W>(out.exu2fu_bru_op, i, s.op());
        pack_lane<BRU_NUM, 3>(out.exu2fu_bru_func3, i, s.func3());
        pack_lane<BRU_NUM, 1>(out.exu2fu_bru_src1_en, i, s.src1_en());
        pack_lane<BRU_NUM, 1>(out.exu2fu_bru_ftq_pred_taken, i, s.ftq_pred_taken());
        pack_lane<BRU_NUM, 1>(out.exu2fu_bru_ftq_is_rvc, i, s.ftq_is_rvc());
        exu2fu_bru_pc_set(out.exu2fu_bru_pc, i, s.pc());
        exu2fu_bru_imm_set(out.exu2fu_bru_imm, i, s.imm());
        exu2fu_bru_ftq_next_pc_set(out.exu2fu_bru_ftq_next_pc, i, s.ftq_next_pc());
        exu2fu_bru_src1_rdata_set(out.exu2fu_bru_src1_rdata, i, s.src1_rdata());
        exu2fu_bru_src2_rdata_set(out.exu2fu_bru_src2_rdata, i, s.src2_rdata());
    }
    for (int i = 0; i < N_AGU; ++i) {
        const auto s = slot(q, AguBase + i);
        exu2fu_agu_src1_rdata_set(out.exu2fu_agu_src1_rdata, i, s.src1_rdata());
        exu2fu_agu_imm_set(out.exu2fu_agu_imm, i, s.imm());
    }
    for (int i = 0; i < N_SDU; ++i) {
        const auto s = slot(q, IQ_STD_PORT_BASE + i);
        out.exe2lsu_sdu_req_uop_rob_flag |= s.rob_flag() << i;
        pack_lane<N_SDU, ROB_IDX_WIDTH>(out.exe2lsu_sdu_req_uop_rob_idx, i, s.rob_idx());
        pack_lane<N_SDU, STQ_IDX_WIDTH>(out.exe2lsu_sdu_req_uop_stq_idx, i, s.stq_idx());
        pack_lane<N_SDU, 1>(out.exu2fu_sdu_is_atomic, i, s.is_atomic());
        pack_lane<N_SDU, 1>(out.exu2fu_sdu_amo_w, i, (s.func3() == 2));
        pack_lane<N_SDU, 7>(out.exu2fu_sdu_func7, i, s.func7());
        exu2fu_sdu_src1_rdata_set(out.exu2fu_sdu_src1_rdata, i, s.src1_rdata());
        exu2fu_sdu_src2_rdata_set(out.exu2fu_sdu_src2_rdata, i, s.src2_rdata());
    }
    for (int i = 0; i < N_MC; ++i) {
        const auto s = slot(q, mc_port[i]);
        pack_lane<N_MC, 3>(out.exu2fu_mc_func3, i, s.func3());
        pack_lane<N_MC, 1>(out.exu2fu_mc_is_word, i, s.is_word());
        out.exu2fu_mc_dest_en |= s.dest_en() << i;
        pack_lane<N_MC, PRF_IDX_WIDTH>(out.exu2fu_mc_dest_preg, i, s.dest_preg());
        out.exu2fu_mc_rob_flag |= s.rob_flag() << i;
        pack_lane<N_MC, ROB_IDX_WIDTH>(out.exu2fu_mc_rob_idx, i, s.rob_idx());
        exu2fu_mc_src1_rdata_set(out.exu2fu_mc_src1_rdata, i, s.src1_rdata());
        exu2fu_mc_src2_rdata_set(out.exu2fu_mc_src2_rdata, i, s.src2_rdata());
    }
    for (int i = 0; i < N_FPU; ++i) {
        const auto s = slot(q, fp_port[i]);
        pack_lane<N_FPU, 3>(out.exu2fu_fp_func3, i, s.func3());
        pack_lane<N_FPU, 7>(out.exu2fu_fp_func7, i, s.func7());
        out.exu2fu_fp_dest_en |= s.dest_en() << i;
        out.exu2fu_fp_rob_flag |= s.rob_flag() << i;
        pack_lane<N_FPU, ROB_IDX_WIDTH>(out.exu2fu_fp_rob_idx, i, s.rob_idx());
        exu2fu_fp_dest_preg_set(out.exu2fu_fp_dest_preg, i, s.dest_preg());
        exu2fu_fp_imm_set(out.exu2fu_fp_imm, i, s.imm());
        exu2fu_fp_src1_rdata_set(out.exu2fu_fp_src1_rdata, i, s.src1_rdata());
        exu2fu_fp_fsrc1_set(out.exu2fu_fp_fsrc1, i, s.fsrc1());
        exu2fu_fp_fsrc2_set(out.exu2fu_fp_fsrc2, i, s.fsrc2());
        exu2fu_fp_fsrc3_set(out.exu2fu_fp_fsrc3, i, s.fsrc3());
    }
    // <<< END OF YOUR STATE OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_0(const In_0& in, const Q& q, Tmp& t, Out_0& out) {
    // >>> YOUR PHASE 0 OUTPUTS: write exactly these 6 outputs:
    //   exe2csr_idx exe2csr_we exe2lsu_sdu_req_valid exu2fu_flush_br exu2fu_fp_en exu2fu_mc_en
    //   inputs that become readable at this phase (11):
    //     dec_bcast_mispred dec_bcast_redirect_rob_flag dec_bcast_redirect_rob_idx lsu2exe_sta_wb_uop_diag_val
    //     lsu2exe_sta_wb_uop_page_fault_store lsu2exe_sta_wb_uop_result lsu2exe_sta_wb_uop_rob_flag
    //     lsu2exe_sta_wb_uop_rob_idx lsu2exe_sta_wb_valid rob_bcast_flush rst_n
    using namespace exu_ctrl_v;
    using namespace uop_op_e;
    out = {};
    out.exu2fu_flush_br = !in.rob_bcast_flush && in.dec_bcast_mispred;
    if (!q.valid) return;
    t.live = in.rob_bcast_flush ? 0 : q.valid;
    if (out.exu2fu_flush_br) {
        for (unsigned p = t.live; p; p &= p - 1) {
            const int port = __builtin_ctz(p);
            const auto s = slot(q, port);
            if (squashed(in, s.rob_idx(), s.rob_flag())) t.live &= ~(1u << port);
        }
    }

    const auto csr = slot(q, CSR_PORT);
    t.csr_active = bit(t.live, CSR_PORT) && csr.op() == UOP_CSR;
    if (t.csr_active) {
        const bool replace = csr_replace(csr.func3());
        t.csr_read = !replace || csr.dest_preg() != 0;
        out.exe2csr_idx = q.csr_idx;
        out.exe2csr_we = replace || csr.imm() != 0;
    }
    for (int i = 0; i < N_MC; ++i)
        if (bit(t.live, mc_port[i]) && slot(q, mc_port[i]).op() == mc_op[i]) out.exu2fu_mc_en |= 1u << i;
    for (int i = 0; i < N_FPU; ++i)
        if (bit(t.live, fp_port[i]) && slot(q, fp_port[i]).op() == fp_op[i]) out.exu2fu_fp_en |= 1u << i;
    for (int i = 0; i < N_SDU; ++i) {
        const int port = IQ_STD_PORT_BASE + i;
        if (bit(t.live, port) && slot(q, port).op() == UOP_STD) out.exe2lsu_sdu_req_valid |= 1u << i;
    }
    t.sdu_live = out.exe2lsu_sdu_req_valid;
    for (int i = 0; i < BRU_NUM; ++i)
        if (branch_live(q, t, i)) t.bru_live |= 1u << i;
    for (int i = 0; i < N_AGU; ++i) {
        const int port = AguBase + i;
        if (!bit(q.valid, port)) continue;
        const auto op = slot(q, port).op();
        if (op == UOP_LOAD || op == UOP_STA) t.agu_raw |= 1u << i;
    }
    // <<< END OF YOUR PHASE 0 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_1(const In_1& in, const Q& q, Tmp& t, Out_1& out) {
    // >>> YOUR PHASE 1 OUTPUTS: write exactly these 10 outputs:
    //   exe2lsu_agu exe2lsu_sdu_req_uop_result exu2id_br_is_rvc exu2id_br_pc exu2id_ftq_idx exu2id_ftq_offset
    //   exu2id_mispred exu2id_redirect_pc exu2id_redirect_rob_flag exu2id_redirect_rob_idx
    //   inputs that become readable at this phase (33):
    //     csr2exe_rdata fu_agu_result fu_bru_br_taken fu_bru_diag_val fu_bru_mispred fu_fp_dest_en fu_fp_dest_preg
    //     fu_fp_fflags fu_fp_fresult fu_fp_illegal fu_fp_result fu_fp_rob_flag fu_fp_rob_idx fu_mc_dest_en
    //     fu_mc_dest_preg fu_mc_result fu_mc_rob_flag fu_mc_rob_idx fu_sdu_result lsu2exe_wb_uop_dest_en
    //     lsu2exe_wb_uop_dest_preg lsu2exe_wb_uop_diag_val lsu2exe_wb_uop_flush_pipe lsu2exe_wb_uop_is_w
    //     lsu2exe_wb_uop_page_fault_load lsu2exe_wb_uop_page_fault_store lsu2exe_wb_uop_result
    //     lsu2exe_wb_uop_rob_defer lsu2exe_wb_uop_rob_flag lsu2exe_wb_uop_rob_idx lsu2exe_wb_valid prf2exe_csr_idx
    //     prf2exe_valid
    using namespace exu_ctrl_v;
    out = {};
    out.exe2lsu_sdu_req_uop_result = in.fu_sdu_result;
    for (int i = 0; i < N_AGU; ++i) {
        const auto s = slot(q, AguBase + i);
        const auto request = exe2lsu_agu_w(out.exe2lsu_agu, i);
        request.valid(bit(t.agu_raw, i) && bit(t.live, AguBase + i));
        request.raw(bit(t.agu_raw, i));
        request.op(s.op());
        request.result(fu_agu_result(in.fu_agu_result, i));
        request.dest_preg(s.dest_preg());
        request.func3(s.func3());
        request.is_atomic(s.is_atomic());
        request.amo_op(s.func7() >> 2);
        request.rob_idx(s.rob_idx());
        request.rob_flag(s.rob_flag());
        request.stq_idx(s.stq_idx());
        request.stq_flag(s.stq_flag());
        request.ldq_idx(s.ldq_idx());
    }

    // Two BRUs: resolve the oldest wrong prediction, breaking ties toward BRU 0.
    const uint64_t mispredictions = in.fu_bru_mispred;
    const bool wrong0 = fu_bru_mispred(mispredictions, 0) && bit(t.bru_live, 0);
    const bool wrong1 = fu_bru_mispred(mispredictions, 1) && bit(t.bru_live, 1);
    out.exu2id_mispred = wrong0 || wrong1;
    if (!out.exu2id_mispred) return;
    unsigned selected = wrong0 ? 1 : 2;
    if (wrong0 && wrong1) {
        const auto b0 = slot(q, IQ_BR_PORT_BASE);
        const auto b1 = slot(q, IQ_BR_PORT_BASE + 1);
        const unsigned age0 = b0.rob_flag() * RobSpan + b0.rob_idx();
        const unsigned age1 = b1.rob_flag() * RobSpan + b1.rob_idx();
        const unsigned gap = (age1 - age0) & (2 * RobSpan - 1);
        // Exactly half a ring apart, neither is older and the mux ORs both.
        selected = gap == RobSpan ? 3 : (gap > RobSpan ? 2 : 1);
    }
    for (; selected; selected &= selected - 1) {
        const int winner = __builtin_ctz(selected);
        const auto s = slot(q, IQ_BR_PORT_BASE + winner);
        out.exu2id_redirect_pc |= fu_bru_diag_val(in.fu_bru_diag_val, winner);
        out.exu2id_redirect_rob_idx |= s.rob_idx();
        out.exu2id_redirect_rob_flag |= s.rob_flag();
        out.exu2id_ftq_idx |= s.ftq_idx();
        out.exu2id_ftq_offset |= s.ftq_offset();
        out.exu2id_br_pc |= s.pc();
        out.exu2id_br_is_rvc |= s.ftq_is_rvc();
    }
    // <<< END OF YOUR PHASE 1 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_2(const In_2& in, const Q& q, Tmp& t, Out_2& out) {
    // >>> YOUR PHASE 2 OUTPUTS: write exactly these 2 outputs:
    //   exe2prf exu2rob
    //   inputs that become readable at this phase (3):
    //     fu_alu_result fu_fp_complete fu_mc_complete
    using namespace exu_ctrl_v;
    using namespace uop_op_e;
    out = {};

    // Integer writeback can come from this cycle's ALU/CSR slot or a late MUL/DIV/I2F.
    constexpr int first_alu_only = 4;
    constexpr unsigned shared_alu_ports = (1u << first_alu_only) - 1;
    constexpr int i2f_base = fp_port[0];
    const unsigned i2f_ports = (in.fu_fp_complete & 3u) << i2f_base;
    for (unsigned p = (t.live & shared_alu_ports) | in.fu_mc_complete | i2f_ports; p; p &= p - 1) {
        const int i = __builtin_ctz(p);
        const auto s = slot(q, IQ_ALU_PORT_BASE + i);
        const bool alu = bit(t.live, i) && alu_op(s.op());
        const bool csr = i == CSR_PORT && t.csr_active;
        const bool mc = bit(in.fu_mc_complete, i);
        const bool i2f = bit(i2f_ports, i);
        if (!(alu || csr || mc || i2f)) continue;

        Completion c;
        if (alu || csr) {
            c.result = alu ? fu_alu_result(in.fu_alu_result, i) : 0;
            c.dest_preg = s.dest_preg();
            c.dest_en = s.dest_en();
            c.rob_idx = s.rob_idx();
            c.rob_flag = s.rob_flag();
            c.op = s.op();
        }
        if (mc) merge_mc(in, c, i);
        if (i2f) merge_fp(in, c, i - i2f_base);
        if (csr && t.csr_read) c.result = in.csr2exe_rdata;
        write_fu_completion(out, WB_ALU_BASE + i, ROB_WB_ALU_BASE + i, c);
    }
    for (int i = first_alu_only; i < ALU_NUM; ++i) {
        const auto s = slot(q, IQ_ALU_PORT_BASE + i);
        const bool valid = bit(t.live, i) && alu_op(s.op());
        Completion c;
        c.result = fu_alu_result(in.fu_alu_result, i);
        c.dest_preg = s.dest_preg();
        c.dest_en = s.dest_en();
        c.rob_idx = s.rob_idx();
        c.rob_flag = s.rob_flag();
        c.op = s.op();
        write_prf(exe2prf_w(out.exe2prf, WB_ALU_BASE + i), c, valid && c.dest_en);
        const auto rob = exu2rob_w(out.exu2rob, ROB_WB_ALU_BASE + i);
        rob.valid(valid);
        rob.rob_idx(c.rob_idx);
        rob.op(c.op);
    }
    for (int i = 0; i < WB_LANES - WB_FP_BASE; ++i) {
        const int first = 2 + 2 * i;  // Skip the two I2F ranks; two candidates per FP port.
        const unsigned complete = (in.fu_fp_complete >> first) & 3;
        if (!complete) continue;
        Completion c;
        if (complete & 1) merge_fp(in, c, first);
        if (complete & 2) merge_fp(in, c, first + 1);
        write_fu_completion(out, WB_FP_BASE + i, ROB_WB_FP_BASE + i, c);
    }

    // LSU payloads are unconditional. Only the ROB valid bit is filtered here.
    const uint64_t load_rob_indices = in.lsu2exe_wb_uop_rob_idx;
    for (int i = 0; i < LSU_LOAD_WB_WIDTH; ++i) {
        Completion c;
        c.op = UOP_LOAD;
        c.result = lsu2exe_wb_uop_result(in.lsu2exe_wb_uop_result, i);
        c.fresult = bit(in.lsu2exe_wb_uop_is_w, i) ? c.result | 0xffffffff00000000ull : c.result;
        c.rob_idx = lsu2exe_wb_uop_rob_idx(load_rob_indices, i);
        c.rob_flag = bit(in.lsu2exe_wb_uop_rob_flag, i);
        c.dest_preg = lsu2exe_wb_uop_dest_preg(in.lsu2exe_wb_uop_dest_preg, i);
        c.dest_en = bit(in.lsu2exe_wb_uop_dest_en, i);
        const bool valid = bit(in.lsu2exe_wb_valid, i);
        write_prf(exe2prf_w(out.exe2prf, WB_LD_BASE + i), c, valid);
        const auto rob = exu2rob_w(out.exu2rob, ROB_WB_LD_BASE + i);
        rob.valid(valid && !squashed(in, c.rob_idx, c.rob_flag));
        rob.rob_idx(c.rob_idx);
        rob.op(c.op);
        rob.result(c.result);
        rob.page_fault_load(bit(in.lsu2exe_wb_uop_page_fault_load, i));
        rob.page_fault_store(bit(in.lsu2exe_wb_uop_page_fault_store, i));
        rob.rob_defer(bit(in.lsu2exe_wb_uop_rob_defer, i));
        rob.flush_pipe(bit(in.lsu2exe_wb_uop_flush_pipe, i));
    }
    const uint64_t store_rob_indices = in.lsu2exe_sta_wb_uop_rob_idx;
    for (int i = 0; i < LSU_STA_COUNT; ++i) {
        const auto rob = exu2rob_w(out.exu2rob, ROB_WB_STA_BASE + i);
        const auto idx = lsu2exe_sta_wb_uop_rob_idx(store_rob_indices, i);
        const bool flag = bit(in.lsu2exe_sta_wb_uop_rob_flag, i);
        rob.valid(bit(in.lsu2exe_sta_wb_valid, i) && !squashed(in, idx, flag));
        rob.rob_idx(idx);
        rob.op(UOP_STA);
        rob.result(lsu2exe_sta_wb_uop_result(in.lsu2exe_sta_wb_uop_result, i));
        rob.page_fault_store(bit(in.lsu2exe_sta_wb_uop_page_fault_store, i));
    }

    // Single-FU ports pass stale metadata through even when no FU completed.
    for (int i = 0; i < N_SDU; ++i) {
        const auto s = slot(q, IQ_STD_PORT_BASE + i);
        const auto rob = exu2rob_w(out.exu2rob, ROB_WB_STD_BASE + i);
        rob.valid(bit(t.sdu_live, i));
        rob.rob_idx(s.rob_idx());
        rob.op(s.op());
    }
    const uint64_t branches_taken = in.fu_bru_br_taken;
    for (int i = 0; i < BRU_NUM; ++i) {
        const auto s = slot(q, IQ_BR_PORT_BASE + i);
        const auto rob = exu2rob_w(out.exu2rob, ROB_WB_BR_BASE + i);
        rob.valid(bit(t.bru_live, i));
        rob.rob_idx(s.rob_idx());
        rob.op(s.op());
        rob.br_taken(fu_bru_br_taken(branches_taken, i));
    }
    // <<< END OF YOUR PHASE 2 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_next(const In& in, const Q& q, const Tmp& t, D& d) {
    // >>> YOUR NEXT STATE: d == q on entry; write only the registers that change (arrays: d.a.at(i) = v); read q, not d
    using namespace exu_ctrl_v;
    d.valid = 0;
    if (!in.rst_n) {
        for (unsigned p = q.loaded; p; p &= p - 1) d.slots.at(__builtin_ctz(p)) = {};
        d.loaded = 0;
        d.csr_idx = 0;
        return;
    }
    if (in.rob_bcast_flush) return;
    for (unsigned p = in.prf2exe_valid; p; p &= p - 1) {
        const int port = __builtin_ctz(p);
        const auto uop = prf2exe_uop(in.prf2exe_uop, port);
        if (in.dec_bcast_mispred && squashed(in, uop.rob_idx(), uop.rob_flag())) continue;
        auto& dst = d.slots.at(port);
        // Copy the packed slot in words; the final word has only 32 payload bits.
        for (unsigned off = 0; off < 512; off += 64) dst.w[off / 64] = pv_get(uop.w, uop.o + off, 64);
        dst.w[8] = pv_get(uop.w, uop.o + 512, 32);
        d.valid |= 1u << port;
        if (port == CSR_PORT && uop.op() == uop_op_e::UOP_CSR) d.csr_idx = in.prf2exe_csr_idx;
    }
    d.loaded = q.loaded | d.valid;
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
static_assert(std::is_same_v<exu_ctrl::In, exu_ctrl_In> && std::is_same_v<exu_ctrl::Out, exu_ctrl_Out> && exu_ctrl::kFrameV3, "exu_ctrl: the generated frame was changed");
