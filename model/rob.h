// rob model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module rob, cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/rob_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/rob_ports.h"
#include "gen/rob_views.h"   // named views of the packed ports (tools/port_views.py)
struct rob {
  using In = rob_In; using Out = rob_Out; using Care = rob_Care; using Out_S = rob_Out_S;
  using In_0 = rob_In_0; using Out_0 = rob_Out_0;
  static constexpr bool kFrameV3 = true;
  struct Q {
      // >>> YOUR REGISTERS: small registers as plain fields (default 0); every array as llmcpp::DArr<Elem, N> (read q.a[i], write d.a.at(i) = v)
    static constexpr unsigned kEntries = rob_v::ROB_NUM;
    static constexpr unsigned kBanks = rob_v::ROB_BANK_NUM;
    static constexpr unsigned kLines = rob_v::ROB_LINE_NUM;

    struct Entry {
      uint16_t flags{};
      uint8_t dest_areg{}, ftq_idx{}, ftq_offset{}, stq_idx{};
      uint8_t type{}, pending{}, fflags{};
    };
    enum EntryFlag : unsigned {
      DestFp = 1u << 0, DestEn = 1u << 1, FtqLast = 1u << 2,
      BrTaken = 1u << 3, IsRet = 1u << 4, IsAmoLr = 1u << 5,
      RobFlag = 1u << 6, StqFlag = 1u << 7, PfInst = 1u << 8,
      PfInstHi = 1u << 9, PfLoad = 1u << 10, PfStore = 1u << 11,
      Illegal = 1u << 12, FsNeed = 1u << 13, FlushPipe = 1u << 14
    };

    // Slot-valid bits are unused by the RTL: occupancy is defined by count.
    llmcpp::DArr<Entry, kEntries> entries;
    llmcpp::DArr<uint32_t, kEntries> inst_words;
    llmcpp::DArr<uint32_t, kBanks> inst_read;
    uint16_t head_pos{}, count{}; // head_pos includes the wrap flag
    uint8_t prev_ctl{}, prev_blk{}, sweep_line{};
    bool payload_written{};
    bool trap_valid{};
    uint8_t trap_idx{};
    uint64_t trap_value{};
      // <<< END OF YOUR REGISTERS
  };
  using D = Q;
  struct Tmp {
      // >>> YOUR PER-CYCLE VALUES: reset every cycle before ph_state; written by a phase, read by later phases / ph_next
    unsigned ctl{}, last{}, serial{}, exception{}, flush_inst{}, incomplete{};
    unsigned commit_count{}, commit_ctl{}, commit_last{};
    bool flush{}, recover{};
      // <<< END OF YOUR PER-CYCLE VALUES
  };
    // >>> YOUR HELPERS: static functions shared by the phases
    using Entry = Q::Entry;
    using enum Q::EntryFlag;
    static constexpr unsigned kEntries = Q::kEntries;
    static constexpr unsigned kBanks = Q::kBanks;
    static constexpr unsigned kLines = Q::kLines;
    static constexpr unsigned kIndexMask = kEntries - 1;
    static constexpr unsigned kPositionMask = 2 * kEntries - 1;
    static constexpr unsigned kBankMask = kBanks - 1;
    static constexpr unsigned kFtqMask = (1u << rob_v::FTQ_IDX_WIDTH) - 1;
    static constexpr unsigned kFtqPcBanks = 8; // FTQ_PC_BANKS in ftq_ibuf_pkg
    // Packed commit lane widths (AREG_IDX_WIDTH, STQ_IDX_WIDTH, INST_TYPE_W and func7).
    static constexpr unsigned kAregWidth = 6, kStqIdxWidth = 6, kInstTypeWidth = 5, kFunc7Width = 7;
    static constexpr unsigned kAmoLrFunc7 = 2u << 2; // AMO_LR in func7[6:2]
    static constexpr unsigned kUopJump = 0, kUopBranch = 2; // dis_pkg uop_op_e
    static constexpr unsigned kStdBase = 13, kBranchBase = 16, kFpBase = 18;
    static constexpr unsigned kCpltG0 = 1, kCpltG1 = 2, kCpltG2 = 4;

    static unsigned slot(unsigned pos) { return pos & kIndexMask; }
    static unsigned bank(unsigned idx) { return idx & kBankMask; }
    static unsigned flag(bool value, unsigned bit) { return value ? bit : 0; }
    static unsigned completion_group(unsigned port) {
      if (port < rob_v::ROB_WB_STA_BASE || port >= kFpBase) return kCpltG0;
      return (port >= kStdBase && port < kBranchBase) ? kCpltG2 : kCpltG1;
    }

    static void enqueue(Entry& e, const rob_v::dis_rob_uop_t& uop) {
      e.dest_areg = uop.dest_areg();
      e.ftq_idx = uop.ftq_idx();
      e.ftq_offset = uop.ftq_offset();
      e.stq_idx = uop.stq_idx();
      e.type = uop.itype();
      e.pending = uop.expect_mask();
      e.fflags = 0;
      const bool is_ret = e.type == rob_v::inst_type_e::INST_JALR &&
                          uop.src1_areg() == 1 && e.dest_areg == 0 && uop.imm() == 0;
      e.flags = flag(uop.dest_fp(), DestFp) | flag(uop.dest_en(), DestEn) |
                flag(uop.ftq_is_last(), FtqLast) | flag(is_ret, IsRet) |
                flag(uop.is_amo_lr(), IsAmoLr) | flag(uop.rob_flag(), RobFlag) |
                flag(uop.stq_flag(), StqFlag) | flag(uop.page_fault_inst(), PfInst) |
                flag(uop.pf_inst_hi(), PfInstHi) | flag(uop.illegal_inst(), Illegal) |
                flag(uop.fs_need(), FsNeed);
    }

    template<unsigned Port = 0, class PortT>
    static unsigned valid_writebacks(const PortT& packed) {
      // Constant port indices let the packed views read each valid bit directly.
      const unsigned bit = flag(rob_v::exu2rob(packed, Port).valid(), 1u << Port);
      if constexpr (Port + 1 == rob_v::ROB_WB_WIDTH) return bit;
      else return bit | valid_writebacks<Port + 1>(packed);
    }
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 30 outputs:
    //   commit_extra_is_ret ftq_rob_pc_req_ftq_idx ftq_rob_pc_req_ftq_offset rob2dis_empty rob2dis_enq_idx
    //   rob2dis_free rob2dis_ready rob2dis_rob_flag rob2dis_stall rob_bcast_head_incomplete_rob_idx
    //   rob_bcast_head_incomplete_valid rob_bcast_head_rob_idx rob_bcast_head_valid rob_commit_uop_br_taken
    //   rob_commit_uop_dest_areg rob_commit_uop_dest_en rob_commit_uop_dest_fp rob_commit_uop_ftq_idx
    //   rob_commit_uop_ftq_is_last rob_commit_uop_ftq_offset rob_commit_uop_func7 rob_commit_uop_illegal_inst
    //   rob_commit_uop_page_fault_inst rob_commit_uop_page_fault_load rob_commit_uop_page_fault_store
    //   rob_commit_uop_rob_flag rob_commit_uop_rob_idx rob_commit_uop_stq_flag rob_commit_uop_stq_idx
    //   rob_commit_uop_type
    using namespace rob_v::inst_type_e;
    const unsigned head = slot(q.head_pos);
    const unsigned tail = head + q.count;
    out.rob2dis_empty = q.count == 0;
    out.rob2dis_ready = q.count != kEntries;
    out.rob2dis_enq_idx = slot(tail);
    out.rob2dis_rob_flag = ((q.head_pos ^ tail) >> rob_v::ROB_IDX_WIDTH) & 1;
    out.rob2dis_free = (kEntries - q.count) & kPositionMask;
    out.rob_bcast_head_valid = q.count != 0;
    out.rob_bcast_head_rob_idx = q.count ? head : 0;
    out.ftq_rob_pc_req_ftq_idx = q.entries[head].ftq_idx;
    out.ftq_rob_pc_req_ftq_offset = q.entries[head].ftq_offset;

    unsigned incomplete = 0;
    unsigned dest_fp = 0, dest_en = 0, taken = 0, ret = 0, rob_flag = 0, stq_flag = 0;
    unsigned pf_inst = 0, pf_load = 0, pf_store = 0, illegal = 0;
    uint64_t dest_areg = 0, ftq_idx = 0, ftq_offset = 0, func7 = 0;
    uint64_t rob_idx = 0, stq_idx = 0, types = 0;
    constexpr unsigned flush_types = (1u << INST_CSR) | (1u << INST_MRET) | (1u << INST_SRET) |
                                     (1u << INST_EBREAK) | (1u << INST_FENCE_I) | (1u << INST_SFENCE_VMA);
    constexpr unsigned serial_types = (1u << INST_FENCE) | (1u << INST_WFI);
    constexpr unsigned ctl_types = (1u << INST_BR) | (1u << INST_JAL) | (1u << INST_JALR);

    // These payloads are visible even outside the occupied portion of the window.
    for (unsigned k = 0; k < kBanks; ++k) {
      const unsigned idx = slot(head + k);
      const Entry& e = q.entries[idx];
      const unsigned bit = 1u << k;
      const unsigned f = e.flags;
      const unsigned type = e.type;
      const unsigned type_bit = 1u << type;
      const bool exception = (f & (PfInst | PfLoad | PfStore | Illegal)) || type == INST_ECALL;
      const bool flush_inst = exception || (f & FlushPipe) || (type_bit & flush_types);
      t.exception |= flag(exception, bit);
      t.flush_inst |= flag(flush_inst, bit);
      t.serial |= flag(type_bit & serial_types, bit);
      t.ctl |= flag(type_bit & ctl_types, bit);
      t.last |= flag(f & FtqLast, bit);
      incomplete |= flag(e.pending != 0, bit);

      dest_fp |= flag(f & DestFp, bit);
      dest_en |= flag(f & DestEn, bit);
      taken |= flag(f & BrTaken, bit);
      ret |= flag(f & IsRet, bit);
      rob_flag |= flag(f & RobFlag, bit);
      stq_flag |= flag(f & StqFlag, bit);
      pf_inst |= flag(f & PfInst, bit);
      pf_load |= flag(f & PfLoad, bit);
      pf_store |= flag(f & PfStore, bit);
      illegal |= flag(f & Illegal, bit);
      dest_areg = (dest_areg << kAregWidth) | e.dest_areg;
      ftq_idx = (ftq_idx << rob_v::FTQ_IDX_WIDTH) | e.ftq_idx;
      ftq_offset = (ftq_offset << rob_v::FTQ_OFFSET_WIDTH) | e.ftq_offset;
      func7 = (func7 << kFunc7Width) | flag(f & IsAmoLr, kAmoLrFunc7);
      rob_idx = (rob_idx << rob_v::ROB_IDX_WIDTH) | idx;
      stq_idx = (stq_idx << kStqIdxWidth) | e.stq_idx;
      types = (types << kInstTypeWidth) | type;
    }
    out.rob_commit_uop_dest_areg = dest_areg;
    out.rob_commit_uop_ftq_idx = ftq_idx;
    out.rob_commit_uop_ftq_offset = ftq_offset;
    out.rob_commit_uop_func7 = func7;
    out.rob_commit_uop_rob_idx = rob_idx;
    out.rob_commit_uop_stq_idx = stq_idx;
    out.rob_commit_uop_type = types;
    out.rob_commit_uop_dest_fp = dest_fp;
    out.rob_commit_uop_dest_en = dest_en;
    out.rob_commit_uop_br_taken = taken;
    out.commit_extra_is_ret = ret;
    out.rob_commit_uop_rob_flag = rob_flag;
    out.rob_commit_uop_stq_flag = stq_flag;
    out.rob_commit_uop_page_fault_inst = pf_inst;
    out.rob_commit_uop_page_fault_load = pf_load;
    out.rob_commit_uop_page_fault_store = pf_store;
    out.rob_commit_uop_illegal_inst = illegal;
    out.rob_commit_uop_ftq_is_last = t.last;

    t.serial |= t.flush_inst;
    const unsigned window = q.count < kBanks ? q.count : kBanks;
    const unsigned occupied = (1u << window) - 1;
    incomplete &= occupied;
    t.incomplete = incomplete;
    out.rob2dis_stall = (t.flush_inst & occupied) != 0;
    out.rob_bcast_head_incomplete_valid = incomplete != 0;
    out.rob_bcast_head_incomplete_rob_idx = incomplete ? slot(head + __builtin_ctz(incomplete)) : 0;
    // <<< END OF YOUR STATE OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_0(const In_0& in, const Q& q, Tmp& t, Out_0& out) {
    // >>> YOUR PHASE 0 OUTPUTS: write exactly these 20 outputs:
    //   rob2csr_commit rob2csr_fflags rob2csr_fs_dirty rob2csr_interrupt_resp rob_bcast_breakpoint rob_bcast_ecall
    //   rob_bcast_exception rob_bcast_fence rob_bcast_fence_i rob_bcast_flush rob_bcast_illegal_inst
    //   rob_bcast_interrupt rob_bcast_mret rob_bcast_page_fault_inst rob_bcast_page_fault_load
    //   rob_bcast_page_fault_store rob_bcast_pc rob_bcast_sret rob_bcast_trap_val rob_commit_valid
    //   inputs that become readable at this phase (13):
    //     bpu_tq_free bpu_upd_free csr2rob_fs_off csr2rob_interrupt_req dec_bcast_mispred dec_bcast_redirect_rob_idx
    //     flush_pend front_stall ftq_head ftq_rob_pc_resp_pc lsu2rob_committed_store_pending ren2rob_walking rst_n
    using namespace rob_v::inst_type_e;
    const unsigned head = slot(q.head_pos);
    const Entry& first = q.entries[head];
    const unsigned flags = first.flags;
    const bool mispred = in.dec_bcast_mispred && !in.flush_pend;
    const bool can_commit = q.count && !mispred && !in.ren2rob_walking;
    const bool interrupt = can_commit && in.csr2rob_interrupt_req;
    const bool head_serial = t.serial & 1;
    const bool head_fence = first.type == INST_FENCE || first.type == INST_FENCE_I || first.type == INST_SFENCE_VMA;
    if (interrupt || (can_commit && head_serial && !(t.incomplete & 1) &&
                      !(head_fence && in.lsu2rob_committed_store_pending))) {
      t.commit_count = 1;
    } else if (can_commit && !head_serial) {
      // Slot zero bypasses the FTQ and BPU limits. Younger slots must form a
      // contiguous prefix and share credits with both older and prior-cycle commits.
      const unsigned stop = t.incomplete | t.serial | (1u << kBanks);
      unsigned limit = __builtin_ctz(stop);
      if (limit > q.count) limit = q.count;
      if (in.front_stall && limit > 1) limit = 1;
      if (limit) {
        int upd_free = in.bpu_upd_free - q.prev_ctl - (t.ctl & 1 ? 1 : 0);
        int tq_free = in.bpu_tq_free - q.prev_blk - (t.last & 1 ? 1 : 0);
        t.commit_count = 1;
        for (unsigned k = 1; k < limit; ++k) {
          const unsigned bit = 1u << k;
          const unsigned ftq_idx = q.entries[slot(head + k)].ftq_idx;
          if (((ftq_idx - in.ftq_head) & kFtqMask) >= kFtqPcBanks) break;
          if ((t.ctl & bit) && upd_free-- <= 0) break;
          if ((t.last & bit) && tq_free-- <= 0) break;
          ++t.commit_count;
        }
      }
    }
    const unsigned committed = (1u << t.commit_count) - 1;
    t.commit_ctl = __builtin_popcount(t.ctl & committed);
    t.commit_last = __builtin_popcount(t.last & committed);
    out.rob_commit_valid = committed;

    unsigned fflags = 0;
    bool fs_dirty = false;
    if (!interrupt) {
      for (unsigned p = committed & ~t.exception; p; p &= p - 1) {
        const Entry& e = q.entries[slot(head + __builtin_ctz(p))];
        fflags |= e.fflags;
        fs_dirty |= (e.flags & DestFp) != 0;
      }
    }
    out.rob2csr_fflags = fflags;
    out.rob2csr_fs_dirty = fs_dirty || fflags;

    // Interrupt takes priority over the head's own cause; flush_pipe alone
    // flushes without selecting any cause. The trap payload has a live default.
    t.flush = interrupt || (t.commit_count && (t.flush_inst & 1));
    t.recover = mispred && !t.flush;
    unsigned cause = rob_v::SEL_NUM;
    if (t.flush && !interrupt) {
      if (first.type == INST_ECALL) cause = rob_v::SEL_ECALL;
      else if (first.type == INST_MRET) cause = rob_v::SEL_MRET;
      else if (first.type == INST_SRET) cause = rob_v::SEL_SRET;
      else if (flags & PfStore) cause = rob_v::SEL_PF_STORE;
      else if (flags & PfLoad) cause = rob_v::SEL_PF_LOAD;
      else if (flags & PfInst) cause = rob_v::SEL_PF_INST;
      else if (flags & Illegal) cause = rob_v::SEL_ILLEGAL;
      else if (first.type == INST_CSR) cause = rob_v::SEL_CSR;
      else if (first.type == INST_SFENCE_VMA) cause = rob_v::SEL_SFENCE;
      else if (first.type == INST_FENCE_I) cause = rob_v::SEL_FENCE_I;
      else if (first.type == INST_EBREAK) cause = rob_v::SEL_BP;
    }
    out.rob_bcast_flush = t.flush;
    out.rob_bcast_exception = t.flush && ((t.exception & 1) || interrupt || first.type == INST_EBREAK);
    out.rob_bcast_interrupt = interrupt;
    out.rob2csr_interrupt_resp = interrupt;
    out.rob_bcast_ecall = cause == rob_v::SEL_ECALL;
    out.rob_bcast_mret = cause == rob_v::SEL_MRET;
    out.rob_bcast_sret = cause == rob_v::SEL_SRET;
    out.rob_bcast_page_fault_store = cause == rob_v::SEL_PF_STORE;
    out.rob_bcast_page_fault_load = cause == rob_v::SEL_PF_LOAD;
    out.rob_bcast_page_fault_inst = cause == rob_v::SEL_PF_INST;
    out.rob_bcast_illegal_inst = cause == rob_v::SEL_ILLEGAL;
    out.rob2csr_commit = cause == rob_v::SEL_CSR;
    out.rob_bcast_fence = cause == rob_v::SEL_SFENCE;
    out.rob_bcast_fence_i = cause == rob_v::SEL_FENCE_I;
    out.rob_bcast_breakpoint = cause == rob_v::SEL_BP;
    out.rob_bcast_pc = in.ftq_rob_pc_resp_pc;
    out.rob_bcast_trap_val = q.trap_valid && q.trap_idx == head ? q.trap_value : 0;
    if (out.rob_bcast_page_fault_inst) out.rob_bcast_trap_val = out.rob_bcast_pc + (flags & PfInstHi ? 2 : 0);
    else if (out.rob_bcast_breakpoint) out.rob_bcast_trap_val = out.rob_bcast_pc;
    else if (out.rob_bcast_illegal_inst) out.rob_bcast_trap_val = q.inst_read[bank(head)];
    // <<< END OF YOUR PHASE 0 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_next(const In& in, const Q& q, const Tmp& t, D& d) {
    // >>> YOUR NEXT STATE: d == q on entry; write only the registers that change (arrays: d.a.at(i) = v); read q, not d
    if (!in.rst_n) {
      d.head_pos = d.count = 0;
      d.prev_ctl = d.prev_blk = 0;
      d.trap_valid = false;
      if (q.payload_written) {
        for (unsigned i = 0; i < kEntries; ++i) d.entries.at(i) = {};
        d.payload_written = false;
      }
      // SRAM reset writes one line across all banks and holds the read latches.
      for (unsigned b = 0; b < kBanks; ++b) {
        const unsigned idx = q.sweep_line * kBanks + b;
        if (q.inst_words[idx]) d.inst_words.at(idx) = 0;
      }
      d.sweep_line = (q.sweep_line + 1) % kLines;
      return;
    }

    const unsigned head = slot(q.head_pos);
    const unsigned redirect = in.dec_bcast_redirect_rob_idx;
    const unsigned branch_distance = slot(redirect - head);
    const unsigned fired = q.count != kEntries ? in.dis2rob_dis_fire : 0;
    d.head_pos = t.flush ? 0 : (q.head_pos + t.commit_count) & kPositionMask;
    d.count = t.flush ? 0 : ((t.recover ? branch_distance + 1 : q.count - t.commit_count)
                             + __builtin_popcount(fired)) & kPositionMask;
    d.prev_ctl = t.commit_ctl;
    d.prev_blk = t.commit_last;
    const unsigned next_head = slot(d.head_pos);
    uint32_t head_word = q.inst_words[next_head];

    // Apply completions in port order, even to unoccupied slots. The entry in d
    // accumulates same-cycle writes (and is initialized from q by the frame).
    // The oldest memory fault survives until flush/recovery; later ports win ties.
    unsigned oldest = q.trap_valid ? slot(q.trap_idx - head) : kEntries;
    if (t.flush || (t.recover && oldest > branch_distance)) oldest = kEntries;
    for (unsigned ports = valid_writebacks(in.exu2rob); ports; ports &= ports - 1) {
      const unsigned p = __builtin_ctz(ports);
      const auto wb = rob_v::exu2rob(in.exu2rob, p);
      if (wb.rob_defer()) continue;
      const unsigned idx = wb.rob_idx();
      auto& e = d.entries.at(idx);
      unsigned flags = e.flags;
      e.pending &= ~completion_group(p);
      e.fflags |= wb.fflags();
      flags |= flag(wb.flush_pipe(), FlushPipe) | flag(wb.illegal() || ((flags & FsNeed) && in.csr2rob_fs_off), Illegal);
      const unsigned op = wb.op();
      if (op == kUopJump || op == kUopBranch) flags = (flags & ~BrTaken) | flag(wb.br_taken(), BrTaken);
      if (p >= rob_v::ROB_WB_LD_BASE && p < kStdBase) {
        const unsigned faults = flag(wb.page_fault_load(), PfLoad) | flag(wb.page_fault_store(), PfStore);
        if (faults) {
          flags |= faults;
          if (p >= rob_v::ROB_WB_STA_BASE && (flags & PfStore)) flags &= ~PfLoad;
          const unsigned distance = slot(idx - head);
          if (!t.flush && (!t.recover || distance <= branch_distance) && distance <= oldest) {
            oldest = distance;
            d.trap_idx = idx;
            d.trap_value = wb.result();
          }
        }
      }
      e.flags = flags;
      d.payload_written = true;
    }
    d.trap_valid = oldest != kEntries;
    if (t.recover) {
      d.entries.at(redirect).flags |= FtqLast;
      d.payload_written = true;
    }

    // Each bank accepts its highest-numbered dispatch lane, independent of
    // count's popcount input. New payloads override both completion and marking.
    unsigned written_banks = 0;
    for (unsigned p = fired; p;) {
      const unsigned lane = 31 - __builtin_clz(p);
      p ^= 1u << lane;
      const auto uop = rob_v::dis2rob_uop(in.dis2rob_uop, lane);
      const unsigned idx = uop.rob_idx();
      const unsigned bank_bit = 1u << bank(idx);
      if (written_banks & bank_bit) continue;
      written_banks |= bank_bit;
      enqueue(d.entries.at(idx), uop);
      d.payload_written = true;
      const uint32_t word = uop.diag_val();
      d.inst_words.at(idx) = word;
      if (idx == next_head) head_word = word;
    }
    const unsigned read_bank = bank(next_head);
    if (q.inst_read[read_bank] != head_word) d.inst_read.at(read_bank) = head_word;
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
static_assert(std::is_same_v<rob::In, rob_In> && std::is_same_v<rob::Out, rob_Out> && rob::kFrameV3, "rob: the generated frame was changed");
