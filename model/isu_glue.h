// isu_glue model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module isu__glue (the module isu with its child units cut out; their ports are the child__port fields), cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/isu_glue_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/isu_glue_ports.h"
#include "gen/isu_glue_views.h"   // named views of the packed ports (tools/port_views.py)
struct isu_glue {
  using In = isu_glue_In; using Out = isu_glue_Out; using Care = isu_glue_Care; using Out_S = isu_glue_Out_S;
  using In_0 = isu_glue_In_0; using Out_0 = isu_glue_Out_0;
  using In_1 = isu_glue_In_1; using Out_1 = isu_glue_Out_1;
  using In_2 = isu_glue_In_2; using Out_2 = isu_glue_Out_2;
  using In_3 = isu_glue_In_3; using Out_3 = isu_glue_Out_3;
  using In_4 = isu_glue_In_4; using Out_4 = isu_glue_Out_4;
  static constexpr bool kFrameV3 = true;
  struct Q {
      // >>> YOUR REGISTERS: small registers as plain fields (default 0); every array as llmcpp::DArr<Elem, N> (read q.a[i], write d.a.at(i) = v)
    struct WbReservation {
      uint32_t busy{};       // bit k: completion reserved k cycles from now
      uint32_t speculative{}; // subset inserted last cycle
      uint8_t cancelMask{};
    };
    llmcpp::DArr<WbReservation, isu_glue_v::ISSUE_WIDTH> wb;

    // Two bitplanes of 2-bit FP reservation counts; bit k is offset k+1.
    uint32_t fpLow{}, fpHigh{};
    uint8_t fpSpecValid{};
    struct FpSpeculation {
      uint32_t slots{};
      uint8_t cancelMask{};
    };
    llmcpp::DArr<FpSpeculation, isu_glue_v::FP_REQ_UNITS> fpSpec;

    struct IterativeUnit {
      uint8_t remaining{}, cancelMask{}, robIndex{};
      bool robFlag{};
    };
    IterativeUnit div{}, fdiv{};
      // <<< END OF YOUR REGISTERS
  };
  using D = Q;
  struct Tmp {
      // >>> YOUR PER-CYCLE VALUES: reset every cycle before ph_state; written by a phase, read by later phases / ph_next
    bool flushBranch{}, divBusy{}, fdivBusy{};
    uint32_t wbBusy0{}, wbBusy2{}, wbBusy3{}, wbBusy16{}, wbBusy17{}, wbBusy18{};
    uint32_t fpLow{}, fpHigh{};
    uint32_t fpNextLow{}, fpNextHigh{};
    uint32_t fpRequestSlots[isu_glue_v::FP_REQ_UNITS]{};
    uint8_t fpAccepted{};
    llmcpp::BV<256> wokenInt{};
    llmcpp::u128 wokenFp{};
      // <<< END OF YOUR PER-CYCLE VALUES
  };
    // >>> YOUR HELPERS: static functions shared by the phases
  static constexpr unsigned kClassOffset[] = {1, 3, 9, 18, 12, 20, 14,
                                               isu_glue_v::DEPTH, 4, 2, 2};
  static constexpr unsigned kClassMask = (1 << isu_glue_v::WB_NCLS) - 1;
  static constexpr unsigned kEnqWidth[] = {4, 6, 4, 5, 4, 4};
  static constexpr unsigned kDispatchBits = 141, kGrantBits = 138;
  static constexpr unsigned kDispatchBusyBit = 87, kDispatchBusyWidth = 3;

  template<int Port>
  static constexpr unsigned wbClasses() {
    if constexpr (Port == 0) return 1 << 1;                // MUL
    if constexpr (Port == 2) return (1 << 1) | (1 << 10);  // MUL / I2F
    if constexpr (Port == 3) return 1 << 10;               // I2F
    if constexpr (Port == 16 || Port == 17) return (1 << 8) | (1 << 9);
    if constexpr (Port == 18) return (15 << 4) | (1 << 9); // FDIV / FSQRT / FMISC
    return 0;
  }

  static inline uint32_t wbEffective(const Q::WbReservation& wb, unsigned cancel) {
    return (cancel & wb.cancelMask) ? wb.busy & ~wb.speculative : wb.busy;
  }

  template<int Port>
  static inline unsigned wbFree(uint32_t busy) {
    // Busy never has a bit as high as the longest supported class's offset.
    unsigned free = kClassMask ^ ((busy >> 1) & 1);
    for (unsigned classes = wbClasses<Port>(); classes; classes &= classes - 1) {
      const unsigned cls = __builtin_ctz(classes);
      free ^= ((busy >> kClassOffset[cls]) & 1) << cls;
    }
    return free;
  }

  template<int Port>
  static inline void reserveWb(D& d, const Q& q, uint32_t effective, bool grant,
                               unsigned classes, unsigned specMask) {
    uint32_t added = 0;
    if (grant) {
      for (unsigned c = classes & wbClasses<Port>(); c; c &= c - 1)
        added |= 1u << (kClassOffset[__builtin_ctz(c)] - 1);
    }
    if (effective | added | q.wb[Port].busy) {
      const uint8_t cancelMask = added ? specMask : 0;
      d.wb.at(Port) = {(effective >> 1) | added, cancelMask ? added : 0, cancelMask};
    }
  }

  static inline uint32_t fpSlots(unsigned classes) {
    uint32_t slots = 0;
    for (unsigned c = classes & (kClassMask & ~15u); c; c &= c - 1)
      slots |= 1u << (kClassOffset[__builtin_ctz(c)] - 1);
    return slots;
  }

  static inline unsigned fpFreeClasses(uint32_t high) {
    unsigned free = 0;
    for (unsigned c = 4; c < isu_glue_v::WB_NCLS; ++c)
      free |= (1 ^ ((high >> (kClassOffset[c] - 1)) & 1)) << (c - 4);
    return free;
  }

  static inline unsigned gateFp(Tmp& t, unsigned rank, unsigned req, unsigned free1,
                                uint64_t packedClasses, uint32_t& prior, uint32_t& priorTwo) {
    unsigned accepted = 0;
    // Visit FP-capable ports in physical issue order, only where a write is requested.
    for (unsigned requests = req; requests; requests &= requests - 1) {
      const unsigned p = __builtin_ctz(requests);
      const unsigned classes = (packedClasses >> ((2 - p) * isu_glue_v::WB_NCLS)) & kClassMask;
      const uint32_t slots = fpSlots(classes);
      constexpr uint32_t sharedSlots = (1u << (kClassOffset[8] - 1)) | (1u << (kClassOffset[9] - 1));
      const uint32_t shared = slots & sharedSlots;
      const uint32_t available = ~(t.fpHigh | prior) | ~(t.fpHigh | t.fpLow | priorTwo);
      if (shared ? (shared & available) != 0 : (free1 & (1 << p)) != 0)
        accepted |= 1 << p;
      priorTwo |= prior & shared;
      prior |= shared;
      t.fpRequestSlots[rank + p] = slots;
      // All requests count toward occupancy, even those rejected by the gate.
      // Counts of two (or three after modular cancellation) stay unchanged.
      const uint32_t add = slots & ~t.fpNextHigh;
      t.fpNextHigh |= t.fpNextLow & add;
      t.fpNextLow ^= add;
    }
    t.fpAccepted |= accepted << rank;
    return accepted | (7 ^ req);
  }

  // Packed payloads are zero-initialized before disjoint slices are inserted.
  static inline void insertBits(uint64_t* words, unsigned offset, unsigned width, uint64_t value) {
    const unsigned shift = offset & 63;
    words[offset >> 6] |= value << shift;
    if (shift + width > 64) words[(offset >> 6) + 1] |= value >> (64 - shift);
  }

  template<unsigned Bits, class Dest, class Src>
  static inline void copyBits(Dest& dest, unsigned dstBit, const Src& src, unsigned srcBit) {
    auto* dw = isu_glue_v::pv_words(dest);
    const auto* sw = isu_glue_v::pv_words(src);
    for (unsigned pos = 0; pos < Bits; pos += 64) {
      const unsigned width = Bits - pos < 64 ? Bits - pos : 64;
      insertBits(dw, dstBit + pos, width, isu_glue_v::pv_get(sw, srcBit + pos, width));
    }
  }

  template<unsigned Queue, class Payload>
  static inline void dispatch(const In_1& in, Payload& enq, uint8_t& valid) {
    constexpr unsigned lanes = kEnqWidth[Queue];
    constexpr unsigned first = (isu_glue_v::IQ_NUM - 1 - Queue) * isu_glue_v::IQ_DISPATCH_WIDTH;
    enq = {};
    valid = 0;
    const uint64_t laneValids = in.dis2iss_req_valid >> (first + isu_glue_v::IQ_DISPATCH_WIDTH - lanes);
    for (unsigned lane = 0; lane < lanes; ++lane) {
      const unsigned src = first + isu_glue_v::IQ_DISPATCH_WIDTH - 1 - lane;
      const unsigned dst = (lanes - 1 - lane) * kDispatchBits;
      valid |= ((laneValids >> (lanes - 1 - lane)) & 1) << lane;
      // The wrapper takes the dispatch uop unchanged except for moving the busy triplet to the bottom.
      const unsigned base = src * kDispatchBits;
      const uint64_t low = isu_glue_v::pv_get(in.dis2iss_req_uop.w, base, 64);
      const uint64_t mid = isu_glue_v::pv_get(in.dis2iss_req_uop.w, base + 64, kDispatchBusyBit - 64);
      const uint64_t busy = isu_glue_v::pv_get(in.dis2iss_req_uop.w, base + kDispatchBusyBit, kDispatchBusyWidth);
      const uint64_t high = isu_glue_v::pv_get(in.dis2iss_req_uop.w, base + kDispatchBusyBit + kDispatchBusyWidth,
                                              kDispatchBits - kDispatchBusyBit - kDispatchBusyWidth);
      insertBits(enq.w, dst, 64, (low << kDispatchBusyWidth) | busy);
      insertBits(enq.w, dst + 64, 64,
                         (low >> (64 - kDispatchBusyWidth)) | (mid << kDispatchBusyWidth) |
                         (high << (kDispatchBusyBit + kDispatchBusyWidth - 64)));
      insertBits(enq.w, dst + 128, kDispatchBits - 128,
                         high >> (128 - kDispatchBusyBit - kDispatchBusyWidth));
    }
  }

  static inline void markWake(Tmp& t, unsigned tag, bool allowFp = true) {
    if (tag < isu_glue_v::PRF_NUM)
      t.wokenInt.w[tag >> 6] |= 1ull << (tag & 63);
    else if (allowFp && tag - isu_glue_v::FP_TAG_BASE < isu_glue_v::FPRF_NUM)
      t.wokenFp |= llmcpp::u128{1} << (tag - isu_glue_v::FP_TAG_BASE);
  }

  template<unsigned Port, unsigned Count>
  static inline void routeGrants(Out_3& out, const llmcpp::BV<Count * kGrantBits>& uops,
                                  unsigned byp1, unsigned byp2, unsigned spec,
                                  unsigned grant, unsigned cand) {
    constexpr unsigned issueWidth = isu_glue_v::ISSUE_WIDTH;
    constexpr unsigned tail = issueWidth - Port - Count;
    constexpr unsigned bypWidth = isu_glue_v::ALU_NUM;
    constexpr unsigned specWidth = isu_glue_v::LSU_LDU_COUNT;
    // Array outputs have port 0 at the top; packed valid vectors have port 0 at the bottom.
    out.iss2prf_valid |= grant << Port;
    out.u_wake_src__cand_valid |= cand << Port;
    out.iss2prf_spec_mask |= llmcpp::u128{spec} << (tail * specWidth);
    out.iss2prf_src1_byp |= llmcpp::u128{byp1} << (tail * bypWidth);
    out.iss2prf_src2_byp |= llmcpp::u128{byp2} << (tail * bypWidth);
    copyBits<Count * kGrantBits>(out.iss2prf_uop, tail * kGrantBits, uops, 0);
    for (unsigned p = 0; p < Count; ++p)
      copyBits<kGrantBits>(out.u_wake_src__grant_uop, (Port + p) * kGrantBits,
                          uops, (Count - 1 - p) * kGrantBits);
  }

  template<unsigned Port, unsigned Lane>
  static inline void routeIntGrant(Out_3& out, const llmcpp::BV<3 * kGrantBits>& uops,
                                    unsigned byp1, unsigned byp2, unsigned spec,
                                    unsigned grant, unsigned cand) {
    constexpr unsigned tail = isu_glue_v::ISSUE_WIDTH - 1 - Port;
    constexpr unsigned bypWidth = isu_glue_v::ALU_NUM;
    constexpr unsigned specWidth = isu_glue_v::LSU_LDU_COUNT;
    constexpr unsigned src = 2 - Lane;
    out.iss2prf_valid |= ((grant >> Lane) & 1) << Port;
    out.u_wake_src__cand_valid |= ((cand >> Lane) & 1) << Port;
    out.iss2prf_spec_mask |= llmcpp::u128{(spec >> (src * specWidth)) & 15} << (tail * specWidth);
    out.iss2prf_src1_byp |= llmcpp::u128{(byp1 >> (src * bypWidth)) & 63} << (tail * bypWidth);
    out.iss2prf_src2_byp |= llmcpp::u128{(byp2 >> (src * bypWidth)) & 63} << (tail * bypWidth);
    copyBits<kGrantBits>(out.iss2prf_uop, tail * kGrantBits, uops, src * kGrantBits);
    copyBits<kGrantBits>(out.u_wake_src__grant_uop, Port * kGrantBits, uops, src * kGrantBits);
  }

  static inline bool branchKills(const In& in, const Tmp& t, const Q::IterativeUnit& unit) {
    return t.flushBranch && (unit.robFlag == in.dec_bcast_redirect_rob_flag
        ? unit.robIndex > in.dec_bcast_redirect_rob_idx
        : unit.robIndex < in.dec_bcast_redirect_rob_idx);
  }

  static inline void startIterative(Q::IterativeUnit& unit, uint8_t cycles, uint8_t cancelMask,
                                    const isu_glue_v::isu_uop_t& uop) {
    unit.remaining = cycles;
    unit.cancelMask = cancelMask;
    unit.robIndex = uop.rob_idx();
    unit.robFlag = uop.rob_flag();
  }

  template<int Port, unsigned Lane>
  static inline void updateWb(D& d, const Q& q, uint32_t effective, unsigned grants,
                              uint64_t classes, unsigned spec) {
    reserveWb<Port>(d, q, effective, (grants >> Lane) & 1,
                    (classes >> ((2 - Lane) * isu_glue_v::WB_NCLS)) & kClassMask,
                    (spec >> ((2 - Lane) * isu_glue_v::LSU_LDU_COUNT)) & 15);
  }

  template<int Port>
  static inline void clearWb(D& d, const Q& q) {
    if (q.wb[Port].busy) d.wb.at(Port) = {};
  }
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 4 outputs:
    //   g_iq_0___u_iq__gate_ok g_iq_1___u_iq__gate_ok g_iq_2___u_iq__gate_ok g_iq_3___u_iq__gate_ok
    // No FP-writing units on the first four queues.
    out.g_iq_0___u_iq__gate_ok = 0b111;
    out.g_iq_1___u_iq__gate_ok = 0b11111;
    out.g_iq_2___u_iq__gate_ok = 0b111;
    out.g_iq_3___u_iq__gate_ok = 0b11;
    // <<< END OF YOUR STATE OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_0(const In_0& in, const Q& q, Tmp& t, Out_0& out) {
    // >>> YOUR PHASE 0 OUTPUTS: write exactly these 25 outputs:
    //   g_iq_0___u_iq__flush_br g_iq_0___u_iq__fp_free1_cls g_iq_0___u_iq__issue_block g_iq_1___u_iq__cls_free
    //   g_iq_1___u_iq__flush_br g_iq_1___u_iq__fp_free1_cls g_iq_1___u_iq__issue_block g_iq_2___u_iq__cls_free
    //   g_iq_2___u_iq__flush_br g_iq_2___u_iq__fp_free1_cls g_iq_2___u_iq__issue_block g_iq_3___u_iq__cls_free
    //   g_iq_3___u_iq__flush_br g_iq_3___u_iq__fp_free1_cls g_iq_3___u_iq__issue_block g_iq_4___u_iq__cls_free
    //   g_iq_4___u_iq__flush_br g_iq_4___u_iq__fp_free1_cls g_iq_4___u_iq__issue_block g_iq_5___u_iq__cls_free
    //   g_iq_5___u_iq__flush_br g_iq_5___u_iq__fp_free1_cls g_iq_5___u_iq__issue_block iss2dis_ready_num
    //   u_wake_src__flush_br
    //   inputs that become readable at this phase (31):
    //     dec_bcast_mispred dec_bcast_redirect_rob_flag dec_bcast_redirect_rob_idx exe2iss_div_wake_preg
    //     g_iq_0___u_iq__grant_fp_cls1h g_iq_0___u_iq__grant_fp_f1 g_iq_0___u_iq__grant_fpw g_iq_0___u_iq__ready_num
    //     g_iq_1___u_iq__grant_fp_cls1h g_iq_1___u_iq__grant_fp_f1 g_iq_1___u_iq__grant_fpw
    //     g_iq_1___u_iq__grant_wb_cls1h g_iq_1___u_iq__ready_num g_iq_2___u_iq__grant_fp_cls1h
    //     g_iq_2___u_iq__grant_fp_f1 g_iq_2___u_iq__grant_fpw g_iq_2___u_iq__grant_wb_cls1h g_iq_2___u_iq__ready_num
    //     g_iq_3___u_iq__grant_fp_cls1h g_iq_3___u_iq__grant_fp_f1 g_iq_3___u_iq__grant_fpw
    //     g_iq_3___u_iq__grant_wb_cls1h g_iq_3___u_iq__ready_num g_iq_4___u_iq__ready_num g_iq_5___u_iq__ready_num
    //     lsu2iss_cancel_preg lsu2iss_cancel_valid rob_bcast_flush rst_n u_wake_src__fast_cancel_preg
    //     u_wake_src__fp_raw_preg
    t.flushBranch = in.dec_bcast_mispred && !in.rob_bcast_flush;
    out.u_wake_src__flush_br = out.g_iq_0___u_iq__flush_br = out.g_iq_1___u_iq__flush_br =
        out.g_iq_2___u_iq__flush_br = out.g_iq_3___u_iq__flush_br =
        out.g_iq_4___u_iq__flush_br = out.g_iq_5___u_iq__flush_br = t.flushBranch;
    out.g_iq_0___u_iq__issue_block = out.g_iq_1___u_iq__issue_block =
        out.g_iq_2___u_iq__issue_block = out.g_iq_3___u_iq__issue_block =
        out.g_iq_4___u_iq__issue_block = out.g_iq_5___u_iq__issue_block =
        in.rob_bcast_flush || in.dec_bcast_mispred;

    using namespace isu_glue_v;
    out.iss2dis_ready_num = 0;
    iss2dis_ready_num_set(out.iss2dis_ready_num, 0, in.g_iq_0___u_iq__ready_num);
    iss2dis_ready_num_set(out.iss2dis_ready_num, 1, in.g_iq_1___u_iq__ready_num);
    iss2dis_ready_num_set(out.iss2dis_ready_num, 2, in.g_iq_2___u_iq__ready_num);
    iss2dis_ready_num_set(out.iss2dis_ready_num, 3, in.g_iq_3___u_iq__ready_num);
    iss2dis_ready_num_set(out.iss2dis_ready_num, 4, in.g_iq_4___u_iq__ready_num);
    iss2dis_ready_num_set(out.iss2dis_ready_num, 5, in.g_iq_5___u_iq__ready_num);

    const unsigned cancel = in.lsu2iss_cancel_valid;
    t.fpLow = q.fpLow;
    t.fpHigh = q.fpHigh;
    if (cancel) {
      for (unsigned p = q.fpSpecValid; p; p &= p - 1) {
        const auto& spec = q.fpSpec[__builtin_ctz(p)];
        if (!(spec.cancelMask & cancel)) continue;
        // Subtract one modulo four in every cancelled slot, borrowing from the high bit.
        t.fpHigh ^= spec.slots & ~t.fpLow;
        t.fpLow ^= spec.slots;
      }
    }
    out.g_iq_0___u_iq__fp_free1_cls = out.g_iq_1___u_iq__fp_free1_cls =
        out.g_iq_2___u_iq__fp_free1_cls = out.g_iq_3___u_iq__fp_free1_cls =
        out.g_iq_4___u_iq__fp_free1_cls = out.g_iq_5___u_iq__fp_free1_cls = fpFreeClasses(t.fpHigh);

    constexpr uint64_t allFree = kClassMask;
    out.g_iq_1___u_iq__cls_free = (1ull << (5 * WB_NCLS)) - 1;
    out.g_iq_2___u_iq__cls_free = (1ull << (3 * WB_NCLS)) - 1;
    out.g_iq_3___u_iq__cls_free = (1ull << (2 * WB_NCLS)) - 1;
    t.wbBusy2 = wbEffective(q.wb[2], cancel);
    t.wbBusy3 = wbEffective(q.wb[3], cancel);
    out.g_iq_5___u_iq__cls_free = (uint64_t{wbFree<2>(t.wbBusy2)} << (2 * WB_NCLS)) |
                                  (wbFree<3>(t.wbBusy3) << WB_NCLS) | allFree;

    t.wbBusy16 = wbEffective(q.wb[16], cancel);
    t.wbBusy17 = wbEffective(q.wb[17], cancel);
    t.wbBusy18 = wbEffective(q.wb[18], cancel);
    unsigned fdivFree = wbFree<18>(t.wbBusy18);
    t.fdivBusy = q.fdiv.remaining && !(q.fdiv.cancelMask & cancel);
    if (t.fdivBusy) fdivFree &= ~(15u << 4);
    out.g_iq_4___u_iq__cls_free = (uint64_t{wbFree<16>(t.wbBusy16)} << (2 * WB_NCLS)) |
                                  (wbFree<17>(t.wbBusy17) << WB_NCLS) | fdivFree;

    t.wbBusy0 = wbEffective(q.wb[0], cancel);
    t.divBusy = q.div.remaining && !(q.div.cancelMask & cancel);
    // <<< END OF YOUR PHASE 0 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_1(const In_1& in, const Q& q, Tmp& t, Out_1& out) {
    // >>> YOUR PHASE 1 OUTPUTS: write exactly these 26 outputs:
    //   g_iq_0___u_iq__enq g_iq_0___u_iq__enq_valid g_iq_0___u_iq__slow_exu_preg g_iq_0___u_iq__slow_exu_valid
    //   g_iq_1___u_iq__enq g_iq_1___u_iq__enq_valid g_iq_1___u_iq__slow_exu_preg g_iq_1___u_iq__slow_exu_valid
    //   g_iq_2___u_iq__enq g_iq_2___u_iq__enq_valid g_iq_2___u_iq__slow_exu_preg g_iq_2___u_iq__slow_exu_valid
    //   g_iq_3___u_iq__enq g_iq_3___u_iq__enq_valid g_iq_3___u_iq__slow_exu_preg g_iq_3___u_iq__slow_exu_valid
    //   g_iq_4___u_iq__enq g_iq_4___u_iq__enq_valid g_iq_4___u_iq__gate_ok g_iq_4___u_iq__slow_exu_preg
    //   g_iq_4___u_iq__slow_exu_valid g_iq_5___u_iq__enq g_iq_5___u_iq__enq_valid g_iq_5___u_iq__gate_ok
    //   g_iq_5___u_iq__slow_exu_preg g_iq_5___u_iq__slow_exu_valid
    //   inputs that become readable at this phase (45):
    //     dis2iss_req_uop dis2iss_req_valid g_iq_1___u_iq__cand_valid g_iq_1___u_iq__grant_spec_mask
    //     g_iq_1___u_iq__grant_src1_byp g_iq_1___u_iq__grant_src2_byp g_iq_1___u_iq__grant_uop
    //     g_iq_1___u_iq__grant_valid g_iq_2___u_iq__cand_valid g_iq_2___u_iq__grant_spec_mask
    //     g_iq_2___u_iq__grant_src1_byp g_iq_2___u_iq__grant_src2_byp g_iq_2___u_iq__grant_uop
    //     g_iq_2___u_iq__grant_valid g_iq_3___u_iq__cand_valid g_iq_3___u_iq__grant_spec_mask
    //     g_iq_3___u_iq__grant_src1_byp g_iq_3___u_iq__grant_src2_byp g_iq_3___u_iq__grant_uop
    //     g_iq_3___u_iq__grant_valid g_iq_4___u_iq__cand_valid g_iq_4___u_iq__grant_fp_cls1h
    //     g_iq_4___u_iq__grant_fp_f1 g_iq_4___u_iq__grant_fpw g_iq_4___u_iq__grant_spec_mask
    //     g_iq_4___u_iq__grant_src1_byp g_iq_4___u_iq__grant_src2_byp g_iq_4___u_iq__grant_uop
    //     g_iq_4___u_iq__grant_wb_cls1h g_iq_5___u_iq__cand_valid g_iq_5___u_iq__grant_fp_cls1h
    //     g_iq_5___u_iq__grant_fp_f1 g_iq_5___u_iq__grant_fpw g_iq_5___u_iq__grant_spec_mask
    //     g_iq_5___u_iq__grant_src1_byp g_iq_5___u_iq__grant_src2_byp g_iq_5___u_iq__grant_uop
    //     g_iq_5___u_iq__grant_wb_cls1h prf_awake_wake_preg prf_awake_wake_valid u_wake_src__fast_cancel_raw
    //     u_wake_src__fast_cancel_valid u_wake_src__fp_raw_valid u_wake_src__slow_exu_preg
    //     u_wake_src__slow_exu_valid
    dispatch<0>(in, out.g_iq_0___u_iq__enq, out.g_iq_0___u_iq__enq_valid);
    dispatch<1>(in, out.g_iq_1___u_iq__enq, out.g_iq_1___u_iq__enq_valid);
    dispatch<2>(in, out.g_iq_2___u_iq__enq, out.g_iq_2___u_iq__enq_valid);
    dispatch<3>(in, out.g_iq_3___u_iq__enq, out.g_iq_3___u_iq__enq_valid);
    dispatch<4>(in, out.g_iq_4___u_iq__enq, out.g_iq_4___u_iq__enq_valid);
    dispatch<5>(in, out.g_iq_5___u_iq__enq, out.g_iq_5___u_iq__enq_valid);

    out.g_iq_0___u_iq__slow_exu_valid = out.g_iq_1___u_iq__slow_exu_valid =
        out.g_iq_2___u_iq__slow_exu_valid = out.g_iq_3___u_iq__slow_exu_valid =
        out.g_iq_4___u_iq__slow_exu_valid = out.g_iq_5___u_iq__slow_exu_valid = in.u_wake_src__slow_exu_valid & 15;
    out.g_iq_0___u_iq__slow_exu_preg = out.g_iq_1___u_iq__slow_exu_preg =
        out.g_iq_2___u_iq__slow_exu_preg = out.g_iq_3___u_iq__slow_exu_preg =
        out.g_iq_4___u_iq__slow_exu_preg = out.g_iq_5___u_iq__slow_exu_preg = in.u_wake_src__slow_exu_preg >> 16;

    t.fpNextLow = t.fpLow;
    t.fpNextHigh = t.fpHigh;
    uint32_t prior = 0, priorTwo = 0;
    out.g_iq_5___u_iq__gate_ok = gateFp(t, 0, in.g_iq_5___u_iq__cand_valid & in.g_iq_5___u_iq__grant_fpw & 3,
                                       in.g_iq_5___u_iq__grant_fp_f1, in.g_iq_5___u_iq__grant_fp_cls1h, prior, priorTwo);
    out.g_iq_4___u_iq__gate_ok = gateFp(t, 2, in.g_iq_4___u_iq__cand_valid & in.g_iq_4___u_iq__grant_fpw,
                                       in.g_iq_4___u_iq__grant_fp_f1, in.g_iq_4___u_iq__grant_fp_cls1h, prior, priorTwo);

    t.fpNextLow >>= 1;
    t.fpNextHigh >>= 1;

    for (unsigned v = in.u_wake_src__fp_raw_valid; v; v &= v - 1)
      markWake(t, isu_glue_v::u_wake_src__fp_raw_preg(in.u_wake_src__fp_raw_preg, __builtin_ctz(v)));
    // <<< END OF YOUR PHASE 1 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_2(const In_2& in, const Q& q, Tmp& t, Out_2& out) {
    // >>> YOUR PHASE 2 OUTPUTS: write exactly these 1 outputs:
    //   g_iq_0___u_iq__cls_free
    //   inputs that become readable at this phase (4):
    //     exe2iss_div_wake_valid exe2iss_div_wb_in2 g_iq_4___u_iq__grant_valid g_iq_5___u_iq__grant_valid
    unsigned divFree = kClassMask;
    if (in.exe2iss_div_wb_in2) divFree &= ~1u;
    if (t.divBusy) divFree &= ~(3u << 2);
    out.g_iq_0___u_iq__cls_free = (uint64_t{wbFree<0>(t.wbBusy0)} << (2 * isu_glue_v::WB_NCLS)) |
                                  (divFree << isu_glue_v::WB_NCLS) | kClassMask;
    // <<< END OF YOUR PHASE 2 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_3(const In_3& in, const Q& q, Tmp& t, Out_3& out) {
    // >>> YOUR PHASE 3 OUTPUTS: write exactly these 21 outputs:
    //   g_iq_0___u_iq__lsu_l1_wake_preg g_iq_0___u_iq__lsu_l1_wake_valid g_iq_1___u_iq__lsu_l1_wake_preg
    //   g_iq_1___u_iq__lsu_l1_wake_valid g_iq_2___u_iq__lsu_l1_wake_preg g_iq_2___u_iq__lsu_l1_wake_valid
    //   g_iq_3___u_iq__lsu_l1_wake_preg g_iq_3___u_iq__lsu_l1_wake_valid g_iq_4___u_iq__lsu_l1_wake_preg
    //   g_iq_4___u_iq__lsu_l1_wake_valid g_iq_5___u_iq__lsu_l1_wake_preg g_iq_5___u_iq__lsu_l1_wake_valid
    //   iss2prf_spec_mask iss2prf_src1_byp iss2prf_src2_byp iss2prf_uop iss2prf_valid u_wake_src__cand_valid
    //   u_wake_src__grant_spec_mask u_wake_src__grant_uop u_wake_src__grant_valid
    //   inputs that become readable at this phase (9):
    //     g_iq_0___u_iq__cand_valid g_iq_0___u_iq__grant_spec_mask g_iq_0___u_iq__grant_src1_byp
    //     g_iq_0___u_iq__grant_src2_byp g_iq_0___u_iq__grant_uop g_iq_0___u_iq__grant_valid
    //     g_iq_0___u_iq__grant_wb_cls1h lsu2iss_wake_preg lsu2iss_wake_valid
    using namespace isu_glue_v;
    const uint64_t l1Pregs = in.lsu2iss_wake_preg >> ((LSU_W_N - LSU_LDU_COUNT) * PRF_IDX_WIDTH);
    const unsigned l1Valid = in.lsu2iss_wake_valid & ((1 << LSU_LDU_COUNT) - 1);
    out.g_iq_0___u_iq__lsu_l1_wake_preg = out.g_iq_1___u_iq__lsu_l1_wake_preg =
        out.g_iq_2___u_iq__lsu_l1_wake_preg = out.g_iq_3___u_iq__lsu_l1_wake_preg =
        out.g_iq_4___u_iq__lsu_l1_wake_preg = out.g_iq_5___u_iq__lsu_l1_wake_preg = l1Pregs;
    out.g_iq_0___u_iq__lsu_l1_wake_valid = out.g_iq_1___u_iq__lsu_l1_wake_valid =
        out.g_iq_2___u_iq__lsu_l1_wake_valid = out.g_iq_3___u_iq__lsu_l1_wake_valid =
        out.g_iq_4___u_iq__lsu_l1_wake_valid = out.g_iq_5___u_iq__lsu_l1_wake_valid = l1Valid;
    for (unsigned v = in.lsu2iss_wake_valid; v; v &= v - 1)
      markWake(t, lsu2iss_wake_preg(in.lsu2iss_wake_preg, __builtin_ctz(v)));

    out.iss2prf_valid = out.u_wake_src__cand_valid = 0;
    out.iss2prf_spec_mask = out.iss2prf_src1_byp = out.iss2prf_src2_byp = 0;
    out.iss2prf_uop = out.u_wake_src__grant_uop = {};

    // Integer queues are interleaved across physical ports; the other queues are contiguous.
    auto int0 = [&]<unsigned Port, unsigned Lane>() {
      routeIntGrant<Port, Lane>(out, in.g_iq_0___u_iq__grant_uop, in.g_iq_0___u_iq__grant_src1_byp,
                               in.g_iq_0___u_iq__grant_src2_byp, in.g_iq_0___u_iq__grant_spec_mask,
                               in.g_iq_0___u_iq__grant_valid, in.g_iq_0___u_iq__cand_valid);
    };
    auto int1 = [&]<unsigned Port, unsigned Lane>() {
      routeIntGrant<Port, Lane>(out, in.g_iq_5___u_iq__grant_uop, in.g_iq_5___u_iq__grant_src1_byp,
                               in.g_iq_5___u_iq__grant_src2_byp, in.g_iq_5___u_iq__grant_spec_mask,
                               in.g_iq_5___u_iq__grant_valid, in.g_iq_5___u_iq__cand_valid);
    };
    int0.template operator()<0, 0>();
    int0.template operator()<1, 1>();
    int0.template operator()<4, 2>();
    int1.template operator()<2, 0>();
    int1.template operator()<3, 1>();
    int1.template operator()<5, 2>();
    routeGrants<6, 5>(out, in.g_iq_1___u_iq__grant_uop, in.g_iq_1___u_iq__grant_src1_byp,
                      in.g_iq_1___u_iq__grant_src2_byp, in.g_iq_1___u_iq__grant_spec_mask,
                      in.g_iq_1___u_iq__grant_valid, in.g_iq_1___u_iq__cand_valid);
    routeGrants<11, 3>(out, in.g_iq_2___u_iq__grant_uop, in.g_iq_2___u_iq__grant_src1_byp,
                       in.g_iq_2___u_iq__grant_src2_byp, in.g_iq_2___u_iq__grant_spec_mask,
                       in.g_iq_2___u_iq__grant_valid, in.g_iq_2___u_iq__cand_valid);
    routeGrants<14, 2>(out, in.g_iq_3___u_iq__grant_uop, in.g_iq_3___u_iq__grant_src1_byp,
                       in.g_iq_3___u_iq__grant_src2_byp, in.g_iq_3___u_iq__grant_spec_mask,
                       in.g_iq_3___u_iq__grant_valid, in.g_iq_3___u_iq__cand_valid);
    routeGrants<16, 3>(out, in.g_iq_4___u_iq__grant_uop, in.g_iq_4___u_iq__grant_src1_byp,
                       in.g_iq_4___u_iq__grant_src2_byp, in.g_iq_4___u_iq__grant_spec_mask,
                       in.g_iq_4___u_iq__grant_valid, in.g_iq_4___u_iq__cand_valid);
    out.u_wake_src__grant_valid = out.iss2prf_valid;
    out.u_wake_src__grant_spec_mask = out.iss2prf_spec_mask;
    // <<< END OF YOUR PHASE 3 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_4(const In_4& in, const Q& q, Tmp& t, Out_4& out) {
    // >>> YOUR PHASE 4 OUTPUTS: write exactly these 24 outputs:
    //   g_iq_0___u_iq__fast_preg g_iq_0___u_iq__fast_valid g_iq_0___u_iq__woken_slow_fp
    //   g_iq_0___u_iq__woken_slow_int g_iq_1___u_iq__fast_preg g_iq_1___u_iq__fast_valid
    //   g_iq_1___u_iq__woken_slow_fp g_iq_1___u_iq__woken_slow_int g_iq_2___u_iq__fast_preg
    //   g_iq_2___u_iq__fast_valid g_iq_2___u_iq__woken_slow_fp g_iq_2___u_iq__woken_slow_int
    //   g_iq_3___u_iq__fast_preg g_iq_3___u_iq__fast_valid g_iq_3___u_iq__woken_slow_fp
    //   g_iq_3___u_iq__woken_slow_int g_iq_4___u_iq__fast_preg g_iq_4___u_iq__fast_valid
    //   g_iq_4___u_iq__woken_slow_fp g_iq_4___u_iq__woken_slow_int g_iq_5___u_iq__fast_preg
    //   g_iq_5___u_iq__fast_valid g_iq_5___u_iq__woken_slow_fp g_iq_5___u_iq__woken_slow_int
    //   inputs that become readable at this phase (2):
    //     u_wake_src__wake_preg u_wake_src__wake_valid
    using namespace isu_glue_v;
    constexpr unsigned slowMask = (1 << (MUL_UNITS + DIV_UNITS + LSU_LOAD_WB_WIDTH)) - 1;
    const unsigned valid = in.u_wake_src__wake_valid;
    for (unsigned v = valid & slowMask; v; v &= v - 1) {
      const unsigned port = __builtin_ctz(v);
      markWake(t, u_wake_src__wake_preg(in.u_wake_src__wake_preg, port), port < LSU_LOAD_WB_WIDTH);
    }
    constexpr unsigned fastMask = (1 << FAST_UNITS) - 1;
    const unsigned fastValid = (valid >> FAST_WAKE_BASE) & fastMask;
    uint64_t fastPregs = 0;
    for (unsigned p = 0; p < FAST_UNITS; ++p) {
      const unsigned preg = u_wake_src__wake_preg(in.u_wake_src__wake_preg, FAST_WAKE_BASE + p);
      fastPregs = (fastPregs << INT_W) | (preg & ((1 << INT_W) - 1));
    }
    out.g_iq_0___u_iq__fast_valid = out.g_iq_1___u_iq__fast_valid = out.g_iq_2___u_iq__fast_valid =
        out.g_iq_3___u_iq__fast_valid = out.g_iq_4___u_iq__fast_valid = out.g_iq_5___u_iq__fast_valid = fastValid;
    out.g_iq_0___u_iq__fast_preg = out.g_iq_1___u_iq__fast_preg = out.g_iq_2___u_iq__fast_preg =
        out.g_iq_3___u_iq__fast_preg = out.g_iq_4___u_iq__fast_preg = out.g_iq_5___u_iq__fast_preg = fastPregs;
    out.g_iq_0___u_iq__woken_slow_int = out.g_iq_1___u_iq__woken_slow_int =
        out.g_iq_2___u_iq__woken_slow_int = out.g_iq_3___u_iq__woken_slow_int =
        out.g_iq_4___u_iq__woken_slow_int = out.g_iq_5___u_iq__woken_slow_int = t.wokenInt;
    out.g_iq_0___u_iq__woken_slow_fp = out.g_iq_1___u_iq__woken_slow_fp =
        out.g_iq_2___u_iq__woken_slow_fp = out.g_iq_3___u_iq__woken_slow_fp =
        out.g_iq_4___u_iq__woken_slow_fp = out.g_iq_5___u_iq__woken_slow_fp = t.wokenFp;
    // <<< END OF YOUR PHASE 4 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_next(const In& in, const Q& q, const Tmp& t, D& d) {
    // >>> YOUR NEXT STATE: d == q on entry; write only the registers that change (arrays: d.a.at(i) = v); read q, not d
    using namespace isu_glue_v;
    if (!in.rst_n || in.rob_bcast_flush) {
      clearWb<0>(d, q);
      clearWb<2>(d, q);
      clearWb<3>(d, q);
      clearWb<16>(d, q);
      clearWb<17>(d, q);
      clearWb<18>(d, q);
      d.fpLow = d.fpHigh = d.fpSpecValid = 0;
      d.div = {};
      d.fdiv = {};
      return;
    }

    updateWb<0, 0>(d, q, t.wbBusy0, in.g_iq_0___u_iq__grant_valid,
                   in.g_iq_0___u_iq__grant_wb_cls1h, in.g_iq_0___u_iq__grant_spec_mask);
    updateWb<2, 0>(d, q, t.wbBusy2, in.g_iq_5___u_iq__grant_valid,
                   in.g_iq_5___u_iq__grant_wb_cls1h, in.g_iq_5___u_iq__grant_spec_mask);
    updateWb<3, 1>(d, q, t.wbBusy3, in.g_iq_5___u_iq__grant_valid,
                   in.g_iq_5___u_iq__grant_wb_cls1h, in.g_iq_5___u_iq__grant_spec_mask);
    updateWb<16, 0>(d, q, t.wbBusy16, in.g_iq_4___u_iq__grant_valid,
                    in.g_iq_4___u_iq__grant_wb_cls1h, in.g_iq_4___u_iq__grant_spec_mask);
    updateWb<17, 1>(d, q, t.wbBusy17, in.g_iq_4___u_iq__grant_valid,
                    in.g_iq_4___u_iq__grant_wb_cls1h, in.g_iq_4___u_iq__grant_spec_mask);
    updateWb<18, 2>(d, q, t.wbBusy18, in.g_iq_4___u_iq__grant_valid,
                    in.g_iq_4___u_iq__grant_wb_cls1h, in.g_iq_4___u_iq__grant_spec_mask);

    d.fpLow = t.fpNextLow;
    d.fpHigh = t.fpNextHigh;
    d.fpSpecValid = 0;
    for (unsigned p = t.fpAccepted; p; p &= p - 1) {
      const unsigned rank = __builtin_ctz(p);
      const uint8_t mask = rank < 2 ? (in.g_iq_5___u_iq__grant_spec_mask >> ((2 - rank) * LSU_LDU_COUNT)) & 15
                                   : (in.g_iq_4___u_iq__grant_spec_mask >> ((4 - rank) * LSU_LDU_COUNT)) & 15;
      const unsigned slots = t.fpRequestSlots[rank] >> 1;
      if (!mask || !slots) continue;
      d.fpSpec.at(rank) = {slots, mask};
      d.fpSpecValid |= 1 << rank;
    }

    const isu_uop_t divUop{pv_words(in.g_iq_0___u_iq__grant_uop), kGrantBits};
    const isu_uop_t fdivUop{pv_words(in.g_iq_4___u_iq__grant_uop), 0};
    if ((in.g_iq_0___u_iq__grant_valid & 2) && divUop.op() == uop_op_e::UOP_DIV) {
      startIterative(d.div, 1, (in.g_iq_0___u_iq__grant_spec_mask >> LSU_LDU_COUNT) & 15, divUop);
    } else if (q.div.remaining) {
      if (!t.divBusy || in.exe2iss_div_wb_in2 || branchKills(in, t, q.div)) d.div = {};
      else d.div.cancelMask = 0;
    }
    if ((in.g_iq_4___u_iq__grant_valid & 4) && fdivUop.op() == uop_op_e::UOP_FDIV) {
      const unsigned func7 = fdivUop.func7();
      const unsigned cls = 4 + 2 * ((func7 >> 2) == 0x0b) + (func7 & 1);
      startIterative(d.fdiv, kClassOffset[cls] - 1, in.g_iq_4___u_iq__grant_spec_mask & 15, fdivUop);
    } else if (q.fdiv.remaining) {
      if (!t.fdivBusy || q.fdiv.remaining <= 1 || branchKills(in, t, q.fdiv)) d.fdiv = {};
      else {
        d.fdiv.remaining = q.fdiv.remaining - 1;
        d.fdiv.cancelMask = 0;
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
    ph_2(in, q, t, out);
    ph_3(in, q, t, out);
    ph_4(in, q, t, out);
    { llmcpp::DArrSync s_; d = q; }
    ph_next(in, q, t, d);
  }
  void seq() { llmcpp::DArrSync s_; q = d; }
  // >>> OPTIONAL care rule: payload outputs compared only while their valid is set (never valids/readies/control)
  // static void care(const Out& ref, Care& c) { if (!ref.x_valid) c.x_bits_y = false; }
  // <<< END OF OPTIONAL care rule
};
static_assert(std::is_same_v<isu_glue::In, isu_glue_In> && std::is_same_v<isu_glue::Out, isu_glue_Out> && isu_glue::kFrameV3, "isu_glue: the generated frame was changed");
