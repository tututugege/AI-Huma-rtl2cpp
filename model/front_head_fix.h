// front_head_fix model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module front_head_fix, cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/front_head_fix_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/front_head_fix_ports.h"
#include "gen/front_head_fix_views.h"   // named views of the packed ports (tools/port_views.py)
struct front_head_fix {
  using In = front_head_fix_In; using Out = front_head_fix_Out; using Care = front_head_fix_Care; using Out_S = front_head_fix_Out_S;
  using In_0 = front_head_fix_In_0; using Out_0 = front_head_fix_Out_0;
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
    static uint32_t field(uint32_t word, unsigned lsb, unsigned width) {
      return (word >> lsb) & ((1u << width) - 1);
    }

    static uint64_t sign_extend(uint64_t value, unsigned width) {
      const uint64_t sign = 1ull << (width - 1);
      return (value ^ sign) - sign;
    }

    static uint32_t encode_i(unsigned opcode, unsigned rd, unsigned funct3,
                             unsigned rs1, unsigned imm) {
      return ((imm & 0xfff) << 20) | (rs1 << 15) | (funct3 << 12) | (rd << 7) | opcode;
    }

    static uint32_t encode_s(unsigned opcode, unsigned funct3, unsigned rs1,
                             unsigned rs2, unsigned imm) {
      return ((imm >> 5) << 25) | (rs2 << 20) | (rs1 << 15) |
             (funct3 << 12) | ((imm & 31) << 7) | opcode;
    }

    static uint32_t encode_r(unsigned opcode, unsigned rd, unsigned funct3,
                             unsigned rs1, unsigned rs2, unsigned funct7 = 0) {
      return encode_i(opcode, rd, funct3, rs1, (funct7 << 5) | rs2);
    }

    static uint32_t expand_rvc(uint32_t half) {
      using namespace front_head_fix_v;
      const auto bits = [half](unsigned lsb, unsigned width) { return field(half, lsb, width); };
      const unsigned funct3 = half >> 13;
      const unsigned rd = bits(7, 5), rs2 = bits(2, 5);
      const unsigned compact_rd = 8 + bits(2, 3), compact_rs1 = 8 + bits(7, 3);
      const unsigned sign = bits(12, 1);
      const unsigned imm6 = (sign << 5) | rs2;
      const uint32_t signed_imm6 = sign_extend(imm6, 6);

      switch (half & 3) {
        case 0: {  // Compact registers and unsigned offsets.
          const unsigned word_offset = (bits(5, 1) << 6) | (bits(10, 3) << 3) | (bits(6, 1) << 2);
          const unsigned double_offset = (bits(5, 2) << 6) | (bits(10, 3) << 3);
          switch (funct3) {
            case 0: {  // C.ADDI4SPN
              const unsigned offset = (bits(7, 4) << 6) | (bits(11, 2) << 4) |
                                      (bits(5, 1) << 3) | (bits(6, 1) << 2);
              return offset ? encode_i(OPIMM, compact_rd, 0, 2, offset) : 0;
            }
            case 1: return FPEN ? encode_i(LOADFP, compact_rd, 3, compact_rs1, double_offset) : 0;
            case 2: return encode_i(LOAD, compact_rd, 2, compact_rs1, word_offset);
            case 3: return encode_i(LOAD, compact_rd, 3, compact_rs1, double_offset);
            case 5: return FPEN ? encode_s(STOREFP, 3, compact_rs1, compact_rd, double_offset) : 0;
            case 6: return encode_s(STORE, 2, compact_rs1, compact_rd, word_offset);
            case 7: return encode_s(STORE, 3, compact_rs1, compact_rd, double_offset);
            default: return 0;
          }
        }
        case 1:  // Immediate ALU operations and direct control transfers.
          switch (funct3) {
            case 0: return encode_i(OPIMM, rd, 0, rd, signed_imm6);  // C.ADDI / C.NOP
            case 1: return rd ? encode_i(OPIMMW, rd, 0, rd, signed_imm6) : 0;
            case 2: return encode_i(OPIMM, rd, 0, 0, signed_imm6);  // C.LI
            case 3: {
              if (!imm6) return 0;
              if (rd != 2) return (signed_imm6 << 12) | (rd << 7) | 0x37;  // C.LUI
              const unsigned offset = (sign << 9) | (bits(3, 2) << 7) | (bits(5, 1) << 6) |
                                      (bits(2, 1) << 5) | (bits(6, 1) << 4);
              return encode_i(OPIMM, 2, 0, 2, sign_extend(offset, 10));  // C.ADDI16SP
            }
            case 4: {
              const unsigned op = bits(10, 2);
              if (op < 2) return encode_i(OPIMM, compact_rs1, 5, compact_rs1, (op << 10) | imm6);
              if (op == 2) return encode_i(OPIMM, compact_rs1, 7, compact_rs1, signed_imm6);
              const unsigned alu = bits(5, 2);
              const unsigned funct7 = alu == 0 ? 0x20 : 0;
              if (sign) return alu < 2 ? encode_r(OPW, compact_rs1, 0, compact_rs1, compact_rd, funct7) : 0;
              constexpr unsigned alu_funct3[] = {0, 4, 6, 7};  // SUB, XOR, OR, AND
              return encode_r(OP, compact_rs1, alu_funct3[alu], compact_rs1, compact_rd, funct7);
            }
            case 5: {  // C.J -> JAL x0
              const unsigned offset = (sign << 11) | (bits(8, 1) << 10) | (bits(9, 2) << 8) |
                                      (bits(6, 1) << 7) | (bits(7, 1) << 6) | (bits(2, 1) << 5) |
                                      (bits(11, 1) << 4) | (bits(3, 3) << 1);
              const uint32_t imm = sign_extend(offset, 12);
              return (sign << 31) | (field(imm, 1, 10) << 21) | (sign << 20) |
                     (field(imm, 12, 8) << 12) | OPCODE_JAL;
            }
            default: {  // C.BEQZ / C.BNEZ
              const unsigned offset = (sign << 8) | (bits(5, 2) << 6) | (bits(2, 1) << 5) |
                                      (bits(10, 2) << 3) | (bits(3, 2) << 1);
              const uint32_t imm = sign_extend(offset, 9);
              return (sign << 31) | (field(imm, 5, 6) << 25) | (compact_rs1 << 15) |
                     ((funct3 & 1) << 12) | (field(imm, 1, 4) << 8) | (sign << 7) | OPCODE_BRANCH;
            }
          }
        case 2: {  // Stack-relative accesses and register operations.
          const unsigned load_double = (bits(2, 3) << 6) | (sign << 5) | (bits(5, 2) << 3);
          const unsigned store_double = (bits(7, 3) << 6) | (bits(10, 3) << 3);
          switch (funct3) {
            case 0: return encode_i(OPIMM, rd, 1, rd, imm6);  // C.SLLI
            case 1: return FPEN ? encode_i(LOADFP, rd, 3, 2, load_double) : 0;
            case 2: {
              const unsigned offset = (bits(2, 2) << 6) | (sign << 5) | (bits(4, 3) << 2);
              return rd ? encode_i(LOAD, rd, 2, 2, offset) : 0;
            }
            case 3: return rd ? encode_i(LOAD, rd, 3, 2, load_double) : 0;
            case 4:
              if (rs2) return encode_r(OP, rd, 0, sign ? rd : 0, rs2);  // C.ADD / C.MV
              if (!rd) return sign ? 0x00100073 : 0;  // C.EBREAK / reserved
              return encode_i(OPCODE_JALR, sign, 0, rd, 0);  // C.JALR / C.JR
            case 5: return FPEN ? encode_s(STOREFP, 3, 2, rs2, store_double) : 0;
            case 6: {
              const unsigned offset = (bits(7, 2) << 6) | (bits(9, 4) << 2);
              return encode_s(STORE, 2, 2, rs2, offset);
            }
            default: return encode_s(STORE, 3, 2, rs2, store_double);
          }
        }
        default: return 0;
      }
    }

    struct Decode {
      unsigned kind;
      unsigned prediction_type;
      uint64_t target;
    };

    static Decode predecode(uint32_t inst, uint64_t pc, bool valid) {
      using namespace front_head_fix_v;
      constexpr unsigned conditional = 1, indirect_jump = 2, direct_jump = 3;
      switch (field(inst, 0, 7)) {
        case OPCODE_BRANCH: {
          const unsigned offset = (field(inst, 31, 1) << 12) | (field(inst, 7, 1) << 11) |
                                  (field(inst, 25, 6) << 5) | (field(inst, 8, 4) << 1);
          return {BR_DIRECT, valid ? conditional : 0, valid ? pc + sign_extend(offset, 13) : 0};
        }
        case OPCODE_JAL: {
          const unsigned offset = (field(inst, 31, 1) << 20) | (field(inst, 12, 8) << 12) |
                                  (field(inst, 20, 1) << 11) | (field(inst, 21, 10) << 1);
          const unsigned kind = field(inst, 7, 5) == 1 ? BR_CALL : BR_JAL;
          return {kind, valid ? direct_jump : 0, valid ? pc + sign_extend(offset, 21) : 0};
        }
        case OPCODE_JALR: {
          const unsigned rd = field(inst, 7, 5);
          const bool is_return = rd == 0 && (inst >> 15) == 1;
          const unsigned kind = is_return ? BR_RET : rd == 1 ? BR_ICALL : BR_IDIRECT;
          return {kind, valid ? indirect_jump : 0, 0};
        }
        default: return {BR_NONCTL, PREDECODE_NON_BRANCH, 0};
      }
    }
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 0 outputs:
    //   (none)
    // <<< END OF YOUR STATE OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_0(const In_0& in, const Q& q, Tmp& t, Out_0& out) {
    // >>> YOUR PHASE 0 OUTPUTS: write exactly these 15 outputs:
    //   carry carry_low group_end_pc insts_o is_rvc_o kind_o pd_pc_o pf_hi_o pf_o ptarget_o ptype_o seq_next_o
    //   slot_pc_o straddle valid_o
    //   inputs that become readable at this phase (6):
    //     inst_e lh_data lh_pc lh_valid pd_base_pc predict_dir
    using namespace front_head_fix_v;
    constexpr unsigned lane_mask = (1u << FETCH_WIDTH) - 1;
    constexpr uint64_t line_mask = ICACHE_LINE_SIZE - 1;
    const auto entry = inst_e(in.inst_e);
    const uint64_t base = entry.base();
    const uint64_t prediction_base = in.pd_base_pc;
    const unsigned raw_valid = entry.valid();
    const unsigned faults = entry.pf();
    const unsigned prefix_size = __builtin_ctz((~raw_valid & lane_mask) | (1u << FETCH_WIDTH));
    const uint64_t raw_end = base + SLOT_BYTES * prefix_size;

    // Both PC streams have the same stride: a base mismatch cuts the entire group.
    // A cut therefore never leaves a partial group with a replacement upper half.
    const unsigned count = base == prediction_base ? prefix_size : 0;
    const bool carry = RVC_ENABLE && count && in.lh_valid && in.lh_pc == base;
    const uint64_t carry_pc = base - SLOT_BYTES;
    const unsigned last = count ? count - 1 : 0;
    const uint64_t tail_pc = base + SLOT_BYTES * last;

    unsigned starts = 0;
    if (RVC_ENABLE) {
      // Start at lane 1 when lane 0 completes the previous group's instruction.
      for (unsigned i = carry; i < count;) {
        starts |= 1u << i;
        i += (entry.half(i) & 3) == 3 ? 2 : 1;
      }
    } else {
      starts = (1u << count) - 1;
    }

    const unsigned last_bit = 1u << last;
    const bool needs_upper = RVC_ENABLE && (starts & last_bit) && !(faults & last_bit) &&
                             (entry.half(last) & 3) == 3;
    const bool upper_available = !entry.single_word() && ((raw_end & line_mask) || entry.tail_ok());
    const bool complete = needs_upper && (in.predict_dir & last_bit) && upper_available;
    const bool straddle = needs_upper && !complete;
    const unsigned valid = (starts | carry) & ~(straddle ? last_bit : 0);

    out.carry = carry;
    out.straddle = straddle;
    out.carry_low = straddle ? entry.half(last) : 0;
    out.group_end_pc = carry && last == 0 ? base : count ? raw_end : base;
    out.seq_next_o = complete ? tail_pc + 4 :
        !entry.is_straddle() && ((base ^ raw_end) & ~line_mask) ? raw_end & ~line_mask : raw_end;
    out.valid_o = valid;
    out.pf_o = faults;
    out.pf_hi_o = faults & carry;

    // These PC streams are independent of the instruction decode.
    for (unsigned i = 0; i < FETCH_WIDTH; ++i) {
      slot_pc_o_set(out.slot_pc_o, i, base + SLOT_BYTES * i);
      pd_pc_o_set(out.pd_pc_o, i, prediction_base + SLOT_BYTES * i);
    }
    if (carry) {
      slot_pc_o_set(out.slot_pc_o, 0, carry_pc);
      pd_pc_o_set(out.pd_pc_o, 0, carry_pc);
    }
    // An empty window is cheap only when its otherwise observable payload is zero.
    if (!raw_valid && !faults) {
      unsigned any_halfword = 0;
      for (unsigned i = 0; i < FETCH_WIDTH; ++i) any_halfword |= entry.half(i);
      if (!any_halfword) {
        out.insts_o = {};
        out.ptarget_o = {};
        out.is_rvc_o = 0;
        out.ptype_o = 0;
        out.kind_o = 0;
        for (unsigned i = 0; i < FETCH_WIDTH; ++i) out.kind_o = (out.kind_o << KIND_W) | BR_NONCTL;
        return;
      }
    }
    // Payloads on invalid lanes still expose the original halfword window and its kind.
    unsigned compressed = 0;
    uint64_t kinds = 0;
    uint32_t prediction_types = 0;
    uint64_t instruction_pair = 0;
    for (unsigned i = 0; i < FETCH_WIDTH; ++i) {
      const unsigned bit = 1u << i;
      const bool assemble = i == 0 && carry;
      const uint64_t pc = assemble ? carry_pc : base + SLOT_BYTES * i;
      const uint32_t low = entry.half(i);
      const bool rvc = RVC_ENABLE && !assemble && (raw_valid & bit) && (low & 3) != 3;
      uint32_t inst;
      if (assemble) {
        inst = (low << 16) | in.lh_data;
      } else if (complete && i == last) {
        inst = (entry.up16() << 16) | low;
      } else if (rvc) {
        inst = expand_rvc(low);
        compressed |= bit;
      } else {
        const uint32_t high = (raw_valid & (bit << 1)) ? entry.half(i + 1) : 0;
        inst = (high << 16) | low;
      }
      const bool fault = faults & bit;
      const bool lane_valid = valid & bit;
      const auto decoded = !fault || lane_valid ? predecode(inst, pc, lane_valid) :
                                                  Decode{BR_NONCTL, PREDECODE_NON_BRANCH, 0};
      const unsigned kind = fault ? BR_NONCTL : decoded.kind;
      kinds = (kinds << KIND_W) | kind;
      prediction_types = (prediction_types << 2) | decoded.prediction_type;
      // Pack two adjacent lanes per word, lane 0 in the most significant half.
      const unsigned payload = fault ? OPIMM : inst;  // NOP (ADDI x0, x0, 0).
      instruction_pair = (instruction_pair << 32) | payload;
      if (i & 1) out.insts_o.w[(FETCH_WIDTH - 1 - i) / 2] = instruction_pair;
      ptarget_o_set(out.ptarget_o, i, decoded.target);
    }
    out.is_rvc_o = compressed;
    out.kind_o = kinds;
    out.ptype_o = prediction_types;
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
static_assert(std::is_same_v<front_head_fix::In, front_head_fix_In> && std::is_same_v<front_head_fix::Out, front_head_fix_Out> && front_head_fix::kFrameV3, "front_head_fix: the generated frame was changed");
