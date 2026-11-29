// ren model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module ren, cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/ren_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/ren_ports.h"
#include "gen/ren_views.h"   // named views of the packed ports (tools/port_views.py)
struct ren {
  using In = ren_In; using Out = ren_Out; using Care = ren_Care; using Out_S = ren_Out_S;
  using In_0 = ren_In_0; using Out_0 = ren_Out_0;
  static constexpr bool kFrameV3 = true;
  struct Q {
      // >>> YOUR REGISTERS: small registers as plain fields (default 0); every array as llmcpp::DArr<Elem, N> (read q.a[i], write d.a.at(i) = v)
    static constexpr int Lanes = ren_v::DECODE_WIDTH;
    static constexpr int RobSize = ren_v::ROB_NUM;
    static constexpr int Checkpoints = ren_v::REN_CKPT_NUM;
    static constexpr int IntRegs = ren_v::RAT_NUM, FpRegs = ren_v::FP_ARF_NUM;
    static constexpr int IntTags = ren_v::PRF_NUM, FpTags = ren_v::FPRF_NUM;

    struct LogEntry {
      uint16_t dest{}, old{};
      uint8_t areg{};
      bool writes{}, fp{}, eliminated{};
      bool operator==(const LogEntry&) const = default;
    };
    template<int Regs, int Tags> struct Domain {
      struct Snapshot {
        llmcpp::BV<Regs * 8> rat{};
        uint8_t head{};
      };
      llmcpp::DArr<uint8_t, Regs> spec, arch;
      llmcpp::DArr<uint8_t, Tags> free;
      llmcpp::DArr<Snapshot, Checkpoints> ckpt;
      Snapshot pending;
      uint8_t head{}, tail{}, committedHead{};
    };
    Domain<IntRegs, IntTags> integer;
    Domain<FpRegs, FpTags> floating;
    llmcpp::DArr<uint8_t, IntTags> archRefs;
    uint64_t returnedTags{}; // eight local integer tags, indexed by retiring lane
    uint8_t returnMask{};

    enum Stage { Decode, Rename };
    llmcpp::DArr<llmcpp::BV<1400>, 2> pipePayload;
    uint8_t decodeValid{}, renameValid{};
    bool renameLoaded{}; // INT RAT read decodes are cleared until the first transfer

    // Derived payload cache for an empty S2, invalidated by stage/RAT changes.
    llmcpp::DArr<llmcpp::BV<1600>, 1> idlePayload;
    bool idleCached{};

    llmcpp::DArr<LogEntry, RobSize> log;
    llmcpp::DArr<LogEntry, Lanes> readWindow;
    llmcpp::u128 commitTags{};
    uint8_t readBase{};
    bool windowStale{}; // log write overlapped this edge's read-before-write window
    uint16_t logUsed{}, walkRemaining{};
    uint8_t robHead{}, robTail{}, walkPtr{};
    bool walking{};
    llmcpp::DArr<uint8_t, Checkpoints> checkpointRob;
    uint8_t checkpointHead{}, checkpointTail{}, checkpointCount{}, checkpointValid{};
    bool checkpointPending{};
    uint8_t pendingSlot{};
      // <<< END OF YOUR REGISTERS
  };
  using D = Q;
  struct Tmp {
      // >>> YOUR PER-CYCLE VALUES: reset every cycle before ph_state; written by a phase, read by later phases / ph_next
    Q::LogEntry renamed[Q::Lanes]{};
    unsigned intRequests{}, fpRequests{}, branches{}, dispatchValid{}, fire{};
    bool advance{}, accept{}, kill{};
    const llmcpp::BV<1600>* idlePayload{}; // newly formatted idle output, valid through ph_next
      // <<< END OF YOUR PER-CYCLE VALUES
  };
    // >>> YOUR HELPERS: static functions shared by the phases
    static constexpr int Lanes = Q::Lanes;
    static constexpr int RobMask = Q::RobSize - 1;
    static constexpr int CheckpointMask = Q::Checkpoints - 1;
    static constexpr int FpBase = ren_v::FP_TAG_BASE;
    static int count(unsigned mask) { return __builtin_popcount(mask); }
    static unsigned through(int lane) { return (2u << lane) - 1; }

    // Unroll packed-port lane offsets so the compiler can fold the bit shifts.
    template<int I = 0, class Fn>
    static inline __attribute__((always_inline)) void for_lanes(const Fn& fn) {
      fn.template operator()<I>();
      if constexpr (I + 1 < Lanes) for_lanes<I + 1>(fn);
    }

    // The INT and FP rings share the same rules, except for modulus and tag base.
    template<int Tags> static int wrap(int pos) {
      if constexpr (Tags == Q::IntTags) return pos & (Tags - 1);
      else return pos >= Tags ? pos - Tags : pos;
    }
    template<int Regs, int Tags> static int available(const Q::Domain<Regs, Tags>& domain) {
      return wrap<Tags>(domain.tail + Tags - domain.head);
    }
    static bool move_shape(const ren_v::ren_inst_t& uop) {
      return uop.inst_type() == ren_v::inst_type_e::INST_ADD && uop.src2_is_imm() &&
             !uop.is_word() && !uop.func3() && !uop.imm() && uop.src1_en() &&
             !uop.src1_is_pc() && uop.src1_areg() && uop.dest_en() && uop.dest_areg();
    }
    // The output preserves the input's common fields, dropping src2_areg and
    // replacing src3_areg with a tag. Copy contiguous fields as groups.
    static inline __attribute__((always_inline)) void pack_uop(llmcpp::BV<1600>& port, int lane, const ren_v::ren_inst_t& uop,
                         unsigned dest, unsigned src1, unsigned src2, unsigned src3, bool elim) {
      const auto out = ren_v::ren2dis_uop_w(port, lane);
      ren_v::pv_put(out.w, out.o + 124, 12, ren_v::pv_get(uop.w, uop.o + 99, 12)); // dest/src1 areg
      out.diag_val(uop.diag_val());
      ren_v::pv_put(out.w, out.o + 44, 64, ren_v::pv_get(uop.w, uop.o + 13, 64)); // enables through faults
      ren_v::pv_put(out.w, out.o + 108, 16, ren_v::pv_get(uop.w, uop.o + 77, 16)); // FTQ and type
      ren_v::pv_put(out.w, out.o + 3, 41, (uint64_t{dest} << 32) | (src1 << 23) |
                    (src2 << 14) | (unsigned{elim} << 13) |
                    (ren_v::pv_get(uop.w, uop.o + 9, 4) << 9) | src3);
      out.fp_cls(uop.fp_cls());
    }

    template<int Regs, int Tags>
    static void reset_domain(Q::Domain<Regs, Tags>& d) {
      d.head = d.committedHead = 0;
      d.tail = Tags - Regs;
      for (int i = 0; i < Regs; ++i) d.arch.at(i) = d.spec.at(i) = i;
      for (int i = 0; i < Tags; ++i) d.free.at(i) = i < Tags - Regs ? i + Regs : 0;
      for (int i = 0; i < Q::Checkpoints; ++i) d.ckpt.at(i) = {};
    }

    // Fold integer architectural references in retirement order. Use an
    // unwrapped count for the zero test, then store the RTL's six-bit count.
    static void retire_integer(const Q& q, unsigned retire, D& d) {
      d.returnMask = 0;
      if (!retire) return;
      uint64_t touched[Q::IntTags / 64]{};
      int refs[Q::IntTags];
      const auto ref = [&](unsigned tag) -> int& {
        const uint64_t bit = 1ull << (tag & 63);
        auto& word = touched[tag >> 6];
        if (!(word & bit)) {
          word |= bit;
          refs[tag] = q.archRefs[tag];
        }
        return refs[tag];
      };
      uint64_t returned = 0;
      for (unsigned p = retire; p; p &= p - 1) {
        const int lane = __builtin_ctz(p);
        const auto& e = q.readWindow[lane];
        ++ref(e.dest);
        if (--ref(e.old) == 0) {
          d.returnMask |= 1u << lane;
          returned |= uint64_t{e.old} << (8 * lane);
        }
      }
      if (d.returnMask) d.returnedTags = returned;
      for (int w = 0; w < Q::IntTags / 64; ++w) {
        for (uint64_t p = touched[w]; p; p &= p - 1) {
          const int tag = w * 64 + __builtin_ctzll(p);
          d.archRefs.at(tag) = refs[tag] & 63;
        }
      }
    }

    struct Recovery {
      int slot = -1, kept{}, ptr{}, remaining{};
    };
    static Recovery redirect(const Q& q, int target) {
      const int age = (target - q.robHead) & RobMask;
      Recovery r{-1, 0, q.robHead, age + 1};
      // Look back from the youngest checkpoint; age is relative to ROB head.
      for (int i = q.checkpointCount - 1; i >= 0; --i) {
        const int slot = (q.checkpointHead + i) & CheckpointMask;
        if (!(q.checkpointValid & (1u << slot))) continue;
        const int index = q.checkpointRob[slot];
        const int ckAge = (index - q.robHead) & RobMask;
        if (ckAge <= age) return {slot, i + 1, (index + 1) & RobMask, age - ckAge};
      }
      return r;
    }

    template<int Regs, int Tags>
    static void advance_domain(const Q::Domain<Regs, Tags>& q, Q::Domain<Regs, Tags>& d,
                               const Q& state, const Tmp& t, unsigned retire, int commitAlloc,
                               int walkStep, int checkpointLane, const Recovery& recovery,
                               bool flush, bool mispred) {
      constexpr bool fp = Tags == Q::FpTags;
      constexpr unsigned localMask = fp ? (1u << ren_v::FP_PTR_W) - 1 : Tags - 1;
      if (state.checkpointPending) d.ckpt.at(state.pendingSlot) = q.pending;
      d.committedHead = wrap<Tags>(q.committedHead + commitAlloc);
      int tail = q.tail;
      for (unsigned p = fp ? retire : state.returnMask; p; p &= p - 1) {
        const int lane = __builtin_ctz(p);
        const unsigned tag = fp ? state.readWindow[lane].old : state.returnedTags >> (8 * lane);
        d.free.at(tail) = tag & localMask;
        tail = wrap<Tags>(tail + 1);
      }
      d.tail = tail;

      // Commit writes precede an architectural restore, even on a flush.
      const bool restoreArch = flush || (mispred && recovery.slot < 0);
      if (restoreArch) {
        for (int a = 0; a < Regs; ++a) d.spec.at(a) = q.arch[a];
      }
      for (unsigned p = retire; p; p &= p - 1) {
        const auto& e = state.readWindow[__builtin_ctz(p)];
        if (e.areg >= Regs) continue;
        d.arch.at(e.areg) = e.dest & localMask;
        if (restoreArch) d.spec.at(e.areg) = e.dest & localMask;
      }
      if (restoreArch) {
        d.head = wrap<Tags>(q.committedHead + commitAlloc);
        return;
      }
      if (mispred) {
        const auto& saved = q.ckpt[recovery.slot];
        for (int a = 0; a < Regs; ++a) d.spec.at(a) = ren_v::pv_get(saved.rat.w, a * 8, 8);
        d.head = saved.head;
        return;
      }

      // Snapshot the speculative map only through the checkpoint's branch.
      const unsigned requests = fp ? t.fpRequests : t.intRequests;
      if (checkpointLane >= 0) {
        for (int a = 0; a < Regs; ++a) ren_v::pv_put(d.pending.rat.w, a * 8, 8, q.spec[a]);
        d.pending.head = wrap<Tags>(q.head + count(requests & through(checkpointLane)));
      }
      int allocated = 0;
      const unsigned update = state.walking ? (1u << walkStep) - 1 : t.fire;
      for (unsigned p = update; p; p &= p - 1) {
        const int lane = __builtin_ctz(p);
        const auto& e = state.walking ? state.readWindow[lane] : t.renamed[lane];
        if (!e.writes || e.fp != fp) continue;
        if (fp || !e.eliminated) ++allocated;
        if (e.areg >= Regs) continue;
        d.spec.at(e.areg) = e.dest & localMask;
        if (lane <= checkpointLane) ren_v::pv_put(d.pending.rat.w, e.areg * 8, 8, e.dest & localMask);
      }
      d.head = wrap<Tags>(q.head + allocated);
    }
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 4 outputs:
    //   ren2dis_uop ren2dis_valid ren2rob_walking ren_commit_dest_preg
    out.ren2rob_walking = q.walking;
    out.ren_commit_dest_preg = q.commitTags;
    if (!q.renameValid) {
      out.ren2dis_valid = 0;
      if (q.idleCached) {
        out.ren2dis_uop = q.idlePayload[0];
        return;
      }
      out.ren2dis_uop = {};
      for_lanes([&]<int i>() {
        const auto uop = ren_v::dec2ren_uop(q.pipePayload[Q::Rename], i);
        const auto lookup = [&](unsigned a, bool fp) -> unsigned {
          if (fp) return a < Q::FpRegs ? FpBase + q.floating.spec[a] : 0;
          return q.renameLoaded && a < Q::IntRegs ? q.integer.spec[a] : 0;
        };
        pack_uop(out.ren2dis_uop, i, uop, 0, lookup(uop.src1_areg(), uop.src1_fp()),
                 lookup(uop.src2_areg(), uop.src2_fp()), lookup(uop.src3_areg(), true), false);
      });
      t.idlePayload = &out.ren2dis_uop;
      return;
    }

    // Each map records the latest older writer in this bundle. The masks
    // distinguish a missing writer from a writer whose tag happens to be zero.
    uint8_t intWriter[64], fpWriter[64];
    uint64_t intWritten = 0, fpWritten = 0;
    uint16_t intAlloc[Lanes];
    int intRank = 0, fpRank = 0, logRank = 0;
    const int intFree = available(q.integer), fpFree = available(q.floating);
    const int logFree = (Q::RobSize - q.logUsed) & (2 * Q::RobSize - 1);
    bool blocked = q.walking;
    out.ren2dis_uop = {};
    for_lanes([&]<int i>() {
      const auto uop = ren_v::dec2ren_uop(q.pipePayload[Q::Rename], i);
      const unsigned bit = 1u << i;
      const bool valid = q.renameValid & bit;
      const bool fp = uop.dest_fp();
      const bool writes = valid && uop.dest_en();
      const unsigned areg = uop.dest_areg(), a1 = uop.src1_areg(), a2 = uop.src2_areg();
      const int producer = (intWritten & (1ull << a1)) ? intWriter[a1] : -1;
      // An eliminated move can inherit a real allocation or a RAT mapping,
      // but not the tag of another eliminated move in this same group.
      const bool elim = valid && move_shape(uop) &&
                        (producer < 0 || !t.renamed[producer].eliminated);
      const auto intRat = [&](unsigned a) -> unsigned {
        return q.renameLoaded && a < Q::IntRegs ? q.integer.spec[a] : 0;
      };
      const auto intLookup = [&](unsigned a) -> unsigned {
        return (intWritten & (1ull << a)) ? t.renamed[intWriter[a]].dest : intRat(a);
      };
      const auto fpLookup = [&](unsigned a) -> unsigned {
        if (fpWritten & (1ull << a)) return t.renamed[fpWriter[a]].dest;
        return a < Q::FpRegs ? FpBase + q.floating.spec[a] : 0;
      };
      intAlloc[i] = 0;
      unsigned fpAlloc = 0;
      if (writes && fp) {
        t.fpRequests |= bit;
        if (fpRank < fpFree) fpAlloc = FpBase + q.floating.free[wrap<Q::FpTags>(q.floating.head + fpRank)];
        else blocked = true;
        ++fpRank;
      } else if (writes && !elim) {
        t.intRequests |= bit;
        if (intRank < intFree) intAlloc[i] = q.integer.free[wrap<Q::IntTags>(q.integer.head + intRank)];
        else blocked = true;
        ++intRank;
      }
      if (valid) {
        if (logRank >= logFree) blocked = true;
        ++logRank;
        if (!blocked) t.dispatchValid |= bit;
        if (uop.inst_type() == ren_v::inst_type_e::INST_BR || uop.inst_type() == ren_v::inst_type_e::INST_JALR)
          t.branches |= bit;
      }
      const unsigned intDest = elim ? (producer >= 0 ? intAlloc[producer] : intRat(a1)) : intAlloc[i];
      const unsigned dest = fp ? fpAlloc : intDest;
      const unsigned src1 = uop.src1_fp() ? fpLookup(a1) : intLookup(a1);
      const unsigned src2 = uop.src2_fp() ? fpLookup(a2) : intLookup(a2);
      const unsigned src3 = fpLookup(uop.src3_areg());
      auto& entry = t.renamed[i];
      entry.dest = dest;
      entry.old = fp ? fpLookup(areg) : intLookup(areg);
      entry.areg = areg;
      entry.writes = writes;
      entry.fp = fp;
      entry.eliminated = elim;
      pack_uop(out.ren2dis_uop, i, uop, dest, src1, src2, src3, elim);
      if (writes) {
        if (fp) {
          fpWriter[areg] = i;
          fpWritten |= 1ull << areg;
        } else {
          intWriter[areg] = i;
          intWritten |= 1ull << areg;
        }
      }
    });
    out.ren2dis_valid = t.dispatchValid;
    // <<< END OF YOUR STATE OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_0(const In_0& in, const Q& q, Tmp& t, Out_0& out) {
    // >>> YOUR PHASE 0 OUTPUTS: write exactly these 1 outputs:
    //   ren2dec_ready
    //   inputs that become readable at this phase (12):
    //     dec_bcast_mispred dec_bcast_redirect_rob_idx dis2ren_ready rob_bcast_flush rob_bcast_interrupt
    //     rob_commit_uop_illegal_inst rob_commit_uop_page_fault_inst rob_commit_uop_page_fault_load
    //     rob_commit_uop_page_fault_store rob_commit_uop_type rob_commit_valid rst_n
    t.kill = in.rob_bcast_flush || in.dec_bcast_mispred;
    t.fire = in.dis2ren_ready ? t.dispatchValid : 0;
    t.advance = t.fire == q.renameValid && !t.kill && !q.walking;
    t.accept = (!q.decodeValid || t.advance) && !t.kill;
    out.ren2dec_ready = t.accept;
    // <<< END OF YOUR PHASE 0 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_next(const In& in, const Q& q, const Tmp& t, D& d) {
    // >>> YOUR NEXT STATE: d == q on entry; write only the registers that change (arrays: d.a.at(i) = v); read q, not d
    const bool flush = in.rob_bcast_flush, mispred = in.dec_bcast_mispred;
    const int committed = count(in.rob_commit_valid);
    const int nextHead = (q.robHead + committed) & RobMask;
    const int walkStep = q.walkRemaining > Lanes ? Lanes : q.walkRemaining;
    const Recovery recovery = mispred && !flush ? redirect(q, in.dec_bcast_redirect_rob_idx) : Recovery{};
    int readBase = nextHead;
    if (flush) readBase = 0;
    else if (mispred) readBase = recovery.remaining ? recovery.ptr : q.robHead;
    else if (q.walking && q.walkRemaining > walkStep) readBase = (q.walkPtr + walkStep) & RobMask;

    // The log read is registered and read-before-write. Neither log port is reset.
    if (readBase != q.readBase || q.windowStale) {
      llmcpp::u128 commitTags = 0;
      for (int i = 0; i < Lanes; ++i) {
        const auto& entry = q.log[(readBase + i) & RobMask];
        if (!(entry == q.readWindow[i])) d.readWindow.at(i) = entry;
        commitTags = (commitTags << 9) | entry.dest;
      }
      d.commitTags = commitTags;
      d.readBase = readBase;
    }
    d.windowStale = false;
    int writePtr = q.robTail;
    for (unsigned p = t.fire; p; p &= p - 1) {
      const auto& src = t.renamed[__builtin_ctz(p)];
      auto& entry = d.log.at(writePtr);
      entry = src;
      const int tagBase = src.fp ? FpBase : 0;
      entry.dest = tagBase | (src.dest & (FpBase - 1));
      entry.old = tagBase | (src.old & (FpBase - 1));
      d.windowStale |= ((writePtr - readBase) & RobMask) < Lanes;
      writePtr = (writePtr + 1) & RobMask;
    }

    const bool changeS2 = t.advance && !(q.pipePayload[Q::Decode] == q.pipePayload[Q::Rename]);
    if (q.renameValid || q.walking || t.kill || !in.rst_n ||
        (t.advance && (q.decodeValid || !q.renameLoaded || changeS2))) {
      d.idleCached = false;
    } else if (t.idlePayload) {
      d.idlePayload.at(0) = *t.idlePayload;
      d.idleCached = true;
    }

    if (!in.rst_n) {
      reset_domain(d.integer);
      reset_domain(d.floating);
      for (int p = 0; p < Q::IntTags; ++p) d.archRefs.at(p) = p < Q::IntRegs;
      d.returnMask = 0;
      d.pipePayload.at(Q::Decode) = {};
      d.pipePayload.at(Q::Rename) = {};
      d.decodeValid = d.renameValid = 0;
      d.renameLoaded = false;
    } else {
      if (t.accept && !(q.pipePayload[Q::Decode] == in.dec2ren_uop)) d.pipePayload.at(Q::Decode) = in.dec2ren_uop;
      if (t.advance) {
        if (changeS2) d.pipePayload.at(Q::Rename) = q.pipePayload[Q::Decode];
        d.renameLoaded = true;
      }
      d.decodeValid = t.kill ? 0 : t.accept ? in.dec2ren_valid : t.advance ? 0 : q.decodeValid;
      d.renameValid = t.kill ? 0 : t.advance ? q.decodeValid : q.renameValid & ~t.fire;
    }

    int checkpointLane = -1;
    d.checkpointPending = false;
    if (!in.rst_n || flush) {
      d.robHead = d.robTail = d.walkPtr = 0;
      d.logUsed = d.walkRemaining = 0;
      d.walking = false;
      d.checkpointHead = d.checkpointTail = d.checkpointCount = d.checkpointValid = 0;
      for (int s = 0; s < Q::Checkpoints; ++s) d.checkpointRob.at(s) = 0;
    } else if (mispred) {
      d.robTail = (in.dec_bcast_redirect_rob_idx + 1) & RobMask;
      d.logUsed = ((in.dec_bcast_redirect_rob_idx - q.robHead) & RobMask) + 1;
      d.walkPtr = recovery.ptr;
      d.walkRemaining = recovery.remaining;
      d.walking = recovery.remaining != 0;
      d.checkpointCount = recovery.kept;
      d.checkpointHead = recovery.kept ? q.checkpointHead : 0;
      d.checkpointTail = (d.checkpointHead + recovery.kept) & CheckpointMask;
      d.checkpointValid = 0;
      for (int k = 0; k < recovery.kept; ++k)
        d.checkpointValid |= 1u << ((q.checkpointHead + k) & CheckpointMask);
    } else {
      if (committed) {
        int numRetired = 0;
        for (unsigned p = q.checkpointValid; p; p &= p - 1) {
          const int s = __builtin_ctz(p);
          if (((s - q.checkpointHead) & CheckpointMask) >= q.checkpointCount) continue;
          if (((q.checkpointRob[s] - q.robHead) & RobMask) < committed) {
            d.checkpointValid &= ~(1u << s);
            ++numRetired;
          }
        }
        d.checkpointHead = (q.checkpointHead + numRetired) & CheckpointMask;
        d.checkpointCount = q.checkpointCount - numRetired;
      }
      d.robHead = nextHead;
      d.robTail = writePtr;
      d.logUsed = (q.logUsed - committed + count(t.fire)) & (2 * Q::RobSize - 1);
      if (q.walking) {
        d.walkPtr = (q.walkPtr + walkStep) & RobMask;
        d.walkRemaining = q.walkRemaining - walkStep;
        d.walking = q.walkRemaining > walkStep;
      } else if ((t.branches & t.fire) && q.checkpointCount < Q::Checkpoints) {
        const int anchor = q.checkpointCount ? q.checkpointRob[(q.checkpointTail - 1) & CheckpointMask] : q.robHead;
        for (unsigned p = t.branches & t.fire; p; p &= p - 1) {
          const int lane = __builtin_ctz(p);
          const int index = (q.robTail + count(t.fire & (through(lane) >> 1))) & RobMask;
          if (((index - anchor) & RobMask) >= ren_v::REN_CKPT_INTERVAL) {
            checkpointLane = lane;
            const int slot = q.checkpointTail;
            d.checkpointRob.at(slot) = index;
            d.checkpointValid |= 1u << slot;
            d.checkpointTail = (slot + 1) & CheckpointMask;
            ++d.checkpointCount;
            d.checkpointPending = true;
            d.pendingSlot = slot;
            break;
          }
        }
      }
    }
    if (!in.rst_n) return;

    if (!committed && !q.returnMask && !q.checkpointPending && !t.kill && !q.walking && !t.fire) return;

    unsigned intRetire = 0, fpRetire = 0, intCommitAlloc = 0;
    const unsigned faults = in.rob_commit_uop_illegal_inst | in.rob_commit_uop_page_fault_inst |
                            in.rob_commit_uop_page_fault_load | in.rob_commit_uop_page_fault_store;
    for (unsigned p = in.rob_bcast_interrupt ? 0 : in.rob_commit_valid & ~faults; p; p &= p - 1) {
      const int i = __builtin_ctz(p);
      const auto& e = q.readWindow[i];
      if (!e.writes || ren_v::rob_commit_uop_type(in.rob_commit_uop_type, i) == ren_v::inst_type_e::INST_ECALL) continue;
      if (e.fp) fpRetire |= 1u << i;
      else {
        intRetire |= 1u << i;
        intCommitAlloc += !e.eliminated;
      }
    }
    retire_integer(q, intRetire, d);
    advance_domain(q.integer, d.integer, q, t, intRetire, intCommitAlloc, walkStep,
                   checkpointLane, recovery, flush, mispred);
    advance_domain(q.floating, d.floating, q, t, fpRetire, count(fpRetire), walkStep,
                   checkpointLane, recovery, flush, mispred);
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
static_assert(std::is_same_v<ren::In, ren_In> && std::is_same_v<ren::Out, ren_Out> && ren::kFrameV3, "ren: the generated frame was changed");
