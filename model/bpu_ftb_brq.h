// bpu_ftb_brq model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module bpu_ftb_brq, cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/bpu_ftb_brq_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/bpu_ftb_brq_ports.h"
#include "gen/bpu_ftb_brq_views.h"   // named views of the packed ports (tools/port_views.py)
struct bpu_ftb_brq {
  using In = bpu_ftb_brq_In; using Out = bpu_ftb_brq_Out; using Care = bpu_ftb_brq_Care; using Out_S = bpu_ftb_brq_Out_S;
  static constexpr bool kFrameV3 = true;
  struct Q {
      // >>> YOUR REGISTERS: small registers as plain fields (default 0); every array as llmcpp::DArr<Elem, N> (read q.a[i], write d.a.at(i) = v)
      struct Branch {
        uint64_t pc, target;
        uint16_t block_id;
        uint8_t type, pcpn;
        bool is_rvc, actual_dir, pred_dir, alt_pred;
      };
      llmcpp::DArr<Branch, bpu_ftb_brq_v::FTB_BRQ_N> branches;
      llmcpp::DArr<llmcpp::BV<bpu_ftb_brq_v::REC_BITS>, bpu_ftb_brq_v::FTB_REC_N> records;
      unsigned head = 0, count = 0, sweep_addr = 0;
      Out_S training{};
      // <<< END OF YOUR REGISTERS
  };
  using D = Q;
  struct Tmp {
      // >>> YOUR PER-CYCLE VALUES: reset every cycle before ph_state; written by a phase, read by later phases / ph_next
      // <<< END OF YOUR PER-CYCLE VALUES
  };
    // >>> YOUR HELPERS: static functions shared by the phases
    static constexpr unsigned kQueueMask = bpu_ftb_brq_v::FTB_BRQ_N - 1;
    static constexpr unsigned kRecordMask = bpu_ftb_brq_v::FTB_REC_N - 1;
    static constexpr unsigned kFetchSlots = 16;  // ttg_cfg_pkg::FETCH_WIDTH
    static constexpr uint64_t kPageMask = 4095;
    // Wide histories are copied as bit slices; the generated view reads at most 64 bits.
    static constexpr unsigned kExHistoryBit = 631;
    static constexpr unsigned kAhKeyHistoryBit = 429;

    static uint64_t block_end(uint64_t base) {
      const uint64_t end = base + kFetchSlots * bpu_ftb_brq_v::SLOT_BYTES;
      return ((base ^ end) & ~kPageMask) ? end & ~kPageMask : end;
    }

    template <int W>
    static void copy_slice(llmcpp::BV<W>& out, const uint64_t* words, unsigned start) {
      for (unsigned bit = 0; bit < W; bit += 64) {
        const unsigned width = W - bit < 64 ? W - bit : 64;
        out.w[bit / 64] = bpu_ftb_brq_v::pv_get(words, start + bit, width);
      }
    }

    static void train(const Q& q, Out_S& out) {
      using namespace bpu_ftb_brq_v;
      out.upd_en = false;
      if (!q.count) return;

      // The RTL reads the *next* head on the same edge that installs it.
      // With write-first forwarding, its latched data is exactly this word in q.
      const auto& branch = q.branches[q.head];
      const auto& record = q.records[branch.block_id & kRecordMask];
      const ftb_rec_t rec{record.w, 0};
      if (!rec.valid() || rec.id() != branch.block_id) return;

      const uint64_t base = rec.base();
      const bool carried = branch.pc + SLOT_BYTES == base;
      if (!carried && (branch.pc < base || branch.pc >= block_end(base))) return;

      out.upd_en = true;
      out.upd_start = base;
      out.upd_pc = branch.pc;
      out.upd_prev_base = rec.prev_base();
      out.upd_ah_v = rec.ah_v();
      out.upd_ah_self0 = rec.ah_self0();
      out.upd_ah_key_base = rec.ah_key_base();
      out.upd_ah_key_ex_fh = pv_get(rec.w, kAhKeyHistoryBit + 64, 8);
      out.upd_ah_key_ex_fh = (out.upd_ah_key_ex_fh << 64) | pv_get(rec.w, kAhKeyHistoryBit, 64);
      copy_slice(out.upd_ex_fh, rec.w, kExHistoryBit);
      copy_slice(out.upd_ftb1_meta, rec.w, rec.ftb1_meta().o);
      copy_slice(out.upd_ah_meta, rec.w, rec.ah_meta().o);

      uint64_t packed[2]{};
      const ftb_br_upd_t_w upd{packed, 0};
      upd.offset(carried ? 0 : (branch.pc - base) >> SLOT_SHIFT);
      upd.carried(carried);
      upd.is_rvc(branch.is_rvc);
      upd.br_type(branch.type);
      upd.actual_dir(branch.actual_dir);
      upd.pred_dir(branch.pred_dir);
      upd.alt_pred(branch.alt_pred);
      upd.pcpn(branch.pcpn);
      upd.target(branch.target);
      const llmcpp::u128 high = packed[1];
      out.upd_br = (high << 64) | packed[0];
    }
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 14 outputs:
    //   commit_tq_free commit_upd_free upd_ah_key_base upd_ah_key_ex_fh upd_ah_meta upd_ah_self0 upd_ah_v upd_br
    //   upd_en upd_ex_fh upd_ftb1_meta upd_pc upd_prev_base upd_start
    out = q.training;
    out.commit_tq_free = 15;
    out.commit_upd_free = 15;
    // <<< END OF YOUR STATE OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_next(const In& in, const Q& q, const Tmp& t, D& d) {
    // >>> YOUR NEXT STATE: d == q on entry; write only the registers that change (arrays: d.a.at(i) = v); read q, not d
    using namespace bpu_ftb_brq_v;
    if (!in.rst_n) {
      d.records.at(q.sweep_addr) = {};
      d.sweep_addr = (q.sweep_addr + 1) & kRecordMask;
      // Emptying the ring makes its old payloads unreachable.
      d.head = 0;
      d.count = 0;
      d.training = {};
      return;
    }

    if (in.rec_wr_en) d.records.at(in.rec_wr_addr) = in.rec_wr_data;
    train(q, d.training);

    // Retire one branch even when its record cannot be used for training.
    const bool pop = q.count != 0;
    const unsigned head = (q.head + pop) & kQueueMask;
    unsigned count = q.count - pop;
    for (unsigned lanes = in.upd_valid; lanes && count < FTB_BRQ_N; lanes &= lanes - 1) {
      const unsigned lane = __builtin_ctz(lanes);
      const uint64_t branch_types = in.br_type;
      const unsigned type = br_type(branch_types, lane);
      if (type == BR_NONCTL) continue;

      auto& branch = d.branches.at((head + count) & kQueueMask);
      ++count;
      const unsigned id_shift = (NCOMMIT - 1 - lane) * FTB_BLK_ID_W;
      constexpr unsigned id_mask = (1u << FTB_BLK_ID_W) - 1;
      branch.block_id = (in.blk_id >> id_shift) & id_mask;
      branch.pc = base_pc(in.base_pc, lane);
      branch.target = target(in.target, lane);
      branch.type = type;
      const uint64_t path_numbers = in.pcpn;
      branch.pcpn = pcpn(path_numbers, lane);
      branch.is_rvc = (in.upd_is_rvc >> lane) & 1;
      branch.actual_dir = (in.actual_dir >> lane) & 1;
      branch.pred_dir = (in.pred_dir >> lane) & 1;
      branch.alt_pred = (in.alt_pred >> lane) & 1;
    }
    d.head = head;
    d.count = count;
    // <<< END OF YOUR NEXT STATE
  }
  // one cycle as the composed tile runs it (the unit check uses this): in/out/q/d/t are the members below
  In in; Out out; Q q, d; Tmp t;
  void cycle() {
    t = Tmp{}; ph_state(q, t, out);
    { llmcpp::DArrSync s_; d = q; }
    ph_next(in, q, t, d);
  }
  void seq() { llmcpp::DArrSync s_; q = d; }
  // >>> OPTIONAL care rule: payload outputs compared only while their valid is set (never valids/readies/control)
  // static void care(const Out& ref, Care& c) { if (!ref.x_valid) c.x_bits_y = false; }
  // <<< END OF OPTIONAL care rule
};
static_assert(std::is_same_v<bpu_ftb_brq::In, bpu_ftb_brq_In> && std::is_same_v<bpu_ftb_brq::Out, bpu_ftb_brq_Out> && bpu_ftb_brq::kFrameV3, "bpu_ftb_brq: the generated frame was changed");
