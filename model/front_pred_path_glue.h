// front_pred_path_glue model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module front_pred_path__glue (the module front_pred_path with its child units cut out; their ports are the child__port fields), cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/front_pred_path_glue_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/front_pred_path_glue_ports.h"
#include "gen/front_pred_path_glue_views.h"   // named views of the packed ports (tools/port_views.py)
struct front_pred_path_glue {
  using In = front_pred_path_glue_In; using Out = front_pred_path_glue_Out; using Care = front_pred_path_glue_Care; using Out_S = front_pred_path_glue_Out_S;
  using In_0 = front_pred_path_glue_In_0; using Out_0 = front_pred_path_glue_Out_0;
  static constexpr bool kFrameV3 = true;
  struct Q {
      // >>> YOUR REGISTERS: small registers as plain fields (default 0); every array as llmcpp::DArr<Elem, N> (read q.a[i], write d.a.at(i) = v)
      // FDIP forwarding register and the saved halfword at a group boundary.
      uint64_t fdip_s2_va{};
      uint64_t lh_pc{};
      uint16_t lh_data{};
      bool fdip_s2_en{}, fdip_s2_clear{}, lh_valid{};

      // Registered repair information from front_pd_info.
      uint64_t pd_ras_val{}, pd_nb_pc{};
      uint8_t pd_ras_op{}, pd_hbits{};
      bool pd_valid{}, pd_flush{}, pd_hn{}, pd_nb_valid{};
      // <<< END OF YOUR REGISTERS
  };
  using D = Q;
  struct Tmp {
      // >>> YOUR PER-CYCLE VALUES: reset every cycle before ph_state; written by a phase, read by later phases / ph_next
      uint64_t corrected_next_pc{};
      unsigned valid_taken{}, false_branches{};
      bool checker_flush{};
      // <<< END OF YOUR PER-CYCLE VALUES
  };
    // >>> YOUR HELPERS: static functions shared by the phases
    static uint8_t history_symbol(uint64_t pc, uint64_t target) {
      using namespace front_pred_path_glue_v;
      constexpr unsigned kSlotShift = 1;  // PCs count halfword slots in the hash.
      const uint64_t slot = pc >> kSlotShift;
      const uint32_t mixed = slot ^ (target >> kSlotShift) ^ (slot >> 7);
      unsigned symbol = 0;
      for (unsigned i = 0; i < 32; i += HSYM_W) symbol ^= mixed >> i;
      return symbol & ((1u << HSYM_W) - 1);
    }

    // The child ports put lane 0 at the MSB end; the FTQ packed arrays
    // put lane 0 at the LSB end. Reverse the groups, not their contents.
    static uint64_t ftq_lane_metadata(uint64_t child_port) {
      using namespace front_pred_path_glue_v;
      static_assert(KIND_W == 3 && PCPN_W == 3);
      constexpr unsigned kBits = FETCH_WIDTH * KIND_W;
      constexpr uint64_t kLaneLsb = ((1ull << kBits) - 1) / 7;
      const uint64_t reversed = __builtin_bitreverse64(child_port) >> (64 - kBits);
      return ((reversed & kLaneLsb) << 2) | (reversed & (kLaneLsb << 1)) |
             ((reversed >> 2) & kLaneLsb);
    }
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 14 outputs:
    //   fdip_s2_clear fdip_s2_en fdip_s2_va u_bpu__pd_flush u_bpu__pd_hbits u_bpu__pd_hn u_bpu__pd_nb_pc
    //   u_bpu__pd_nb_valid u_bpu__pd_ras_op u_bpu__pd_ras_val u_bpu__pd_valid u_head_fix__lh_data u_head_fix__lh_pc
    //   u_head_fix__lh_valid
    out.fdip_s2_en = q.fdip_s2_en;
    out.fdip_s2_clear = q.fdip_s2_clear;
    out.fdip_s2_va = q.fdip_s2_va;
    out.u_head_fix__lh_valid = q.lh_valid;
    out.u_head_fix__lh_pc = q.lh_pc;
    out.u_head_fix__lh_data = q.lh_data;
    out.u_bpu__pd_valid = q.pd_valid;
    out.u_bpu__pd_flush = q.pd_flush;
    out.u_bpu__pd_hn = q.pd_hn;
    out.u_bpu__pd_hbits = q.pd_hbits;
    out.u_bpu__pd_ras_op = q.pd_ras_op;
    out.u_bpu__pd_ras_val = q.pd_ras_val;
    out.u_bpu__pd_nb_valid = q.pd_nb_valid;
    out.u_bpu__pd_nb_pc = q.pd_nb_pc;
    // <<< END OF YOUR STATE OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_0(const In_0& in, const Q& q, Tmp& t, Out_0& out) {
    // >>> YOUR PHASE 0 OUTPUTS: write exactly these 5 outputs:
    //   checker_flush_address checker_flush_enable fe2ftq_pd fe2ftq_s2 out_lane_valid
    //   inputs that become readable at this phase (58):
    //     actual_dir alt_pred base_pc be_refetch blk_id bpu_icache_read_ready br_type ftq_pd_base_pc ftq_pd_idx
    //     ftq_pd_next_pc ftq_pd_pred_dir global_refetch inst_rd next_rf_blk pcpn pred_dir predecode_can_run
    //     refetch_address refetch_pd rf_blk rf_is_rvc rf_pc rf_type rf_valid rst_n s2_wr_en target
    //     u_bpu__commit_tq_free u_bpu__commit_upd_free u_bpu__fetch_address u_bpu__hold_n u_bpu__icache_read_valid
    //     u_bpu__out_alt_pred u_bpu__out_blk_id u_bpu__out_pcpn u_bpu__out_pred_dir u_bpu__override_squash_n
    //     u_bpu__override_valid u_bpu__predict_next_fetch_address u_bpu__s2_base_pc u_bpu__s2_wr_req
    //     u_head_fix__carry u_head_fix__carry_low u_head_fix__group_end_pc u_head_fix__insts_o u_head_fix__is_rvc_o
    //     u_head_fix__kind_o u_head_fix__pd_pc_o u_head_fix__pf_hi_o u_head_fix__pf_o u_head_fix__ptarget_o
    //     u_head_fix__ptype_o u_head_fix__seq_next_o u_head_fix__slot_pc_o u_head_fix__straddle u_head_fix__valid_o
    //     upd_is_rvc upd_valid
    using namespace front_pred_path_glue_v;

    // Direct and indirect jumps are always taken; only conditional branches
    // use the predicted direction. The checker does not mask invalid lanes.
    constexpr unsigned kTypeWidth = 2;
    static_assert(FETCH_WIDTH * kTypeWidth == 32 && PREDECODE_NON_BRANCH == 0);
    const uint64_t types = in.u_head_fix__ptype_o;
    unsigned corrected_dir = 0;
    // Each nonzero pair describes a control lane, starting with lane 0 at the MSB.
    for (uint32_t control = types; control;) {
      const unsigned lane = __builtin_clz(control) / kTypeWidth;
      const unsigned bit = 1u << lane;
      const auto type = u_head_fix__ptype_o(types, lane);
      if (type != PREDECODE_BRANCH || (in.ftq_pd_pred_dir & bit)) corrected_dir |= bit;
      control &= ~(3u << ((FETCH_WIDTH - 1 - lane) * kTypeWidth));
    }
    t.corrected_next_pc = in.u_head_fix__seq_next_o;
    if (corrected_dir) {
      const unsigned lane = __builtin_ctz(corrected_dir);
      t.corrected_next_pc = u_head_fix__ptype_o(types, lane) == PREDECODE_JALR
                            ? in.ftq_pd_next_pc : u_head_fix__ptarget_o(in.u_head_fix__ptarget_o, lane);
    }
    t.checker_flush = t.corrected_next_pc != in.ftq_pd_next_pc;
    out.checker_flush_address = t.corrected_next_pc;
    out.checker_flush_enable = t.checker_flush;

    // Keep the valid prefix through the first valid taken lane, inclusive.
    const unsigned valid = in.u_head_fix__valid_o;
    t.valid_taken = valid & corrected_dir;
    t.false_branches = valid & in.ftq_pd_pred_dir & ~corrected_dir;
    const unsigned first_taken = t.valid_taken & -t.valid_taken;
    const unsigned cut_valid = first_taken ? valid & (first_taken * 2 - 1) : valid;
    out.out_lane_valid = in.predecode_can_run ? cut_valid : 0;

    out.fe2ftq_pd = {};
    const auto pd = fe2ftq_pd_w(out.fe2ftq_pd);
    pd.fire(in.predecode_can_run);
    pd.flush(in.predecode_can_run && t.checker_flush);
    pd.empty_blk(!cut_valid);
    pd.carry(in.u_head_fix__carry);
    pd.pc0(u_head_fix__pd_pc_o(in.u_head_fix__pd_pc_o, 0));
    pd.pred_dir(first_taken);
    pd.is_rvc(in.u_head_fix__is_rvc_o);
    pd.next_pc(t.corrected_next_pc);
    // slot_kind is the low field of the PD bundle.
    pv_put(pd.w, pd.o, FETCH_WIDTH * KIND_W, ftq_lane_metadata(in.u_head_fix__kind_o));

    out.fe2ftq_s2 = {};
    const auto s2 = fe2ftq_s2_w(out.fe2ftq_s2);
    s2.wr_en(in.s2_wr_en);
    s2.base_pc(in.u_bpu__s2_base_pc);
    s2.pred_dir(in.u_bpu__out_pred_dir);
    s2.next_pc(in.u_bpu__predict_next_fetch_address);
    s2.alt_pred(in.u_bpu__out_alt_pred);
    s2.blk_id(in.u_bpu__out_blk_id);
    // pcpn sits immediately above blk_id in the S2 bundle.
    pv_put(s2.w, s2.o + FTB_BLK_ID_W, FETCH_WIDTH * PCPN_W,
           ftq_lane_metadata(in.u_bpu__out_pcpn));
    // <<< END OF YOUR PHASE 0 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_next(const In& in, const Q& q, const Tmp& t, D& d) {
    // >>> YOUR NEXT STATE: d == q on entry; write only the registers that change (arrays: d.a.at(i) = v); read q, not d
    using namespace front_pred_path_glue_v;

    const bool checked = in.predecode_can_run;
    // Refetch/reset clears the carry valid bit, not the saved payload.
    if (!in.rst_n || in.be_refetch) d.lh_valid = false;
    else if (checked)
      d.lh_valid = in.u_head_fix__straddle && !t.valid_taken &&
                   (!t.checker_flush || t.corrected_next_pc == in.u_head_fix__group_end_pc);
    if (checked) {
      d.lh_pc = in.u_head_fix__group_end_pc;
      d.lh_data = in.u_head_fix__carry_low;
    }

    d.fdip_s2_en = in.rst_n && in.u_bpu__s2_wr_req;
    d.fdip_s2_clear = in.rst_n && (in.global_refetch || in.u_bpu__override_valid);
    d.fdip_s2_va = in.rst_n ? in.u_bpu__predict_next_fetch_address : 0;

    const bool pd_valid = in.rst_n && checked;
    d.pd_valid = pd_valid;
    const bool flush = pd_valid && t.checker_flush;
    d.pd_flush = flush;

    // Repair records are replaced every cycle, and are zero without a flush.
    d.pd_nb_valid = flush && t.false_branches;
    d.pd_nb_pc = (flush && t.false_branches)
                     ? u_head_fix__slot_pc_o(in.u_head_fix__slot_pc_o, __builtin_ctz(t.false_branches)) : 0;
    d.pd_hn = flush && t.valid_taken;
    d.pd_hbits = 0;
    d.pd_ras_op = 0;
    d.pd_ras_val = 0;
    if (flush && t.valid_taken) {
      const unsigned lane = __builtin_ctz(t.valid_taken);
      const auto pc = u_head_fix__slot_pc_o(in.u_head_fix__slot_pc_o, lane);
      const uint64_t types = in.u_head_fix__ptype_o;

      const auto type = u_head_fix__ptype_o(types, lane);
      const auto target = type == PREDECODE_JALR ? in.ftq_pd_next_pc
                                                : u_head_fix__ptarget_o(in.u_head_fix__ptarget_o, lane);
      d.pd_hbits = history_symbol(pc, target);
      const auto kind = u_head_fix__kind_o(in.u_head_fix__kind_o, lane);
      if (kind == BR_CALL) {
        d.pd_ras_op = 1;
        d.pd_ras_val = pc + ((in.u_head_fix__is_rvc_o & (1u << lane)) ? 2 : 4);
      } else if (kind == BR_RET) {
        d.pd_ras_op = 2;
      }
    }
    // <<< END OF YOUR NEXT STATE
  }
  // one cycle as the composed tile runs it (the unit check uses this): in/out/q/d/t are the members below
  In in; Out out; Q q, d; Tmp t;
  void cycle() {
    t = Tmp{}; ph_state(q, t, out);
    ph_0(in, q, t, out);
    { llmcpp::DArrSync s_; d = q; }
    ph_next(in, q, t, d);
  }
  void seq() { llmcpp::DArrSync s_; q = d; }
  // >>> OPTIONAL care rule: payload outputs compared only while their valid is set (never valids/readies/control)
  // static void care(const Out& ref, Care& c) { if (!ref.x_valid) c.x_bits_y = false; }
  // <<< END OF OPTIONAL care rule
};
static_assert(std::is_same_v<front_pred_path_glue::In, front_pred_path_glue_In> && std::is_same_v<front_pred_path_glue::Out, front_pred_path_glue_Out> && front_pred_path_glue::kFrameV3, "front_pred_path_glue: the generated frame was changed");
