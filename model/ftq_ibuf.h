// ftq_ibuf model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module ftq_ibuf, cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/ftq_ibuf_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/ftq_ibuf_ports.h"
#include "gen/ftq_ibuf_views.h"   // named views of the packed ports (tools/port_views.py)
struct ftq_ibuf {
  using In = ftq_ibuf_In; using Out = ftq_ibuf_Out; using Care = ftq_ibuf_Care; using Out_S = ftq_ibuf_Out_S;
  using In_0 = ftq_ibuf_In_0; using Out_0 = ftq_ibuf_Out_0;
  using In_1 = ftq_ibuf_In_1; using Out_1 = ftq_ibuf_Out_1;
  using In_2 = ftq_ibuf_In_2; using Out_2 = ftq_ibuf_Out_2;
  static constexpr bool kFrameV3 = true;
  struct Q {
      // >>> YOUR REGISTERS: small registers as plain fields (default 0); every array as llmcpp::DArr<Elem, N> (read q.a[i], write d.a.at(i) = v)
    struct PcEntry {
      uint64_t base{}, next{};
      uint16_t taken{}, rvc{};
      bool carry{};
    };
    struct TrainEntry {
      uint64_t pcpn{};
      uint16_t alt{}, block{};
    };
    llmcpp::DArr<PcEntry, ftq_ibuf_v::FTQ_SIZE> pc;
    llmcpp::DArr<TrainEntry, ftq_ibuf_v::FTQ_SIZE> train;
    llmcpp::DArr<uint16_t, ftq_ibuf_v::FTQ_SIZE> redirect_block;
    llmcpp::DArr<uint64_t, ftq_ibuf_v::FTQ_SIZE> redirect_kind;
    llmcpp::DArr<uint64_t, ftq_ibuf_v::IDU_INST_BUFFER_SIZE> instructions;

    uint64_t empty_blocks{};
    unsigned commit{}, pd{}, s2{}, ifu{}, bpu{};
    unsigned ib_head{}, ib_tail{}, ib_count{};
    bool flush_prev{};

    // SRAM clears are represented by presence bits. The launched read keeps
    // its own mask because reset clears memory without updating read data.
    uint64_t train_present{}, train_read_present{};
    unsigned train_read_head{}, sweep_row{};
      // <<< END OF YOUR REGISTERS
  };
  using D = Q;
  struct Tmp {
      // >>> YOUR PER-CYCLE VALUES: reset every cycle before ph_state; written by a phase, read by later phases / ph_next
    unsigned ifu_count{};
    unsigned last_commit_tail{};
    bool retires_block{};
    unsigned push_count{};
    uint64_t push[ftq_ibuf_v::BACKEND_FETCH_WIDTH];
      // <<< END OF YOUR PER-CYCLE VALUES
  };
    // >>> YOUR HELPERS: static functions shared by the phases
  static constexpr unsigned kFtqMask = ftq_ibuf_v::FTQ_SIZE - 1;
  static constexpr unsigned kBankMask = ftq_ibuf_v::FTQ_PC_BANKS - 1;
  static constexpr unsigned kIbMask = ftq_ibuf_v::IDU_INST_BUFFER_SIZE - 1;
  static constexpr unsigned kIbCountMask = (1u << ftq_ibuf_v::IB_COUNT_W) - 1;
  static constexpr unsigned kIbEntryBits = 45;  // packed ib_entry_t

  static uint64_t bit(unsigned index) { return 1ull << index; }

  // An index selects only a bank; the window supplies that bank's row.
  static unsigned window_entry(unsigned head, unsigned index) {
    return (head + ((index - head) & kBankMask)) & kFtqMask;
  }

  static uint64_t slot_pc(const Q::PcEntry& entry, unsigned slot) {
    const unsigned step = slot ? slot + entry.carry : 0;
    return entry.base + (step << ftq_ibuf_v::SLOT_SHIFT);
  }

  // Half-open circular range [first, end), empty when both pointers match.
  static uint64_t ring_span(unsigned first, unsigned end) {
    const unsigned count = (end - first) & kFtqMask;
    const uint64_t low = bit(count) - 1;
    return (low << first) | ((low >> (kFtqMask - first)) >> 1);
  }

  static uint64_t make_instruction(const In_2& in, unsigned slot, bool last) {
    using namespace ftq_ibuf_v;
    uint64_t packed = 0;
    const ib_entry_t_w entry{&packed, 0};
    entry.inst(front2ftq_inst(in.front2ftq_inst, slot));
    entry.page_fault_inst(in.front2ftq_page_fault_inst >> slot);
    entry.pf_inst_hi(in.front2ftq_pf_inst_hi >> slot);
    entry.ftq_idx(in.front2ftq_ftq_idx);
    entry.ftq_offset(slot);
    entry.ftq_is_last(last);
    return packed;
  }
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 2 outputs:
    //   ftq2fe ftq_head_out
    using namespace ftq_ibuf_v;
    t.ifu_count = (q.bpu - q.ifu) & kFtqMask;
    const unsigned occupied = (q.bpu - q.commit) & kFtqMask;
    out.ftq2fe = {};

    const auto fe = ftq2fe_w(out.ftq2fe);
    const auto& pd = q.pc[q.pd];
    fe.ftq_full(occupied == kFtqMask || t.ifu_count >= 15);
    fe.ifu_empty(!t.ifu_count);
    fe.ifu_cnt_sat(t.ifu_count < 3 ? t.ifu_count : 3);
    fe.s2_empty(q.pd == q.s2);
    fe.ifu_addr(q.pc[q.ifu].base);
    fe.ifu_next_set_idx(q.pc[(q.ifu + 1) & kFtqMask].base >> 6);
    fe.pd_idx(q.pd);
    fe.pd_base_pc(pd.base);
    fe.pd_pred_dir(pd.taken);
    fe.pd_next_pc(pd.next);
    out.ftq_head_out = q.commit;
    // <<< END OF YOUR STATE OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_0(const In_0& in, const Q& q, Tmp& t, Out_0& out) {
    // >>> YOUR PHASE 0 OUTPUTS: write exactly these 11 outputs:
    //   ftq_commit_info_resp_alt_pred ftq_commit_info_resp_blk_id ftq_commit_info_resp_is_rvc
    //   ftq_commit_info_resp_next_pc ftq_commit_info_resp_pc ftq_commit_info_resp_pcpn
    //   ftq_commit_info_resp_pred_taken ftq_rob_pc_resp_is_rvc ftq_rob_pc_resp_pc out_rf_blk out_rf_type
    //   inputs that become readable at this phase (11):
    //     br_redirect_ftq_idx br_redirect_ftq_offset br_redirect_mispred br_redirect_pc ftq_rob_pc_req_ftq_idx
    //     ftq_rob_pc_req_ftq_offset rob_bcast_flush rob_commit_uop_ftq_idx rob_commit_uop_ftq_is_last
    //     rob_commit_uop_ftq_offset rst_n
    using namespace ftq_ibuf_v;
    const auto& rob = q.pc[window_entry(q.commit, in.ftq_rob_pc_req_ftq_idx)];
    const unsigned rob_slot = in.ftq_rob_pc_req_ftq_offset;
    out.ftq_rob_pc_resp_pc = slot_pc(rob, rob_slot);
    out.ftq_rob_pc_resp_is_rvc = (rob.rvc >> rob_slot) & 1;

    out.ftq_commit_info_resp_is_rvc = 0;
    out.ftq_commit_info_resp_pred_taken = 0;
    out.ftq_commit_info_resp_alt_pred = 0;
    out.ftq_commit_info_resp_pcpn = 0;
    out.ftq_commit_info_resp_blk_id = 0;
    const uint64_t commit_offsets = in.rob_commit_uop_ftq_offset;
    for (unsigned lane = 0; lane < COMMIT_WIDTH; ++lane) {
      const unsigned idx = rob_commit_uop_ftq_idx(in.rob_commit_uop_ftq_idx, lane);
      const unsigned slot = rob_commit_uop_ftq_offset(commit_offsets, lane);
      const auto& pc = q.pc[window_entry(q.commit, idx)];
      ftq_commit_info_resp_pc_set(out.ftq_commit_info_resp_pc, lane, slot_pc(pc, slot));
      ftq_commit_info_resp_next_pc_set(out.ftq_commit_info_resp_next_pc, lane, pc.next);
      const unsigned packed_lane = COMMIT_WIDTH - 1 - lane;
      out.ftq_commit_info_resp_is_rvc |= ((pc.rvc >> slot) & 1) << packed_lane;
      out.ftq_commit_info_resp_pred_taken |= ((pc.taken >> slot) & 1) << packed_lane;

      const unsigned train_idx = window_entry(q.train_read_head, idx);
      if (q.train_read_present & bit(train_idx)) {
        const auto& meta = q.train[train_idx];
        out.ftq_commit_info_resp_alt_pred |= ((meta.alt >> slot) & 1) << lane;
        constexpr unsigned pcpn_mask = (1u << PCPN_W) - 1;
        const unsigned pcpn = (meta.pcpn >> (slot * PCPN_W)) & pcpn_mask;
        out.ftq_commit_info_resp_pcpn |= pcpn << (packed_lane * PCPN_W);
        ftq_commit_info_resp_blk_id_set(out.ftq_commit_info_resp_blk_id, lane, meta.block);
      }
    }

    out.out_rf_blk = q.redirect_block[in.br_redirect_ftq_idx];
    constexpr unsigned kind_mask = (1u << KIND_W) - 1;
    out.out_rf_type = (q.redirect_kind[in.br_redirect_ftq_idx] >>
                       (in.br_redirect_ftq_offset * KIND_W)) & kind_mask;
    // <<< END OF YOUR PHASE 0 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_1(const In_1& in, const Q& q, Tmp& t, Out_1& out) {
    // >>> YOUR PHASE 1 OUTPUTS: write exactly these 7 outputs:
    //   ftq_dis_resp_is_rvc ftq_dis_resp_mdp ftq_dis_resp_pc ftq_prf_pc_resp_is_rvc ftq_prf_pc_resp_next_pc
    //   ftq_prf_pc_resp_pc ftq_prf_pc_resp_pred_taken
    //   inputs that become readable at this phase (5):
    //     ftq_dis_req_ftq_idx ftq_dis_req_ftq_offset ftq_prf_pc_req_ftq_idx ftq_prf_pc_req_ftq_offset
    //     rob_commit_valid
    using namespace ftq_ibuf_v;
    const uint64_t dispatch_offsets = in.ftq_dis_req_ftq_offset;
    const uint64_t prf_offsets = in.ftq_prf_pc_req_ftq_offset;
    const uint64_t prf_indices = in.ftq_prf_pc_req_ftq_idx;
    const unsigned head = ftq_dis_req_ftq_idx(in.ftq_dis_req_ftq_idx, 0);
    out.ftq_dis_resp_is_rvc = 0;
    out.ftq_dis_resp_mdp = 0;

    for (unsigned lane = 0; lane < DECODE_WIDTH; ++lane) {
      const unsigned idx = ftq_dis_req_ftq_idx(in.ftq_dis_req_ftq_idx, lane);
      const unsigned slot = ftq_dis_req_ftq_offset(dispatch_offsets, lane);
      const auto& pc = q.pc[window_entry(head, idx)];
      const uint32_t addr = slot_pc(pc, slot);
      ftq_dis_resp_pc_set(out.ftq_dis_resp_pc, lane, addr);
      ftq_dis_resp_mdp_set(out.ftq_dis_resp_mdp, lane,
                          (addr >> SLOT_SHIFT) ^ (addr >> (SLOT_SHIFT + LSU_MDP_BITS)));
      out.ftq_dis_resp_is_rvc |= ((pc.rvc >> slot) & 1) << lane;
    }

    out.ftq_prf_pc_resp_is_rvc = 0;
    out.ftq_prf_pc_resp_pred_taken = 0;
    for (unsigned lane = 0; lane < FTQ_PRF_PC_PORT_NUM; ++lane) {
      const auto& pc = q.pc[ftq_prf_pc_req_ftq_idx(prf_indices, lane)];
      const unsigned slot = ftq_prf_pc_req_ftq_offset(prf_offsets, lane);
      ftq_prf_pc_resp_pc_set(out.ftq_prf_pc_resp_pc, lane, slot_pc(pc, slot));
      ftq_prf_pc_resp_next_pc_set(out.ftq_prf_pc_resp_next_pc, lane, pc.next);
      out.ftq_prf_pc_resp_is_rvc |= ((pc.rvc >> slot) & 1) << lane;
      out.ftq_prf_pc_resp_pred_taken |= ((pc.taken >> slot) & 1) << lane;
    }

    const unsigned last = in.rob_commit_valid & in.rob_commit_uop_ftq_is_last;
    if (last) {
      const unsigned lane = 31 - __builtin_clz(last);
      t.last_commit_tail = (rob_commit_uop_ftq_idx(in.rob_commit_uop_ftq_idx, lane) + 1) & kFtqMask;
      t.retires_block = true;
    }
    // <<< END OF YOUR PHASE 1 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_2(const In_2& in, const Q& q, Tmp& t, Out_2& out) {
    // >>> YOUR PHASE 2 OUTPUTS: write exactly these 4 outputs:
    //   ftq2front_fire ftq2front_ready ibuf2idu_entry ibuf2idu_valid
    //   inputs that become readable at this phase (8):
    //     fe2ftq_pd fe2ftq_s0 fe2ftq_s2 front2ftq_ftq_idx front2ftq_inst front2ftq_page_fault_inst
    //     front2ftq_pf_inst_hi front2ftq_valid
    using namespace ftq_ibuf_v;
    const unsigned valid = in.front2ftq_valid;
    const unsigned incoming = __builtin_popcount(valid);
    const unsigned free = (IDU_INST_BUFFER_SIZE - q.ib_count) & kIbCountMask;
    const bool ready = !in.br_redirect_mispred && !q.flush_prev && incoming <= free;
    out.ftq2front_ready = ready;
    out.ftq2front_fire = ready ? valid : 0;
    if (ready) {
      t.push_count = incoming;
      unsigned rank = 0;
      for (unsigned lanes = valid; lanes;) {
        const unsigned slot = __builtin_ctz(lanes);
        lanes &= lanes - 1;
        t.push[rank++] = make_instruction(in, slot, !lanes);
      }
    }

    // The bypass zero-fills unused lanes; a nonempty queue exposes stale slots.
    const unsigned available = q.ib_count ? q.ib_count : t.push_count;
    const unsigned issued = available < DECODE_WIDTH ? available : DECODE_WIDTH;
    out.ibuf2idu_valid = (1u << issued) - 1;
    out.ibuf2idu_entry = {};
    if (q.ib_count) {
      for (unsigned lane = 0; lane < DECODE_WIDTH; ++lane) {
        const auto dst = ibuf2idu_entry_w(out.ibuf2idu_entry, lane);
        pv_put(dst.w, dst.o, kIbEntryBits, q.instructions[(q.ib_head + lane) & kIbMask]);
      }
    } else {
      for (unsigned lane = 0; lane < issued; ++lane) {
        const auto dst = ibuf2idu_entry_w(out.ibuf2idu_entry, lane);
        pv_put(dst.w, dst.o, kIbEntryBits, t.push[lane]);
      }
    }
    // <<< END OF YOUR PHASE 2 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_next(const In& in, const Q& q, const Tmp& t, D& d) {
    // >>> YOUR NEXT STATE: d == q on entry; write only the registers that change (arrays: d.a.at(i) = v); read q, not d
    using namespace ftq_ibuf_v;
    const bool flush = in.rob_bcast_flush;
    const bool recover = in.br_redirect_mispred;

    for (unsigned rank = 0; rank < t.push_count; ++rank) {
      d.instructions.at((q.ib_tail + rank) & kIbMask) = t.push[rank];
    }
    d.flush_prev = in.rst_n && flush;
    if (!in.rst_n || flush || recover) {
      d.ib_head = d.ib_tail = d.ib_count = 0;
    } else {
      // The first zero bit ends the consumed prefix, even if later lanes fire.
      const unsigned pop = __builtin_ctz(~in.idu_consume_fire | (1u << DECODE_WIDTH));
      d.ib_head = (q.ib_head + pop) & kIbMask;
      d.ib_tail = (q.ib_tail + t.push_count) & kIbMask;
      d.ib_count = (q.ib_count + t.push_count - pop) & kIbCountMask;
    }

    const auto s0 = fe2ftq_s0(in.fe2ftq_s0);
    const auto s2 = fe2ftq_s2(in.fe2ftq_s2);
    const auto pd = fe2ftq_pd(in.fe2ftq_pd);
    const bool frontend_live = !flush && !recover;
    const bool alloc = frontend_live && s0.wr_en();
    const bool predict = frontend_live && s2.wr_en();
    const bool decode = frontend_live && pd.fire();
    const unsigned drop = s0.drop_tail_n() < t.ifu_count ? s0.drop_tail_n() : t.ifu_count;
    const unsigned alloc_idx = (q.bpu - drop) & kFtqMask;

    // FTQ data tables are not reset along with the pointer registers.
    if (recover && !flush) {
      d.pc.at(in.br_redirect_ftq_idx).next = in.br_redirect_pc;
    } else if (frontend_live) {
      if (alloc) d.pc.at(alloc_idx) = {s0.addr(), 0, 0, 0, false};
      if (predict) {
        auto& pc = d.pc.at(q.s2);
        pc.taken = s2.pred_dir();
        pc.next = s2.next_pc();
        d.redirect_block.at(q.s2) = s2.blk_id();
      }
      if (decode) {
        auto& pc = d.pc.at(q.pd);
        pc.base = pd.pc0();
        pc.next = pd.next_pc();
        pc.taken = pd.pred_dir();
        pc.rvc = pd.is_rvc();
        pc.carry = pd.carry();
        uint64_t kinds = 0;
        for (unsigned slot = 0; slot < FETCH_WIDTH; ++slot) {
          kinds |= pd.slot_kind(slot) << (slot * KIND_W);
        }
        d.redirect_kind.at(q.pd) = kinds;
      }
    }

    if (!in.rst_n) {
      d.commit = d.pd = d.s2 = d.ifu = d.bpu = 0;
      d.empty_blocks = 0;
      // All SRAM banks sweep the same row; no read is launched during reset.
      d.train_present = q.train_present &
          ~(uint64_t{(1u << FTQ_PC_BANKS) - 1} << (q.sweep_row * FTQ_PC_BANKS));
      d.sweep_row = (q.sweep_row + 1) & (FTQ_SIZE / FTQ_PC_BANKS - 1);
      return;
    }

    // Pointer priority: ROB flush, branch recovery, then frontend and commit.
    unsigned next_commit = q.commit;
    if (flush) {
      next_commit = d.pd = d.s2 = d.ifu = d.bpu = 0;
      d.empty_blocks = 0;
    } else if (recover) {
      const unsigned tail = (in.br_redirect_ftq_idx + 1) & kFtqMask;
      d.pd = d.s2 = d.ifu = d.bpu = tail;
      d.empty_blocks = q.empty_blocks & ~ring_span(tail, q.bpu);
    } else {
      uint64_t empty = q.empty_blocks;
      // The two explicit drop flags clear at most two marks, even for drop=3.
      if (drop >= 1) empty &= ~bit((q.bpu - 1) & kFtqMask);
      if (drop >= 2) empty &= ~bit((q.bpu - 2) & kFtqMask);
      if (alloc) empty &= ~bit(alloc_idx);
      unsigned tail = (alloc_idx + alloc) & kFtqMask;
      const unsigned pd_head = (q.pd + decode) & kFtqMask;
      d.pd = pd_head;
      if (decode) {
        const uint64_t mark = bit(q.pd);
        empty = pd.empty_blk() ? empty | mark : empty & ~mark;
      }
      if (decode && pd.flush()) {
        empty &= ~ring_span(pd_head, tail);
        tail = d.ifu = d.s2 = pd_head;
      } else {
        d.ifu = (q.ifu + s0.ifu_pop()) & kFtqMask;
        d.s2 = (q.s2 + predict) & kFtqMask;
      }
      d.bpu = tail;

      if (t.retires_block) {
        next_commit = t.last_commit_tail;
        empty &= ~ring_span(q.commit, next_commit);
      }
      // Retirement can also skip one predecoded block that emitted no uops.
      if (next_commit != pd_head && (empty & bit(next_commit))) {
        empty &= ~bit(next_commit);
        next_commit = (next_commit + 1) & kFtqMask;
      }
      d.empty_blocks = empty;
    }
    d.commit = next_commit;

    // Each launched read sees the post-write data (write-first SRAM).
    uint64_t present = q.train_present;
    if (predict) {
      auto& meta = d.train.at(q.s2);
      meta.block = s2.blk_id();
      meta.alt = s2.alt_pred();
      uint64_t pcpn = 0;
      for (unsigned slot = 0; slot < BACKEND_FETCH_WIDTH; ++slot) {
        pcpn |= s2.pcpn(slot) << (slot * PCPN_W);
      }
      meta.pcpn = pcpn;
      present |= bit(q.s2);
      d.train_present = present;
    }
    d.train_read_head = next_commit;
    d.train_read_present = present;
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
static_assert(std::is_same_v<ftq_ibuf::In, ftq_ibuf_In> && std::is_same_v<ftq_ibuf::Out, ftq_ibuf_Out> && ftq_ibuf::kFrameV3, "ftq_ibuf: the generated frame was changed");
