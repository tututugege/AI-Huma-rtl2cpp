// idu model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module idu, cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/idu_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/idu_ports.h"
#include "gen/idu_views.h"   // named views of the packed ports (tools/port_views.py)
struct idu {
  using In = idu_In; using Out = idu_Out; using Care = idu_Care; using Out_S = idu_Out_S;
  using In_0 = idu_In_0; using Out_0 = idu_Out_0;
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
  enum CtrlFlag : unsigned {
    Write = 1 << 0, Read1 = 1 << 1, Read2 = 1 << 2,
    UsePC = 1 << 3, UseImm = 1 << 4, Word = 1 << 5,
    Atomic = 1 << 6, ZeroFunc3 = 1 << 7, ZeroSrc1 = 1 << 8,
    Illegal = 1 << 9, FpDest = 1 << 10, FpSrc1 = 1 << 11,
    FpSrc2 = 1 << 12, Read3 = 1 << 13
  };
  struct Control {
    long long type;
    unsigned flags;
    unsigned imm = idu_v::IMM_NONE;
    unsigned fpClass = idu_v::FPC_NONE;
  };
  static constexpr Control illegalControl() { return {idu_v::T_NOP, UseImm | Illegal}; }

  static bool knownCsr(unsigned csr) {
    switch (csr) {
      case 0x001: case 0x002: case 0x003:  // floating-point status and control
      case 0x100: case 0x104: case 0x105: case 0x140: case 0x141:
      case 0x142: case 0x143: case 0x144: case 0x180:  // supervisor
      case 0x300: case 0x301: case 0x302: case 0x303: case 0x304:
      case 0x305: case 0x340: case 0x341: case 0x342: case 0x343:
      case 0x344: case 0xf14:  // machine
        return true;
      default:
        return false;
    }
  }

  static Control systemControl(uint32_t inst, unsigned f3, unsigned f7, unsigned rd) {
    using namespace idu_v;
    if (f3 & 3) {
      const bool immediate = f3 & 4;
      if (!knownCsr(inst >> 20)) return {T_NOP, Illegal | (immediate ? UseImm : 0u)};
      return {T_CSR, Write | Read1 | (immediate ? UseImm : Read2), IMM_CSR};
    }
    switch (inst) {
      case INST_ECALL:  return {T_ECALL, 0};
      case INST_EBREAK: return {T_EBREAK, 0};
      case INST_MRET:   return {T_MRET, 0};
      case INST_SRET:   return {T_SRET, 0};
      case INST_WFI:    return {T_WFI, 0};
      default:
        if (f7 == 0x09 && f3 == 0 && rd == 0) return {T_SFENCE_VMA, Read1 | Read2};
        return {T_NOP, 0};  // RTL accepts unrecognized non-CSR SYSTEM words as NOPs.
    }
  }

  static Control wordRegisterControl(unsigned f3, unsigned f7, unsigned rs2) {
    using namespace idu_v;
    if (f7 == 1) {
      if (f3 == 0) return {T_MUL, Write | Read1 | Read2 | Word};
      if (f3 >= 4) return {T_DIV, Write | Read1 | Read2 | Word};
      return illegalControl();
    }
    // Each mask marks the funct3 values accepted for this funct7.
    unsigned allowed = 0;
    switch (f7) {
      case 0x00: allowed = 0b00100011; break;  // addw, sllw, srlw
      case 0x20: allowed = 0b00100001; break;  // subw, sraw
      case 0x04: allowed = rs2 == 0 ? 0b00010001 : 0b00000001; break;
      case 0x10: allowed = 0b01010100; break;
      case 0x30: allowed = 0b00100010; break;  // rolw, rorw
    }
    if ((allowed >> f3) & 1) return {T_ADD, Write | Read1 | Read2 | Word};
    return illegalControl();
  }

  static Control fpControl(unsigned f7) {
    using namespace idu_v;
    if (f7 & 2) return illegalControl();  // only single and double precision
    constexpr unsigned unary = Write | Read1;
    constexpr unsigned binary = unary | Read2;
    constexpr unsigned fpUnary = unary | FpDest | FpSrc1;
    constexpr unsigned fpBinary = binary | FpDest | FpSrc1 | FpSrc2;
    switch (f7 >> 2) {
      case 0: case 1: case 2: return {T_FPOP, fpBinary, IMM_FP, FPC_FMA};
      case 3:                return {T_FPOP, fpBinary, IMM_FP, FPC_FDIV};
      case 0x0b:             return {T_FPOP, fpUnary, IMM_FP, FPC_FDIV};
      case 4: case 5:        return {T_FPOP, fpBinary, IMM_FP, FPC_MISC};
      case 8:                return {T_FPOP, fpUnary, IMM_FP, FPC_MISC};
      case 0x14:             return {T_FPOP, binary | FpSrc1 | FpSrc2, IMM_FP, FPC_MISC};
      case 0x18: case 0x1c:  return {T_FPOP, unary | FpSrc1, IMM_FP, FPC_MISC};
      case 0x1a: case 0x1e:  return {T_FPOP, unary | FpDest, IMM_FP, FPC_I2F};
      default:               return illegalControl();
    }
  }

  static Control decodeControl(uint32_t inst, unsigned f3, unsigned f7,
                               unsigned rd, unsigned rs2) {
    using namespace idu_v;
    constexpr unsigned reg = Write | Read1 | Read2;
    constexpr unsigned regImm = Write | Read1 | UseImm;
    switch (inst & 0x7f) {
      case OPC_OP:
        return {f7 == 1 ? (f3 < 4 ? T_MUL : T_DIV) : T_ADD, reg};
      case OPC_OPIMM:   return {T_ADD, regImm, IMM_I};
      case OPC_OPIMM32: return {T_ADD, regImm | Word, IMM_I};
      case OPC_OP32:    return wordRegisterControl(f3, f7, rs2);
      case OPC_LUI:     return {T_ADD, regImm | ZeroFunc3 | ZeroSrc1, IMM_U};
      case OPC_AUIPC:   return {T_ADD, Write | UsePC | UseImm | ZeroFunc3, IMM_U};
      case OPC_JAL:     return {T_JAL, Write | UsePC | UseImm | ZeroFunc3, IMM_J};
      case OPC_JALR:    return {T_JALR, regImm | UsePC | ZeroFunc3, IMM_I};
      case OPC_BRANCH:  return {T_BR, Read1 | Read2 | UseImm, IMM_B};
      case OPC_LOAD:    return {T_LOAD, regImm, IMM_I};
      case OPC_STORE:   return {T_STORE, Read1 | Read2 | UseImm, IMM_S};
      case OPC_FENCE:   return {f3 == 1 ? T_FENCE_I : T_FENCE, UseImm};
      case OPC_SYSTEM:  return systemControl(inst, f3, f7, rd);
      case OPC_AMO:
        return {T_AMO, regImm | Atomic | ((f7 >> 2) == AMO_LR ? 0u : Read2)};
      case OPC_LOAD_FP:
        if ((f3 >> 1) == 1) return {T_LOAD, regImm | FpDest, IMM_I};
        return illegalControl();
      case OPC_STORE_FP:
        if ((f3 >> 1) == 1) return {T_STORE, Read1 | Read2 | UseImm | FpSrc2, IMM_S};
        return illegalControl();
      case OPC_FMADD: case OPC_FMSUB: case OPC_FNMSUB: case OPC_FNMADD:
        if (f7 & 2) return illegalControl();
        return {T_FPOP, reg | FpDest | FpSrc1 | FpSrc2 | Read3, IMM_FP, FPC_FMA};
      case OPC_OP_FP: return fpControl(f7);
      default:        return illegalControl();
    }
  }

  static uint32_t signExtend(uint32_t bits, unsigned width) {
    const uint32_t sign = 1u << (width - 1);
    return (bits ^ sign) - sign;
  }

  static uint32_t immediate(uint32_t inst, unsigned format) {
    using namespace idu_v;
    switch (format) {
      case IMM_U: return inst & 0xfffff000;
      case IMM_I: return signExtend(inst >> 20, 12);
      case IMM_S: return signExtend(((inst >> 20) & 0xfe0) | ((inst >> 7) & 31), 12);
      case IMM_B:
        return signExtend(((inst >> 19) & 0x1000) | ((inst << 4) & 0x800) |
                          ((inst >> 20) & 0x7e0) | ((inst >> 7) & 0x1e), 13);
      case IMM_J:
        return signExtend(((inst >> 11) & 0x100000) | (inst & 0xff000) |
                          ((inst >> 9) & 0x800) | ((inst >> 20) & 0x7fe), 21);
      case IMM_CSR: return (inst >> 15) & 31;
      case IMM_FP:  return (((inst >> 2) & 31) << 12) | (inst >> 20);
      default:      return 0;
    }
  }

  static constexpr unsigned entryBits = 45;
  static constexpr unsigned uopBits = 175;

  static llmcpp::BV<uopBits> decodeLane(const llmcpp::BV<entryBits>& packedEntry) {
    // Decode at fixed offsets, then copy the completed uop to the wide port.
    llmcpp::BV<uopBits> packedUop{};
    const idu_v::ib_entry_t entry{packedEntry.w, 0};
    const idu_v::ren_inst_t_w uop{packedUop.w, 0};
    const uint32_t inst = entry.inst();
    const bool fault = entry.page_fault_inst();
    uop.diag_val(inst);
    uop.ftq_idx(entry.ftq_idx());
    uop.ftq_offset(entry.ftq_offset());
    uop.ftq_is_last(entry.ftq_is_last());
    uop.page_fault_inst(fault);
    uop.pf_inst_hi(entry.pf_inst_hi());
    if (fault) return packedUop;  // All decoded fields stay zero for a fetch fault.

    unsigned rd = (inst >> 7) & 31;
    const unsigned f3 = (inst >> 12) & 7;
    const unsigned f7 = inst >> 25;
    unsigned rs1 = (inst >> 15) & 31;
    unsigned rs2 = (inst >> 20) & 31;
    const auto ctrl = decodeControl(inst, f3, f7, rd, rs2);
    unsigned flags = ctrl.flags;
    if (ctrl.type == idu_v::T_AMO && rd == 0 && (f7 >> 2) != idu_v::AMO_SC &&
        (f7 >> 2) != idu_v::AMO_LR) {
      rd = 32;  // Discarded AMO results use a pseudo-register, except LR/SC.
    }
    if (flags & ZeroSrc1) rs1 = 0;
    const bool write = (flags & Write) && (rd != 0 || (flags & FpDest));
    const unsigned func3 = (flags & ZeroFunc3) ? 0 : f3;

    // Normalize ADD rd,x0,rs2 (including expanded C.MV) for move elimination.
    const bool move = ctrl.type == idu_v::T_ADD && !(flags & (UseImm | Word)) &&
                      (flags & (Read1 | Read2)) == (Read1 | Read2) &&
                      func3 == 0 && f7 == 0 && rs1 == 0 && rs2 != 0 && write;
    if (move) {
      rs1 = rs2;
      rs2 = 0;
      flags = (flags & ~Read2) | UseImm;
    }

    uop.dest_areg(rd);
    uop.src1_areg(rs1);
    uop.src2_areg(rs2);
    uop.inst_type(ctrl.type);
    uop.dest_en(write);
    uop.src1_en((flags & Read1) != 0);
    uop.src2_en((flags & Read2) != 0);
    uop.is_atomic((flags & Atomic) != 0);
    uop.src1_is_pc((flags & UsePC) != 0);
    uop.src2_is_imm((flags & UseImm) != 0);
    uop.is_word((flags & Word) != 0);
    uop.func3(func3);
    uop.func7(f7);
    uop.imm(move ? 0 : immediate(inst, ctrl.imm));
    uop.csr_idx(inst >> 20);
    uop.illegal_inst((flags & Illegal) != 0);
    uop.dest_fp((flags & FpDest) != 0);
    uop.src1_fp((flags & FpSrc1) != 0);
    uop.src2_fp((flags & FpSrc2) != 0);
    uop.src3_en((flags & Read3) != 0);
    uop.src3_areg((flags & Read3) ? f7 >> 2 : 0);
    uop.fp_cls(ctrl.fpClass);
    return packedUop;
  }
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 0 outputs:
    //   (none)
    // <<< END OF YOUR STATE OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_0(const In_0& in, const Q& q, Tmp& t, Out_0& out) {
    // >>> YOUR PHASE 0 OUTPUTS: write exactly these 3 outputs:
    //   dec2ren_uop dec2ren_valid idu_consume_fire
    //   inputs that become readable at this phase (5):
    //     dec_bcast_mispred ibuf2idu_entry ibuf2idu_valid ren2dec_ready rob_bcast_flush
    using namespace idu_v;
    unsigned valid = in.ibuf2idu_valid;
    const unsigned base = ibuf2idu_entry(in.ibuf2idu_entry, 0).ftq_idx();
    constexpr unsigned ftqMask = (1u << FTQ_IDX_WIDTH) - 1;
    // Invalid lanes do not close the prefix. The first valid lane outside the
    // FTQ bank window suppresses itself and all subsequent lanes.
    for (unsigned pending = valid & ~1u; pending; pending &= pending - 1) {
      const unsigned lane = __builtin_ctz(pending);
      const unsigned idx = ibuf2idu_entry(in.ibuf2idu_entry, lane).ftq_idx();
      if (((idx - base) & ftqMask) >= FTQ_PC_BANKS) {
        valid &= (1u << lane) - 1;
        break;
      }
    }
    out.dec2ren_valid = valid;
    out.idu_consume_fire = in.ren2dec_ready && !in.rob_bcast_flush && !in.dec_bcast_mispred
                         ? valid : 0;

    // Payloads are observable regardless of lane validity.
    out.dec2ren_uop = {};
    uint64_t anyEntry = 0;
    for (const auto word : in.ibuf2idu_entry.w) anyEntry |= word;
    if (!anyEntry) {
      // The idle buffer presents zero instructions, which decode as illegal.
      for (unsigned lane = 0; lane < DECODE_WIDTH; ++lane) {
        const auto uop = dec2ren_uop_w(out.dec2ren_uop, lane);
        uop.illegal_inst(1);
        uop.src2_is_imm(1);
      }
      return;
    }
    for (unsigned lane = 0; lane < DECODE_WIDTH; ++lane) {
      const auto entry = ibuf2idu_entry(in.ibuf2idu_entry, lane);
      const auto uop = dec2ren_uop_w(out.dec2ren_uop, lane);
      const llmcpp::BV<entryBits> packedEntry{{pv_get(entry.w, entry.o, entryBits)}};
      const auto bits = decodeLane(packedEntry);
      pv_put(uop.w, uop.o, 64, bits.w[0]);
      pv_put(uop.w, uop.o + 64, 64, bits.w[1]);
      pv_put(uop.w, uop.o + 128, uopBits - 128, bits.w[2]);
    }
    // <<< END OF YOUR PHASE 0 OUTPUTS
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
    { llmcpp::DArrSync s_; d = q; }
    ph_next(in, q, t, d);
  }
  void seq() { llmcpp::DArrSync s_; q = d; }
  // >>> OPTIONAL care rule: payload outputs compared only while their valid is set (never valids/readies/control)
  // static void care(const Out& ref, Care& c) { if (!ref.x_valid) c.x_bits_y = false; }
  // <<< END OF OPTIONAL care rule
};
static_assert(std::is_same_v<idu::In, idu_In> && std::is_same_v<idu::Out, idu_Out> && idu::kFrameV3, "idu: the generated frame was changed");
