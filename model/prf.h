// prf model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module prf, cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/prf_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/prf_ports.h"
#include "gen/prf_views.h"   // named views of the packed ports (tools/port_views.py)
struct prf {
  using In = prf_In; using Out = prf_Out; using Care = prf_Care; using Out_S = prf_Out_S;
  using In_0 = prf_In_0; using Out_0 = prf_Out_0;
  using In_1 = prf_In_1; using Out_1 = prf_Out_1;
  static constexpr bool kFrameV3 = true;
  struct Q {
      // >>> YOUR REGISTERS: small registers as plain fields (default 0); every array as llmcpp::DArr<Elem, N> (read q.a[i], write d.a.at(i) = v)
    struct Writeback {
      uint64_t result{};
      uint64_t fp_result{};
      uint16_t preg{};
      uint8_t rob_idx{};
      bool rob_flag{};
    };
    unsigned wb_valid{};
    unsigned wb_load{};
    llmcpp::DArr<Writeback, prf_v::WB_LANES> wb;

    // Back the two files with one array in physical-tag order.
    static_assert(prf_v::PRF_NUM == prf_v::FP_TAG_BASE);
    llmcpp::DArr<uint64_t, prf_v::FP_TAG_BASE + prf_v::FPRF_NUM> rf;
    bool rf_written{};
      // <<< END OF YOUR REGISTERS
  };
  using D = Q;
  struct Tmp {
      // >>> YOUR PER-CYCLE VALUES: reset every cycle before ph_state; written by a phase, read by later phases / ph_next
    unsigned fp_wb{};
    unsigned lsu_valid{};
    uint16_t lsu_preg[prf_v::LSU_LOAD_WB_WIDTH];
    uint64_t lsu_result[prf_v::LSU_LOAD_WB_WIDTH];
    uint64_t lsu_fp_result[prf_v::LSU_LOAD_WB_WIDTH];
    bool fdiv_valid{};
    uint16_t fdiv_preg{};
    uint64_t fdiv_result{};
      // <<< END OF YOUR PER-CYCLE VALUES
  };
    // >>> YOUR HELPERS: static functions shared by the phases
  static constexpr int kPcLane[] = {
    prf_v::IQ_ALU_PORT_BASE, prf_v::IQ_ALU_PORT_BASE + 2,
    prf_v::IQ_BR_PORT_BASE, prf_v::IQ_BR_PORT_BASE + 1,
  };
  static_assert(prf_v::FTQ_PRF_PC_PORT_NUM == 4 && prf_v::BRU_NUM == 2);
  static constexpr unsigned kLoadLanes =
      ((1u << prf_v::LSU_LOAD_WB_WIDTH) - 1) << prf_v::WB_LD_BASE;
  // ALU lanes 2 and 3 support I2F (dis_pkg::issue_port_cap).
  static constexpr unsigned kFpUnitLanes = (1u << (prf_v::WB_ALU_BASE + 2)) |
      (1u << (prf_v::WB_ALU_BASE + 3)) |
      (((1u << prf_v::FP_LANES) - 1) << prf_v::WB_FP_BASE);
  static constexpr unsigned kFpResultLanes = kLoadLanes | kFpUnitLanes;

  static bool killed(const In_0& in, unsigned idx, bool flag) {
    return in.dec_bcast_mispred && (flag == in.dec_bcast_redirect_rob_flag
        ? idx > in.dec_bcast_redirect_rob_idx : idx < in.dec_bcast_redirect_rob_idx);
  }

  static unsigned fp_writes(const Q& q) {
    // Load lanes have dedicated ports. Compact qualifying unit writes into
    // the remaining FP ports in ascending WB lane order.
    unsigned writes = q.wb_valid & kLoadLanes;
    int slots = prf_v::FP_WB_PORTS;
    for (unsigned lanes = q.wb_valid & kFpUnitLanes; lanes && slots; lanes &= lanes - 1) {
      const int lane = __builtin_ctz(lanes);
      if (q.wb[lane].preg >= prf_v::FP_TAG_BASE) {
        writes |= 1u << lane;
        --slots;
      }
    }
    return writes;
  }

  static uint64_t read_int(const In_1& in, const Q& q, const Tmp& t,
                           unsigned preg, unsigned fu_sel) {
    if (!preg) return 0;
    uint64_t data = 0;
    if (fu_sel) {
      for (unsigned sel = fu_sel; sel; sel &= sel - 1)
        data |= prf_v::exe2prf(in.exe2prf, prf_v::WB_ALU_BASE + __builtin_ctz(sel)).result();
      return data;
    }
    bool hit = false;
    for (unsigned sel = t.lsu_valid; sel; sel &= sel - 1) {
      const int lane = __builtin_ctz(sel);
      if (t.lsu_preg[lane] == preg) {
        data |= t.lsu_result[lane];
        hit = true;
      }
    }
    if (hit) return data;
    for (unsigned sel = q.wb_valid; sel; sel &= sel - 1) {
      const auto& wb = q.wb[__builtin_ctz(sel)];
      if (wb.preg == preg) {
        data |= wb.result;
        hit = true;
      }
    }
    // The integer RF's address drops the high tag bit, unlike bypass matches.
    return hit ? data : q.rf[preg & ((1u << prf_v::IW) - 1)];
  }

  static uint64_t read_fp(const Q& q, const Tmp& t, unsigned preg) {
    bool hit = t.fdiv_valid && t.fdiv_preg == preg;
    uint64_t data = hit ? t.fdiv_result : 0;
    for (unsigned sel = t.lsu_valid; sel; sel &= sel - 1) {
      const int lane = __builtin_ctz(sel);
      if (t.lsu_preg[lane] == preg) {
        data |= t.lsu_fp_result[lane];
        hit = true;
      }
    }
    for (unsigned sel = t.fp_wb; sel; sel &= sel - 1) {
      const auto& wb = q.wb[__builtin_ctz(sel)];
      if (wb.preg == preg) {
        data |= wb.fp_result;
        hit = true;
      }
    }
    return hit ? data : (preg >= prf_v::FP_TAG_BASE && preg < q.rf.size() ? q.rf[preg] : 0);
  }

  template <bool Fp>
  static void commit_writes(const Q& q, unsigned lanes, D& d) {
    while (lanes) {
      const auto& wb = q.wb[__builtin_ctz(lanes)];
      lanes &= lanes - 1;
      const unsigned preg = wb.preg;
      if (Fp ? (preg < prf_v::FP_TAG_BASE || preg >= q.rf.size()) : preg >= prf_v::PRF_NUM)
        continue;
      // The RTL write mux is an OR, even if multiple lanes target one tag.
      uint64_t data = Fp ? wb.fp_result : wb.result;
      for (unsigned rest = lanes; rest; rest &= rest - 1) {
        const unsigned lane = __builtin_ctz(rest);
        const auto& other = q.wb[lane];
        if (other.preg == preg) {
          data |= Fp ? other.fp_result : other.result;
          lanes &= ~(1u << lane);
        }
      }
      d.rf.at(preg) = data;
      d.rf_written = true;
    }
  }

  static void copy_uop_metadata(const prf_v::isu_uop_t& uop, const prf_v::xc_inst_t_w& dst) {
    using prf_v::pv_get;
    using prf_v::pv_put;
    // Shared low 27 bits: ROB/queue positions, ROB flag, opcode.
    const uint64_t identity = pv_get(uop.w, uop.o, 27);
    // imm through src1_is_pc: skip the issue-only CSR index below this group.
    const uint64_t decode = pv_get(uop.w, uop.o + 39, 45);
    // src1_en through ftq_idx: skip the issue-only source/FP controls below it.
    const uint64_t request = pv_get(uop.w, uop.o + 89, 13);
    pv_put(dst.w, dst.o, 64, identity | (decode << 27));
    pv_put(dst.w, dst.o + 64, 21, (decode >> 37) | (request << 8));
    dst.dest_preg(uop.dest_preg());
  }

  // Each lane has a fixed packed offset; specialize only metadata packing,
  // keeping the operand-resolution loop shared across lanes.
  template <unsigned Lane = 0, class IssuePort, class ExecutePort>
  static inline __attribute__((always_inline)) void copy_all_metadata(
      const IssuePort& issue, ExecutePort& execute) {
    copy_uop_metadata(prf_v::iss2prf_uop(issue, Lane), prf_v::prf2exe_uop_w(execute, Lane));
    if constexpr (Lane + 1 < prf_v::ISSUE_WIDTH)
      copy_all_metadata<Lane + 1>(issue, execute);
  }
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 0 outputs:
    //   (none)
    t.fp_wb = fp_writes(q);
    // <<< END OF YOUR STATE OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_0(const In_0& in, const Q& q, Tmp& t, Out_0& out) {
    // >>> YOUR PHASE 0 OUTPUTS: write exactly these 5 outputs:
    //   ftq_prf_pc_req_ftq_idx ftq_prf_pc_req_ftq_offset prf2exe_csr_idx prf_awake_wake_preg prf_awake_wake_valid
    //   inputs that become readable at this phase (8):
    //     dec_bcast_mispred dec_bcast_redirect_rob_flag dec_bcast_redirect_rob_idx iss2prf_src1_byp iss2prf_src2_byp
    //     iss2prf_uop rob_bcast_flush rst_n
    out.ftq_prf_pc_req_ftq_idx = 0;
    out.ftq_prf_pc_req_ftq_offset = 0;
    for (int lane : kPcLane) {
      const auto uop = prf_v::iss2prf_uop(in.iss2prf_uop, lane);
      out.ftq_prf_pc_req_ftq_idx = (out.ftq_prf_pc_req_ftq_idx << prf_v::FTQ_IDX_WIDTH) | uop.ftq_idx();
      out.ftq_prf_pc_req_ftq_offset = (out.ftq_prf_pc_req_ftq_offset << prf_v::FTQ_OFFSET_WIDTH) | uop.ftq_offset();
    }
    out.prf2exe_csr_idx = prf_v::iss2prf_uop(in.iss2prf_uop, prf_v::IQ_ALU_PORT_BASE).csr_idx();

    out.prf_awake_wake_valid = 0;
    out.prf_awake_wake_preg = 0;
    unsigned slot = 0;
    for (unsigned lanes = q.wb_load; lanes && slot < prf_v::LSU_LOAD_WB_WIDTH; lanes &= lanes - 1) {
      const auto& wb = q.wb[__builtin_ctz(lanes)];
      if (killed(in, wb.rob_idx, wb.rob_flag)) continue;
      out.prf_awake_wake_valid |= 1u << slot;
      prf_v::prf_awake_wake_preg_set(out.prf_awake_wake_preg, slot++, wb.preg);
    }
    // <<< END OF YOUR PHASE 0 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_1(const In_1& in, const Q& q, Tmp& t, Out_1& out) {
    // >>> YOUR PHASE 1 OUTPUTS: write exactly these 1 outputs:
    //   prf2exe_uop
    //   inputs that become readable at this phase (10):
    //     exe2prf ftq_prf_pc_resp_is_rvc ftq_prf_pc_resp_next_pc ftq_prf_pc_resp_pc ftq_prf_pc_resp_pred_taken
    //     iss2prf_valid lsu_byp_dest_preg lsu_byp_is_w lsu_byp_result lsu_byp_valid
    using namespace prf_v;
    t.lsu_valid = in.lsu_byp_valid;
    for (unsigned sel = t.lsu_valid; sel; sel &= sel - 1) {
      const unsigned lane = __builtin_ctz(sel);
      const uint64_t result = lsu_byp_result(in.lsu_byp_result, lane);
      t.lsu_preg[lane] = lsu_byp_dest_preg(in.lsu_byp_dest_preg, lane);
      t.lsu_result[lane] = result;
      // Single-precision loads are NaN-boxed only on the FP side.
      t.lsu_fp_result[lane] = (in.lsu_byp_is_w & (1u << lane))
          ? result | 0xffffffff00000000ull : result;
    }
    const auto fdiv = exe2prf(in.exe2prf, FDIV_LANE);
    t.fdiv_valid = fdiv.valid() && fdiv.dest_en();
    if (t.fdiv_valid) {
      t.fdiv_preg = fdiv.dest_preg();
      t.fdiv_result = fdiv.fresult();
    }

    // Issue valid is a separate wire; all payload lanes are driven regardless of it.
    out.prf2exe_uop = {};
    copy_all_metadata(in.iss2prf_uop, out.prf2exe_uop);
    for (int lane = 0; lane < ISSUE_WIDTH; ++lane) {
      const auto uop = iss2prf_uop(in.iss2prf_uop, lane);
      const auto dst = prf2exe_uop_w(out.prf2exe_uop, lane);

      if (lane >= IQ_FP_PORT_BASE) {
        if (uop.src1_en() && uop.src1_fp()) dst.fsrc1(read_fp(q, t, uop.src1_preg()));
        if (uop.src2_en() && uop.src2_fp()) dst.fsrc2(read_fp(q, t, uop.src2_preg()));
        if (uop.src3_en()) dst.fsrc3(read_fp(q, t, uop.src3_preg()));
      } else {
        if (uop.src1_en())
          dst.src1_rdata(read_int(in, q, t, uop.src1_preg(), iss2prf_src1_byp(in.iss2prf_src1_byp, lane)));
        const bool agu = lane >= IQ_AGU_PORT_BASE && lane < IQ_AGU_PORT_BASE + LSU_AGU_COUNT;
        const bool store_data = lane >= IQ_STD_PORT_BASE && lane < IQ_STD_PORT_BASE + LSU_SDU_COUNT;
        if (!agu && uop.src2_en()) {
          const unsigned preg = uop.src2_preg();
          if (store_data && uop.src2_fp()) {
            const uint64_t data = read_fp(q, t, preg);
            dst.fsrc2(data);
            dst.src2_rdata(data);
          } else {
            dst.src2_rdata(read_int(in, q, t, preg, iss2prf_src2_byp(in.iss2prf_src2_byp, lane)));
          }
        }
      }
    }
    for (unsigned port = 0; port < FTQ_PRF_PC_PORT_NUM; ++port) {
      const auto dst = prf2exe_uop_w(out.prf2exe_uop, kPcLane[port]);
      dst.pc(ftq_prf_pc_resp_pc(in.ftq_prf_pc_resp_pc, port));
      dst.ftq_next_pc(ftq_prf_pc_resp_next_pc(in.ftq_prf_pc_resp_next_pc, port));
      dst.ftq_pred_taken((in.ftq_prf_pc_resp_pred_taken >> port) & 1);
      dst.ftq_is_rvc((in.ftq_prf_pc_resp_is_rvc >> port) & 1);
    }
    // <<< END OF YOUR PHASE 1 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_next(const In& in, const Q& q, const Tmp& t, D& d) {
    // >>> YOUR NEXT STATE: d == q on entry; write only the registers that change (arrays: d.a.at(i) = v); read q, not d
    d.wb_valid = 0;
    d.wb_load = 0;
    if (!in.rst_n) {
      if (q.rf_written) {
        for (int preg = 0; preg < q.rf.size(); ++preg)
          if (q.rf[preg]) d.rf.at(preg) = 0;
        d.rf_written = false;
      }
      return;
    }

    // Recovery filters incoming WB and load wakeups, not the RF commit of
    // writes already in the WB stage.
    commit_writes<false>(q, q.wb_valid, d);
    commit_writes<true>(q, t.fp_wb, d);
    if (in.rob_bcast_flush) return;
    for (int lane = 0; lane < prf_v::WB_LANES; ++lane) {
      const auto exe = prf_v::exe2prf(in.exe2prf, lane);
      if (!exe.valid() || !exe.dest_en()) continue;
      const unsigned idx = exe.rob_idx();
      const bool flag = exe.rob_flag();
      if (killed(in, idx, flag)) continue;
      const unsigned bit = 1u << lane;
      d.wb_valid |= bit;
      auto& wb = d.wb.at(lane);
      wb.preg = exe.dest_preg();
      wb.result = exe.result();
      if (kFpResultLanes & bit) wb.fp_result = exe.fresult();
      if (exe.op() == prf_v::uop_op_e::UOP_LOAD) {
        d.wb_load |= bit;
        wb.rob_idx = idx;
        wb.rob_flag = flag;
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
static_assert(std::is_same_v<prf::In, prf_In> && std::is_same_v<prf::Out, prf_Out> && prf::kFrameV3, "prf: the generated frame was changed");
