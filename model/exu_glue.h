// exu_glue model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module exu__glue (the module exu with its child units cut out; their ports are the child__port fields), cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/exu_glue_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/exu_glue_ports.h"
#include "gen/exu_glue_views.h"   // named views of the packed ports (tools/port_views.py)
struct exu_glue {
  using In = exu_glue_In; using Out = exu_glue_Out; using Care = exu_glue_Care; using Out_S = exu_glue_Out_S;
  using In_0 = exu_glue_In_0; using Out_0 = exu_glue_Out_0;
  using In_1 = exu_glue_In_1; using Out_1 = exu_glue_Out_1;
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
    static uint64_t extend_imm(uint64_t imm) {
      constexpr uint64_t sign = 1ull << 31;
      return (imm ^ sign) - sign;
    }

    static bool branch_condition(unsigned func3, uint64_t a, uint64_t b) {
      constexpr uint64_t sign = 1ull << 63;
      switch (func3) {
        case 0: return a == b;                     // BEQ
        case 1: return a != b;                     // BNE
        case 4: return (a ^ sign) < (b ^ sign);    // BLT
        case 5: return (a ^ sign) >= (b ^ sign);   // BGE
        case 6: return a < b;                      // BLTU
        case 7: return a >= b;                     // BGEU
        default: return true;
      }
    }

    static uint64_t atomic_store(unsigned op, bool word, uint64_t a, uint64_t b) {
      using namespace exu_glue_v;
      switch (op) {
        case AMO_ADD: return a + b;
        case AMO_XOR: return a ^ b;
        case AMO_AND: return a & b;
        case AMO_OR: return a | b;
        case AMO_MIN:
        case AMO_MAX:
        case AMO_MINU:
        case AMO_MAXU: {
          // AMO.W compares the low words but returns the full selected operand.
          const uint64_t mask = word ? 0xffffffffull : ~0ull;
          const bool signed_op = op == AMO_MIN || op == AMO_MAX;
          const uint64_t sign = signed_op ? (1ull << (word ? 31 : 63)) : 0;
          const bool less = ((a & mask) ^ sign) < ((b & mask) ^ sign);
          const bool max_op = op == AMO_MAX || op == AMO_MAXU;
          return less != max_op ? a : b;
        }
        default: return b;
      }
    }
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 0 outputs:
    //   (none)
    // <<< END OF YOUR STATE OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_0(const In_0& in, const Q& q, Tmp& t, Out_0& out) {
    // >>> YOUR PHASE 0 OUTPUTS: write exactly these 194 outputs:
    //   g_alu_0___u_alu__func3 g_alu_0___u_alu__func7 g_alu_0___u_alu__imm g_alu_0___u_alu__is_word
    //   g_alu_0___u_alu__op g_alu_0___u_alu__pc g_alu_0___u_alu__src1_is_pc g_alu_0___u_alu__src1_rdata
    //   g_alu_0___u_alu__src2_is_imm g_alu_0___u_alu__src2_rdata g_alu_1___u_alu__func3 g_alu_1___u_alu__func7
    //   g_alu_1___u_alu__imm g_alu_1___u_alu__is_word g_alu_1___u_alu__op g_alu_1___u_alu__pc
    //   g_alu_1___u_alu__src1_is_pc g_alu_1___u_alu__src1_rdata g_alu_1___u_alu__src2_is_imm
    //   g_alu_1___u_alu__src2_rdata g_alu_2___u_alu__func3 g_alu_2___u_alu__func7 g_alu_2___u_alu__imm
    //   g_alu_2___u_alu__is_word g_alu_2___u_alu__op g_alu_2___u_alu__pc g_alu_2___u_alu__src1_is_pc
    //   g_alu_2___u_alu__src1_rdata g_alu_2___u_alu__src2_is_imm g_alu_2___u_alu__src2_rdata g_alu_3___u_alu__func3
    //   g_alu_3___u_alu__func7 g_alu_3___u_alu__imm g_alu_3___u_alu__is_word g_alu_3___u_alu__op g_alu_3___u_alu__pc
    //   g_alu_3___u_alu__src1_is_pc g_alu_3___u_alu__src1_rdata g_alu_3___u_alu__src2_is_imm
    //   g_alu_3___u_alu__src2_rdata g_alu_4___u_alu__func3 g_alu_4___u_alu__func7 g_alu_4___u_alu__imm
    //   g_alu_4___u_alu__is_word g_alu_4___u_alu__op g_alu_4___u_alu__pc g_alu_4___u_alu__src1_is_pc
    //   g_alu_4___u_alu__src1_rdata g_alu_4___u_alu__src2_is_imm g_alu_4___u_alu__src2_rdata g_alu_5___u_alu__func3
    //   g_alu_5___u_alu__func7 g_alu_5___u_alu__imm g_alu_5___u_alu__is_word g_alu_5___u_alu__op g_alu_5___u_alu__pc
    //   g_alu_5___u_alu__src1_is_pc g_alu_5___u_alu__src1_rdata g_alu_5___u_alu__src2_is_imm
    //   g_alu_5___u_alu__src2_rdata g_div_0___u_div__dest_en g_div_0___u_div__dest_preg g_div_0___u_div__en
    //   g_div_0___u_div__func3 g_div_0___u_div__is_word g_div_0___u_div__rob_flag g_div_0___u_div__rob_idx
    //   g_div_0___u_div__src1_rdata g_div_0___u_div__src2_rdata g_mul_0___u_mul__dest_en g_mul_0___u_mul__dest_preg
    //   g_mul_0___u_mul__en g_mul_0___u_mul__func3 g_mul_0___u_mul__is_word g_mul_0___u_mul__rob_flag
    //   g_mul_0___u_mul__rob_idx g_mul_0___u_mul__src1_rdata g_mul_0___u_mul__src2_rdata g_mul_1___u_mul__dest_en
    //   g_mul_1___u_mul__dest_preg g_mul_1___u_mul__en g_mul_1___u_mul__func3 g_mul_1___u_mul__is_word
    //   g_mul_1___u_mul__rob_flag g_mul_1___u_mul__rob_idx g_mul_1___u_mul__src1_rdata g_mul_1___u_mul__src2_rdata
    //   g_unit_0___g_pipe__u_fp__dest_en g_unit_0___g_pipe__u_fp__dest_preg g_unit_0___g_pipe__u_fp__en
    //   g_unit_0___g_pipe__u_fp__fsrc1 g_unit_0___g_pipe__u_fp__fsrc2 g_unit_0___g_pipe__u_fp__fsrc3
    //   g_unit_0___g_pipe__u_fp__func3 g_unit_0___g_pipe__u_fp__imm g_unit_0___g_pipe__u_fp__rob_flag
    //   g_unit_0___g_pipe__u_fp__rob_idx g_unit_0___g_pipe__u_fp__src1_rdata g_unit_1___g_pipe__u_fp__dest_en
    //   g_unit_1___g_pipe__u_fp__dest_preg g_unit_1___g_pipe__u_fp__en g_unit_1___g_pipe__u_fp__fsrc1
    //   g_unit_1___g_pipe__u_fp__fsrc2 g_unit_1___g_pipe__u_fp__fsrc3 g_unit_1___g_pipe__u_fp__func3
    //   g_unit_1___g_pipe__u_fp__imm g_unit_1___g_pipe__u_fp__rob_flag g_unit_1___g_pipe__u_fp__rob_idx
    //   g_unit_1___g_pipe__u_fp__src1_rdata g_unit_2___g_pipe__u_fp__dest_en g_unit_2___g_pipe__u_fp__dest_preg
    //   g_unit_2___g_pipe__u_fp__en g_unit_2___g_pipe__u_fp__fsrc1 g_unit_2___g_pipe__u_fp__fsrc2
    //   g_unit_2___g_pipe__u_fp__fsrc3 g_unit_2___g_pipe__u_fp__func3 g_unit_2___g_pipe__u_fp__imm
    //   g_unit_2___g_pipe__u_fp__rob_flag g_unit_2___g_pipe__u_fp__rob_idx g_unit_2___g_pipe__u_fp__src1_rdata
    //   g_unit_3___g_pipe__u_fp__dest_en g_unit_3___g_pipe__u_fp__dest_preg g_unit_3___g_pipe__u_fp__en
    //   g_unit_3___g_pipe__u_fp__fsrc1 g_unit_3___g_pipe__u_fp__fsrc2 g_unit_3___g_pipe__u_fp__fsrc3
    //   g_unit_3___g_pipe__u_fp__func3 g_unit_3___g_pipe__u_fp__imm g_unit_3___g_pipe__u_fp__rob_flag
    //   g_unit_3___g_pipe__u_fp__rob_idx g_unit_3___g_pipe__u_fp__src1_rdata g_unit_4___g_pipe__u_fp__dest_en
    //   g_unit_4___g_pipe__u_fp__dest_preg g_unit_4___g_pipe__u_fp__en g_unit_4___g_pipe__u_fp__fsrc1
    //   g_unit_4___g_pipe__u_fp__fsrc2 g_unit_4___g_pipe__u_fp__fsrc3 g_unit_4___g_pipe__u_fp__func3
    //   g_unit_4___g_pipe__u_fp__imm g_unit_4___g_pipe__u_fp__rob_flag g_unit_4___g_pipe__u_fp__rob_idx
    //   g_unit_4___g_pipe__u_fp__src1_rdata g_unit_5___g_pipe__u_fp__dest_en g_unit_5___g_pipe__u_fp__dest_preg
    //   g_unit_5___g_pipe__u_fp__en g_unit_5___g_pipe__u_fp__fsrc1 g_unit_5___g_pipe__u_fp__fsrc2
    //   g_unit_5___g_pipe__u_fp__fsrc3 g_unit_5___g_pipe__u_fp__func3 g_unit_5___g_pipe__u_fp__imm
    //   g_unit_5___g_pipe__u_fp__rob_flag g_unit_5___g_pipe__u_fp__rob_idx g_unit_5___g_pipe__u_fp__src1_rdata
    //   g_unit_6___g_div__u_fp__dest_en g_unit_6___g_div__u_fp__dest_preg g_unit_6___g_div__u_fp__en
    //   g_unit_6___g_div__u_fp__fsrc1 g_unit_6___g_div__u_fp__fsrc2 g_unit_6___g_div__u_fp__fsrc3
    //   g_unit_6___g_div__u_fp__func3 g_unit_6___g_div__u_fp__func7 g_unit_6___g_div__u_fp__imm
    //   g_unit_6___g_div__u_fp__rob_flag g_unit_6___g_div__u_fp__rob_idx g_unit_6___g_div__u_fp__src1_rdata
    //   g_unit_7___g_pipe__u_fp__dest_en g_unit_7___g_pipe__u_fp__dest_preg g_unit_7___g_pipe__u_fp__en
    //   g_unit_7___g_pipe__u_fp__fsrc1 g_unit_7___g_pipe__u_fp__fsrc2 g_unit_7___g_pipe__u_fp__fsrc3
    //   g_unit_7___g_pipe__u_fp__func3 g_unit_7___g_pipe__u_fp__imm g_unit_7___g_pipe__u_fp__rob_flag
    //   g_unit_7___g_pipe__u_fp__rob_idx g_unit_7___g_pipe__u_fp__src1_rdata u_ctrl__fu_agu_result
    //   u_ctrl__fu_bru_br_taken u_ctrl__fu_bru_diag_val u_ctrl__fu_bru_mispred u_ctrl__fu_fp_dest_en
    //   u_ctrl__fu_fp_dest_preg u_ctrl__fu_fp_fflags u_ctrl__fu_fp_fresult u_ctrl__fu_fp_illegal
    //   u_ctrl__fu_fp_result u_ctrl__fu_fp_rob_flag u_ctrl__fu_fp_rob_idx u_ctrl__fu_mc_dest_en
    //   u_ctrl__fu_mc_dest_preg u_ctrl__fu_mc_result u_ctrl__fu_mc_rob_flag u_ctrl__fu_mc_rob_idx
    //   u_ctrl__fu_sdu_result
    //   inputs that become readable at this phase (146):
    //     csr2exe_frm dec_bcast_mispred dec_bcast_redirect_rob_flag dec_bcast_redirect_rob_idx
    //     g_div_0___u_div__done_dest_en g_div_0___u_div__done_dest_preg g_div_0___u_div__done_rob_flag
    //     g_div_0___u_div__done_rob_idx g_div_0___u_div__result g_div_0___u_div__wake_preg
    //     g_mul_0___u_mul__done_dest_en g_mul_0___u_mul__done_dest_preg g_mul_0___u_mul__done_rob_flag
    //     g_mul_0___u_mul__done_rob_idx g_mul_0___u_mul__result g_mul_1___u_mul__done_dest_en
    //     g_mul_1___u_mul__done_dest_preg g_mul_1___u_mul__done_rob_flag g_mul_1___u_mul__done_rob_idx
    //     g_mul_1___u_mul__result g_unit_0___g_pipe__u_fp__done_dest_en g_unit_0___g_pipe__u_fp__done_dest_preg
    //     g_unit_0___g_pipe__u_fp__done_rob_flag g_unit_0___g_pipe__u_fp__done_rob_idx
    //     g_unit_0___g_pipe__u_fp__fflags g_unit_0___g_pipe__u_fp__fresult g_unit_0___g_pipe__u_fp__illegal
    //     g_unit_1___g_pipe__u_fp__done_dest_en g_unit_1___g_pipe__u_fp__done_dest_preg
    //     g_unit_1___g_pipe__u_fp__done_rob_flag g_unit_1___g_pipe__u_fp__done_rob_idx
    //     g_unit_1___g_pipe__u_fp__fflags g_unit_1___g_pipe__u_fp__fresult g_unit_1___g_pipe__u_fp__illegal
    //     g_unit_2___g_pipe__u_fp__done_dest_en g_unit_2___g_pipe__u_fp__done_dest_preg
    //     g_unit_2___g_pipe__u_fp__done_rob_flag g_unit_2___g_pipe__u_fp__done_rob_idx
    //     g_unit_2___g_pipe__u_fp__fflags g_unit_2___g_pipe__u_fp__fresult g_unit_2___g_pipe__u_fp__illegal
    //     g_unit_3___g_pipe__u_fp__done_dest_en g_unit_3___g_pipe__u_fp__done_dest_preg
    //     g_unit_3___g_pipe__u_fp__done_rob_flag g_unit_3___g_pipe__u_fp__done_rob_idx
    //     g_unit_3___g_pipe__u_fp__fflags g_unit_3___g_pipe__u_fp__fresult g_unit_3___g_pipe__u_fp__illegal
    //     g_unit_4___g_pipe__u_fp__done_dest_en g_unit_4___g_pipe__u_fp__done_dest_preg
    //     g_unit_4___g_pipe__u_fp__done_rob_flag g_unit_4___g_pipe__u_fp__done_rob_idx
    //     g_unit_4___g_pipe__u_fp__fflags g_unit_4___g_pipe__u_fp__fresult g_unit_4___g_pipe__u_fp__illegal
    //     g_unit_5___g_pipe__u_fp__done_dest_en g_unit_5___g_pipe__u_fp__done_dest_preg
    //     g_unit_5___g_pipe__u_fp__done_rob_flag g_unit_5___g_pipe__u_fp__done_rob_idx
    //     g_unit_5___g_pipe__u_fp__fflags g_unit_5___g_pipe__u_fp__fresult g_unit_5___g_pipe__u_fp__illegal
    //     g_unit_6___g_div__u_fp__done_dest_en g_unit_6___g_div__u_fp__done_dest_preg
    //     g_unit_6___g_div__u_fp__done_rob_flag g_unit_6___g_div__u_fp__done_rob_idx g_unit_6___g_div__u_fp__fflags
    //     g_unit_6___g_div__u_fp__fresult g_unit_6___g_div__u_fp__illegal g_unit_7___g_pipe__u_fp__done_dest_en
    //     g_unit_7___g_pipe__u_fp__done_dest_preg g_unit_7___g_pipe__u_fp__done_rob_flag
    //     g_unit_7___g_pipe__u_fp__done_rob_idx g_unit_7___g_pipe__u_fp__fflags g_unit_7___g_pipe__u_fp__fresult
    //     g_unit_7___g_pipe__u_fp__illegal lsu2exe_sta_wb_uop_diag_val lsu2exe_sta_wb_uop_page_fault_store
    //     lsu2exe_sta_wb_uop_result lsu2exe_sta_wb_uop_rob_flag lsu2exe_sta_wb_uop_rob_idx lsu2exe_sta_wb_valid
    //     prf2exe_csr_idx prf2exe_valid rob_bcast_flush rst_n u_ctrl__exe2csr_idx u_ctrl__exe2csr_wcmd
    //     u_ctrl__exe2csr_wdata u_ctrl__exe2csr_we u_ctrl__exe2lsu_sdu_req_uop_rob_flag
    //     u_ctrl__exe2lsu_sdu_req_uop_rob_idx u_ctrl__exe2lsu_sdu_req_uop_stq_idx u_ctrl__exe2lsu_sdu_req_valid
    //     u_ctrl__exu2fu_agu_imm u_ctrl__exu2fu_agu_src1_rdata u_ctrl__exu2fu_alu_func3 u_ctrl__exu2fu_alu_func7
    //     u_ctrl__exu2fu_alu_imm u_ctrl__exu2fu_alu_is_word u_ctrl__exu2fu_alu_op u_ctrl__exu2fu_alu_pc
    //     u_ctrl__exu2fu_alu_src1_is_pc u_ctrl__exu2fu_alu_src1_rdata u_ctrl__exu2fu_alu_src2_is_imm
    //     u_ctrl__exu2fu_alu_src2_rdata u_ctrl__exu2fu_bru_ftq_is_rvc u_ctrl__exu2fu_bru_ftq_next_pc
    //     u_ctrl__exu2fu_bru_ftq_pred_taken u_ctrl__exu2fu_bru_func3 u_ctrl__exu2fu_bru_imm u_ctrl__exu2fu_bru_op
    //     u_ctrl__exu2fu_bru_pc u_ctrl__exu2fu_bru_src1_en u_ctrl__exu2fu_bru_src1_rdata
    //     u_ctrl__exu2fu_bru_src2_rdata u_ctrl__exu2fu_flush_all u_ctrl__exu2fu_flush_br
    //     u_ctrl__exu2fu_flush_rob_flag u_ctrl__exu2fu_flush_rob_idx u_ctrl__exu2fu_fp_dest_en
    //     u_ctrl__exu2fu_fp_dest_preg u_ctrl__exu2fu_fp_en u_ctrl__exu2fu_fp_fsrc1 u_ctrl__exu2fu_fp_fsrc2
    //     u_ctrl__exu2fu_fp_fsrc3 u_ctrl__exu2fu_fp_func3 u_ctrl__exu2fu_fp_func7 u_ctrl__exu2fu_fp_imm
    //     u_ctrl__exu2fu_fp_rob_flag u_ctrl__exu2fu_fp_rob_idx u_ctrl__exu2fu_fp_src1_rdata
    //     u_ctrl__exu2fu_mc_dest_en u_ctrl__exu2fu_mc_dest_preg u_ctrl__exu2fu_mc_en u_ctrl__exu2fu_mc_func3
    //     u_ctrl__exu2fu_mc_is_word u_ctrl__exu2fu_mc_rob_flag u_ctrl__exu2fu_mc_rob_idx
    //     u_ctrl__exu2fu_mc_src1_rdata u_ctrl__exu2fu_mc_src2_rdata u_ctrl__exu2fu_sdu_amo_w
    //     u_ctrl__exu2fu_sdu_func7 u_ctrl__exu2fu_sdu_is_atomic u_ctrl__exu2fu_sdu_src1_rdata
    //     u_ctrl__exu2fu_sdu_src2_rdata
    using namespace exu_glue_v;

    // AGUs use the same 64-bit wrapping address addition for loads and stores.
    for (unsigned i = 0; i < LSU_AGU_COUNT; ++i) {
      const auto base = u_ctrl__exu2fu_agu_src1_rdata(in.u_ctrl__exu2fu_agu_src1_rdata, i);
      const auto imm = u_ctrl__exu2fu_agu_imm(in.u_ctrl__exu2fu_agu_imm, i);
      u_ctrl__fu_agu_result_set(out.u_ctrl__fu_agu_result, i, base + extend_imm(imm));
    }

    // Resolve each branch against its FTQ prediction, including idle payloads.
    uint64_t branch_taken = 0, branch_mispred = 0;
    for (unsigned i = 0; i < BRU_NUM; ++i) {
      const auto op = u_ctrl__exu2fu_bru_op<uint64_t>(in.u_ctrl__exu2fu_bru_op, i);
      const auto pc = u_ctrl__exu2fu_bru_pc(in.u_ctrl__exu2fu_bru_pc, i);
      const auto a = u_ctrl__exu2fu_bru_src1_rdata(in.u_ctrl__exu2fu_bru_src1_rdata, i);
      const bool jump = op == uop_op_e::UOP_JUMP;
      const bool taken = jump || (op == uop_op_e::UOP_BR && branch_condition(
          u_ctrl__exu2fu_bru_func3<uint64_t>(in.u_ctrl__exu2fu_bru_func3, i), a,
          u_ctrl__exu2fu_bru_src2_rdata(in.u_ctrl__exu2fu_bru_src2_rdata, i)));
      const bool predicted_taken = u_ctrl__exu2fu_bru_ftq_pred_taken<uint64_t>(in.u_ctrl__exu2fu_bru_ftq_pred_taken, i);
      uint64_t next_pc;
      bool mispred;
      if (taken) {
        const auto imm = extend_imm(u_ctrl__exu2fu_bru_imm(in.u_ctrl__exu2fu_bru_imm, i));
        const bool jalr = jump && u_ctrl__exu2fu_bru_src1_en<uint64_t>(in.u_ctrl__exu2fu_bru_src1_en, i);
        next_pc = jalr ? (a + imm) & ~1ull : pc + imm;
        mispred = !predicted_taken || next_pc !=
            u_ctrl__exu2fu_bru_ftq_next_pc(in.u_ctrl__exu2fu_bru_ftq_next_pc, i);
      } else {
        next_pc = pc + (u_ctrl__exu2fu_bru_ftq_is_rvc<uint64_t>(in.u_ctrl__exu2fu_bru_ftq_is_rvc, i) ? 2 : 4);
        mispred = predicted_taken;
      }
      u_ctrl__fu_bru_diag_val_set(out.u_ctrl__fu_bru_diag_val, i, next_pc);
      u_ctrl__fu_bru_br_taken_set(branch_taken, i, taken);
      u_ctrl__fu_bru_mispred_set(branch_mispred, i, mispred);
    }

    out.u_ctrl__fu_bru_br_taken = branch_taken;
    out.u_ctrl__fu_bru_mispred = branch_mispred;

    for (unsigned i = 0; i < LSU_SDU_COUNT; ++i) {
      auto data = u_ctrl__exu2fu_sdu_src2_rdata(in.u_ctrl__exu2fu_sdu_src2_rdata, i);
      if (u_ctrl__exu2fu_sdu_is_atomic<uint64_t>(in.u_ctrl__exu2fu_sdu_is_atomic, i)) {
        data = atomic_store(u_ctrl__exu2fu_sdu_func7<uint64_t>(in.u_ctrl__exu2fu_sdu_func7, i) >> 2,
                            u_ctrl__exu2fu_sdu_amo_w<uint64_t>(in.u_ctrl__exu2fu_sdu_amo_w, i),
                            u_ctrl__exu2fu_sdu_src1_rdata(in.u_ctrl__exu2fu_sdu_src1_rdata, i), data);
      }
      u_ctrl__fu_sdu_result_set(out.u_ctrl__fu_sdu_result, i, data);
    }

    // Each cut ALU takes one element of the controller's unpacked port arrays.
    const auto issue_alu = [&](unsigned i, uint8_t& op, uint8_t& func3, uint8_t& func7,
                               uint8_t& src1_is_pc, uint8_t& src2_is_imm, uint8_t& is_word,
                               uint64_t& pc, uint32_t& imm, uint64_t& src1, uint64_t& src2) {
      op = u_ctrl__exu2fu_alu_op<uint64_t>(in.u_ctrl__exu2fu_alu_op, i);
      func3 = u_ctrl__exu2fu_alu_func3<uint64_t>(in.u_ctrl__exu2fu_alu_func3, i);
      func7 = u_ctrl__exu2fu_alu_func7(in.u_ctrl__exu2fu_alu_func7, i);
      src1_is_pc = u_ctrl__exu2fu_alu_src1_is_pc<uint64_t>(in.u_ctrl__exu2fu_alu_src1_is_pc, i);
      src2_is_imm = u_ctrl__exu2fu_alu_src2_is_imm<uint64_t>(in.u_ctrl__exu2fu_alu_src2_is_imm, i);
      is_word = u_ctrl__exu2fu_alu_is_word<uint64_t>(in.u_ctrl__exu2fu_alu_is_word, i);
      pc = u_ctrl__exu2fu_alu_pc(in.u_ctrl__exu2fu_alu_pc, i);
      imm = u_ctrl__exu2fu_alu_imm(in.u_ctrl__exu2fu_alu_imm, i);
      src1 = u_ctrl__exu2fu_alu_src1_rdata(in.u_ctrl__exu2fu_alu_src1_rdata, i);
      src2 = u_ctrl__exu2fu_alu_src2_rdata(in.u_ctrl__exu2fu_alu_src2_rdata, i);
    };
    issue_alu(0, out.g_alu_0___u_alu__op, out.g_alu_0___u_alu__func3, out.g_alu_0___u_alu__func7,
              out.g_alu_0___u_alu__src1_is_pc, out.g_alu_0___u_alu__src2_is_imm, out.g_alu_0___u_alu__is_word,
              out.g_alu_0___u_alu__pc, out.g_alu_0___u_alu__imm,
              out.g_alu_0___u_alu__src1_rdata, out.g_alu_0___u_alu__src2_rdata);
    issue_alu(1, out.g_alu_1___u_alu__op, out.g_alu_1___u_alu__func3, out.g_alu_1___u_alu__func7,
              out.g_alu_1___u_alu__src1_is_pc, out.g_alu_1___u_alu__src2_is_imm, out.g_alu_1___u_alu__is_word,
              out.g_alu_1___u_alu__pc, out.g_alu_1___u_alu__imm,
              out.g_alu_1___u_alu__src1_rdata, out.g_alu_1___u_alu__src2_rdata);
    issue_alu(2, out.g_alu_2___u_alu__op, out.g_alu_2___u_alu__func3, out.g_alu_2___u_alu__func7,
              out.g_alu_2___u_alu__src1_is_pc, out.g_alu_2___u_alu__src2_is_imm, out.g_alu_2___u_alu__is_word,
              out.g_alu_2___u_alu__pc, out.g_alu_2___u_alu__imm,
              out.g_alu_2___u_alu__src1_rdata, out.g_alu_2___u_alu__src2_rdata);
    issue_alu(3, out.g_alu_3___u_alu__op, out.g_alu_3___u_alu__func3, out.g_alu_3___u_alu__func7,
              out.g_alu_3___u_alu__src1_is_pc, out.g_alu_3___u_alu__src2_is_imm, out.g_alu_3___u_alu__is_word,
              out.g_alu_3___u_alu__pc, out.g_alu_3___u_alu__imm,
              out.g_alu_3___u_alu__src1_rdata, out.g_alu_3___u_alu__src2_rdata);
    issue_alu(4, out.g_alu_4___u_alu__op, out.g_alu_4___u_alu__func3, out.g_alu_4___u_alu__func7,
              out.g_alu_4___u_alu__src1_is_pc, out.g_alu_4___u_alu__src2_is_imm, out.g_alu_4___u_alu__is_word,
              out.g_alu_4___u_alu__pc, out.g_alu_4___u_alu__imm,
              out.g_alu_4___u_alu__src1_rdata, out.g_alu_4___u_alu__src2_rdata);
    issue_alu(5, out.g_alu_5___u_alu__op, out.g_alu_5___u_alu__func3, out.g_alu_5___u_alu__func7,
              out.g_alu_5___u_alu__src1_is_pc, out.g_alu_5___u_alu__src2_is_imm, out.g_alu_5___u_alu__is_word,
              out.g_alu_5___u_alu__pc, out.g_alu_5___u_alu__imm,
              out.g_alu_5___u_alu__src1_rdata, out.g_alu_5___u_alu__src2_rdata);

    // Integer multi-cycle slots are ordered MUL0, DIV0, MUL1 in the controller.
    out.u_ctrl__fu_mc_dest_en = 0;
    out.u_ctrl__fu_mc_rob_flag = 0;
    uint64_t mc_dest_preg = 0, mc_rob_idx = 0;
    const auto issue_mc = [&](unsigned i, uint8_t& en, uint8_t& func3, uint8_t& is_word,
                              uint64_t& src1, uint64_t& src2, uint8_t& rob_idx,
                              uint8_t& rob_flag, uint16_t& dest_preg, uint8_t& dest_en) {
      en = (in.u_ctrl__exu2fu_mc_en >> i) & 1;
      func3 = u_ctrl__exu2fu_mc_func3<uint64_t>(in.u_ctrl__exu2fu_mc_func3, i) & 3;
      is_word = u_ctrl__exu2fu_mc_is_word<uint64_t>(in.u_ctrl__exu2fu_mc_is_word, i);
      src1 = u_ctrl__exu2fu_mc_src1_rdata(in.u_ctrl__exu2fu_mc_src1_rdata, i);
      src2 = u_ctrl__exu2fu_mc_src2_rdata(in.u_ctrl__exu2fu_mc_src2_rdata, i);
      rob_idx = u_ctrl__exu2fu_mc_rob_idx<uint64_t>(in.u_ctrl__exu2fu_mc_rob_idx, i);
      rob_flag = (in.u_ctrl__exu2fu_mc_rob_flag >> i) & 1;
      dest_preg = u_ctrl__exu2fu_mc_dest_preg<uint64_t>(in.u_ctrl__exu2fu_mc_dest_preg, i);
      dest_en = (in.u_ctrl__exu2fu_mc_dest_en >> i) & 1;
    };
    const auto collect_mc = [&](unsigned i, uint64_t result, unsigned rob_idx, unsigned rob_flag,
                                unsigned dest_preg, unsigned dest_en) {
      u_ctrl__fu_mc_result_set(out.u_ctrl__fu_mc_result, i, result);
      u_ctrl__fu_mc_rob_idx_set(mc_rob_idx, i, rob_idx);
      u_ctrl__fu_mc_dest_preg_set(mc_dest_preg, i, dest_preg);
      out.u_ctrl__fu_mc_rob_flag |= rob_flag << i;
      out.u_ctrl__fu_mc_dest_en |= dest_en << i;
    };
    issue_mc(0, out.g_mul_0___u_mul__en, out.g_mul_0___u_mul__func3, out.g_mul_0___u_mul__is_word,
             out.g_mul_0___u_mul__src1_rdata, out.g_mul_0___u_mul__src2_rdata,
             out.g_mul_0___u_mul__rob_idx, out.g_mul_0___u_mul__rob_flag,
             out.g_mul_0___u_mul__dest_preg, out.g_mul_0___u_mul__dest_en);
    issue_mc(1, out.g_div_0___u_div__en, out.g_div_0___u_div__func3, out.g_div_0___u_div__is_word,
             out.g_div_0___u_div__src1_rdata, out.g_div_0___u_div__src2_rdata,
             out.g_div_0___u_div__rob_idx, out.g_div_0___u_div__rob_flag,
             out.g_div_0___u_div__dest_preg, out.g_div_0___u_div__dest_en);
    issue_mc(2, out.g_mul_1___u_mul__en, out.g_mul_1___u_mul__func3, out.g_mul_1___u_mul__is_word,
             out.g_mul_1___u_mul__src1_rdata, out.g_mul_1___u_mul__src2_rdata,
             out.g_mul_1___u_mul__rob_idx, out.g_mul_1___u_mul__rob_flag,
             out.g_mul_1___u_mul__dest_preg, out.g_mul_1___u_mul__dest_en);
    collect_mc(0, in.g_mul_0___u_mul__result, in.g_mul_0___u_mul__done_rob_idx,
               in.g_mul_0___u_mul__done_rob_flag, in.g_mul_0___u_mul__done_dest_preg, in.g_mul_0___u_mul__done_dest_en);
    collect_mc(1, in.g_div_0___u_div__result, in.g_div_0___u_div__done_rob_idx,
               in.g_div_0___u_div__done_rob_flag, in.g_div_0___u_div__done_dest_preg, in.g_div_0___u_div__done_dest_en);
    collect_mc(2, in.g_mul_1___u_mul__result, in.g_mul_1___u_mul__done_rob_idx,
               in.g_mul_1___u_mul__done_rob_flag, in.g_mul_1___u_mul__done_dest_preg, in.g_mul_1___u_mul__done_dest_en);

    out.u_ctrl__fu_mc_dest_preg = mc_dest_preg;
    out.u_ctrl__fu_mc_rob_idx = mc_rob_idx;

    // FP slots follow the instance numbering; only slot 6 takes func7.
    const auto issue_fp = [&](unsigned i, uint8_t& en, uint8_t& func3, uint32_t& imm,
                              uint64_t& src1, uint64_t& fsrc1, uint64_t& fsrc2, uint64_t& fsrc3,
                              uint8_t& rob_idx, uint8_t& rob_flag, uint16_t& dest_preg, uint8_t& dest_en) {
      en = (in.u_ctrl__exu2fu_fp_en >> i) & 1;
      func3 = u_ctrl__exu2fu_fp_func3<uint64_t>(in.u_ctrl__exu2fu_fp_func3, i);
      imm = u_ctrl__exu2fu_fp_imm(in.u_ctrl__exu2fu_fp_imm, i);
      src1 = u_ctrl__exu2fu_fp_src1_rdata(in.u_ctrl__exu2fu_fp_src1_rdata, i);
      fsrc1 = u_ctrl__exu2fu_fp_fsrc1(in.u_ctrl__exu2fu_fp_fsrc1, i);
      fsrc2 = u_ctrl__exu2fu_fp_fsrc2(in.u_ctrl__exu2fu_fp_fsrc2, i);
      fsrc3 = u_ctrl__exu2fu_fp_fsrc3(in.u_ctrl__exu2fu_fp_fsrc3, i);
      rob_idx = u_ctrl__exu2fu_fp_rob_idx(in.u_ctrl__exu2fu_fp_rob_idx, i);
      rob_flag = (in.u_ctrl__exu2fu_fp_rob_flag >> i) & 1;
      dest_preg = u_ctrl__exu2fu_fp_dest_preg(in.u_ctrl__exu2fu_fp_dest_preg, i);
      dest_en = (in.u_ctrl__exu2fu_fp_dest_en >> i) & 1;
    };
    issue_fp(0, out.g_unit_0___g_pipe__u_fp__en, out.g_unit_0___g_pipe__u_fp__func3, out.g_unit_0___g_pipe__u_fp__imm,
             out.g_unit_0___g_pipe__u_fp__src1_rdata, out.g_unit_0___g_pipe__u_fp__fsrc1,
             out.g_unit_0___g_pipe__u_fp__fsrc2, out.g_unit_0___g_pipe__u_fp__fsrc3,
             out.g_unit_0___g_pipe__u_fp__rob_idx, out.g_unit_0___g_pipe__u_fp__rob_flag,
             out.g_unit_0___g_pipe__u_fp__dest_preg, out.g_unit_0___g_pipe__u_fp__dest_en);
    issue_fp(1, out.g_unit_1___g_pipe__u_fp__en, out.g_unit_1___g_pipe__u_fp__func3, out.g_unit_1___g_pipe__u_fp__imm,
             out.g_unit_1___g_pipe__u_fp__src1_rdata, out.g_unit_1___g_pipe__u_fp__fsrc1,
             out.g_unit_1___g_pipe__u_fp__fsrc2, out.g_unit_1___g_pipe__u_fp__fsrc3,
             out.g_unit_1___g_pipe__u_fp__rob_idx, out.g_unit_1___g_pipe__u_fp__rob_flag,
             out.g_unit_1___g_pipe__u_fp__dest_preg, out.g_unit_1___g_pipe__u_fp__dest_en);
    issue_fp(2, out.g_unit_2___g_pipe__u_fp__en, out.g_unit_2___g_pipe__u_fp__func3, out.g_unit_2___g_pipe__u_fp__imm,
             out.g_unit_2___g_pipe__u_fp__src1_rdata, out.g_unit_2___g_pipe__u_fp__fsrc1,
             out.g_unit_2___g_pipe__u_fp__fsrc2, out.g_unit_2___g_pipe__u_fp__fsrc3,
             out.g_unit_2___g_pipe__u_fp__rob_idx, out.g_unit_2___g_pipe__u_fp__rob_flag,
             out.g_unit_2___g_pipe__u_fp__dest_preg, out.g_unit_2___g_pipe__u_fp__dest_en);
    issue_fp(3, out.g_unit_3___g_pipe__u_fp__en, out.g_unit_3___g_pipe__u_fp__func3, out.g_unit_3___g_pipe__u_fp__imm,
             out.g_unit_3___g_pipe__u_fp__src1_rdata, out.g_unit_3___g_pipe__u_fp__fsrc1,
             out.g_unit_3___g_pipe__u_fp__fsrc2, out.g_unit_3___g_pipe__u_fp__fsrc3,
             out.g_unit_3___g_pipe__u_fp__rob_idx, out.g_unit_3___g_pipe__u_fp__rob_flag,
             out.g_unit_3___g_pipe__u_fp__dest_preg, out.g_unit_3___g_pipe__u_fp__dest_en);
    issue_fp(4, out.g_unit_4___g_pipe__u_fp__en, out.g_unit_4___g_pipe__u_fp__func3, out.g_unit_4___g_pipe__u_fp__imm,
             out.g_unit_4___g_pipe__u_fp__src1_rdata, out.g_unit_4___g_pipe__u_fp__fsrc1,
             out.g_unit_4___g_pipe__u_fp__fsrc2, out.g_unit_4___g_pipe__u_fp__fsrc3,
             out.g_unit_4___g_pipe__u_fp__rob_idx, out.g_unit_4___g_pipe__u_fp__rob_flag,
             out.g_unit_4___g_pipe__u_fp__dest_preg, out.g_unit_4___g_pipe__u_fp__dest_en);
    issue_fp(5, out.g_unit_5___g_pipe__u_fp__en, out.g_unit_5___g_pipe__u_fp__func3, out.g_unit_5___g_pipe__u_fp__imm,
             out.g_unit_5___g_pipe__u_fp__src1_rdata, out.g_unit_5___g_pipe__u_fp__fsrc1,
             out.g_unit_5___g_pipe__u_fp__fsrc2, out.g_unit_5___g_pipe__u_fp__fsrc3,
             out.g_unit_5___g_pipe__u_fp__rob_idx, out.g_unit_5___g_pipe__u_fp__rob_flag,
             out.g_unit_5___g_pipe__u_fp__dest_preg, out.g_unit_5___g_pipe__u_fp__dest_en);
    issue_fp(6, out.g_unit_6___g_div__u_fp__en, out.g_unit_6___g_div__u_fp__func3, out.g_unit_6___g_div__u_fp__imm,
             out.g_unit_6___g_div__u_fp__src1_rdata, out.g_unit_6___g_div__u_fp__fsrc1,
             out.g_unit_6___g_div__u_fp__fsrc2, out.g_unit_6___g_div__u_fp__fsrc3,
             out.g_unit_6___g_div__u_fp__rob_idx, out.g_unit_6___g_div__u_fp__rob_flag,
             out.g_unit_6___g_div__u_fp__dest_preg, out.g_unit_6___g_div__u_fp__dest_en);
    issue_fp(7, out.g_unit_7___g_pipe__u_fp__en, out.g_unit_7___g_pipe__u_fp__func3, out.g_unit_7___g_pipe__u_fp__imm,
             out.g_unit_7___g_pipe__u_fp__src1_rdata, out.g_unit_7___g_pipe__u_fp__fsrc1,
             out.g_unit_7___g_pipe__u_fp__fsrc2, out.g_unit_7___g_pipe__u_fp__fsrc3,
             out.g_unit_7___g_pipe__u_fp__rob_idx, out.g_unit_7___g_pipe__u_fp__rob_flag,
             out.g_unit_7___g_pipe__u_fp__dest_preg, out.g_unit_7___g_pipe__u_fp__dest_en);
    out.g_unit_6___g_div__u_fp__func7 = u_ctrl__exu2fu_fp_func7(in.u_ctrl__exu2fu_fp_func7, 6);

    // Collect data and metadata without masking by completion (which arrives in phase 1).
    out.u_ctrl__fu_fp_dest_en = 0;
    out.u_ctrl__fu_fp_dest_preg = 0;
    out.u_ctrl__fu_fp_fflags = 0;
    out.u_ctrl__fu_fp_illegal = 0;
    out.u_ctrl__fu_fp_rob_flag = 0;
    out.u_ctrl__fu_fp_rob_idx = 0;
    const auto collect_fp = [&](unsigned i, uint64_t result, unsigned fflags, unsigned illegal,
                                unsigned rob_idx, unsigned rob_flag, unsigned dest_preg, unsigned dest_en) {
      u_ctrl__fu_fp_fresult_set(out.u_ctrl__fu_fp_fresult, i, result);
      u_ctrl__fu_fp_fflags_set(out.u_ctrl__fu_fp_fflags, i, fflags);
      u_ctrl__fu_fp_rob_idx_set(out.u_ctrl__fu_fp_rob_idx, i, rob_idx);
      u_ctrl__fu_fp_dest_preg_set(out.u_ctrl__fu_fp_dest_preg, i, dest_preg);
      out.u_ctrl__fu_fp_illegal |= illegal << i;
      out.u_ctrl__fu_fp_rob_flag |= rob_flag << i;
      out.u_ctrl__fu_fp_dest_en |= dest_en << i;
    };
    collect_fp(0, in.g_unit_0___g_pipe__u_fp__fresult, in.g_unit_0___g_pipe__u_fp__fflags,
               in.g_unit_0___g_pipe__u_fp__illegal, in.g_unit_0___g_pipe__u_fp__done_rob_idx,
               in.g_unit_0___g_pipe__u_fp__done_rob_flag, in.g_unit_0___g_pipe__u_fp__done_dest_preg,
               in.g_unit_0___g_pipe__u_fp__done_dest_en);
    collect_fp(1, in.g_unit_1___g_pipe__u_fp__fresult, in.g_unit_1___g_pipe__u_fp__fflags,
               in.g_unit_1___g_pipe__u_fp__illegal, in.g_unit_1___g_pipe__u_fp__done_rob_idx,
               in.g_unit_1___g_pipe__u_fp__done_rob_flag, in.g_unit_1___g_pipe__u_fp__done_dest_preg,
               in.g_unit_1___g_pipe__u_fp__done_dest_en);
    collect_fp(2, in.g_unit_2___g_pipe__u_fp__fresult, in.g_unit_2___g_pipe__u_fp__fflags,
               in.g_unit_2___g_pipe__u_fp__illegal, in.g_unit_2___g_pipe__u_fp__done_rob_idx,
               in.g_unit_2___g_pipe__u_fp__done_rob_flag, in.g_unit_2___g_pipe__u_fp__done_dest_preg,
               in.g_unit_2___g_pipe__u_fp__done_dest_en);
    collect_fp(3, in.g_unit_3___g_pipe__u_fp__fresult, in.g_unit_3___g_pipe__u_fp__fflags,
               in.g_unit_3___g_pipe__u_fp__illegal, in.g_unit_3___g_pipe__u_fp__done_rob_idx,
               in.g_unit_3___g_pipe__u_fp__done_rob_flag, in.g_unit_3___g_pipe__u_fp__done_dest_preg,
               in.g_unit_3___g_pipe__u_fp__done_dest_en);
    collect_fp(4, in.g_unit_4___g_pipe__u_fp__fresult, in.g_unit_4___g_pipe__u_fp__fflags,
               in.g_unit_4___g_pipe__u_fp__illegal, in.g_unit_4___g_pipe__u_fp__done_rob_idx,
               in.g_unit_4___g_pipe__u_fp__done_rob_flag, in.g_unit_4___g_pipe__u_fp__done_dest_preg,
               in.g_unit_4___g_pipe__u_fp__done_dest_en);
    collect_fp(5, in.g_unit_5___g_pipe__u_fp__fresult, in.g_unit_5___g_pipe__u_fp__fflags,
               in.g_unit_5___g_pipe__u_fp__illegal, in.g_unit_5___g_pipe__u_fp__done_rob_idx,
               in.g_unit_5___g_pipe__u_fp__done_rob_flag, in.g_unit_5___g_pipe__u_fp__done_dest_preg,
               in.g_unit_5___g_pipe__u_fp__done_dest_en);
    collect_fp(6, in.g_unit_6___g_div__u_fp__fresult, in.g_unit_6___g_div__u_fp__fflags,
               in.g_unit_6___g_div__u_fp__illegal, in.g_unit_6___g_div__u_fp__done_rob_idx,
               in.g_unit_6___g_div__u_fp__done_rob_flag, in.g_unit_6___g_div__u_fp__done_dest_preg,
               in.g_unit_6___g_div__u_fp__done_dest_en);
    collect_fp(7, in.g_unit_7___g_pipe__u_fp__fresult, in.g_unit_7___g_pipe__u_fp__fflags,
               in.g_unit_7___g_pipe__u_fp__illegal, in.g_unit_7___g_pipe__u_fp__done_rob_idx,
               in.g_unit_7___g_pipe__u_fp__done_rob_flag, in.g_unit_7___g_pipe__u_fp__done_dest_preg,
               in.g_unit_7___g_pipe__u_fp__done_dest_en);
    out.u_ctrl__fu_fp_result = out.u_ctrl__fu_fp_fresult;
    // <<< END OF YOUR PHASE 0 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_1(const In_1& in, const Q& q, Tmp& t, Out_1& out) {
    // >>> YOUR PHASE 1 OUTPUTS: write exactly these 5 outputs:
    //   exe2iss_div_wake_valid exe2iss_div_wb_in2 u_ctrl__fu_alu_result u_ctrl__fu_fp_complete
    //   u_ctrl__fu_mc_complete
    //   inputs that become readable at this phase (42):
    //     csr2exe_rdata g_alu_0___u_alu__result g_alu_1___u_alu__result g_alu_2___u_alu__result
    //     g_alu_3___u_alu__result g_alu_4___u_alu__result g_alu_5___u_alu__result g_div_0___u_div__complete
    //     g_div_0___u_div__wake_valid g_div_0___u_div__wb_in2 g_mul_0___u_mul__complete g_mul_1___u_mul__complete
    //     g_unit_0___g_pipe__u_fp__complete g_unit_1___g_pipe__u_fp__complete g_unit_2___g_pipe__u_fp__complete
    //     g_unit_3___g_pipe__u_fp__complete g_unit_4___g_pipe__u_fp__complete g_unit_5___g_pipe__u_fp__complete
    //     g_unit_6___g_div__u_fp__complete g_unit_7___g_pipe__u_fp__complete lsu2exe_wb_uop_dest_en
    //     lsu2exe_wb_uop_dest_preg lsu2exe_wb_uop_diag_val lsu2exe_wb_uop_flush_pipe lsu2exe_wb_uop_is_w
    //     lsu2exe_wb_uop_page_fault_load lsu2exe_wb_uop_page_fault_store lsu2exe_wb_uop_result
    //     lsu2exe_wb_uop_rob_defer lsu2exe_wb_uop_rob_flag lsu2exe_wb_uop_rob_idx lsu2exe_wb_valid
    //     u_ctrl__exe2lsu_agu u_ctrl__exe2lsu_sdu_req_uop_result u_ctrl__exu2id_br_is_rvc u_ctrl__exu2id_br_pc
    //     u_ctrl__exu2id_ftq_idx u_ctrl__exu2id_ftq_offset u_ctrl__exu2id_mispred u_ctrl__exu2id_redirect_pc
    //     u_ctrl__exu2id_redirect_rob_flag u_ctrl__exu2id_redirect_rob_idx
    using namespace exu_glue_v;
    out.exe2iss_div_wake_valid = !in.rob_bcast_flush && in.g_div_0___u_div__wake_valid;
    out.exe2iss_div_wb_in2 = !in.rob_bcast_flush && in.g_div_0___u_div__wb_in2;

    u_ctrl__fu_alu_result_set(out.u_ctrl__fu_alu_result, 0, in.g_alu_0___u_alu__result);
    u_ctrl__fu_alu_result_set(out.u_ctrl__fu_alu_result, 1, in.g_alu_1___u_alu__result);
    u_ctrl__fu_alu_result_set(out.u_ctrl__fu_alu_result, 2, in.g_alu_2___u_alu__result);
    u_ctrl__fu_alu_result_set(out.u_ctrl__fu_alu_result, 3, in.g_alu_3___u_alu__result);
    u_ctrl__fu_alu_result_set(out.u_ctrl__fu_alu_result, 4, in.g_alu_4___u_alu__result);
    u_ctrl__fu_alu_result_set(out.u_ctrl__fu_alu_result, 5, in.g_alu_5___u_alu__result);

    // Completion is a packed vector: the controller's slot 0 is the low bit.
    out.u_ctrl__fu_mc_complete = in.g_mul_0___u_mul__complete
        | (in.g_div_0___u_div__complete << 1)
        | (in.g_mul_1___u_mul__complete << 2);
    out.u_ctrl__fu_fp_complete = in.g_unit_0___g_pipe__u_fp__complete
        | (in.g_unit_1___g_pipe__u_fp__complete << 1)
        | (in.g_unit_2___g_pipe__u_fp__complete << 2)
        | (in.g_unit_3___g_pipe__u_fp__complete << 3)
        | (in.g_unit_4___g_pipe__u_fp__complete << 4)
        | (in.g_unit_5___g_pipe__u_fp__complete << 5)
        | (in.g_unit_6___g_div__u_fp__complete << 6)
        | (in.g_unit_7___g_pipe__u_fp__complete << 7);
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
static_assert(std::is_same_v<exu_glue::In, exu_glue_In> && std::is_same_v<exu_glue::Out, exu_glue_Out> && exu_glue::kFrameV3, "exu_glue: the generated frame was changed");
