// front_top_glue model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module front_top__glue (the module front_top with its child units cut out; their ports are the child__port fields), cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/front_top_glue_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/front_top_glue_ports.h"
#include "gen/front_top_glue_views.h"   // named views of the packed ports (tools/port_views.py)
struct front_top_glue {
  using In = front_top_glue_In; using Out = front_top_glue_Out; using Care = front_top_glue_Care; using Out_S = front_top_glue_Out_S;
  using In_0 = front_top_glue_In_0; using Out_0 = front_top_glue_Out_0;
  using In_1 = front_top_glue_In_1; using Out_1 = front_top_glue_Out_1;
  using In_2 = front_top_glue_In_2; using Out_2 = front_top_glue_Out_2;
  static constexpr bool kFrameV3 = true;
  struct Q {
      // >>> YOUR REGISTERS: small registers as plain fields (default 0); every array as llmcpp::DArr<Elem, N> (read q.a[i], write d.a.at(i) = v)
    llmcpp::DArr<llmcpp::BV<371>, front_top_glue_v::INST_FIFO_DEPTH> fetch_fifo;
    uint8_t read_ptr{}, write_ptr{}, count{};
    bool predecode_refetch{};
    uint64_t predecode_refetch_address{};
      // <<< END OF YOUR REGISTERS
  };
  using D = Q;
  struct Tmp {
      // >>> YOUR PER-CYCLE VALUES: reset every cycle before ph_state; written by a phase, read by later phases / ph_next
    bool refetch{};
    bool ftq_ready{};
    bool ifu_pending{};
    bool predecode_can_run{};
    bool predecode_flush{};
      // <<< END OF YOUR PER-CYCLE VALUES
  };
    // >>> YOUR HELPERS: static functions shared by the phases
    static inline uint16_t cache_half(const llmcpp::BV<256>& data, unsigned lane) {
      // ICache halfwords are an unpacked port, with lane zero at the MSB.
      constexpr unsigned lanes = front_top_glue_v::FETCH_WIDTH;
      const unsigned slot = lanes - 1 - lane;
      return data.w[slot / 4] >> (16 * (slot % 4));
    }

    static inline uint64_t reverse_halfwords(uint64_t word) {
      constexpr uint64_t even_halfwords = 0x0000ffff0000ffffULL;
      word = ((word & even_halfwords) << 16) | ((word >> 16) & even_halfwords);
      return (word << 32) | (word >> 32);
    }

    static inline void store_fetch(const In_1& in, llmcpp::BV<371>& slot) {
      using namespace front_top_glue_v;
      constexpr unsigned lanes = FETCH_WIDTH;
      constexpr unsigned lane_mask = (1u << lanes) - 1;
      const unsigned a_valid = in.u_icache__inst_valid;
      const unsigned a_fault = in.u_icache__page_fault_inst;
      const bool single_word = in.u_icache__fetch_single_word;
      const bool can_merge = !(a_fault & 1) && !single_word;
      const bool straddle = can_merge && in.u_icache__b_is_straddle;
      const unsigned b_len = in.u_icache__b_actual_n;
      const bool b_ok = in.u_icache__b_hit && b_len != 0;
      const bool tail_ok = can_merge && in.u_icache__b_is_tail && b_ok;
      const unsigned a_len = straddle ? in.u_icache__b_a_len : lanes;
      const unsigned a_mask = (1u << a_len) - 1;
      const unsigned b_valid = straddle && b_ok ? ((1u << b_len) - 1) << a_len : 0;
      const unsigned valid = ((a_valid & a_mask) | b_valid) & lane_mask;

      // Without a merged B, up16 follows the initial contiguous run of valid slots.
      uint16_t up16 = 0;
      if (straddle && b_ok) {
        up16 = cache_half(in.u_icache__b_half, b_len);
      } else if (valid & 1) {
        const unsigned next_lane = __builtin_ctz(~valid);
        if (!(a_fault & (1u << (next_lane - 1)))) {
          if (next_lane < lanes && (a_valid & (1u << next_lane))) {
            up16 = cache_half(in.u_icache__fetch_half, next_lane);
          } else {
            up16 = tail_ok ? cache_half(in.u_icache__b_half, 0) : in.u_icache__fetch_up16;
          }
        }
      }

      const auto entry = u_pred_path__inst_rd_w(slot);
      entry.is_straddle(straddle);
      entry.single_word(single_word);
      entry.tail_ok(tail_ok);
      entry.base(in.u_icache__fetch_pc);
      entry.valid(valid);
      entry.pf(a_fault & a_mask);
      entry.up16(up16);
      if (straddle) {
        for (unsigned lane = 0; lane < a_len; ++lane)
          entry.half(lane, cache_half(in.u_icache__fetch_half, lane));
        for (unsigned lane = a_len; lane < lanes; ++lane)
          entry.half(lane, (b_valid & (1u << lane)) ? cache_half(in.u_icache__b_half, lane - a_len) : INST_NOP_LO);
      } else {
        // Copy four halfwords at a time, reversing the unpacked port's lane order.
        // The packed half array starts just above the 16-bit up16 field.
        constexpr unsigned half_offset = 16;
        constexpr unsigned words = lanes / 4;
        for (unsigned i = 0; i < words; ++i) {
          pv_put(entry.w, entry.o + half_offset + 64 * i, 64,
                 reverse_halfwords(in.u_icache__fetch_half.w[words - 1 - i]));
        }
      }
    }
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 1 outputs:
    //   u_pred_path__inst_rd
    // The unqualified read port exposes the stored payload even when empty.
    out.u_pred_path__inst_rd = q.fetch_fifo[q.read_ptr];
    // <<< END OF YOUR STATE OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_0(const In_0& in, const Q& q, Tmp& t, Out_0& out) {
    // >>> YOUR PHASE 0 OUTPUTS: write exactly these 11 outputs:
    //   u_icache__fetch_address u_icache__refetch u_pred_path__bpu_icache_read_ready u_pred_path__ftq_pd_base_pc
    //   u_pred_path__ftq_pd_idx u_pred_path__ftq_pd_next_pc u_pred_path__ftq_pd_pred_dir u_pred_path__global_refetch
    //   u_pred_path__predecode_can_run u_pred_path__refetch_address u_pred_path__refetch_pd
    //   inputs that become readable at this phase (48):
    //     actual_dir alt_pred base_pc be_next_rf_blk be_refetch be_refetch_address be_rf_blk be_rf_is_rvc be_rf_pc
    //     be_rf_type be_rf_valid blk_id br_type csr_status_mstatus_mpp csr_status_mstatus_mprv
    //     csr_status_mstatus_mxr csr_status_mstatus_sum csr_status_privilege csr_status_satp dc_resp_data
    //     dc_resp_miss dc_resp_retry dc_resp_valid fence_i fifo_read_enable ftq2fe itlb_flush mem_req_accepted
    //     mem_req_accepted_id mem_req_ready mem_resp_id mem_resp_valid pcpn pred_dir rst_n target u_icache__b_a_len
    //     u_icache__b_actual_n u_icache__fetch_single_word u_pred_path__bpu_fetch_address u_pred_path__bpu_hold_n
    //     u_pred_path__commit_tq_free u_pred_path__commit_upd_free u_pred_path__fdip_s2_clear
    //     u_pred_path__fdip_s2_en u_pred_path__fdip_s2_va upd_is_rvc upd_valid
    const auto ftq = front_top_glue_v::ftq2fe(in.ftq2fe);
    t.refetch = in.be_refetch || q.predecode_refetch;
    t.ftq_ready = !ftq.ftq_full();
    t.ifu_pending = !t.refetch && !ftq.ifu_empty() && ftq.ifu_cnt_sat() > in.u_pred_path__bpu_hold_n;
    t.predecode_can_run = !t.refetch && in.fifo_read_enable && q.count != 0 && !ftq.s2_empty();

    out.u_icache__fetch_address = ftq.ifu_addr();
    out.u_icache__refetch = t.refetch;
    out.u_pred_path__global_refetch = t.refetch;
    out.u_pred_path__refetch_address = in.be_refetch ? in.be_refetch_address : q.predecode_refetch_address;
    out.u_pred_path__refetch_pd = q.predecode_refetch && !in.be_refetch;
    out.u_pred_path__predecode_can_run = t.predecode_can_run;
    out.u_pred_path__bpu_icache_read_ready = t.ftq_ready;
    out.u_pred_path__ftq_pd_base_pc = ftq.pd_base_pc();
    out.u_pred_path__ftq_pd_idx = ftq.pd_idx();
    out.u_pred_path__ftq_pd_next_pc = ftq.pd_next_pc();
    out.u_pred_path__ftq_pd_pred_dir = ftq.pd_pred_dir();
    // <<< END OF YOUR PHASE 0 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_1(const In_1& in, const Q& q, Tmp& t, Out_1& out) {
    // >>> YOUR PHASE 1 OUTPUTS: write exactly these 3 outputs:
    //   fe2ftq_s0 u_icache__req_valid u_pred_path__s2_wr_en
    //   inputs that become readable at this phase (27):
    //     mem_resp_data ptw_walk_req_ready ptw_walk_resp_fault ptw_walk_resp_leaf_level ptw_walk_resp_leaf_perm
    //     ptw_walk_resp_leaf_ppn ptw_walk_resp_valid ptw_walk_resp_vpn u_icache__b_half u_icache__b_hit
    //     u_icache__b_is_straddle u_icache__b_is_tail u_icache__fetch_half u_icache__fetch_pc u_icache__fetch_up16
    //     u_icache__ic_inflight u_icache__icache_ready u_icache__inst_valid u_icache__page_fault_inst
    //     u_icache__read_complete u_pred_path__bpu_icache_read_valid u_pred_path__bpu_override_squash_n
    //     u_pred_path__bpu_s2_wr_req u_pred_path__out_ftq_idx u_pred_path__out_instructions
    //     u_pred_path__out_page_fault_inst u_pred_path__out_pf_inst_hi
    const bool fifo_room = q.count + in.u_icache__ic_inflight < front_top_glue_v::INST_FIFO_DEPTH;
    const bool issue_fetch = t.ifu_pending && in.u_icache__icache_ready && fifo_room;
    out.u_icache__req_valid = issue_fetch;
    out.u_pred_path__s2_wr_en = in.u_pred_path__bpu_s2_wr_req && !t.refetch;

    out.fe2ftq_s0 = 0;
    const auto s0 = front_top_glue_v::fe2ftq_s0_w(out.fe2ftq_s0);
    s0.wr_en(in.u_pred_path__bpu_icache_read_valid && (t.ftq_ready || t.refetch));
    s0.addr(in.u_pred_path__bpu_fetch_address);
    s0.drop_tail_n(t.refetch ? 0 : in.u_pred_path__bpu_override_squash_n);
    s0.ifu_pop(issue_fetch);
    // <<< END OF YOUR PHASE 1 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_2(const In_2& in, const Q& q, Tmp& t, Out_2& out) {
    // >>> YOUR PHASE 2 OUTPUTS: write exactly these 1 outputs:
    //   u_icache__invalidate
    //   inputs that become readable at this phase (6):
    //     u_icache__ptw_walk_flush u_pred_path__checker_flush_address u_pred_path__checker_flush_enable
    //     u_pred_path__fe2ftq_pd u_pred_path__fe2ftq_s2 u_pred_path__out_lane_valid
    t.predecode_flush = t.predecode_can_run && in.u_pred_path__checker_flush_enable;
    out.u_icache__invalidate = t.predecode_flush;
    // <<< END OF YOUR PHASE 2 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_next(const In& in, const Q& q, const Tmp& t, D& d) {
    // >>> YOUR NEXT STATE: d == q on entry; write only the registers that change (arrays: d.a.at(i) = v); read q, not d
    constexpr unsigned depth = front_top_glue_v::INST_FIFO_DEPTH;
    const bool push = in.u_icache__read_complete && !t.refetch && q.count < depth;
    // FIFO storage has its own write enable and is not reset.
    if (push) store_fetch(in, d.fetch_fifo.at(q.write_ptr));

    if (!in.rst_n) {
      d.read_ptr = d.write_ptr = d.count = 0;
      d.predecode_refetch = false;
      d.predecode_refetch_address = 0;
      return;
    }
    d.predecode_refetch = t.predecode_flush;
    d.predecode_refetch_address = in.u_pred_path__checker_flush_address;

    if (t.refetch) {
      // Flush the queue by moving the head to the tail, without clearing its slots.
      d.read_ptr = q.write_ptr;
      d.count = 0;
    } else {
      const bool pop = t.predecode_can_run;
      if (push) d.write_ptr = (q.write_ptr + 1) & (depth - 1);
      if (pop) d.read_ptr = (q.read_ptr + 1) & (depth - 1);
      d.count = q.count + push - pop;
    }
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
static_assert(std::is_same_v<front_top_glue::In, front_top_glue_In> && std::is_same_v<front_top_glue::Out, front_top_glue_Out> && front_top_glue::kFrameV3, "front_top_glue: the generated frame was changed");
