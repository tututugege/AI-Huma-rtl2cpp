// dispatch model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module dispatch, cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/dispatch_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/dispatch_ports.h"
#include "gen/dispatch_views.h"   // named views of the packed ports (tools/port_views.py)
struct dispatch {
  using In = dispatch_In; using Out = dispatch_Out; using Care = dispatch_Care; using Out_S = dispatch_Out_S;
  using In_0 = dispatch_In_0; using Out_0 = dispatch_Out_0;
  static constexpr bool kFrameV3 = true;
  struct Q {
      // >>> YOUR REGISTERS: small registers as plain fields (default 0); every array as llmcpp::DArr<Elem, N> (read q.a[i], write d.a.at(i) = v)
    struct Lane {
      llmcpp::BV<200> renamed;
      // Rename-derived ROB fields are stable even after the lane becomes invalid.
      llmcpp::BV<150> rob_payload;
      uint32_t pc{};
      uint8_t mdp{};
      bool compressed{};
      bool memory{};
      bool loaded{};
    };
    uint8_t valid{};
    llmcpp::DArr<Lane, dispatch_v::NUM_SLOTS> lanes;
    // One bit per physical tag; pad to the full encoded tag space.
    llmcpp::BV<(1 << dispatch_v::PRF_IDX_WIDTH)> busy;
      // <<< END OF YOUR REGISTERS
  };
  using D = Q;
  struct Tmp {
      // >>> YOUR PER-CYCLE VALUES: reset every cycle before ph_state; written by a phase, read by later phases / ph_next
    llmcpp::BV<(1 << dispatch_v::PRF_IDX_WIDTH)> canceled;
    uint8_t fired{};
    bool ready{};
      // <<< END OF YOUR PER-CYCLE VALUES
  };
    // >>> YOUR HELPERS: static functions shared by the phases
  using Renamed = dispatch_v::ren_out_uop_t;
  using Tags = llmcpp::BV<(1 << dispatch_v::PRF_IDX_WIDTH)>;
  struct Route {
    bool load, store, atomic, sc, branch, fp, integer, serial, stop_after;
  };
  struct Allocation {
    unsigned rob_idx, stq_idx, ldq_idx;
    bool rob_flag, stq_flag;
  };

  static inline Route route(const Renamed& u) {
    using namespace dispatch_v;
    using namespace inst_type_e;
    constexpr unsigned amo_sc = 3, fp_i2f = 4; // dis_pkg encodings
    const unsigned type = u.inst_type(), amo_op = u.func7() >> 2;
    const bool atomic = type == INST_AMO;
    const bool sc = atomic && amo_op == amo_sc;
    const bool load = type == INST_LOAD || (atomic && !sc);
    const bool store = type == INST_STORE || (atomic && amo_op != AMO_LR);
    const bool branch = type == INST_BR || type == INST_JAL || type == INST_JALR;
    const bool fp = type == INST_FPOP && u.fp_cls() != fp_i2f;
    const bool integer = !load && !store && !fp && type != INST_BR && !u.me_elim();
    const bool serial = atomic || type == INST_CSR || type == INST_MRET ||
                        type == INST_ECALL || type == INST_EBREAK;
    return {load, store, atomic, sc, branch, fp, integer, serial, atomic || type == INST_WFI};
  }

  static inline unsigned integer_op(unsigned type) {
    using namespace dispatch_v::inst_type_e;
    using namespace dispatch_v::uop_op_e;
    switch (type) {
      case INST_MUL: return UOP_MUL;
      case INST_DIV: return UOP_DIV;
      case INST_CSR: return UOP_CSR;
      case INST_FENCE: return UOP_FENCE;
      case INST_ECALL: return UOP_ECALL;
      case INST_MRET: return UOP_MRET;
      case INST_SRET: return UOP_SRET;
      case INST_SFENCE_VMA: return UOP_SFENCE_VMA;
      case INST_FENCE_I: return UOP_FENCE_I;
      case INST_EBREAK: return UOP_EBREAK;
      case INST_WFI: return UOP_WFI;
      case INST_FPOP: return UOP_I2F;
      default: return UOP_ADD;
    }
  }

  static inline void set_tag(Tags& tags, unsigned tag) {
    tags.w[tag >> 6] |= 1ull << (tag & 63);
  }
  static inline void clear_tag(Tags& tags, unsigned tag) {
    tags.w[tag >> 6] &= ~(1ull << (tag & 63));
  }

  static inline void write_rob_payload(const Renamed& u, const Route& r,
                                      const dispatch_v::dis_rob_uop_t_w& dst) {
    using namespace dispatch_v;
    using namespace inst_type_e;
    const unsigned type = u.inst_type();
    const unsigned csr = u.csr_idx();
    dst.diag_val(u.diag_val());
    dst.dest_areg(u.dest_areg());
    dst.src1_areg(u.src1_areg());
    dst.dest_fp(u.dest_fp());
    dst.fs_need(type == INST_FPOP || (type == INST_LOAD && u.dest_fp()) ||
                (type == INST_STORE && u.src2_fp()) || (type == INST_CSR && csr >= 1 && csr <= 3));
    dst.ftq_idx(u.ftq_idx());
    dst.ftq_offset(u.ftq_offset());
    dst.ftq_is_last(u.ftq_is_last());
    dst.itype(type);
    dst.dest_en(u.dest_en());
    dst.is_amo_lr((u.func7() >> 2) == AMO_LR);
    dst.imm(u.imm());
    const unsigned completion = ((r.integer || r.load || r.fp) ? CPLT_G0 : 0) |
                                ((r.branch || r.store) ? CPLT_G1 : 0) |
                                (r.store ? CPLT_G2 : 0);
    dst.expect_mask(r.sc ? CPLT_G0 | CPLT_G2 : completion);
    dst.page_fault_inst(u.page_fault_inst());
    dst.pf_inst_hi(u.pf_inst_hi());
    dst.illegal_inst(u.illegal_inst());
  }

  static inline void write_rob_slot(const Q::Lane& lane, const Allocation& a,
                                   const dispatch_v::dis_rob_uop_t_w& dst) {
    using namespace dispatch_v;
    // All allocation fields fit in the low word of dis_rob_uop_t.
    uint64_t low = lane.rob_payload.w[0];
    const dis_rob_uop_t_w fields{&low, 0};
    fields.rob_idx(a.rob_idx);
    fields.rob_flag(a.rob_flag);
    fields.stq_idx(a.stq_idx);
    fields.stq_flag(a.stq_flag);
    if (!lane.loaded) fields.expect_mask(CPLT_G0); // The zeroed stage decodes as a NOP.
    pv_put(dst.w, dst.o, 64, low);
    pv_put(dst.w, dst.o + 64, 64, lane.rob_payload.w[1]);
    pv_put(dst.w, dst.o + 128, 22, lane.rob_payload.w[2]);
  }

  static inline void write_issue(const Q::Lane& lane, const Renamed& u, const Route& r,
                                 const Allocation& a, const Tags& busy, unsigned op,
                                 const dispatch_v::dis_iss_uop_t_w& dst) {
    using namespace dispatch_v;
    using namespace inst_type_e;
    using namespace uop_op_e;
    const unsigned type = u.inst_type();
    const bool link = op == UOP_ADD && (type == INST_JAL || type == INST_JALR);
    const bool rmw_data = op == UOP_STD && r.atomic && !r.sc;
    const unsigned src1 = u.src1_preg(), src2 = u.src2_preg(), src3 = u.src3_preg();
    const unsigned dest = u.dest_preg();
    dst.dest_preg(dest);
    dst.src1_preg(rmw_data ? dest : src1);
    dst.src2_preg(src2);
    dst.src3_preg(src3);
    dst.ftq_idx(u.ftq_idx());
    dst.ftq_offset(u.ftq_offset());
    dst.is_atomic(u.is_atomic() || (op == UOP_STD && r.atomic));
    bool dest_en = u.dest_en();
    if (op == UOP_JUMP || (op == UOP_STD && r.atomic)) dest_en = false;
    if (op == UOP_STA && r.atomic) dest_en = r.sc;
    dst.dest_en(dest_en);
    dst.src1_en((op == UOP_JUMP && type == INST_JALR) ||
                (u.src1_en() && !link && !(op == UOP_STD && (type == INST_STORE || r.sc))));
    dst.src2_en((op == UOP_STD && type == INST_STORE) ||
                (u.src2_en() && !link && op != UOP_STA && !(op == UOP_LOAD && r.atomic)));
    dst.src3_en(u.src3_en());
    // Enable overrides on decomposed uops do not change their inherited busy bits.
    dst.src1_busy(rmw_data ? (u.func7() >> 2) != AMO_SWAP : u.src1_en() && busy.bit(src1));
    dst.src2_busy(u.src2_en() && busy.bit(src2));
    dst.src3_busy(u.src3_en() && busy.bit(src3));
    dst.dest_fp(u.dest_fp());
    dst.src1_fp(u.src1_fp());
    dst.src2_fp(u.src2_fp());
    dst.src1_is_pc(u.src1_is_pc());
    dst.src2_is_imm(u.src2_is_imm());
    dst.is_word(u.is_word());
    dst.func3(u.func3());
    dst.func7(u.func7());
    dst.imm(link ? (lane.compressed ? 2 : 4) : u.imm());
    dst.csr_idx(u.csr_idx());
    dst.rob_idx(a.rob_idx);
    dst.stq_idx(a.stq_idx);
    dst.stq_flag(a.stq_flag);
    dst.ldq_idx(a.ldq_idx);
    dst.rob_flag(a.rob_flag);
    dst.op(op);
  }
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 1 outputs:
    //   pmu_slot_valid
    // The PMU port is unpacked (lane zero is the most significant bit).
    out.pmu_slot_valid = __builtin_bitreverse8(q.valid);
    // <<< END OF YOUR STATE OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_0(const In_0& in, const Q& q, Tmp& t, Out_0& out) {
    // >>> YOUR PHASE 0 OUTPUTS: write exactly these 14 outputs:
    //   dis2iss_req_uop dis2iss_req_valid dis2lsu_alloc_req dis2lsu_ldq_alloc_req dis2lsu_ldq_idx dis2lsu_ldq_mdp
    //   dis2lsu_ldq_pc dis2lsu_ldq_rob_flag dis2lsu_ldq_rob_idx dis2lsu_rob_flag dis2lsu_rob_idx dis2ren_ready
    //   dis2rob_dis_fire dis2rob_uop
    //   inputs that become readable at this phase (21):
    //     dec_bcast_mispred iss2dis_ready_num iss_awake_cancel_preg iss_awake_cancel_valid lsu2dis_ldq_alloc_idx
    //     lsu2dis_ldq_free lsu2dis_stq_free lsu2dis_stq_tail lsu2dis_stq_tail_flag lsu2iss_cancel_preg
    //     lsu2iss_cancel_valid ren2dis_uop ren2dis_valid rob2dis_empty rob2dis_enq_idx rob2dis_free rob2dis_ready
    //     rob2dis_rob_flag rob2dis_stall rob_bcast_flush rst_n
    using namespace dispatch_v;
    using namespace uop_op_e;
    using namespace inst_type_e;

    out.dis2iss_req_uop = {};
    out.dis2iss_req_valid = 0;
    out.dis2lsu_alloc_req = 0;
    out.dis2lsu_rob_idx = 0;
    out.dis2lsu_rob_flag = 0;
    out.dis2lsu_ldq_alloc_req = 0;
    out.dis2lsu_ldq_idx = 0;
    out.dis2lsu_ldq_rob_idx = 0;
    out.dis2lsu_ldq_rob_flag = 0;
    out.dis2lsu_ldq_mdp = 0;
    out.dis2lsu_ldq_pc = {};
    out.dis2rob_uop = {};

    for (unsigned p = in.iss_awake_cancel_valid; p; p &= p - 1) {
      const unsigned tag = iss_awake_cancel_preg(in.iss_awake_cancel_preg, __builtin_ctz(p));
      if (tag < TAG_NUM) set_tag(t.canceled, tag);
    }
    for (unsigned p = in.lsu2iss_cancel_valid; p; p &= p - 1) {
      const unsigned tag = lsu2iss_cancel_preg(in.lsu2iss_cancel_preg, __builtin_ctz(p));
      if (tag < TAG_NUM) set_tag(t.canceled, tag);
    }
    Tags busy;
    if (q.valid) {
      for (unsigned w = 0; w < (1u << PRF_IDX_WIDTH) / 64; ++w)
        busy.w[w] = q.busy.w[w] | t.canceled.w[w];
    }

    constexpr unsigned rob_size = 1u << ROB_IDX_WIDTH;
    constexpr unsigned stq_size = 1u << STQ_IDX_WIDTH;
    unsigned rank = 0, loads = 0, stores = 0;
    unsigned used[IQ_NUM]{};
    const bool enabled = in.rob2dis_ready && !in.rob2dis_stall &&
                         !in.rob_bcast_flush && !in.dec_bcast_mispred;
    bool stopped = false;
    for (unsigned i = 0; i < NUM_SLOTS; ++i) {
      const auto& lane = q.lanes[i];
      const unsigned rob_pos = in.rob2dis_enq_idx + rank;
      const unsigned stq_pos = in.lsu2dis_stq_tail + stores;
      Allocation a{rob_pos & (rob_size - 1), lane.memory ? stq_pos & (stq_size - 1) : 0,
                   0, in.rob2dis_rob_flag != (rob_pos >= rob_size),
                   lane.memory && (in.lsu2dis_stq_tail_flag ^ (stq_pos >= stq_size))};
      write_rob_slot(lane, a, dis2rob_uop_w(out.dis2rob_uop, i));
      if (!(q.valid & (1u << i))) continue;
      const Renamed u{lane.renamed.w, 0};
      const Route r = route(u);
      if (r.load) a.ldq_idx = lsu2dis_ldq_alloc_idx(in.lsu2dis_ldq_alloc_idx, loads);

      bool fits = enabled && !stopped && rank < in.rob2dis_free &&
                  (!r.load || loads < in.lsu2dis_ldq_free) &&
                  (!r.store || stores < in.lsu2dis_stq_free) &&
                  (!r.serial || (rank == 0 && in.rob2dis_empty));
      // Allocate IQ positions before testing fire. Blocked lanes still drive their IQ payloads.
      uint64_t issue_ports = 0;
      const auto emit = [&](unsigned queue, unsigned op) {
        const unsigned port = used[queue]++;
        fits &= port < iss2dis_ready_num(in.iss2dis_ready_num, queue);
        if (port < IQ_PORTS) {
          const unsigned flat = queue * IQ_PORTS + port;
          issue_ports |= 1ull << (IQ_NUM * IQ_PORTS - 1 - flat);
          write_issue(lane, u, r, a, busy, op, dis2iss_req_uop_w(out.dis2iss_req_uop, flat));
        }
      };
      if (r.integer) {
        const unsigned op = integer_op(u.inst_type());
        const bool second = op == UOP_I2F || (op != UOP_CSR && op != UOP_DIV && (a.rob_idx & 1));
        emit(second ? IQ_INT1 : IQ_INT, op);
      }
      if (r.load) emit(IQ_MEM, UOP_LOAD);
      if (r.store) {
        emit(IQ_MEM, UOP_STA);
        emit(IQ_STD, UOP_STD);
      }
      if (r.branch) emit(IQ_BR, u.inst_type() == INST_BR ? UOP_BR : UOP_JUMP);
      if (r.fp) emit(IQ_FP, u.fp_cls() == FPC_FDIV ? UOP_FDIV :
                           u.fp_cls() == FPC_MISC ? UOP_FMISC : UOP_FMA);

      if (fits) {
        t.fired |= 1u << i;
        out.dis2iss_req_valid |= issue_ports;
        if (r.store) {
          out.dis2lsu_alloc_req |= 1u << stores;
          if (a.rob_flag) out.dis2lsu_rob_flag |= 1u << stores;
          dis2lsu_rob_idx_set(out.dis2lsu_rob_idx, stores, a.rob_idx);
        }
        if (r.load) {
          out.dis2lsu_ldq_alloc_req |= 1u << loads;
          if (a.rob_flag) out.dis2lsu_ldq_rob_flag |= 1u << loads;
          dis2lsu_ldq_idx_set(out.dis2lsu_ldq_idx, loads, a.ldq_idx);
          dis2lsu_ldq_rob_idx_set(out.dis2lsu_ldq_rob_idx, loads, a.rob_idx);
          dis2lsu_ldq_mdp_set(out.dis2lsu_ldq_mdp, loads, lane.mdp);
          dis2lsu_ldq_pc_set(out.dis2lsu_ldq_pc, loads, lane.pc);
        }
      }
      stopped |= !fits || r.stop_after;
      if (u.dest_en() && !u.me_elim() && (u.dest_areg() || u.dest_fp()))
        set_tag(busy, u.dest_preg());
      ++rank;
      loads += r.load;
      stores += r.store;
    }
    out.dis2rob_dis_fire = t.fired;
    out.dis2ren_ready = t.ready = !stopped;
    // <<< END OF YOUR PHASE 0 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_next(const In& in, const Q& q, const Tmp& t, D& d) {
    // >>> YOUR NEXT STATE: d == q on entry; write only the registers that change (arrays: d.a.at(i) = v); read q, not d
    using namespace dispatch_v;
    if (!in.rst_n) {
      d.valid = 0;
      d.busy = {};
      for (unsigned i = 0; i < NUM_SLOTS; ++i)
        if (q.lanes[i].loaded) d.lanes.at(i) = {};
      return;
    }

    // A cancel makes a tag busy again; a wake wins over cancel, and dispatch wins over both.
    for (unsigned w = 0; w < (1u << PRF_IDX_WIDTH) / 64; ++w)
      d.busy.w[w] = q.busy.w[w] | t.canceled.w[w];
    for (unsigned p = in.iss_awake_wake_valid; p; p &= p - 1)
      clear_tag(d.busy, iss_awake_wake_preg(in.iss_awake_wake_preg, __builtin_ctz(p)));
    for (unsigned p = in.lsu2iss_wake_valid; p; p &= p - 1)
      clear_tag(d.busy, lsu2iss_wake_preg(in.lsu2iss_wake_preg, __builtin_ctz(p)));
    for (unsigned p = t.fired; p; p &= p - 1) {
      const auto& lane = q.lanes[__builtin_ctz(p)];
      const Renamed u{lane.renamed.w, 0};
      if (u.dest_en() && !u.me_elim() && u.dest_preg() < TAG_NUM)
        set_tag(d.busy, u.dest_preg());
    }

    const bool kill = in.rob_bcast_flush || in.dec_bcast_mispred;
    d.valid = kill ? 0 : t.ready ? in.ren2dis_valid : q.valid & ~t.fired;
    if (t.ready) {
      // Rename payloads are sampled even for invalid lanes and during a kill.
      for (unsigned i = 0; i < NUM_SLOTS; ++i) {
        const auto u = ren2dis_uop(in.ren2dis_uop, i);
        const auto& old = q.lanes[i];
        const llmcpp::BV<200> renamed{{pv_get(u.w, u.o, 64), pv_get(u.w, u.o + 64, 64),
                                     pv_get(u.w, u.o + 128, 64), pv_get(u.w, u.o + 192, 8)}};
        const unsigned pc = ren2dis_uop_pc(in.ren2dis_uop_pc, i);
        const unsigned mdp = ren2dis_uop_mdp(in.ren2dis_uop_mdp, i);
        const bool compressed = (in.ren2dis_uop_is_rvc >> i) & 1;
        const bool renamed_changed = renamed != old.renamed;
        if (!renamed_changed && pc == old.pc && mdp == old.mdp && compressed == old.compressed)
          continue;

        auto& lane = d.lanes.at(i);
        lane.pc = pc;
        lane.mdp = mdp;
        lane.compressed = compressed;
        if (renamed_changed || !old.loaded) {
          const Route r = route(u);
          lane.renamed = renamed;
          lane.loaded = true;
          lane.memory = r.load || r.store;
          write_rob_payload(u, r, {lane.rob_payload.w, 0});
        }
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
static_assert(std::is_same_v<dispatch::In, dispatch_In> && std::is_same_v<dispatch::Out, dispatch_Out> && dispatch::kFrameV3, "dispatch: the generated frame was changed");
