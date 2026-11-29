// lp_core_glue model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module lp_core__glue (the module lp_core with its child units cut out; their ports are the child__port fields), cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/lp_core_glue_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/lp_core_glue_ports.h"
#include "gen/lp_core_glue_views.h"   // named views of the packed ports (tools/port_views.py)
struct lp_core_glue {
  using In = lp_core_glue_In; using Out = lp_core_glue_Out; using Care = lp_core_glue_Care; using Out_S = lp_core_glue_Out_S;
  using In_0 = lp_core_glue_In_0; using Out_0 = lp_core_glue_Out_0;
  using In_1 = lp_core_glue_In_1; using Out_1 = lp_core_glue_Out_1;
  using In_2 = lp_core_glue_In_2; using Out_2 = lp_core_glue_Out_2;
  using In_3 = lp_core_glue_In_3; using Out_3 = lp_core_glue_Out_3;
  static constexpr bool kFrameV3 = true;
  struct Q {
      // >>> YOUR REGISTERS: small registers as plain fields (default 0); every array as llmcpp::DArr<Elem, N> (read q.a[i], write d.a.at(i) = v)
    struct Load {
      uint64_t va{}, result{};
      uint32_t pa{}, pc{};
      uint16_t dest{};
      uint8_t rob{}, epoch{}, snap{}, f3{}, cause{}, blocker{}, wait{}, replay{}, mdp{}, state{};
      bool flag{}, paValid{}, mmio{}, pf{}, lr{}, second{}, waitStore{}, noSpecWake{}, spec{}, vio{};
    };
    struct Store {
      uint64_t va{}, data{};
      uint32_t pa{};
      uint16_t dest{};
      uint8_t rob{}, f3{}, replay{}, wait{}, leader{};
      bool flag{}, vaValid{}, paValid{}, dataValid{}, pf{}, mmio{}, sc{}, pass{}, suppress{}, follower{};
    };
    struct Direct {
      uint64_t data{};
      uint8_t idx{};
      bool hasData{};
    };
    struct AddressEvent {
      uint64_t data{};
      uint32_t pa{}, plus{}, minus{};
      uint16_t voff{};
      uint8_t idx{}, f3{};
      bool vaValid{}, paValid{}, dataValid{}, holdSC{}, suppress{};
    };
    llmcpp::DArr<Load, 64> loads;
    llmcpp::DArr<Store, 64> stores;
    // Packed mirror for the drain and forwarding cut ports (stale slots included).
    llmcpp::DArr<uint64_t, 201> storeWords;
    uint64_t live{}, pipe{}, wb3{}, wbp{}, mmwLoad{}, ready{}, parked{}, speculativeDone{};
    uint64_t storeUsed{}, addressKnown{}, suppressed{}, storeWbp{}, storeWbd{}, scStore{};
    uint64_t committed{}, issued{}, mmwStore{}, done{}, tlbRetry{}, buffered{};
    uint8_t head{}, count{}, committedCount{};
    bool headFlag{};
    bool uncValid{}, uncLoad{};
    uint8_t uncIdx{}, uncF3{};
    uint32_t uncAddr{};
    uint64_t uncData{};
    llmcpp::BV<256> bloom{};
    llmcpp::DArr<llmcpp::BV<148>, 4> l12;
    llmcpp::DArr<Direct, 4> l3;
    unsigned l3Valid{}, l3Spec{};
    llmcpp::DArr<llmcpp::BV<134>, 4> replayPayload;
    uint32_t replayIndices{};
    uint8_t replayValid{}, replayPtr{}, storeReplayPtr{}, storeReplayIdx{};
    bool storeReplayValid{};
    uint64_t replayHigh{}, storeReplayHigh{};
    llmcpp::DArr<uint8_t, 256> wakePredictor;
    unsigned cancelValid{};
    uint64_t cancelPreg{};
    uint64_t mdpTable{}, mdpTrain{};
    unsigned mdpTimer{};
    bool scReq{}, reservation{}, reservationSpec{}, reservationFlag{};
    uint8_t scIdx{}, reservationRob{};
    uint32_t reservationAddr{};
    llmcpp::DArr<AddressEvent, 3> addressEvents;
    llmcpp::DArr<llmcpp::u128, 3> dataEvents;
    uint64_t addressEventMask{}, dataEventMask{};
    unsigned addressEventLanes{};
      // <<< END OF YOUR REGISTERS
  };
  using D = Q;
  struct Tmp {
      // >>> YOUR PER-CYCLE VALUES: reset every cycle before ph_state; written by a phase, read by later phases / ph_next
    uint64_t alive{}, committedWindow{}, retire{}, storeWb{}, scGo{}, wb{}, wbDirect{};
    uint64_t killed{}, l2Ok{}, storeCommit{}, aliveFl{}, flushed{}, storeEligible{};
    unsigned retireCount{}, countFl{}, ccount{}, agAcc{}, saAcc{}, l1Wake{}, launch{};
    unsigned uncIdx{}, l2aWake{}, l2bWake{}, wbpCount{}, wbpSelectCount{}, scCandidate{};
    bool resp{}, uncBusy{}, newLoad{}, preStore{}, scFire{}, scCandidateValid{};
    int lrDirect{-1}, lrPending{-1};
    unsigned wbpIdx[2]{};
    uint8_t storeReplayType[64]{};
    uint64_t storeResponse{}, storeRspHit{};
      // <<< END OF YOUR PER-CYCLE VALUES
  };
    // >>> YOUR HELPERS: static functions shared by the phases
  using Load = Q::Load;
  using Store = Q::Store;
  using AddressEvent = Q::AddressEvent;
  static uint64_t bit(unsigned i) { return 1ull << i; }
  static bool has(uint64_t mask, unsigned i) { return (mask & bit(i)) != 0; }
  static uint64_t low(unsigned n) { return n >= 64 ? ~0ull : bit(n) - 1; }
  static unsigned first(uint64_t mask) { return mask ? __builtin_ctzll(mask) : 0; }
  static uint64_t rot(uint64_t mask, unsigned n) {
    return (mask << (n & 63)) | (mask >> ((64 - n) & 63));
  }
  static unsigned take(uint64_t& mask) {
    unsigned i = first(mask); mask &= mask - 1; return i;
  }
  static bool younger(unsigned a, bool af, unsigned b, bool bf) {
    return af == bf ? a > b : a < b;
  }
  static bool wrongPath(const In_0& in, unsigned rob, bool flag) {
    return in.rb_flush || (in.dec_mispred && younger(rob, flag, in.dec_rob_idx, in.dec_rob_flag));
  }
  template<class T> static uint64_t lane(const T& value, unsigned count, unsigned width, unsigned i) {
    return (value >> ((count - 1 - i) * width)) & low(width);
  }
  static unsigned min(unsigned a, unsigned b) { return a < b ? a : b; }
  static unsigned older(const Q& q, unsigned snap) {
    return min(q.count, (snap - (q.head + 64 * q.headFlag)) & 127);
  }
  static uint64_t extract(uint64_t raw, unsigned off, unsigned f3) {
    raw >>= 8 * (off & 7);
    unsigned width = 8u << (f3 & 3);
    if (width == 64) return raw;
    raw &= low(width);
    return !(f3 & 4) && has(raw, width - 1) ? raw | ~low(width) : raw;
  }
  static unsigned replayWait(unsigned replay) { return replay >= 2 ? 4 : 0; }

  static void patchStoreWord(D& d, unsigned offset, unsigned width, uint64_t value) {
    const unsigned shift = offset & 63;
    const uint64_t mask = low(width);
    auto& word = d.storeWords.at(offset >> 6);
    word = (word & ~(mask << shift)) | ((value & mask) << shift);
    if (width + shift > 64) {
      const unsigned rest = 64 - shift;
      auto& high = d.storeWords.at((offset >> 6) + 1);
      high = (high & ~(mask >> rest)) | ((value & mask) >> rest);
    }
  }
  static void publishStore(D& d, unsigned i, const Store& s) {
    using namespace lp_core_glue_v;
    llmcpp::BV<201> packed;
    const auto w = lp_stq_t_w{packed.w, 0};
    w.va_v(s.vaValid); w.pa_v(s.paValid); w.data_v(s.dataValid); w.pf(s.pf); w.mmio(s.mmio);
    w.lrsc(s.sc); w.sc_pass(s.pass); w.suppress(s.suppress); w.trp(has(d.tlbRetry, i));
    w.wbp(has(d.storeWbp, i)); w.wbd(has(d.storeWbd, i)); w.cmt(has(d.committed, i));
    w.iss(has(d.issued, i)); w.mmw(has(d.mmwStore, i)); w.done(has(d.done, i));
    w.vaddr(s.va); w.paddr(s.pa); w.data(s.data); w.func3(s.f3); w.dest_preg(s.dest);
    w.rob_idx(s.rob); w.rob_flag(s.flag); w.rtype(s.replay); w.rwait(s.wait);
    const unsigned offset = (SQ - 1 - i) * 201;
    for (unsigned j = 0; j < 3; ++j) patchStoreWord(d, offset + 64 * j, 64, packed.w[j]);
    patchStoreWord(d, offset + 192, 9, packed.w[3]);
  }
  template<class Writer> static void packReplay(const Load& e, const Writer& w) {
    w.vaddr(e.va); w.func3(e.f3); w.snap_idx(e.snap & 63); w.snap_flag(e.snap >> 6);
    w.pa_v(e.paValid); w.paddr(e.pa); w.mmio(e.mmio); w.lrsc(e.lr); w.epoch(e.epoch);
    w.second(e.second); w.wait_b(e.waitStore); w.dest_preg(e.dest); w.rob_idx(e.rob);
    w.rob_flag(e.flag); w.no_l1_spec(e.noSpecWake);
  }
  static void assignBit(uint64_t& mask, unsigned i, bool value) {
    if (value) mask |= bit(i); else mask &= ~bit(i);
  }
  static unsigned relative(unsigned lo, unsigned lf, unsigned so, unsigned sf,
                           bool same, bool storeNext, bool loadNext) {
    int storeOffset = so & 7, loadOffset = lo & 7;
    int delta = storeOffset - loadOffset;
    int lw = 1 << (lf & 3), sw = 1 << (sf & 3);
    if (same && delta <= 0 && delta + sw >= lw) return 1;
    if (loadNext && delta - 8 + sw >= lw) return 1;
    return ((same && delta < lw && delta + sw > 0) ||
            (storeNext && delta + 8 < lw) || (loadNext && delta - 8 + sw > 0)) ? 2 : 0;
  }
  static unsigned overlap12(unsigned lo, unsigned lf, unsigned so, unsigned sf) {
    lo &= 4095; so &= 4095;
    return relative(lo, lf, so, sf, lo / 8 == so / 8, lo / 8 + 1 == so / 8, lo / 8 == so / 8 + 1);
  }
  static void wakeParked(const Q& q, const Tmp& t, Load& e, unsigned cause, unsigned idx,
                         unsigned wait, unsigned va, unsigned pa, unsigned f3) {
    using namespace lp_core_glue_v;
    using namespace lp_ld_st_t;
    using namespace lp_rc_t;
    const bool retired = has(t.retire, idx);
    if (cause == RC_HOLD) {
      if (retired || has(t.scGo, idx)) e.state = LS_RDY;
    } else if (cause == RC_DATA) {
      if (has(q.dataEventMask, idx)) {
        uint64_t data = 0;
        for (unsigned p = 0; p < NSD; ++p) {
          auto s = lp_std_t{pv_words(q.dataEvents[p]), 0};
          if (s.v() && s.stq() == idx) data = s.data();
        }
        e.result = extract(data, wait, f3);
        e.state = LS_WBP;
      } else if (retired) e.state = LS_RDY;
    } else if (cause == RC_ADDR && (retired || has(q.addressEventMask, idx))) {
      const AddressEvent empty{};
      const AddressEvent* s = &empty;
      for (unsigned p = 0; p < NST; ++p)
        if (has(q.addressEventLanes, p) && q.addressEvents[p].idx == idx) s = &q.addressEvents[p];
      if (!has(t.aliveFl & ~t.retire, idx) || s->suppress) e.state = LS_RDY;
      else if (s->vaValid) {
        if (!s->paValid) {
          if (!overlap12(va, f3, s->voff, s->f3)) e.state = LS_RDY;
        } else {
          unsigned lw = pa >> 3, sw = s->pa >> 3;
          unsigned relation = relative(pa, f3, s->pa, s->f3, lw == sw,
                                       lw == s->minus && sw != 0, lw == s->plus && sw != low(29));
          if (!relation) e.state = LS_RDY;
          else if (relation == 2) e.cause = RC_HOLD;
          else if (!s->dataValid) { e.cause = RC_DATA; e.wait = (pa - s->pa) & 7; }
          else if (s->holdSC) e.cause = RC_HOLD;
          else { e.state = LS_WBP; e.result = extract(s->data, pa - s->pa, f3); }
        }
      }
    }
  }

  static void advanceStores(const In& in, const Q& q, const Tmp& t, D& d) {
    using namespace lp_core_glue_v;
    unsigned allocate[64];
    uint64_t al = 0, sa = 0, sd = 0, tl = 0;
    unsigned saLane[64], sdLane[64], tlLane[64];
    unsigned tail = q.head + q.count;
    for (unsigned p = 0; p < NDIS; ++p) if (dis_st(in.dis_st, p).v()) {
      unsigned i = tail++ & 63;
      al |= bit(i); allocate[i] = p;
    }
    d.addressEventMask = 0;
    d.dataEventMask = 0;
    d.bloom = {};
    for (uint64_t work = t.alive & q.addressKnown & ~q.suppressed; work;) {
      unsigned index = (q.stores[take(work)].va >> 3) & 255;
      d.bloom.w[index >> 6] |= bit(index & 63);
    }
    for (unsigned p = 0; p < NST; ++p) {
      if (has(t.saAcc, p)) {
        auto issue = ags(in.ags, p);
        unsigned i = issue.stq(), index = (issue.vaddr() >> 3) & 255;
        sa |= bit(i); saLane[i] = p;
        d.bloom.w[index >> 6] |= bit(index & 63);
      }
      if (has(in.u_l1__s1_v, p)) {
        unsigned i = lane(in.u_l1__s1_stq, NST, SQW, p);
        tl |= bit(i); tlLane[i] = p;
      }
    }
    for (unsigned p = 0; p < NSD; ++p) {
      auto issue = sdw(in.sdw, p);
      const auto& s = q.stores[issue.stq()];
      if (issue.v() && issue.rob_idx() == s.rob && issue.rob_flag() == s.flag) {
        sd |= bit(issue.stq()); sdLane[issue.stq()] = p;
      }
    }
    if (in.rst_n) {
      d.dataEventMask = sd;
      if (sd) for (unsigned p = 0; p < NSD; ++p) {
        auto issue = sdw(in.sdw, p);
        auto& packed = d.dataEvents.at(p);
        pv_put(pv_words(packed), 0, 64, pv_get(issue.w, issue.o, 64));
        pv_put(pv_words(packed), 64, 16, pv_get(issue.w, issue.o + 64, 16));
      }
    } else d.bloom = {};

    uint64_t srp = q.tlbRetry & ~al & ~sa & t.aliveFl & ~t.retire;
    uint64_t srpHi = srp & q.storeReplayHigh;
    bool replayBusy = q.storeReplayValid && !in.u_l1__srp_cons && has(t.aliveFl, q.storeReplayIdx);
    uint64_t srpTake = 0;
    if (!replayBusy && srp) {
      unsigned i = first(srpHi ? srpHi : srp);
      srpTake = bit(i);
      d.storeReplayIdx = i;
      d.storeReplayPtr = (i + 1) & 63;
    }
    if (!in.rst_n) d.storeReplayPtr = 0;
    d.storeReplayHigh = ~low(d.storeReplayPtr);
    d.storeReplayValid = in.rst_n && (replayBusy || srp);

    // A fill wakes all matching lines, but only three MSHR-full stores.
    uint64_t fillCandidates = 0;
    if (in.fill_valid) for (uint64_t work = q.committed & t.committedWindow &
           ~(q.issued & ~t.storeResponse) & ~(q.done | t.storeRspHit); work;) {
      unsigned i = take(work);
      const auto& s = q.stores[i];
      if (t.resp && !q.uncLoad && q.uncIdx == i && has(q.mmwStore, i)) continue;
      unsigned replay = has(t.storeResponse, i) ? t.storeReplayType[i] : s.replay;
      unsigned wait = has(t.storeResponse, i) ? replayWait(replay) : s.wait;
      if (wait && replay == REPLAY_MSHR_FULL) fillCandidates |= bit(i);
    }
    uint64_t fillFull = 0, ranked = rot(fillCandidates, 64 - q.head);
    for (unsigned p = 0; p < NST && ranked; ++p) fillFull |= bit((q.head + take(ranked)) & 63);
    uint64_t mmDone = t.resp && !q.uncLoad ? q.mmwStore & bit(q.uncIdx) : 0;
    uint64_t cmtSuppressed = t.storeCommit & (in.rb_flush_now ? ~0ull : q.scStore);
    for (uint64_t work = cmtSuppressed; work;) {
      unsigned i = take(work);
      if (!in.rb_flush_now && q.stores[i].pass) cmtSuppressed &= ~bit(i);
    }
    d.storeUsed |= al | sa | sd | tl | in.u_drain__dr_pick | in.u_drain__dr_mmio | t.storeCommit;
    d.committed = in.rst_n ? (q.committed | t.storeCommit) & ~al : 0;
    d.done = in.rst_n ? (q.done | mmDone | t.storeRspHit | cmtSuppressed) & ~al : 0;
    d.issued = in.rst_n ? ((q.issued & ~t.storeResponse) | in.u_drain__dr_pick) & ~al : 0;
    d.mmwStore = in.rst_n ? ((q.mmwStore & ~mmDone) | in.u_drain__dr_mmio) & ~al : 0;
    d.storeWbd = in.rst_n ? (q.storeWbd | t.storeWb) & ~al : 0;
    d.storeWbp = in.rst_n ? q.storeWbp & ~(al | t.storeWb) : 0;
    d.tlbRetry = in.rst_n ? q.tlbRetry & ~(al | sa | srpTake) : 0;
    d.buffered = in.rst_n ? (q.buffered | in.u_drain__wb_mark) & ~al : 0;

    // Store address broadcasts are captured before the DTLB changes the entry.
    unsigned events = 0;
    for (unsigned p = 0; p < NST; ++p) {
      if (!in.rst_n || !has(in.u_l1__s1_v, p)) continue;
      auto trans = u_l1__tl_s(in.u_l1__tl_s, p);
      if (has(in.u_l1__s1_replay, p) && !trans.hit() && !trans.pf()) continue;
      auto& event = d.addressEvents.at(p);
      unsigned i = lane(in.u_l1__s1_stq, NST, SQW, p);
      const auto& s = q.stores[i];
      auto ag = ags(in.ags, has(sa, i) ? saLane[i] : 0);
      bool newAddr = has(sa, i), newData = has(sd, i);
      bool pass = has(t.scGo, i) ? q.reservation && q.reservationAddr == s.pa : s.pass;
      event.idx = i;
      event.vaValid = s.vaValid || newAddr;
      event.voff = (newAddr ? ag.vaddr() : s.va) & 4095;
      event.f3 = newAddr ? ag.func3() : s.f3;
      event.paValid = trans.hit() || (!newAddr && s.paValid);
      event.pa = trans.hit() ? trans.paddr() : newAddr ? 0 : s.pa;
      event.plus = trans.hit() ? u_l1__tl_s_p1(in.u_l1__tl_s_p1, p) : 1;
      event.minus = trans.hit() ? u_l1__tl_s_m1(in.u_l1__tl_s_m1, p) : low(29);
      event.dataValid = s.dataValid || newData;
      event.data = newData ? sdw(in.sdw, sdLane[i]).data() : s.data;
      event.holdSC = (newAddr ? ag.sc() != 0 : s.sc) && !pass;
      event.suppress = has(t.scGo, i) ? !pass : s.suppress || has(cmtSuppressed, i);
      events |= 1u << p;
      d.addressEventMask |= bit(i);
    }
    d.addressEventLanes = events;
    uint64_t followerReset = !in.rst_n ? q.storeUsed : 0;
    uint64_t waits = t.storeEligible | t.storeResponse | fillFull;
    uint64_t published = 0;
    for (uint64_t work = al | sa | sd | tl | waits | cmtSuppressed | t.scGo | in.u_drain__dr_pick | followerReset; work;) {
      unsigned i = take(work);
      const auto& s = q.stores[i];
      if (!(has(al | sa | sd | tl | t.storeResponse | cmtSuppressed | t.scGo | in.u_drain__dr_pick, i) ||
            (has(waits, i) && s.wait) || (has(followerReset, i) && s.follower))) continue;
      auto& n = d.stores.at(i);
      if (has(al, i)) {
        auto a = dis_st(in.dis_st, allocate[i]);
        n.va = n.pa = n.data = n.dest = n.replay = n.wait = 0;
        n.vaValid = n.paValid = n.dataValid = n.pf = n.mmio = n.sc = n.pass = n.suppress = false;
        n.rob = a.rob_idx(); n.flag = a.rob_flag(); n.f3 = a.func3();
      } else {
        bool pending = false;
        bool written = has(q.storeWbd | t.storeWb, i);
        if (has(sa, i)) {
          auto ag = ags(in.ags, saLane[i]);
          n.va = ag.vaddr(); n.vaValid = true; n.pa = 0; n.paValid = false;
          n.f3 = ag.func3(); n.sc = ag.sc(); n.dest = ag.dest();
        }
        if (has(sd, i)) {
          n.data = sdw(in.sdw, sdLane[i]).data(); n.dataValid = true;
          pending = s.paValid && !written;
        }
        if (has(tl, i)) {
          unsigned p = tlLane[i];
          auto trans = u_l1__tl_s(in.u_l1__tl_s, p);
          if (has(in.u_l1__tl_s_miss, p) && in.rst_n && !has(srpTake, i)) d.tlbRetry |= bit(i);
          if (trans.hit()) {
            n.pa = trans.paddr(); n.paValid = true; n.mmio = trans.mmio();
            pending |= (s.dataValid || has(sd, i)) && !written;
          }
          if (trans.pf()) { n.pf = true; pending |= !written; }
        }
        if (pending && in.rst_n) d.storeWbp |= bit(i);
        if (has(t.scGo, i)) {
          n.pass = q.reservation && q.reservationAddr == s.pa;
          n.suppress = !n.pass;
        } else if (has(cmtSuppressed, i)) n.suppress = true;
        unsigned replay = has(t.storeResponse, i) ? t.storeReplayType[i] : s.replay;
        unsigned wait = has(t.storeResponse, i) ? replayWait(replay) : s.wait;
        bool hitWake = in.fill_valid && has(q.committed & t.committedWindow, i) &&
                       !has((q.issued & ~t.storeResponse) | q.done | mmDone | t.storeRspHit, i) &&
                       replay == REPLAY_MSHR_HIT && (s.pa >> 6) == in.fill_line;
        if (hitWake || has(fillFull, i)) wait = 0;
        if (wait && has(t.storeEligible, i)) --wait;
        n.replay = replay; n.wait = wait;
      }
      if (!in.rst_n) n.follower = false;
      else if (has(in.u_drain__dr_pick, i)) n.follower = has(in.u_drain__dr_fol, i);
      if (has(in.u_drain__dr_pick, i)) n.leader = u_drain__dr_ml(in.u_drain__dr_ml, i);
      assignBit(d.addressKnown, i, n.vaValid);
      assignBit(d.suppressed, i, n.suppress);
      assignBit(d.scStore, i, n.sc);
      publishStore(d, i, n);
      published |= bit(i);
    }
    const uint64_t statusChanges = (d.committed ^ q.committed) | (d.issued ^ q.issued) |
        (d.done ^ q.done) | (d.mmwStore ^ q.mmwStore) | (d.storeWbd ^ q.storeWbd) |
        (d.storeWbp ^ q.storeWbp) | (d.tlbRetry ^ q.tlbRetry);
    for (uint64_t work = statusChanges & ~published; work;) {
      unsigned i = take(work);
      publishStore(d, i, q.stores[i]);
    }
  }

  static void setLoadState(D& d, unsigned i, unsigned state) {
    using namespace lp_core_glue_v::lp_ld_st_t;
    assignBit(d.live, i, state != LS_EMPTY);
    assignBit(d.pipe, i, state == LS_PIPE);
    assignBit(d.wb3, i, state == LS_WB3);
    assignBit(d.wbp, i, state == LS_WBP);
    assignBit(d.mmwLoad, i, state == LS_MMW);
    assignBit(d.ready, i, state == LS_RDY);
    assignBit(d.parked, i, state == LS_RPW);
    assignBit(d.speculativeDone, i, state == LS_SPD);
  }

  // Free replay registers take ready loads in round-robin order.
  static uint64_t selectLoadReplays(const In& in, const Q& q, const Tmp& t, D& d) {
    using namespace lp_core_glue_v;
    uint64_t replayPick = 0;
    uint64_t candidates = q.ready & ~t.killed;
    auto replayValid = q.replayValid & ~in.u_l1__rp_cons;
    for (unsigned p = 0; p < NRP; ++p) {
      const unsigned i = lane(q.replayIndices, NRP, LQW, p);
      if (has(t.killed, i)) replayValid &= ~(1u << p);
      if (has(replayValid, p) || !candidates) continue;
      uint64_t high = candidates & q.replayHigh;
      unsigned pick = first(high ? high : candidates);
      replayPick |= bit(pick);
      candidates &= ~bit(pick);
      const unsigned offset = (NRP - 1 - p) * LQW;
      d.replayIndices = (d.replayIndices & ~(63u << offset)) | (pick << offset);
      packReplay(q.loads[pick], lp_rp_ent_t_w{d.replayPayload.at(p).w, 0});
      d.replayPtr = (pick + 1) & 63;
      replayValid |= 1u << p;
    }
    if (!in.rst_n) d.replayPtr = replayValid = 0;
    d.replayHigh = ~low(d.replayPtr);
    d.replayValid = replayValid;

    return replayPick;
  }

  static void captureL12(const In& in, const Q& q, const Tmp& t, D& d, unsigned p,
                         const lp_core_glue_v::lp_l1in_t& l) {
    using namespace lp_core_glue_v;
    // PL12 payload fields update even when the stage's valid is low.
    llmcpp::BV<148> packed;
    auto w = lp_pl12_t_w{packed.w, 0};
    bool ok = l.v() && !has(t.killed, l.ldq());
    bool hit = lane(in.u_l1__l_hit, NLD, 1, p), mmio = lane(in.u_l1__l_mmio, NLD, 1, p);
    bool busy = has(in.ld_retry_busy, p);
    bool bloom = !l.replay() && q.bloom.bit((l.vaddr() >> 3) & 255);
    w.v(ok); w.ldq(l.ldq()); w.epoch(l.epoch() + (ok && has(t.launch, p)));
    w.tlb(lane(in.u_l1__l_tlb, NLD, 2, p)); w.mmio(mmio); w.dcblk(hit && !mmio && busy);
    w.bloom(hit && !mmio && !busy && bloom);
    w.paddr(u_l1__l_paddr(in.u_l1__l_paddr, p));
    w.paddr_p1(u_l1__l_paddr_p1(in.u_l1__l_paddr_p1, p));
    w.paddr_m1(u_l1__l_paddr_m1(in.u_l1__l_paddr_m1, p));
    w.voff(l.vaddr()); w.func3(l.func3()); w.snap_idx(l.snap_idx()); w.snap_flag(l.snap_flag());
    w.spec_ok(!l.second() && !l.lrsc() && !l.wait_b()); w.replay(l.replay());
    w.spec_w(ok && has(t.l1Wake, p)); w.spec_preg(l.dest()); w.pc8(l.pc8());
    if (packed != q.l12[p]) d.l12.at(p) = packed;
  }

  static void advanceLoads(const In& in, const Q& q, const Tmp& t, D& d) {
    using namespace lp_core_glue_v;
    using namespace lp_ld_st_t;
    using namespace lp_l2act_t;
    using namespace lp_rc_t;
    const uint64_t replayPick = selectLoadReplays(in, q, t, d);
    unsigned agLane[64], tlLane[64], dispatchLane[64], responseLane[64], decLane[64], wakeLane[64];
    uint64_t agMask = 0, tlMask = 0, allocation = 0, response = 0, launch = 0, decB = 0, specSet = 0, specValue = 0;
    uint64_t l2aDirect = 0, l2bDirect = 0, wakeFromB = 0;
    uint64_t nextCancelPreg = 0;
    unsigned nextCancel = 0, nextDirect = 0, nextL3Spec = 0;
    // Match L2a, L2b and cache replies by slot and epoch. A later lane
    // takes priority only when it refers to the same live request.
    for (unsigned p = 0; p < NLD; ++p) {
      auto a = lp_pl12_t{q.l12[p].w, 0};
      auto b = u_l2__pl2b_q(in.u_l2__pl2b_q, p);
      auto aDec = u_l2__dec_a(in.u_l2__dec_a, p);
      const auto& ea = q.loads[a.ldq()];
      const auto& eb = q.loads[b.ldq()];
      if (a.v() && a.epoch() == ea.epoch) {
        decLane[a.ldq()] = p;
        decB &= ~bit(a.ldq());
        if (has(in.u_l2__cam_en, p)) {
          specSet |= bit(a.ldq());
          assignBit(specValue, a.ldq(), has(in.u_l2__cam_unk, p));
        }
      }
      if (b.v() && b.epoch() == eb.epoch) {
        decLane[b.ldq()] = wakeLane[b.ldq()] = p;
        decB |= bit(b.ldq()); wakeFromB |= bit(b.ldq());
      }
      if (aDec.act() == L2_WBD && has(t.l2Ok, a.ldq()) && a.epoch() == ea.epoch) l2aDirect |= bit(p);
      if (has(in.u_l2__wbd_l2b, p) && b.epoch() == eb.epoch) l2bDirect |= bit(p);
      unsigned id = dcl_req_id(in.dcl_req_id, p);
      unsigned i = id & 63;
      if (has(in.dcl_valid, p) && !(id >> 31) && ((id >> LQW) & 15) == q.loads[i].epoch) {
        response |= bit(i); responseLane[i] = p;
      }
      if (has(t.agAcc, p)) {
        unsigned target = agl(in.agl, p).ldq();
        agMask |= bit(target); agLane[target] = p;
      }
      auto l = u_l1__l1(in.u_l1__l1, p);
      if (l.v() && l.need_tlb()) { tlMask |= bit(l.ldq()); tlLane[l.ldq()] = p; }
      if (has(t.launch, p)) launch |= bit(l.ldq());

      captureL12(in, q, t, d, p, l);
    }
    specSet &= t.l2Ok;
    auto decision = [&](unsigned i) {
      unsigned p = decLane[i];
      return has(decB, i) ? u_l2__dec_b(in.u_l2__dec_b, p) : u_l2__dec_a(in.u_l2__dec_a, p);
    };
    auto replyOk = [&](unsigned i) {
      if (has(t.l2Ok, i)) {
        unsigned act = decision(i).act();
        if (act != L2_NONE) return act == L2_DCW;
      }
      return q.loads[i].state == LS_DCW;
    };
    unsigned predictorIndex[4], predictorValue[4], trainings = 0;
    for (unsigned p = 0; p < NLD; ++p) {
      auto a = lp_pl12_t{q.l12[p].w, 0};
      auto b = u_l2__pl2b_q(in.u_l2__pl2b_q, p);
      unsigned id = dcl_req_id(in.dcl_req_id, p), rs = id & 63;
      const auto& er = q.loads[rs];
      bool fromB = has(l2bDirect, p), fromA = has(l2aDirect, p);
      bool cache = has(in.dcl_valid, p) && !(id >> 31) && ((id >> LQW) & 15) == er.epoch &&
                   replyOk(rs) && lane(in.dcl_replay, NLD, 2, p) == REPLAY_HIT;
      bool valid = fromB || fromA || cache;
      unsigned idx = fromB ? b.ldq() : fromA ? a.ldq() : rs;
      if (valid) {
        auto& direct = d.l3.at(p);
        direct.idx = idx;
        direct.hasData = fromB || !fromA;
        direct.data = fromB ? u_l2__fwd_data(in.u_l2__fwd_data, p)
                            : extract(dcl_data(in.dcl_data, p), er.pa, er.f3);
        nextDirect |= 1u << p;
      } else if (q.l3[p].idx != idx) {
        // The index still drives the inactive wakeup lane's payload.
        d.l3.at(p).idx = idx;
      }
      const auto& e = q.loads[a.ldq()];
      bool path = !wrongPath(in, e.rob, e.flag);
      bool l1Effective = a.v() && a.spec_w() && path;
      bool tracked = l1Effective || has(t.l2aWake, p);
      bool hit = valid && idx == a.ldq() && a.tlb() == PL12_TLB_HIT;
      nextCancelPreg |= (l1Effective ? a.spec_preg() : uint64_t{e.dest}) << ((NLD - 1 - p) * PRFW);
      if (tracked && !hit) nextCancel |= 1u << p;
      if ((tracked && hit) || has(t.l2bWake, p)) nextL3Spec |= 1u << p;
      if (in.rst_n && a.v() && !a.replay() && !a.dcblk() && has(q.pipe, a.ldq()) && a.epoch() == e.epoch &&
          !e.second && e.dest && path) {
        unsigned bucket = a.pc8();
        unsigned value = q.wakePredictor[bucket];
        for (unsigned k = 0; k < trainings; ++k) if (predictorIndex[k] == bucket) value = predictorValue[k];
        value = hit ? min(3, value + 1) : value ? value - 1 : 0;
        predictorIndex[trainings] = bucket; predictorValue[trainings++] = value;
        d.wakePredictor.at(bucket) = value;
      }
    }
    d.cancelPreg = nextCancelPreg;
    d.cancelValid = in.rst_n ? nextCancel : 0;
    d.l3Valid = in.rst_n ? nextDirect : 0;
    d.l3Spec = in.rst_n ? nextL3Spec : 0;
    if (!in.rst_n) for (unsigned i = 0; i < 256; ++i)
      if (q.wakePredictor[i] != 2) d.wakePredictor.at(i) = 2;

    for (unsigned p = 0; p < NDIS; ++p) {
      auto a = dis_ld(in.dis_ld, p);
      if (a.v()) { allocation |= bit(a.ldq()); dispatchLane[a.ldq()] = p; }
    }
    const bool clearMdp = allocation && !q.mdpTimer;
    uint64_t train = q.mdpTrain & q.live;
    d.mdpTable = clearMdp ? 0 : q.mdpTable;
    if (train) d.mdpTable |= bit(q.loads[take(train)].mdp);
    d.mdpTrain = train;
    d.mdpTimer = clearMdp ? LSU_MDP_CLR - 1 : q.mdpTimer ? q.mdpTimer - 1 : 0;

    unsigned unkRank = first(rot(~(q.addressKnown | q.suppressed), 64 - q.head));
    bool unknown = (q.addressKnown | q.suppressed) != ~0ull;
    uint64_t fullOk = 0;
    if (in.fill_valid) {
      unsigned n = 0;
      for (uint64_t work = q.parked & ~t.killed; work && n < NLD;) {
        unsigned i = take(work);
        if (q.loads[i].cause == RC_DC && q.loads[i].replay == REPLAY_MSHR_FULL) { fullOk |= bit(i); ++n; }
      }
    }
    uint64_t mmResponse = t.resp && q.uncLoad && q.loads[q.uncIdx].state == LS_MMR ? bit(q.uncIdx) : 0;
    uint64_t mmIssue = t.newLoad ? bit(t.uncIdx) : 0;
    uint64_t specCheck = t.saAcc ? q.live : 0;
    uint64_t reset = in.rst_n ? 0 : q.live;
    uint64_t work = (t.killed & q.live) | agMask | tlMask | allocation | response | launch | t.l2Ok | t.wb |
                    replayPick | q.parked | q.speculativeDone | mmResponse | mmIssue | specCheck | reset;
    while (work) {
      unsigned i = take(work);
      const auto& e = q.loads[i];
      bool allocated = has(allocation, i), addressed = has(agMask, i), translated = has(tlMask, i);
      bool killed = has(t.killed, i);
      unsigned state = has(mmResponse, i) ? LS_WBP : e.state;
      unsigned cause = e.cause, blocker = e.blocker, wait = e.wait, replay = e.replay;
      uint64_t result = has(mmResponse, i) ? in.periph_rdata : e.result;
      bool parkA = false, noSpecWake = e.noSpecWake;
      if (has(t.l2Ok, i)) {
        auto dec = decision(i);
        switch (dec.act()) {
          case L2_WBD: state = LS_WB3; break;
          case L2_PARK:
            state = LS_RPW; parkA = true;
            cause = dec.cause(); blocker = dec.blk(); wait = dec.wait_c();
            noSpecWake |= cause == RC_TLB;
            break;
          case L2_MMW: state = LS_MMW; break;
          case L2_DCW: state = LS_DCW; break;
          case L2_RDY: state = LS_RDY; break;
          case L2_WBP: state = LS_WBP; break;
          default: break;
        }
      }
      if (state == LS_DCW && has(response, i)) {
        unsigned p = responseLane[i];
        replay = lane(in.dcl_replay, NLD, 2, p);
        if (replay == REPLAY_HIT) {
          bool busy = has(l2aDirect | l2bDirect, p);
          state = busy ? LS_WBP : LS_WB3;
          if (busy) result = extract(dcl_data(in.dcl_data, p), e.pa, e.f3);
        } else {
          state = LS_RPW; cause = RC_DC; blocker = 0; wait = replayWait(replay);
          noSpecWake |= replay != REPLAY_CONFLICT;
        }
      }
      const bool parked = state == LS_RPW && !killed;
      bool deferred = has(t.wb, i) && !e.second && e.spec && !e.pf && !e.mmio && !e.lr;
      bool second = e.second || (deferred && e.vio), vio = e.vio;
      if (has(t.wb, i)) state = deferred ? (e.vio ? LS_RDY : LS_SPD) : LS_EMPTY;
      unsigned olderCount = older(q, e.snap);
      if (state == LS_SPD && !has(t.wb & ~t.wbDirect, i) && (!unknown || olderCount <= unkRank)) {
        state = LS_WBP; second = true;
      }
      bool spec = has(specSet, i) ? has(specValue, i) : e.spec;
      if (spec && !vio && !second && (state == LS_PIPE || state == LS_DCW || state == LS_WBP ||
                                    state == LS_WB3 || state == LS_SPD || state == LS_RPW)) {
        for (unsigned ports = t.saAcc; ports; ports &= ports - 1) {
          auto s = ags(in.ags, first(ports));
          if (((s.stq() - q.head) & 63) < olderCount && overlap12(e.va, e.f3, s.vaddr(), s.func3())) {
            vio = true; d.mdpTrain |= bit(i);
            if (state == LS_SPD) { state = LS_RDY; second = true; }
            break;
          }
        }
      }
      if (addressed) state = LS_PIPE;
      if (has(mmIssue, i)) state = LS_MMR;
      auto allocationInfo = dis_ld(in.dis_ld, allocated ? dispatchLane[i] : 0);
      if (allocated) state = LS_ALLOC;
      if (in.rb_flush || (in.dec_mispred && state != LS_EMPTY &&
          younger(allocated ? allocationInfo.rob_idx() : e.rob, allocated ? allocationInfo.rob_flag() : e.flag,
                  in.dec_rob_idx, in.dec_rob_flag))) state = LS_EMPTY;
      bool wakeStore = parked && (cause == RC_ADDR || cause == RC_HOLD || cause == RC_DATA);
      if (parked && (cause == RC_DC || cause == RC_TLB)) {
        bool line = in.fill_valid && replay == REPLAY_MSHR_HIT && (e.pa >> 6) == in.fill_line;
        if (cause == RC_DC && line) noSpecWake = false;
        if (cause == RC_DC && (line || (in.fill_valid && replay == REPLAY_MSHR_FULL && has(fullOk, i)))) wait = 0;
        else if (wait) --wait;
        if (!wait) state = LS_RDY;
      }
      if (deferred && has(t.wbDirect, i)) for (unsigned p = 0; p < NLD; ++p)
        if (has(q.l3Valid, p) && q.l3[p].idx == i && has(q.wb3, i)) result = q.l3[p].data;
      if (has(replayPick, i)) state = LS_PIPE;
      if (!in.rst_n) state = LS_EMPTY;
      bool bumpEpoch = allocated || (!killed && has(launch, i));
      if (!allocated && !addressed && !translated && !bumpEpoch && !wakeStore && state == e.state &&
          cause == e.cause && blocker == e.blocker && wait == e.wait && replay == e.replay &&
          result == e.result && spec == e.spec && second == e.second && vio == e.vio && noSpecWake == e.noSpecWake) continue;
      auto& n = d.loads.at(i);
      n.state = state; n.result = result; n.cause = cause; n.blocker = blocker;
      n.wait = wait; n.replay = replay; n.second = second; n.vio = vio; n.spec = spec; n.noSpecWake = noSpecWake;
      if (wakeStore) {
        if (parkA) {
          if (has(wakeFromB, i)) {
            unsigned p = wakeLane[i];
            auto b = u_l2__pl2b_q(in.u_l2__pl2b_q, p);
            auto dec = u_l2__dec_b(in.u_l2__dec_b, p);
            wakeParked(q, t, n, dec.cause(), b.cand(), dec.wait_c(), b.voff(), b.paddr(), b.func3());
          }
        } else wakeParked(q, t, n, e.cause, e.blocker, e.wait, e.va, e.pa, e.f3);
        if (deferred && has(t.wbDirect, i)) n.result = result;
        if (has(replayPick, i)) n.state = LS_PIPE;
        if (!in.rst_n) n.state = LS_EMPTY;
      }
      if (bumpEpoch) n.epoch = (e.epoch + 1) & 15;
      if (allocated) {
        n.rob = allocationInfo.rob_idx(); n.flag = allocationInfo.rob_flag(); n.pc = allocationInfo.pc();
        n.mdp = allocationInfo.mdp(); n.waitStore = !clearMdp && has(q.mdpTable, n.mdp);
        n.vio = n.second = n.spec = n.paValid = n.mmio = n.pf = n.lr = n.noSpecWake = false;
        n.dest = n.f3 = n.va = n.pa = n.result = n.snap = n.cause = n.blocker = n.wait = n.replay = 0;
      } else {
        uint64_t va = e.va;
        if (addressed) {
          auto a = agl(in.agl, agLane[i]);
          n.va = va = a.vaddr(); n.dest = a.dest(); n.f3 = a.func3(); n.lr = a.lr();
          n.snap = (a.snap_flag() << SQW) | a.snap_idx(); n.paValid = false; n.pa = 0;
        }
        if (translated) {
          auto tl = u_l1__tl_l(in.u_l1__tl_l, tlLane[i]);
          if (tl.hit()) { n.paValid = true; n.pa = tl.paddr(); n.mmio = tl.mmio(); }
          if (tl.pf()) { n.pf = true; n.result = va; }
        }
      }
      setLoadState(d, i, n.state);
    }
    if (!in.rst_n) { d.mdpTable = d.mdpTrain = 0; d.mdpTimer = 0; }
  }
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 34 outputs:
    //   o_cn_preg o_cn_valid o_committed_store_pending o_ldq_alloc_idx o_ldq_alloc_valid o_ldq_free o_stq_free
    //   o_stq_tail o_stq_tail_flag per_addr per_func3 per_wdata sta_pf sta_rob sta_rob_flag sta_vaddr sta_valid
    //   u_drain__head_q u_drain__sq u_drain__wbi_v u_l1__rp_f u_l1__rp_ldq u_l1__rp_pipe u_l1__rp_v u_l1__srp_ok
    //   u_l1__srp_stq u_l1__srp_v u_l1__srp_vaddr u_l2__alive_w u_l2__count_q u_l2__head_flag_q u_l2__head_q
    //   u_l2__pl12 u_l2__sq
    using namespace lp_core_glue_v;
    t.alive = rot(low(q.count), q.head);
    t.committedWindow = rot(low(min(q.count, q.committedCount)), q.head);
    unsigned tail = q.head + q.count;
    out.o_stq_tail = tail & 63;
    out.o_stq_tail_flag = q.headFlag != (tail >= 64);
    out.o_stq_free = (64 - q.count) & 127;
    out.o_committed_store_pending = q.committedCount != 0;
    uint64_t freeLoads = ~q.live;
    out.o_ldq_free = __builtin_popcountll(freeLoads);
    out.o_ldq_alloc_idx = 0;
    out.o_ldq_alloc_valid = 0;
    for (unsigned p = 0; p < NDIS && freeLoads; ++p) {
      out.o_ldq_alloc_valid |= 1u << p;
      out.o_ldq_alloc_idx |= uint64_t{take(freeLoads)} << ((NDIS - 1 - p) * LQW);
    }
    out.o_cn_valid = q.cancelValid;
    out.o_cn_preg = q.cancelPreg;
    out.per_addr = q.uncAddr; out.per_wdata = q.uncData; out.per_func3 = q.uncF3;
    out.u_l2__head_q = out.u_drain__head_q = q.head;
    out.u_l2__head_flag_q = q.headFlag;
    out.u_l2__count_q = q.count;
    out.u_l2__alive_w = t.alive;
    out.u_drain__wbi_v = q.buffered;
    for (unsigned w = 0; w < 201; ++w) out.u_l2__sq.w[w] = q.storeWords[w];
    out.u_drain__sq = out.u_l2__sq;
    out.u_l2__pl12 = {};
    out.u_l1__rp_f = {};
    out.u_l1__rp_pipe = 0;
    out.u_l1__rp_ldq = q.replayIndices;
    out.u_l1__rp_v = q.replayValid;
    for (unsigned p = 0; p < NRP; ++p) {
      const auto& b = q.l12[p];
      for (unsigned w = 0; w < 3; ++w)
        pv_put(out.u_l2__pl12.w, (NLD - 1 - p) * 148 + 64 * w, w == 2 ? 20 : 64, b.w[w]);
      const auto& replay = q.replayPayload[p];
      for (unsigned w = 0; w < 3; ++w)
        pv_put(out.u_l1__rp_f.w, (NRP - 1 - p) * 134 + 64 * w, w == 2 ? 6 : 64, replay.w[w]);
      if (has(q.pipe, lane(q.replayIndices, NRP, LQW, p))) out.u_l1__rp_pipe |= 1u << p;
    }
    const auto& sr = q.stores[q.storeReplayIdx];
    out.u_l1__srp_v = q.storeReplayValid;
    out.u_l1__srp_stq = q.storeReplayIdx;
    out.u_l1__srp_vaddr = sr.va;
    out.u_l1__srp_ok = has(t.alive, q.storeReplayIdx) && sr.vaValid && !sr.paValid && !sr.pf;

    // Store writeback selects the oldest non-SC entries in the ring.
    uint64_t sta = rot(q.storeWbp & ~q.scStore & t.alive, 64 - q.head);
    uint64_t sc = rot(q.storeWbp & q.scStore & t.alive, 64 - q.head);
    t.scCandidate = (q.head + first(sc)) & 63;
    t.scCandidateValid = sc != 0;
    out.sta_valid = out.sta_pf = out.sta_rob_flag = 0;
    out.sta_rob = 0; out.sta_vaddr = {};
    for (unsigned p = 0; p < NST && sta; ++p) {
      unsigned i = (q.head + take(sta)) & 63;
      const auto& s = q.stores[i];
      t.storeWb |= bit(i);
      out.sta_valid |= 1u << p;
      if (s.pf) out.sta_pf |= 1u << p;
      if (s.flag) out.sta_rob_flag |= 1u << p;
      out.sta_rob |= uint32_t{s.rob} << ((NST - 1 - p) * ROBW);
      sta_vaddr_set(out.sta_vaddr, p, s.va);
    }
    while (t.retireCount < NRET && t.retireCount < min(q.count, q.committedCount) &&
           has(q.done, (q.head + t.retireCount) & 63)) ++t.retireCount;
    t.retire = rot(low(t.retireCount), q.head);
    // <<< END OF YOUR STATE OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_0(const In_0& in, const Q& q, Tmp& t, Out_0& out) {
    // >>> YOUR PHASE 0 OUTPUTS: write exactly these 15 outputs:
    //   per_is_mmio per_wen u_l2__l2_ok wb_defer wb_dest wb_dest_en wb_diag wb_flushp wb_isw wb_pf_load wb_pf_store
    //   wb_result wb_rob wb_rob_flag wb_valid
    //   inputs that become readable at this phase (33):
    //     cm_amo_op cm_rob_flag cm_rob_idx cm_stq_idx cm_type cm_valid dcs_req_id dec_mispred dec_rob_flag
    //     dec_rob_idx periph_is_mmio periph_rdata periph_ready pf_xq_llc pf_xq_v pf_xq_va rb_flush rb_flush_now
    //     rb_head_rob_idx rb_head_valid rb_hi_rob_idx rb_hi_valid rst_n u_drain__st_addr u_drain__st_func3
    //     u_drain__st_idx u_drain__st_wdata u_drain__wb_mark u_l2__cam_en u_l2__cam_unk u_l2__dec_b u_l2__fwd_data
    //     u_l2__pl2b_q
    using namespace lp_core_glue_v;
    t.resp = in.periph_is_mmio && q.uncValid;
    t.uncBusy = q.uncValid && !t.resp;
    out.per_is_mmio = in.periph_ready && t.uncBusy && !(q.uncLoad && (in.rb_flush || in.dec_mispred));
    out.per_wen = out.per_is_mmio && !q.uncLoad;
    for (unsigned p = 0; p < NLD; ++p) {
      auto a = lp_pl12_t{q.l12[p].w, 0};
      auto b = u_l2__pl2b_q(in.u_l2__pl2b_q, p);
      if (a.v() && has(q.pipe, a.ldq()) && a.epoch() == q.loads[a.ldq()].epoch) t.l2Ok |= bit(a.ldq());
      if (b.v() && has(q.pipe, b.ldq()) && b.epoch() == q.loads[b.ldq()].epoch) t.l2Ok |= bit(b.ldq());
    }
    out.u_l2__l2_ok = t.l2Ok;
    if (in.rb_flush) t.killed = ~0ull;
    else if (in.dec_mispred) for (uint64_t work = q.live; work;) {
      unsigned i = take(work);
      if (wrongPath(in, q.loads[i].rob, q.loads[i].flag)) t.killed |= bit(i);
    }

    // Direct completions reserve their original lanes; WBP and SC use the holes.
    uint64_t pending = q.wbp;
    bool mmComplete = t.resp && q.uncLoad && q.loads[q.uncIdx].state == lp_ld_st_t::LS_MMR;
    if (mmComplete) pending |= bit(q.uncIdx);
    for (uint64_t work = pending; work && t.wbpSelectCount < NWBP;)
      t.wbpIdx[t.wbpSelectCount++] = take(work);
    bool scLive = q.scReq && has(t.alive & q.storeWbp & q.scStore, q.scIdx);
    out.wb_valid = out.wb_dest_en = out.wb_defer = out.wb_isw = out.wb_flushp = 0;
    out.wb_pf_load = out.wb_pf_store = out.wb_rob_flag = 0;
    out.wb_rob = 0; out.wb_dest = 0; out.wb_diag = {}; out.wb_result = {};
    for (unsigned p = 0; p < NLD; ++p) {
      const auto& direct = q.l3[p];
      const bool directValid = has(q.l3Valid, p) && has(q.wb3, direct.idx);
      const bool fromPending = !directValid && t.wbpCount < t.wbpSelectCount;
      const unsigned pm = 1u << p;
      if (directValid || fromPending) {
        unsigned i = directValid ? direct.idx : t.wbpIdx[t.wbpCount++];
        const auto& e = q.loads[i];
        t.wb |= bit(i);
        if (directValid) t.wbDirect |= bit(i);
        if (e.lr && !e.pf) {
          if (directValid) t.lrDirect = i; else t.lrPending = i;
        }
        out.wb_valid |= pm;
        if (e.flag) out.wb_rob_flag |= pm;
        if (e.pf) out.wb_pf_load |= pm;
        if (!e.pf && e.dest) out.wb_dest_en |= pm;
        if (!e.second && e.spec && !e.pf && !e.mmio && !e.lr) out.wb_defer |= pm;
        if (e.second && e.vio) out.wb_flushp |= pm;
        if ((e.f3 & 3) == 2) out.wb_isw |= pm;
        wb_diag_set(out.wb_diag, p, e.va);
        wb_result_set(out.wb_result, p, e.pf ? e.va : directValid && direct.hasData ? direct.data :
                      mmComplete && i == q.uncIdx ? in.periph_rdata : e.result);
        wb_dest_set(out.wb_dest, p, e.pf ? 0 : e.dest);
        out.wb_rob |= uint32_t{e.rob} << ((NLD - 1 - p) * ROBW);
      } else if (scLive && !t.scFire) {
        const auto& s = q.stores[q.scIdx];
        t.scFire = true;
        t.storeWb |= bit(q.scIdx);
        if (!s.pf) t.scGo = bit(q.scIdx);
        out.wb_valid |= pm;
        if (s.flag) out.wb_rob_flag |= pm;
        if (s.pf) out.wb_pf_store |= pm;
        if (!s.pf && s.dest) out.wb_dest_en |= pm;
        wb_diag_set(out.wb_diag, p, s.va);
        wb_result_set(out.wb_result, p, s.pf ? s.va : !(q.reservation && q.reservationAddr == s.pa));
        wb_dest_set(out.wb_dest, p, s.pf ? 0 : s.dest);
        out.wb_rob |= uint32_t{s.rob} << ((NLD - 1 - p) * ROBW);
      }
    }
    // <<< END OF YOUR PHASE 0 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_1(const In_1& in, const Q& q, Tmp& t, Out_1& out) {
    // >>> YOUR PHASE 1 OUTPUTS: write exactly these 6 outputs:
    //   u_drain__unc_busy u_l1__ag_acc u_l1__ag_epoch u_l1__ag_pc8 u_l1__ag_wait_b u_l1__sa_acc
    //   inputs that become readable at this phase (12):
    //     agl ags dcl_req_id dcl_valid dcs_valid dis_ld dis_st ld_retry_busy sdw st_retry_busy u_l2__dec_a
    //     u_l2__wbd_l2b
    using namespace lp_core_glue_v;
    out.u_l1__ag_epoch = out.u_l1__ag_pc8 = out.u_l1__ag_wait_b = 0;
    for (unsigned p = 0; p < NLD; ++p) {
      auto ag = agl(in.agl, p);
      const auto& e = q.loads[ag.ldq()];
      if (ag.v() && e.rob == ag.rob_idx() && e.flag == ag.rob_flag()) t.agAcc |= 1u << p;
      if (e.waitStore) out.u_l1__ag_wait_b |= 1u << p;
      out.u_l1__ag_epoch |= uint32_t{e.epoch} << ((NLD - 1 - p) * EPW);
      out.u_l1__ag_pc8 |= ((e.pc >> 1) & 255) << ((NLD - 1 - p) * 8);
    }
    for (unsigned p = 0; p < NST; ++p) {
      auto ag = ags(in.ags, p);
      const auto& s = q.stores[ag.stq()];
      if (ag.v() && s.rob == ag.rob_idx() && s.flag == ag.rob_flag()) t.saAcc |= 1u << p;
    }
    out.u_l1__ag_acc = t.agAcc;
    out.u_l1__sa_acc = t.saAcc;

    unsigned matched = 0;
    bool prefix = true, firstStore = true;
    for (unsigned work = in.cm_valid; work && prefix; work &= work - 1) {
      unsigned p = first(work);
      unsigned type = cm_type(in.cm_type, p);
      if (type != 6 && (type != 18 || cm_amo_op(in.cm_amo_op, p) == AMO_LR)) continue;
      unsigned i = cm_stq_idx(in.cm_stq_idx, p);
      if (firstStore && i != ((q.head + q.committedCount) & 63)) break;
      firstStore = false;
      prefix = has(q.storeWbd, i);
      if (prefix) { ++matched; t.storeCommit |= bit(i); }
    }
    t.ccount = min(64, (q.committedCount + matched) & 127);
    unsigned allocated = 0;
    for (unsigned p = 0; p < NDIS; ++p) allocated += dis_st(in.dis_st, p).v();
    unsigned countFlushed = in.rb_flush ? min(t.ccount, q.count) : (q.count + allocated) & 127;
    t.flushed = rot(low(countFlushed), q.head);
    uint64_t committed = rot(low(t.ccount), q.head);
    t.aliveFl = t.alive & (in.rb_flush ? committed : ~0ull);
    t.countFl = countFlushed;
    if (in.dec_mispred) {
      t.countFl = in.rb_flush ? countFlushed : q.count;
      for (uint64_t work = t.aliveFl & ~committed; work;) {
        unsigned i = take(work);
        const auto& s = q.stores[i];
        if (!younger(s.rob, s.flag, in.dec_rob_idx, in.dec_rob_flag)) continue;
        t.aliveFl &= ~bit(i);
        t.countFl = min(t.countFl, (i - q.head) & 63);
      }
    }

    t.uncIdx = q.uncIdx;
    if (!t.uncBusy && (in.rb_hi_valid || in.rb_head_valid)) {
      unsigned rob = in.rb_hi_valid ? in.rb_hi_rob_idx : in.rb_head_rob_idx;
      unsigned headTag = q.head + 64 * q.headFlag;
      for (uint64_t work = q.mmwLoad; work;) {
        unsigned i = take(work);
        const auto& e = q.loads[i];
        if (e.rob == rob && e.snap == headTag) { t.newLoad = true; t.uncIdx = i; break; }
      }
    }
    bool load = t.newLoad || q.uncLoad;
    t.preStore = t.uncBusy || t.newLoad;
    if (in.rb_flush) t.preStore = t.preStore && !load && has(t.flushed & q.mmwStore, t.uncIdx);
    if (in.dec_mispred && (load ? has(t.killed, t.uncIdx) : !has(t.aliveFl, t.uncIdx))) t.preStore = false;
    out.u_drain__unc_busy = t.preStore;
    // <<< END OF YOUR PHASE 1 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_2(const In_2& in, const Q& q, Tmp& t, Out_2& out) {
    // >>> YOUR PHASE 2 OUTPUTS: write exactly these 6 outputs:
    //   dcl_req_id_o dcl_req_pc dcl_req_va o_wk_preg o_wk_valid u_drain__d_elig
    //   inputs that become readable at this phase (15):
    //     dcs_replay fill_valid mmu_entry u_l1__l1 u_l1__mmu_req_idx u_l1__mmu_req_st u_l1__mmu_req_vaddr
    //     u_l1__mmu_req_valid u_l1__pf_xans_llc u_l1__pf_xq_pop u_l1__rp_cons u_l1__s1_replay u_l1__s1_stq
    //     u_l1__s1_v u_l1__srp_cons
    using namespace lp_core_glue_v;
    out.dcl_req_id_o = out.dcl_req_pc = out.o_wk_preg = 0;
    out.dcl_req_va = {};
    out.o_wk_valid = 0;
    auto wake = [&](unsigned slot, unsigned preg, bool valid) {
      o_wk_preg_set(out.o_wk_preg, slot, preg);
      if (valid) out.o_wk_valid |= 1u << slot;
    };
    auto eligible = [&](const Load& e) { return !e.second && e.dest && !wrongPath(in, e.rob, e.flag); };
    for (unsigned p = 0; p < NLD; ++p) {
      auto l = u_l1__l1(in.u_l1__l1, p);
      const auto& e = q.loads[l.ldq()];
      dcl_req_id_o_set(out.dcl_req_id_o, p, (((l.epoch() + 1) & 15) << LQW) | l.ldq());
      dcl_req_pc_set(out.dcl_req_pc, p, e.pc);
      dcl_req_va_set(out.dcl_req_va, p, l.vaddr());
      bool l1 = l.v() && !l.no_l1_spec() && !has(in.ld_retry_busy, p) &&
                (l.replay() || q.wakePredictor[l.pc8()] >= 2) && !l.second() && l.dest() &&
                !wrongPath(in, l.rob_idx(), l.rob_flag());
      if (l1) t.l1Wake |= 1u << p;
      wake(p, l.dest(), l1);
      unsigned l3i = q.l3[p].idx;
      const auto& l3 = q.loads[l3i];
      wake(NLD + p, l3.dest, has(q.l3Valid & ~q.l3Spec, p) && has(q.wb3, l3i) && !l3.pf && eligible(l3));
      auto a = lp_pl12_t{q.l12[p].w, 0};
      auto b = u_l2__pl2b_q(in.u_l2__pl2b_q, p);
      const auto& ea = q.loads[a.ldq()];
      const auto& eb = q.loads[b.ldq()];
      bool bWake = has(in.u_l2__wbd_l2b, p) && b.epoch() == eb.epoch && eligible(eb);
      bool aWake = !a.spec_w() && !bWake && a.v() && has(t.l2Ok, a.ldq()) && a.epoch() == ea.epoch &&
                   a.tlb() == PL12_TLB_HIT && !a.mmio() && !a.dcblk() && !a.bloom() && eligible(ea);
      if (bWake) t.l2bWake |= 1u << p;
      if (aWake) t.l2aWake |= 1u << p;
      wake(2 * NLD + p, bWake ? eb.dest : ea.dest, aWake || bWake);
    }
    for (unsigned m = 0; m < NWBP; ++m) {
      const auto& e = q.loads[t.wbpIdx[m]];
      wake(3 * NLD + m, m < t.wbpSelectCount ? e.dest : 0, m < t.wbpCount && !e.pf && eligible(e));
    }

    for (uint64_t work = in.dcs_valid ? q.issued : 0; work;) {
      unsigned i = take(work);
      const auto& s = q.stores[i];
      for (unsigned p = 0; p < NST; ++p) {
        if (!has(in.dcs_valid, p)) continue;
        unsigned id = dcs_req_id(in.dcs_req_id, p);
        if (id != i && !(s.follower && id == s.leader)) continue;
        t.storeResponse |= bit(i);
        t.storeReplayType[i] = lane(in.dcs_replay, NST, 2, p);
      }
      if (has(t.storeResponse, i) && t.storeReplayType[i] == REPLAY_HIT) t.storeRspHit |= bit(i);
    }
    t.storeEligible = t.committedWindow & q.committed & ~(q.done | q.issued | t.storeRspHit | q.mmwStore);
    out.u_drain__d_elig = t.storeEligible;
    // <<< END OF YOUR PHASE 2 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_3(const In_3& in, const Q& q, Tmp& t, Out_3& out) {
    // >>> YOUR PHASE 3 OUTPUTS: write exactly these 4 outputs:
    //   dcl_req_addr dcl_req_replay dcl_req_valid u_drain__d_rdy
    //   inputs that become readable at this phase (28):
    //     dcl_data dcl_replay dtlb_walk_next_v dtlb_walk_next_vpn fill_line mmu_paddr mmu_paddr_m1 mmu_paddr_p1
    //     mmu_result mmu_valid u_drain__dr_mmio u_drain__st_set u_l1__dtlb_pf_page_set u_l1__dtlb_pf_page_vpn
    //     u_l1__l_hit u_l1__l_mmio u_l1__l_paddr u_l1__l_paddr_m1 u_l1__l_paddr_p1 u_l1__l_tlb u_l1__pf_any
    //     u_l1__pf_xans_line u_l1__pf_xans_v u_l1__tl_l u_l1__tl_s u_l1__tl_s_m1 u_l1__tl_s_miss u_l1__tl_s_p1
    using namespace lp_core_glue_v;
    out.dcl_req_addr = in.u_l1__l_paddr;
    out.dcl_req_valid = out.dcl_req_replay = 0;
    for (unsigned p = 0; p < NLD; ++p) {
      auto l = u_l1__l1(in.u_l1__l1, p);
      bool bloom = !l.replay() && q.bloom.bit((l.vaddr() >> 3) & 255);
      bool launch = l.v() && lane(in.u_l1__l_hit, NLD, 1, p) && !lane(in.u_l1__l_mmio, NLD, 1, p) &&
                    !has(in.ld_retry_busy, p) && !bloom;
      if (launch) t.launch |= 1u << p;
      if (launch && !has(t.killed, l.ldq())) {
        out.dcl_req_valid |= 1u << p;
        if (q.loads[l.ldq()].replay != REPLAY_HIT) out.dcl_req_replay |= 1u << p;
      }
    }
    out.u_drain__d_rdy = t.storeEligible;
    for (uint64_t work = t.storeEligible; work;) {
      unsigned i = take(work);
      const auto& s = q.stores[i];
      if (s.wait > 1 && !(in.fill_valid && s.replay == REPLAY_MSHR_HIT && (s.pa >> 6) == in.fill_line))
        out.u_drain__d_rdy &= ~bit(i);
    }
    // <<< END OF YOUR PHASE 3 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_next(const In& in, const Q& q, const Tmp& t, D& d) {
    // >>> YOUR NEXT STATE: d == q on entry; write only the registers that change (arrays: d.a.at(i) = v); read q, not d
    using namespace lp_core_glue_v;
    advanceStores(in, q, t, d);
    advanceLoads(in, q, t, d);
    unsigned head = q.head + t.retireCount;
    d.head = in.rst_n ? head & 63 : 0;
    d.headFlag = in.rst_n && (q.headFlag != (head >= 64));
    d.count = in.rst_n ? (t.countFl - t.retireCount) & 127 : 0;
    d.committedCount = in.rst_n ? (t.ccount - t.retireCount) & 127 : 0;

    d.uncValid = in.rst_n && (t.preStore || in.u_drain__st_set);
    if (in.u_drain__st_set) {
      d.uncLoad = false; d.uncIdx = in.u_drain__st_idx;
      d.uncAddr = in.u_drain__st_addr; d.uncData = in.u_drain__st_wdata; d.uncF3 = in.u_drain__st_func3;
    } else if (t.newLoad) {
      d.uncLoad = true; d.uncIdx = t.uncIdx;
      d.uncAddr = q.loads[t.uncIdx].pa; d.uncF3 = q.loads[t.uncIdx].f3;
    }
    if (!in.rst_n || in.rb_flush || in.dec_mispred) { d.scReq = false; d.scIdx = 0; }
    else if (q.scReq && has(t.alive & q.storeWbp & q.scStore, q.scIdx)) d.scReq = !t.scFire;
    else { d.scReq = t.scCandidateValid; d.scIdx = t.scCandidate; }

    bool reservation = q.reservation, spec = q.reservationSpec;
    if (spec) for (unsigned work = in.cm_valid; work; work &= work - 1) {
      unsigned p = first(work);
      if (cm_rob_idx(in.cm_rob_idx, p) == q.reservationRob && has(in.cm_rob_flag, p) == q.reservationFlag) spec = false;
    }
    int lr = t.lrPending >= 0 ? t.lrPending : t.scGo ? -1 : t.lrDirect;
    unsigned rob = q.reservationRob;
    bool flag = q.reservationFlag;
    if (t.scGo) reservation = spec = false;
    if (lr >= 0) {
      const auto& e = q.loads[lr];
      reservation = spec = true; rob = e.rob; flag = e.flag;
      d.reservationAddr = e.pa;
    } else if (t.lrDirect >= 0) {
      const auto& e = q.loads[t.lrDirect];
      d.reservationAddr = e.pa; rob = e.rob; flag = e.flag;
    }
    d.reservationRob = rob; d.reservationFlag = flag;
    d.reservation = in.rst_n && reservation && !in.u_l1__pf_any &&
                    !(in.dec_mispred && spec && younger(rob, flag, in.dec_rob_idx, in.dec_rob_flag));
    d.reservationSpec = d.reservation && spec;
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
    { llmcpp::DArrSync s_; d = q; }
    ph_next(in, q, t, d);
  }
  void seq() { llmcpp::DArrSync s_; q = d; }
  // >>> OPTIONAL care rule: payload outputs compared only while their valid is set (never valids/readies/control)
  // static void care(const Out& ref, Care& c) { if (!ref.x_valid) c.x_bits_y = false; }
  // <<< END OF OPTIONAL care rule
};
static_assert(std::is_same_v<lp_core_glue::In, lp_core_glue_In> && std::is_same_v<lp_core_glue::Out, lp_core_glue_Out> && lp_core_glue::kFrameV3, "lp_core_glue: the generated frame was changed");
