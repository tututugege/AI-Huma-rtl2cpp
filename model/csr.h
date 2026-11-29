// csr model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module csr, cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/csr_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/csr_ports.h"
#include "gen/csr_views.h"   // named views of the packed ports (tools/port_views.py)
struct csr {
  using In = csr_In; using Out = csr_Out; using Care = csr_Care; using Out_S = csr_Out_S;
  using In_0 = csr_In_0; using Out_0 = csr_Out_0;
  static constexpr bool kFrameV3 = true;
  struct Q {
      // >>> YOUR REGISTERS: small registers as plain fields (default 0); every array as llmcpp::DArr<Elem, N> (read q.a[i], write d.a.at(i) = v)
    llmcpp::DArr<uint64_t, csr_v::NREG> regs;
    uint64_t pending_data{};
    uint16_t pending_addr{};
    uint8_t pending_cmd{};
    uint8_t privilege{};
    bool pending_valid{};
      // <<< END OF YOUR REGISTERS
  };
  using D = Q;
  struct Tmp {
      // >>> YOUR PER-CYCLE VALUES: reset every cycle before ph_state; written by a phase, read by later phases / ph_next
    enum class Event : uint8_t { None, MachineTrap, SupervisorTrap, MachineReturn, SupervisorReturn };
    Event event{};
    uint16_t machine_irqs{}, supervisor_irqs{};
    uint64_t cause{};
    bool record_trap_value{};
      // <<< END OF YOUR PER-CYCLE VALUES
  };
    // >>> YOUR HELPERS: static functions shared by the phases
  static constexpr uint64_t kAllBits = ~0ull;
  static constexpr uint64_t kDirtyFs = 3ull << csr_v::MSTATUS_FS;
  static constexpr uint64_t kInterruptCause = 1ull << (csr_v::XLEN_BITS - 1);
  static constexpr uint64_t kMisaReset = 0x800000000014112full; // RV64, with F/D and C
  static constexpr unsigned kMachineIrqMask = (1u << csr_v::MIP_MSIP) |
                                             (1u << csr_v::MIP_MTIP) |
                                             (1u << csr_v::MIP_MEIP);
  static constexpr unsigned kIrqModeShift = 2;
  static constexpr unsigned kSupervisorSoftwareIrq = csr_v::MIP_MSIP - kIrqModeShift;
  static constexpr unsigned kSupervisorTimerIrq = csr_v::MIP_MTIP - kIrqModeShift;
  static constexpr unsigned kSupervisorIrqMask = kMachineIrqMask >> kIrqModeShift;
  static constexpr unsigned kIrqMask = kMachineIrqMask | kSupervisorIrqMask;
  static constexpr unsigned kUserEcall = csr_v::MEDELEG_U_ECALL;
  static constexpr unsigned kSupervisorEcall = csr_v::MEDELEG_S_ECALL;
  static constexpr unsigned kMachineEcall = 11;
  static constexpr unsigned kIllegal = csr_v::MEDELEG_ILLEGAL;
  static constexpr unsigned kBreakpoint = csr_v::MEDELEG_BREAKPOINT;
  static constexpr unsigned kPageFaults = (1u << csr_v::MEDELEG_PF_INST) |
                                          (1u << csr_v::MEDELEG_PF_LOAD) |
                                          (1u << csr_v::MEDELEG_PF_STORE);
  static constexpr unsigned kFaultsWithValue = kPageFaults | (1u << kIllegal) | (1u << kBreakpoint);
  static constexpr unsigned kFpRoundingShift = 5;
  static constexpr uint64_t kFpFlagsMask = (1u << kFpRoundingShift) - 1;
  static constexpr int kNoReg = -1;
  // Backing slots from csr_pkg.sv that are not exported by csr_views.h.
  static constexpr int kMscratch = 6, kSscratch = 13, kMhartid = 16;

  struct CsrView {
    int reg;
    uint64_t write_mask = kAllBits;
    uint64_t read_mask = kAllBits;
    unsigned shift = 0;
    bool delegated = false;
  };

  static CsrView decode(uint16_t addr) {
    using namespace csr_v;
    // Views share their backing word; the masks are in CSR (unshifted) coordinates.
    switch (addr) {
      case 0x001: return {R_FCSR, kFpFlagsMask, kFpFlagsMask};
      case 0x002: return {R_FCSR, 7, 7, kFpRoundingShift};
      case 0x003: return {R_FCSR, 0xff, 0xff};
      case 0x100: return {R_MSTATUS, 0xde133, SSTATUS_MASK};
      case 0x104: return {R_MIE, kSupervisorIrqMask, kSupervisorIrqMask, 0, true};
      case 0x105: return {R_STVEC};
      case 0x140: return {kSscratch};
      case 0x141: return {R_SEPC};
      case 0x142: return {R_SCAUSE};
      case 0x143: return {R_STVAL};
      case 0x144: return {R_MIP, 1u << kSupervisorSoftwareIrq, kSupervisorIrqMask, 0, true}; // SSIP writable
      case 0x180: return {R_SATP};
      case 0x300: return {R_MSTATUS, 0x7ff9bb};
      case 0x301: return {R_MISA};
      case 0x302: return {R_MEDELEG};
      case 0x303: return {R_MIDELEG, kSupervisorIrqMask};
      case 0x304: return {R_MIE, kIrqMask};
      case 0x305: return {R_MTVEC};
      case 0x340: return {kMscratch};
      case 0x341: return {R_MEPC};
      case 0x342: return {R_MCAUSE};
      case 0x343: return {R_MTVAL};
      case 0x344: return {R_MIP, kIrqMask};
      case 0xf14: return {kMhartid};
      default:    return {kNoReg};
    }
  }

  static uint64_t read_view(const Q& q, const CsrView& view) {
    using namespace csr_v;
    if (view.reg == kNoReg) return 0;
    const uint64_t word = q.regs[view.reg];
    uint64_t value = (word >> view.shift) & view.read_mask;
    if (view.delegated) value &= q.regs[R_MIDELEG];
    if (view.reg == R_MSTATUS && (word & kDirtyFs) == kDirtyFs) value |= 1ull << (XLEN_BITS - 1);
    return value;
  }

  static uint64_t merge_bits(uint64_t old, uint64_t bits, uint64_t mask) {
    return (old & ~mask) | (bits & mask);
  }

  static unsigned exception_mask(const In_0& in, unsigned privilege) {
    using namespace csr_v;
    unsigned flags = (in.rob_bcast_page_fault_inst << MEDELEG_PF_INST) |
                     (in.rob_bcast_page_fault_load << MEDELEG_PF_LOAD) |
                     (in.rob_bcast_page_fault_store << MEDELEG_PF_STORE) |
                     (in.rob_bcast_illegal_inst << kIllegal) |
                     (in.rob_bcast_breakpoint << kBreakpoint);
    if (in.rob_bcast_ecall) {
      if (privilege == PRV_U) flags |= 1u << kUserEcall;
      if (privilege == PRV_S) flags |= 1u << kSupervisorEcall;
      if (privilege == PRV_M) flags |= 1u << kMachineEcall;
    }
    return flags;
  }

  static unsigned fault_code(unsigned exceptions) {
    if (exceptions & kPageFaults) return __builtin_ctz(exceptions & kPageFaults);
    if (exceptions & (1u << kIllegal)) return kIllegal;
    return exceptions & (1u << kBreakpoint) ? kBreakpoint : 0;
  }

  static unsigned machine_code(unsigned irqs, unsigned traps, unsigned exceptions, unsigned delegation) {
    if (irqs) return __builtin_ctz(irqs); // software, timer, external
    // M ecall selects code 11 only if U ecall isn't delegated. Illegal is
    // considered for the cause even if it did not trigger the machine trap.
    if ((traps & (1u << kMachineEcall)) && !(delegation & (1u << kUserEcall))) return kMachineEcall;
    constexpr unsigned lower_ecalls = (1u << kUserEcall) | (1u << kSupervisorEcall);
    if (traps & lower_ecalls) return __builtin_ctz(traps & lower_ecalls);
    return fault_code(traps | (exceptions & (1u << kIllegal)));
  }

  static unsigned supervisor_code(unsigned irqs, unsigned traps) {
    using namespace csr_v;
    if ((irqs & (1u << MIP_SEIP)) || (traps & (1u << kSupervisorEcall))) return kSupervisorEcall;
    if (irqs & (1u << kSupervisorTimerIrq)) return kSupervisorTimerIrq;
    if (traps & (1u << kUserEcall)) return kUserEcall;
    if (irqs) return kSupervisorSoftwareIrq;
    return fault_code(traps);
  }

  static uint64_t trap_target(uint64_t tvec, bool interrupt, unsigned code) {
    return interrupt && (tvec & 1) ? (tvec & ~3ull) + 4ull * code : tvec;
  }
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 7 outputs:
    //   csr2exe_frm csr2rob_fs_off csr2rob_interrupt_req csr_status_mstatus csr_status_privilege csr_status_satp
    //   csr_status_sstatus
    using namespace csr_v;
    const uint64_t status = q.regs[R_MSTATUS];
    out.csr2exe_frm = q.regs[R_FCSR] >> kFpRoundingShift;
    out.csr2rob_fs_off = !(status & kDirtyFs);
    out.csr_status_mstatus = status;
    out.csr_status_sstatus = status & SSTATUS_MASK;
    out.csr_status_satp = q.regs[R_SATP];
    out.csr_status_privilege = q.privilege;

    // Keep the pending bits in cause-code positions. For supervisor causes,
    // a delegated machine interrupt moves down two bit positions.
    const unsigned enabled = q.regs[R_MIE] & q.regs[R_MIP];
    if (enabled) {
      const unsigned delegated = enabled & kMachineIrqMask & q.regs[R_MIDELEG];
      if (q.privilege != PRV_M || (status & (1ull << MSTATUS_MIE)))
        t.machine_irqs = enabled & kMachineIrqMask & ~delegated;
      if (q.privilege == PRV_U || (q.privilege == PRV_S && (status & (1ull << MSTATUS_SIE))))
        t.supervisor_irqs = (enabled & kSupervisorIrqMask) | (delegated >> kIrqModeShift);
    }
    out.csr2rob_interrupt_req = t.machine_irqs || t.supervisor_irqs;
    // <<< END OF YOUR STATE OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_0(const In_0& in, const Q& q, Tmp& t, Out_0& out) {
    // >>> YOUR PHASE 0 OUTPUTS: write exactly these 3 outputs:
    //   csr2exe_rdata csr2front_epc csr2front_trap_pc
    //   inputs that become readable at this phase (27):
    //     exe2csr_idx exe2csr_wcmd exe2csr_wdata exe2csr_we interrupt_inject_external_irq_pending
    //     interrupt_inject_external_irq_pending_valid interrupt_inject_software_irq_pending
    //     interrupt_inject_software_irq_pending_valid interrupt_inject_supervisor_external_irq_pending
    //     interrupt_inject_supervisor_external_irq_pending_valid interrupt_inject_timer_irq_pending
    //     interrupt_inject_timer_irq_pending_valid rob2csr_commit rob2csr_fflags rob2csr_fs_dirty
    //     rob2csr_interrupt_resp rob_bcast_breakpoint rob_bcast_ecall rob_bcast_illegal_inst rob_bcast_mret
    //     rob_bcast_page_fault_inst rob_bcast_page_fault_load rob_bcast_page_fault_store rob_bcast_pc rob_bcast_sret
    //     rob_bcast_trap_val rst_n
    using namespace csr_v;
    using Event = Tmp::Event;
    const uint16_t addr = in.exe2csr_idx;
    out.csr2exe_rdata = addr ? read_view(q, decode(addr)) : 0;
    out.csr2front_epc = q.regs[R_SEPC];

    const unsigned exceptions = exception_mask(in, q.privilege);
    unsigned delegation = 0;
    unsigned supervisor_traps = 0;
    if (exceptions) {
      delegation = q.regs[R_MEDELEG];
      // Breakpoints in M and M ecalls cannot delegate. The RTL tests
      // the delegation bits directly for faults other than breakpoint.
      const unsigned nondelegable = (1u << kMachineEcall) |
                                    ((q.privilege == PRV_M) << kBreakpoint);
      supervisor_traps = exceptions & delegation & ~nondelegable;
    }
    const unsigned machine_traps = exceptions & ~supervisor_traps;
    if (machine_traps || (t.machine_irqs && in.rob2csr_interrupt_resp)) {
      const unsigned code = machine_code(t.machine_irqs, machine_traps, exceptions, delegation);
      t.event = Event::MachineTrap;
      t.cause = (t.machine_irqs ? kInterruptCause : 0) | code;
      t.record_trap_value = exceptions & kFaultsWithValue;
      out.csr2front_trap_pc = trap_target(q.regs[R_MTVEC], t.machine_irqs, code);
      return;
    }

    const bool supervisor_taken = supervisor_traps || (t.supervisor_irqs && in.rob2csr_interrupt_resp);
    // Even without a trap, STVEC is the output and can be vectored by a pending IRQ.
    const uint64_t stvec = q.regs[R_STVEC];
    out.csr2front_trap_pc = stvec;
    if (supervisor_taken || (t.supervisor_irqs && (stvec & 1))) {
      const unsigned code = supervisor_code(t.supervisor_irqs, supervisor_traps);
      out.csr2front_trap_pc = trap_target(stvec, t.supervisor_irqs, code);
      if (supervisor_taken) {
        t.event = Event::SupervisorTrap;
        t.cause = (t.supervisor_irqs ? kInterruptCause : 0) | code;
        t.record_trap_value = exceptions & kFaultsWithValue;
        return;
      }
    }
    if (in.rob_bcast_mret) {
      t.event = Event::MachineReturn;
      out.csr2front_epc = q.regs[R_MEPC];
    } else if (in.rob_bcast_sret) {
      t.event = Event::SupervisorReturn;
    }
    // <<< END OF YOUR PHASE 0 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_next(const In& in, const Q& q, const Tmp& t, D& d) {
    // >>> YOUR NEXT STATE: d == q on entry; write only the registers that change (arrays: d.a.at(i) = v); read q, not d
    using namespace csr_v;
    using Event = Tmp::Event;
    if (!in.rst_n) {
      for (int r = 0; r < NREG; ++r) {
        const uint64_t reset_value = r == R_MISA ? kMisaReset : r == R_MSTATUS ? MSTATUS_RESET : 0;
        if (q.regs[r] != reset_value) d.regs.at(r) = reset_value;
      }
      d.privilege = PRV_M;
      d.pending_valid = false;
      d.pending_addr = 0;
      d.pending_data = 0;
      d.pending_cmd = 0;
      return;
    }

    const bool commit = in.rob2csr_commit && q.pending_valid;
    if (in.exe2csr_we) {
      d.pending_addr = in.exe2csr_idx;
      d.pending_data = in.exe2csr_wdata;
      d.pending_cmd = in.exe2csr_wcmd;
      d.pending_valid = true;
    }
    // A simultaneous commit or drop clears the staged valid, even on execute write.
    if (commit || in.rob_bcast_illegal_inst) d.pending_valid = false;

    const bool inject_pending = in.interrupt_inject_software_irq_pending_valid |
                                in.interrupt_inject_external_irq_pending_valid |
                                in.interrupt_inject_supervisor_external_irq_pending_valid |
                                in.interrupt_inject_timer_irq_pending_valid;
    if (t.event == Event::None && !commit && !inject_pending &&
        !(in.rob2csr_fflags | in.rob2csr_fs_dirty)) return;

    uint64_t status = q.regs[R_MSTATUS];
    uint64_t fcsr = q.regs[R_FCSR];
    uint64_t mip = q.regs[R_MIP];
    bool fs_dirty = in.rob2csr_fs_dirty;

    if (t.event != Event::None) {
      const bool trap = t.event == Event::MachineTrap || t.event == Event::SupervisorTrap;
      const bool machine = t.event == Event::MachineTrap || t.event == Event::MachineReturn;
      const unsigned ie = machine ? MSTATUS_MIE : MSTATUS_SIE;
      const unsigned pie = machine ? MSTATUS_MPIE : MSTATUS_SPIE;
      const unsigned pp = machine ? MSTATUS_MPP : MSTATUS_SPP;
      const uint64_t pp_mask = machine ? 3 : 1;
      const uint64_t stack_mask = (1ull << ie) | (1ull << pie) | (pp_mask << pp);
      uint64_t stack_bits;
      if (trap) {
        const uint64_t prior_priv = machine ? q.privilege : q.privilege == PRV_S;
        stack_bits = (prior_priv << pp) | (((status >> ie) & 1) << pie);
        d.privilege = machine ? PRV_M : PRV_S;
        d.regs.at(machine ? R_MEPC : R_SEPC) = in.rob_bcast_pc;
        d.regs.at(machine ? R_MCAUSE : R_SCAUSE) = t.cause;
        d.regs.at(machine ? R_MTVAL : R_STVAL) = t.record_trap_value ? in.rob_bcast_trap_val : 0;
      } else {
        stack_bits = (1ull << pie) | (((status >> pie) & 1) << ie);
        d.privilege = (status >> pp) & pp_mask;
      }
      status = merge_bits(status, stack_bits, stack_mask);
    }

    if (commit) {
      const auto view = decode(q.pending_addr);
      if (view.reg != kNoReg) {
        uint64_t data = q.pending_data;
        if (q.pending_cmd == WCMD_S) data |= read_view(q, view);
        if (q.pending_cmd == WCMD_C) data = read_view(q, view) & ~data;
        const unsigned satp_mode = data >> 60;
        if (view.reg != R_SATP || satp_mode == 0 || satp_mode == 8) {
          uint64_t mask = view.write_mask;
          if (view.delegated) mask &= q.regs[R_MIDELEG];
          // Committed writes replace the trap's update to this word; their
          // unmasked bits come from the old register, not the trap result.
          const uint64_t word = merge_bits(q.regs[view.reg], data << view.shift, mask << view.shift);
          if (view.reg == R_MSTATUS) status = word;
          else if (view.reg == R_FCSR) { fcsr = word; fs_dirty = true; }
          else if (view.reg == R_MIP) mip = word;
          else d.regs.at(view.reg) = word;
        }
      }
    }

    fcsr |= in.rob2csr_fflags;
    if (fs_dirty) status |= kDirtyFs;
    const auto inject = [&](unsigned bit, bool valid, bool pending) {
      if (valid) mip = merge_bits(mip, pending ? 1ull << bit : 0, 1ull << bit);
    };
    inject(MIP_MSIP, in.interrupt_inject_software_irq_pending_valid, in.interrupt_inject_software_irq_pending);
    inject(MIP_MEIP, in.interrupt_inject_external_irq_pending_valid, in.interrupt_inject_external_irq_pending);
    inject(MIP_SEIP, in.interrupt_inject_supervisor_external_irq_pending_valid,
           in.interrupt_inject_supervisor_external_irq_pending);
    inject(MIP_MTIP, in.interrupt_inject_timer_irq_pending_valid, in.interrupt_inject_timer_irq_pending);

    if (status != q.regs[R_MSTATUS]) d.regs.at(R_MSTATUS) = status;
    if (fcsr != q.regs[R_FCSR]) d.regs.at(R_FCSR) = fcsr;
    if (mip != q.regs[R_MIP]) d.regs.at(R_MIP) = mip;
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
static_assert(std::is_same_v<csr::In, csr_In> && std::is_same_v<csr::Out, csr_Out> && csr::kFrameV3, "csr: the generated frame was changed");
