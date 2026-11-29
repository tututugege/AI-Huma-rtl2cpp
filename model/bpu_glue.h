// bpu_glue model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module bpu__glue (the module bpu with its child units cut out; their ports are the child__port fields), cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/bpu_glue_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/bpu_glue_ports.h"
#include "gen/bpu_glue_views.h"   // named views of the packed ports (tools/port_views.py)
struct bpu_glue {
  using In = bpu_glue_In; using Out = bpu_glue_Out; using Care = bpu_glue_Care; using Out_S = bpu_glue_Out_S;
  using In_0 = bpu_glue_In_0; using Out_0 = bpu_glue_Out_0;
  static constexpr bool kFrameV3 = true;
  struct Q {
      // >>> YOUR REGISTERS: small registers as plain fields (default 0); every array as llmcpp::DArr<Elem, N> (read q.a[i], write d.a.at(i) = v)
    using Checkpoint = llmcpp::BV<306>;
    using History = llmcpp::BV<216>;
    struct Pred {
      uint64_t next{}, rasValue{};
      uint8_t symbol{}, rasOp{};
      bool hit{}, taken{};
    };
    struct Ahead {
      // Per-slot metadata: [37:34] provider, [33] way, [32:31] pred/alt,
      // [30:29] base counter, [28:26] provider counter, [25:24] usefulness.
      uint64_t slot[4]{};
      uint8_t direction[4]{}; // provider direction, tagged alternate, alternate direction, use alternate
      uint64_t itt{};
    };
    struct Key {
      uint64_t base{};
      llmcpp::u128 fold{};
      bool valid{};
    };
    struct Block {
      uint64_t base{}, prevBase{};
      Key key{};
      Checkpoint ck{};
      Pred guess{};
      Ahead ahead{};
      bool valid{}, sequential{}, aheadValid{};
    };
    struct RawAhead {
      llmcpp::u128 tage[6]{};
      uint64_t itt[4]{};
      uint8_t tageSuppressed{}, ittSuppressed{};
    };
    struct Entry {
      uint64_t slot[4]{}; // RTL 50-bit branch slots, indexed by physical slot number
      uint32_t tag{};
      bool valid{};
      bool operator==(const Entry&) const = default;
    };
    struct Set { Entry way[4]{}; };
    struct MainWrite { Entry entry{}; unsigned set{}, way{}; bool valid{}; };
    struct Repair { Checkpoint ck{}; uint64_t base{}; unsigned id{}, epoch{}; bool valid{}; };
    struct PdEntry { Checkpoint ck{}; uint64_t base{}; };
    struct Clear { uint64_t base{}, pc{}; bool valid{}; };
    template<class Value> struct Bypass {
      struct Item { unsigned key{}; Value value{}; };
      llmcpp::DArr<Item, 8> entries;
      unsigned valid{}, next{};
    };

    uint64_t pc{}, prevBase{};
    unsigned blockId{}, epoch{};
    Block s1{}, s2{};
    Key launchKey{}, aheadKey{};
    RawAhead rawRead{}, aheadRaw{}, selfRaw{};
    bool selfValid{}, resetActive{}, hasRun{};
    uint64_t useAlt{};
    unsigned lfsr{}, trainCount{}, agePending{}, ageRow{}, ageSlot{}, sweep{}, clearedRows{};
    llmcpp::DArr<llmcpp::u128, 6 * 2048> tage;
    llmcpp::DArr<uint64_t, 4 * 512> itt;
    Bypass<unsigned> tageBypass;

    llmcpp::DArr<Set, 64> micro;
    llmcpp::DArr<Set, 1024> main;
    llmcpp::DArr<uint8_t, 64> microPlru;
    llmcpp::DArr<uint8_t, 1024> mainPlru;
    Bypass<MainWrite> mainBypass;
    Set mainBank0{}, mainBank1{}, clearSnapshot{};
    unsigned mainReadBank{};
    MainWrite buffered{};
    Clear pendingClear{}, activeClear{};

    llmcpp::DArr<Repair, 256> repairs;
    Repair repairRead{};
    llmcpp::DArr<PdEntry, 32> pd;
    unsigned pdHead{}, pdTail{}, pdCount{};
      // <<< END OF YOUR REGISTERS
  };
  using D = Q;
  struct Tmp {
      // >>> YOUR PER-CYCLE VALUES: reset every cycle before ph_state; written by a phase, read by later phases / ph_next
    Q::Pred final{}, guess{};
    Q::Ahead ahead{};
    const Q::Entry* mainHit{};
    bool diff{}, delivered{}, override{}, issue{}, pdRestore{}, repair{}, aheadValid{};
      // <<< END OF YOUR PER-CYCLE VALUES
  };
    // >>> YOUR HELPERS: static functions shared by the phases
  using Pred = Q::Pred;
  using Entry = Q::Entry;
  using Ahead = Q::Ahead;
  using Checkpoint = Q::Checkpoint;
  static constexpr uint64_t targetMask = (1ull << bpu_glue_v::FTB_VA_BITS) - 1;
  static constexpr uint64_t slotValid = 1ull << 49;
  // BR_IDIRECT is not exported by the generated views.
  static constexpr unsigned indirectJump = 3;

  static unsigned bits(uint64_t x, unsigned shift, unsigned mask) { return (x >> shift) & mask; }
  static unsigned offset(uint64_t slot) { return bits(slot, 45, 15); }
  static unsigned branchType(uint64_t slot) { return bits(slot, 40, 7); }
  static unsigned counter(uint64_t slot) { return bits(slot, 38, 3); }
  static bool carried(uint64_t slot) { return (slot & (1ull << 44)) && offset(slot) == 0; }
  static bool isIndirect(unsigned type) { return type == indirectJump || type == bpu_glue_v::BR_ICALL; }
  static unsigned rasOp(unsigned type) {
    using namespace bpu_glue_v;
    return type == BR_CALL || type == BR_ICALL ? 1 : type == BR_RET ? 2 : 0;
  }
  static uint64_t unpackTarget(uint64_t target) {
    const uint64_t signedBit = 1ull << 38;
    return (((target & targetMask) << 1) ^ signedBit) - signedBit;
  }
  static uint64_t boundary(uint64_t base) {
    const uint64_t end = base + bpu_glue_v::NLANE * bpu_glue_v::SLOT_BYTES;
    return (base ^ end) >> 12 ? end & ~4095ull : end;
  }
  static unsigned historySymbol(uint64_t pc, uint64_t target) {
    const uint64_t word = pc >> 1;
    uint32_t x = word ^ (target >> 1) ^ (word >> 7);
    x ^= x >> 24;
    x ^= x >> 12;
    x ^= x >> 6;
    return (x ^ (x >> 3)) & 7;
  }
  static llmcpp::u128 keyFold(const uint64_t* w, unsigned start = 0) {
    const llmcpp::u128 high = bpu_glue_v::pv_get(w, start + 64, 8);
    return bpu_glue_v::pv_get(w, start, 64) | (high << 64);
  }
  static llmcpp::BV<224> histCk(const Checkpoint& ck) {
    llmcpp::BV<224> result{};
    for (unsigned i = 0; i < 3; ++i) result.w[i] = bpu_glue_v::pv_get(ck.w, 82 + 64*i, 64);
    result.w[3] = bpu_glue_v::pv_get(ck.w, 274, 32);
    return result;
  }
  static llmcpp::u128 rasCk(const Checkpoint& ck) {
    const llmcpp::u128 high = ck.w[1] & 0x3ffff;
    return ck.w[0] | (high << 64);
  }
  static unsigned hashSet(uint64_t pc, unsigned width) {
    const uint32_t word = pc >> 1;
    return (word ^ (word >> width)) & ((1u << width) - 1);
  }
  static unsigned hashTag(uint64_t pc, unsigned width, unsigned tagWidth) {
    const uint32_t word = pc >> 1;
    return (word >> width) & ((1u << tagWidth) - 1);
  }
  static int lookup(const Q::Set& set, unsigned tag) {
    for (int way = 0; way < 4; ++way) if (set.way[way].valid && set.way[way].tag == tag) return way;
    return -1;
  }
  static unsigned victim(unsigned tree) { return tree & 1 ? 2 + (tree >> 2) : (tree >> 1) & 1; }
  static unsigned touch(unsigned tree, unsigned way) {
    return way < 2 ? (tree & 4) | 1 | ((way == 0) << 1) : (tree & 2) | ((way == 2) << 2);
  }
  static unsigned sat(unsigned value, unsigned max, bool up) {
    return up ? value + (value < max) : value - (value != 0);
  }
  template<class Value>
  static int bypassFind(const Q::Bypass<Value>& cam, unsigned key, unsigned exclude = 0) {
    for (unsigned mask = cam.valid & ~exclude; mask; mask &= mask - 1) {
      const int i = __builtin_ctz(mask);
      if (cam.entries[i].key == key) return i;
    }
    return -1;
  }
  template<class Value>
  static unsigned bypassPut(Q::Bypass<Value>& dest, int found, unsigned key, const Value& value) {
    const unsigned i = found < 0 ? dest.next : found;
    if (found < 0) {
      dest.valid |= 1u << i;
      dest.next = (i + 1) & 7;
    }
    dest.entries.at(i) = {key, value};
    return 1u << i;
  }
  static unsigned aheadIndex(uint64_t keyBase, llmcpp::u128 fold, unsigned table, unsigned shift, unsigned mask) {
    const uint32_t word = keyBase >> 1;
    return (word ^ (word >> shift) ^ (fold >> (12 * table))) & mask;
  }
  static unsigned aheadTag(uint64_t keyBase, uint64_t base, const uint64_t* folds, unsigned foldStart,
                           uint64_t prevBase, bool self, unsigned table, unsigned shift, unsigned mask) {
    const uint32_t word = base >> 1;
    const unsigned salt = self ? (shift == 11 ? 0x555 : 0x2aa) : (prevBase >> 1) ^ (prevBase >> 7);
    const unsigned h1 = bpu_glue_v::pv_get(folds, foldStart + 72 + 12*table, 12);
    const unsigned h2 = bpu_glue_v::pv_get(folds, foldStart + 144 + 12*table, 12);
    return (word ^ (word >> shift) ^ (keyBase >> 1) ^ h1 ^ (h2 << 1) ^ salt) & mask;
  }
  static constexpr unsigned ittHistory[4] = {1, 2, 3, 5};
  static unsigned chooserIndex(uint64_t base, uint64_t keyBase) {
    const uint32_t word = base >> 1;
    return ((word ? word : keyBase >> 1) >> 2) & 15;
  }
  static Ahead selectAhead(const Q::RawAhead& raw, bool valid, uint64_t keyBase, uint64_t base,
                           const uint64_t* folds, unsigned foldStart, uint64_t prevBase, bool self, uint64_t useAlt) {
    Ahead result{};
    for (auto& slot : result.slot) slot = 6ull << 34;
    if (!valid) return result;
    const bool useWeakAlternate = bits(useAlt, 4 * chooserIndex(base, keyBase), 15) <= 8;
    unsigned tags[6];
    for (unsigned t = 0; t < 6; ++t) tags[t] = aheadTag(keyBase, base, folds, foldStart, prevBase, self, t, 11, 2047);
    for (unsigned s = 0; s < 4; ++s) {
      unsigned provider = 6, way = 0, count = 0, useful = 0, allUseful = 0, direction = 0;
      for (int t = 5; t >= 0; --t) {
        if (raw.tageSuppressed & (1u << t)) {
          allUseful |= 5u << (4*t);
          continue;
        }
        const unsigned pair = raw.tage[t] >> (32*s);
        const unsigned low = pair & 65535, high = pair >> 16;
        allUseful |= ((low >> 14) | ((high >> 14) << 2)) << (4*t);
        if (direction & 4) continue;
        const bool loMatch = bits(low, 3, 2047) == tags[t];
        if (!loMatch && bits(high, 3, 2047) != tags[t]) continue;
        const unsigned lane = loMatch ? low : high;
        if (provider == 6) {
          provider = t;
          way = !loMatch;
          count = lane & 7;
          useful = lane >> 14;
          direction = ((count >= 4) << 3) | (useWeakAlternate && !useful && (count == 3 || count == 4));
        } else {
          direction |= 4 | ((lane & 4) >> 1);
        }
      }
      result.direction[s] = direction;
      result.slot[s] = (uint64_t{provider} << 34) | (uint64_t{way} << 33) |
                       (uint64_t{count} << 26) | (uint64_t{useful} << 24) | allUseful;
    }
    using namespace bpu_glue_v;
    const auto meta = itt_meta_t_w{&result.itt, 0};
    unsigned validMask = 0, usefulMask = 0;
    for (unsigned t = 0; t < 4; ++t) {
      if (raw.ittSuppressed & (1u << t)) continue;
      const auto e = raw.itt[t];
      usefulMask |= bits(e, 38, 1) << t;
      if (!(e >> 51)) continue;
      validMask |= 1u << t;
      if (bits(e, 41, 1023) == aheadTag(keyBase, base, folds, foldStart, prevBase, self, ittHistory[t], 10, 1023)) {
        meta.hit(1);
        meta.hit_k(t);
        meta.conf(bits(e, 39, 3));
        meta.target(e);
      }
    }
    meta.valid_mask(validMask);
    meta.u_mask(usefulMask);
    return result;
  }

  // The same earliest-taken selection serves S0 and S2. S2 also emits
  // each slot's direction and updates the training record, even on bubbles.
  template<bool Main>
  static Pred predict(uint64_t base, const Entry* entry, bool aheadValid, Ahead& ahead,
                      bool rasNonempty, uint64_t rasTop, Out_S* out = nullptr) {
    using namespace bpu_glue_v;
    Pred pred{};
    pred.next = boundary(base);
    pred.hit = entry != nullptr;
    if (!entry) return pred;
    const unsigned slots = pred.next ? ((pred.next - base + 1) & 63) >> 1 : 0;
    unsigned bestOffset = 16;
    uint64_t winner = 0;
    for (unsigned s = 0; s < FTB_SLOTS; ++s) {
      const auto slot = entry->slot[s];
      if constexpr (!Main) { if (!(slot & slotValid)) continue; }
      const unsigned off = offset(slot), ctr = counter(slot), provider = ahead.slot[s] >> 34;
      const unsigned dirs = ahead.direction[s];
      const bool baseDir = ctr >= 2;
      const bool alt = aheadValid && (dirs & 4) ? (dirs & 2) != 0 : baseDir;
      const bool direction = !aheadValid || provider >= EX_TN ? baseDir : (dirs & 1) ? alt : (dirs & 8) != 0;
      const bool inRange = carried(slot) ? pred.next && (base >> 1) : off < slots;
      const bool taken = (slot & slotValid) && inRange && (branchType(slot) != BR_DIRECT || direction);
      if constexpr (Main) {
        auto& meta = ahead.slot[s];
        meta = (meta & ~(15ull << 29)) | (uint64_t{direction} << 32) | (uint64_t{alt} << 31) | (uint64_t{ctr} << 29);
        if (provider >= EX_TN) meta = (meta & ~(7ull << 26)) | (uint64_t{ctr} << 26);
        if ((slot & slotValid) && off < slots) {
          const unsigned mask = 1u << off;
          out->out_pred_dir = (out->out_pred_dir & ~mask) | (taken ? mask : 0);
          out->out_alt_pred = (out->out_alt_pred & ~mask) | (alt ? mask : 0);
          out_pcpn_set(out->out_pcpn, off, aheadValid && provider < EX_TN ? (provider < TN ? provider : TN-1) : TN);
        }
      }
      if (taken && off < bestOffset) { bestOffset = off; winner = slot; }
    }
    if (bestOffset == 16) return pred;
    const auto type = branchType(winner);
    const uint64_t branchPc = carried(winner) ? base - SLOT_BYTES : base + SLOT_BYTES*bestOffset;
    constexpr auto microMask = (1ull << FTB_S0_TGT_B) - 1;
    const auto target = Main ? winner : ((base >> 1) & ~microMask) | (winner & microMask);
    const auto ittMeta = itt_meta_t{&ahead.itt, 0};
    pred.next = type == BR_RET && rasNonempty ? rasTop :
                isIndirect(type) && aheadValid && ittMeta.hit() ? unpackTarget(ittMeta.target()) : unpackTarget(target);
    pred.taken = true;
    pred.symbol = historySymbol(branchPc, pred.next);
    pred.rasOp = rasOp(type);
    if (pred.rasOp == 1) pred.rasValue = branchPc + (bits(winner, 43, 1) ? 2 : 4);
    return pred;
  }

  static bool predictionDiffers(const Pred& a, const Pred& b) {
    return a.next != b.next || a.taken != b.taken || a.symbol != b.symbol || a.rasOp != b.rasOp ||
           (a.rasOp == 1 && a.rasValue != b.rasValue);
  }
  static void packRecord(const Q& q, const Ahead& ahead, bool self, const Entry* entry, unsigned way, Out_S& out) {
    using namespace bpu_glue_v;
    auto& data = out.u_brq__rec_wr_data;
    data = {};
    const auto rec = u_brq__rec_wr_data_w(data);
    const auto& s2 = q.s2;
    rec.valid(1);
    rec.id(q.blockId);
    rec.base(s2.base);
    // The generated ex_fh accessor is limited to 64 bits, but each row is 72.
    for (unsigned i = 0; i < 3; ++i) pv_put(data.w, 631 + 64*i, 64, pv_get(s2.ck.w, 82 + 64*i, 64));
    pv_put(data.w, 823, 24, pv_get(s2.ck.w, 274, 24));
    rec.ah_v(s2.aheadValid);
    rec.ah_self0(self);
    rec.ah_key_base(s2.key.base);
    rec.prev_base(s2.prevBase);
    pv_put(data.w, 429, 64, s2.key.fold);
    pv_put(data.w, 493, 8, s2.key.fold >> 64);
    const auto meta = rec.ftb1_meta();
    if (entry) {
      meta.hit(1);
      meta.way(way);
      const auto ent = meta.ent();
      ent.valid(entry->valid);
      ent.tag(entry->tag);
      for (unsigned s = 0; s < 4; ++s) ent.s(s, entry->slot[s]);
    }
    data.w[0] = ahead.itt;
    for (unsigned s = 0; s < 4; ++s) rec.ah_meta().ex_tage(s, ahead.slot[s]);
  }

  struct Training {
    Q::MainWrite write{};
    int slot{-1};
    unsigned keyTag{};
    bool slotMetaValid{};
  };
  static Training mainTraining(const In& in, const Q& q, bpu_glue_v::ftb_br_upd_t branch) {
    using namespace bpu_glue_v;
    Training result{};
    if (!in.u_brq__upd_en) return result;
    auto& wr = result.write;
    wr.set = hashSet(in.u_brq__upd_start, 10);
    const auto tag = hashTag(in.u_brq__upd_start, 10, FTB_S1_TAG_W);
    result.keyTag = tag;
    const auto meta = u_brq__upd_ftb1_meta(in.u_brq__upd_ftb1_meta);
    const auto metaEntry = meta.ent();
    const int bypass = bypassFind(q.mainBypass, (wr.set << FTB_S1_TAG_W) | tag);
    bool hit = false;
    if (bypass >= 0) {
      const auto& saved = q.mainBypass.entries[bypass].value;
      wr.way = saved.way;
      hit = saved.entry.valid && saved.entry.tag == tag;
      wr.entry = saved.entry;
    } else if (meta.hit()) {
      wr.way = meta.way();
      wr.entry.tag = metaEntry.tag();
      wr.entry.valid = metaEntry.valid();
      for (unsigned s = 0; s < 4; ++s) wr.entry.slot[s] = metaEntry.s(s);
      hit = true;
    } else {
      wr.way = victim(q.mainPlru[wr.set]);
    }
    if (!hit) {
      wr.entry = {};
      wr.entry.valid = true;
      wr.entry.tag = tag;
    }
    const auto old = wr.entry;
    const unsigned off = branch.offset(), type = branch.br_type();
    const bool taken = branch.actual_dir();
    int match = -1, free = -1, replace = 3;
    unsigned weakest = 4;
    for (int s = 0; s < 4; ++s) {
      const auto slot = old.slot[s];
      if (!(slot & slotValid)) { if (free < 0) free = s; continue; }
      if (match < 0 && offset(slot) == off) match = s;
      if (branchType(slot) == BR_DIRECT && counter(slot) < weakest) {
        weakest = counter(slot);
        replace = s;
      }
    }
    result.slot = match >= 0 ? match : free >= 0 ? free : (taken || type != BR_DIRECT ? replace : -1);
    if (result.slot >= 0) {
      const auto s = result.slot;
      const unsigned ctr = type != BR_DIRECT ? 3 : match >= 0 ? sat(counter(old.slot[s]), 3, taken) : taken ? 2 : 1;
      const auto target = (match >= 0 && !taken ? old.slot[s] : branch.target() >> 1) & targetMask;
      wr.entry.slot[s] = slotValid | (uint64_t{off} << 45) | (branch.carried() << 44) | (branch.is_rvc() << 43) |
                         (uint64_t{type} << 40) | (uint64_t{ctr} << 38) | target;
      const auto recorded = metaEntry.s(s);
      result.slotMetaValid = meta.hit() && (recorded & slotValid) && offset(recorded) == off;
    }
    wr.valid = !hit || !(old == wr.entry);
    return result;
  }

  static bool clearSlot(Entry& entry, uint64_t base, uint64_t pc) {
    if (pc + 2 != base && pc < base) return false;
    const unsigned off = pc + 2 == base ? 0 : ((pc - base) >> 1) & 15;
    bool any = false;
    for (auto& slot : entry.slot) {
      if (!(slot & slotValid)) continue;
      if (offset(slot) == off) slot = 0;
      else any = true;
    }
    entry.valid = any;
    return true;
  }
  static void stepMicro(const In& in, const Q& q, const Tmp& t, const Training& training, bool actual,
                        const Q::Clear& clear, D& d) {
    using namespace bpu_glue_v;
    int writtenSet = -1, writtenWay = -1;
    Entry mirror{};
    const bool commit = in.u_brq__upd_en;
    const bool fastFill = t.delivered && t.mainHit && !q.s2.guess.hit && t.final.taken;
    if (commit || fastFill) {
      const uint64_t base = commit ? in.u_brq__upd_start : q.s2.base;
      const auto& src = commit ? training.write.entry : *t.mainHit;
      const unsigned set = hashSet(base, 6), tag = hashTag(base, 6, FTB_S0_TAG_W);
      const auto& old = q.micro[set];
      const int hit = lookup(old, tag);
      mirror.tag = tag;
      constexpr auto lowTarget = (1ull << FTB_S0_TGT_B) - 1;
      for (unsigned s = 0; s < FTB_SLOTS; ++s) {
        const auto slot = src.slot[s];
        if (!(slot & slotValid)) continue;
        if (branchType(slot) == BR_RET || ((base ^ unpackTarget(slot)) >> (FTB_S0_TGT_B + 1)) == 0) {
          mirror.slot[s] = slot & (~targetMask | lowTarget);
          mirror.valid = true;
        }
      }
      if (hit >= 0 || (mirror.valid && (!commit || actual))) {
        writtenSet = set;
        writtenWay = hit;
        if (writtenWay < 0) {
          for (int w = 0; w < 4; ++w) if (!old.way[w].valid) { writtenWay = w; break; }
          if (writtenWay < 0) writtenWay = victim(q.microPlru[set]);
        }
        if (mirror.valid) d.microPlru.at(set) = touch(q.microPlru[set], writtenWay);
        d.micro.at(set).way[writtenWay] = mirror;
      }
    }
    if (!clear.valid || (clear.pc + 2 != clear.base && clear.pc < clear.base)) return;
    const unsigned set = hashSet(clear.base, 6), tag = hashTag(clear.base, 6, FTB_S0_TAG_W);
    const auto& old = q.micro[set];
    for (int way = 0; way < 4; ++way) {
      const auto& entry = writtenSet == set && writtenWay == way ? mirror : old.way[way];
      if (!entry.valid || entry.tag != tag) continue;
      auto updated = entry;
      clearSlot(updated, clear.base, clear.pc);
      d.micro.at(set).way[way] = updated;
      break;
    }
  }

  static void stepMain(const Q& q, const Training& training, const Q::Clear& clear, D& d) {
    using namespace bpu_glue_v;
    const auto& fresh = training.write;
    const unsigned readSet = hashSet(q.s1.base, 10);
    unsigned busy = q.s1.valid ? 1u << (readSet & 1) : 0u;
    const Q::MainWrite* write = nullptr;
    if (q.buffered.valid) {
      if (!(busy & (1u << (q.buffered.set & 1)))) write = &q.buffered;
      if (fresh.valid) d.buffered = fresh;
      else if (write) d.buffered.valid = false;
    } else if (fresh.valid) {
      if (busy & (1u << (fresh.set & 1))) d.buffered = fresh;
      else write = &fresh;
    }
    const Q::MainWrite* forward = fresh.valid ? &fresh : nullptr;
    if (fresh.valid) d.mainPlru.at(fresh.set) = touch(q.mainPlru[fresh.set], fresh.way);
    if (write) busy |= 1u << (write->set & 1);
    if (q.s1.valid) {
      const unsigned bank = readSet & 1;
      d.mainReadBank = bank;
      (bank ? d.mainBank1 : d.mainBank0) = q.main[readSet];
    }

    Q::MainWrite cleared{};
    d.activeClear.valid = false;
    if (q.activeClear.valid) {
      const auto& active = q.activeClear;
      const auto tag = hashTag(active.base, 10, FTB_S1_TAG_W);
      const int way = lookup(q.clearSnapshot, tag);
      if (way >= 0) {
        cleared.entry = q.clearSnapshot.way[way];
        if (clearSlot(cleared.entry, active.base, active.pc)) {
          cleared.set = hashSet(active.base, 10);
          cleared.way = way;
          const unsigned bank = 1u << (cleared.set & 1);
          if (!write && !fresh.valid && !(busy & bank)) {
            write = forward = &cleared;
            busy |= bank;
          } else d.activeClear.valid = true;
        }
      }
    }
    const auto& request = q.pendingClear.valid ? q.pendingClear : clear;
    bool consumed = false;
    if (request.valid && !d.activeClear.valid) {
      const unsigned set = hashSet(request.base, 10), bank = set & 1;
      if (!(busy & (1u << bank))) {
        consumed = true;
        d.activeClear = request;
        d.clearSnapshot = q.main[set];
        (bank ? d.mainBank1 : d.mainBank0) = q.main[set];
      }
    }
    if (clear.valid && (!consumed || q.pendingClear.valid)) d.pendingClear = clear;
    else d.pendingClear.valid = q.pendingClear.valid && !consumed;
    if (forward) {
      const unsigned tag = forward == &cleared ? hashTag(q.activeClear.base, 10, FTB_S1_TAG_W) : training.keyTag;
      // Commit metadata carries the original tag even in a stale way; use the lookup key, not that payload.
      const unsigned key = (forward->set << FTB_S1_TAG_W) | tag;
      bypassPut(d.mainBypass, bypassFind(q.mainBypass, key), key, *forward);
    }
    if (write) {
      auto entry = write->entry;
      entry.tag &= (1u << FTB_S1_TAG_W) - 1;
      d.main.at(write->set).way[write->way] = entry;
    }
  }

  struct AheadKey {
    uint64_t base{}, keyBase{}, prevBase{};
    llmcpp::u128 fold{};
    const uint64_t* history{};
    bool self{};
  };
  struct TageWrite { unsigned row{}, way{}, value{}, mask{}; };
  static unsigned tageBypassKey(unsigned table, unsigned slot, unsigned row, unsigned way) {
    return (table << 14) | (slot << 12) | (row << 1) | way;
  }
  static void trainTage(const Q& q, D& d, const AheadKey& key, unsigned slot, unsigned baseCtr, bool actual,
                        bool metaValid, uint64_t meta, TageWrite (&writes)[6]) {
    const unsigned provider = metaValid ? bits(meta, 34, 15) : 6;
    const unsigned providerWay = bits(meta, 33, 1);
    const bool alt = metaValid ? bits(meta, 31, 1) != 0 : baseCtr >= 2;
    const bool pred = metaValid ? bits(meta, 32, 1) != 0 : baseCtr >= 2;
    const bool miss = !metaValid || pred != actual;
    const unsigned start = provider == 6 ? 0 : (provider + 1) & 15;
    unsigned freeMask = 0, freeWay = 0;
    unsigned decayWay[6]{}, decayUseful[6]{};
    for (unsigned t = 0; t < 6; ++t) {
      auto& wr = writes[t];
      if (t != provider && (!miss || t < start)) continue;
      wr.row = aheadIndex(key.keyBase, key.fold, t, 11, 2047);
      if (t == provider) {
        const unsigned camKey = tageBypassKey(t, slot, wr.row, providerWay);
        const int bypass = bypassFind(q.tageBypass, camKey);
        const unsigned value = bypass < 0 ? (bits(meta, 24, 3) << 3) | bits(meta, 26, 7) : q.tageBypass.entries[bypass].value;
        const unsigned count = value & 7, useful = value >> 3;
        const bool dir = count >= 4;
        const unsigned newCount = sat(count, 7, actual);
        const unsigned newUseful = dir == alt ? useful : sat(useful, 3, dir == actual);
        if (newCount != count || newUseful != useful) wr = {wr.row, providerWay, (newUseful << 14) | newCount, 0xc007};
        if ((count == 3 || count == 4) && dir != alt) {
          const unsigned shift = 4 * chooserIndex(key.base, key.keyBase);
          d.useAlt = (q.useAlt & ~(15ull << shift)) | (uint64_t{sat(bits(q.useAlt, shift, 15), 15, alt != actual)} << shift);
        }
        // If the wrapped start is zero (provider 15), there is no provider here.
        continue;
      }
      unsigned useful[2];
      for (unsigned way = 0; way < 2; ++way) {
        const int bypass = bypassFind(q.tageBypass, tageBypassKey(t, slot, wr.row, way));
        useful[way] = bypass >= 0 ? q.tageBypass.entries[bypass].value >> 3 : metaValid ? bits(meta, 4*t + 2*way, 3) : 0;
      }
      if (!useful[0] || !useful[1]) {
        freeMask |= 1u << t;
        if (!useful[0] && !useful[1] ? q.lfsr & 1 : useful[0] != 0) freeWay |= 1u << t;
      }
      unsigned way = useful[1] < useful[0];
      if (!useful[way]) way ^= 1;
      decayWay[t] = way;
      decayUseful[t] = useful[way];
    }
    int allocated = -1;
    if (freeMask) {
      const unsigned others = freeMask & (freeMask - 1);
      allocated = __builtin_ctz(others && !(q.lfsr & 3) ? others : freeMask);
      auto& wr = writes[allocated];
      wr.way = (freeWay >> allocated) & 1;
      const unsigned tag = aheadTag(key.keyBase, key.base, key.history, 0, key.prevBase, key.self, allocated, 11, 2047);
      wr.value = (tag << 3) | (actual ? 4 : 3);
      wr.mask = 0xffff;
    } else if (miss) {
      for (unsigned t = start; t < 6; ++t) {
        if (decayUseful[t]) writes[t] = {writes[t].row, decayWay[t], (decayUseful[t] - 1) << 14, 0xc000};
      }
    }
    unsigned overwritten = 0;
    if (provider < 6 && writes[provider].mask == 0xc007) {
      const auto& wr = writes[provider];
      const auto camKey = tageBypassKey(provider, slot, wr.row, wr.way);
      overwritten = bypassPut(d.tageBypass, bypassFind(q.tageBypass, camKey), camKey, ((wr.value >> 14) << 3) | (wr.value & 7));
    }
    if (allocated >= 0) {
      const auto& wr = writes[allocated];
      const auto camKey = tageBypassKey(allocated, slot, wr.row, wr.way);
      bypassPut(d.tageBypass, bypassFind(q.tageBypass, camKey, overwritten), camKey, wr.value & 7);
    }
    const unsigned lfsr = ((q.lfsr << 1) & 15) | (((q.lfsr >> 3) ^ (q.lfsr >> 2)) & 1);
    d.lfsr = lfsr ? lfsr : 1;
  }

  struct IttWrite { unsigned row{}; uint64_t entry{}; bool valid{}, clearUseful{}; };
  static uint64_t ittEntry(unsigned tag, unsigned confidence, bool useful, uint64_t target) {
    return (1ull << 51) | (uint64_t{tag} << 41) | (uint64_t{confidence} << 39) | (uint64_t{useful} << 38) | target;
  }
  static void trainItt(const AheadKey& key, uint64_t target, bpu_glue_v::itt_meta_t meta, IttWrite (&writes)[4]) {
    const bool hit = meta.hit();
    const unsigned provider = meta.hit_k(), count = meta.conf();
    const unsigned useful = meta.u_mask();
    const bool correct = hit && meta.target() == target;
    const auto plan = [&](unsigned t, unsigned ctr, bool u, uint64_t tgt) {
      const auto tag = aheadTag(key.keyBase, key.base, key.history, 0, key.prevBase, key.self, ittHistory[t], 10, 1023);
      writes[t] = {aheadIndex(key.keyBase, key.fold, ittHistory[t], 10, 511), ittEntry(tag, ctr, u, tgt), true, false};
    };
    if (hit && (!correct || count < 3 || !(useful & (1u << provider)))) {
      if (correct) plan(provider, sat(count, 3, true), true, target);
      else if (count <= 1) plan(provider, 1, false, target);
      else plan(provider, count - 1, false, meta.target());
    }
    if (correct) return;
    const unsigned start = hit ? provider + 1 : 0;
    const unsigned free = (15u & ~((1u << start) - 1)) & ~(useful & meta.valid_mask());
    if (free) plan(__builtin_ctz(free), 1, false, target);
    else for (unsigned t = start; t < 4; ++t) writes[t] = {aheadIndex(key.keyBase, key.fold, ittHistory[t], 10, 511), 0, true, true};
  }

  static void stepAhead(const In& in, const Q& q, const Tmp& t, const Training& training,
                        bpu_glue_v::ftb_br_upd_t branch, D& d) {
    using namespace bpu_glue_v;
    const bool read = !in.refetch && (t.override || in.icache_read_ready);
    const bool hasContext = in.u_brq__upd_en && (in.u_brq__upd_ah_v || in.u_brq__upd_ah_self0);
    const bool updateTage = hasContext && branch.br_type() == BR_DIRECT && training.slot >= 0;
    const bool updateItt = hasContext && isIndirect(branch.br_type()) && branch.actual_dir();
    if (!read && !updateTage && !updateItt && !q.agePending) return;
    const uint64_t readBase = t.override ? q.s2.base : q.pc;
    const auto readFold = t.override ? keyFold(q.s2.ck.w, 82) : keyFold(in.u_spec__spec_ex_fh.w);
    if (read) d.launchKey = {readBase, readFold, true};
    TageWrite tageWrite[6]{};
    IttWrite ittWrite[4]{};
    if (updateTage || updateItt) {
      const bool self = !in.u_brq__upd_ah_v;
      const uint64_t base = in.u_brq__upd_start;
      const auto* history = in.u_brq__upd_ex_fh.w;
      const AheadKey key{base, self ? base : in.u_brq__upd_ah_key_base, self ? 0 : in.u_brq__upd_prev_base,
                         self ? keyFold(history) : in.u_brq__upd_ah_key_ex_fh, history, self};
      const auto meta = u_brq__upd_ah_meta(in.u_brq__upd_ah_meta);
      if (updateTage) {
        trainTage(q, d, key, training.slot, counter(training.write.entry.slot[training.slot]), branch.actual_dir(),
                  training.slotMetaValid, meta.ex_tage(training.slot), tageWrite);
      }
      if (updateItt) trainItt(key, (branch.target() >> 1) & targetMask, meta.itt(), ittWrite);
    }
    unsigned age = q.agePending, ageRow = q.ageRow, ageSlot = q.ageSlot;
    if (updateTage) {
      d.trainCount = q.trainCount + 1;
      if (!(d.trainCount & ((1u << EX_TAGE_URST) - 1))) {
        age = 63;
        d.ageRow = ageRow = (d.trainCount >> EX_TAGE_URST) & 2047;
        d.ageSlot = ageSlot = training.slot;
      }
    }
    if (read) d.rawRead.tageSuppressed = d.rawRead.ittSuppressed = 0;
    for (unsigned table = 0; table < 6; ++table) {
      const auto& wr = tageWrite[table];
      unsigned busy = 0;
      if (wr.mask) {
        const unsigned index = 2048*table + wr.row;
        const unsigned shift = 32*training.slot + 16*wr.way;
        const llmcpp::u128 mask = wr.mask, value = wr.value;
        d.tage.at(index) = (q.tage[index] & ~(mask << shift)) | (value << shift);
        busy = 1u << (wr.row & 3);
      }
      if (read) {
        const unsigned row = aheadIndex(readBase, readFold, table, 11, 2047);
        const unsigned bank = 1u << (row & 3);
        if (busy & bank) d.rawRead.tageSuppressed |= 1u << table;
        else { d.rawRead.tage[table] = q.tage[2048*table + row]; busy |= bank; }
      }
      if ((age & (1u << table)) && !(busy & (1u << (ageRow & 3)))) {
        const llmcpp::u128 mask = 0x80008000u;
        const unsigned index = 2048*table + ageRow;
        d.tage.at(index) = q.tage[index] & ~(mask << (32*ageSlot));
        age &= ~(1u << table);
      }
    }
    d.agePending = age;
    for (unsigned table = 0; table < 4; ++table) {
      const auto& wr = ittWrite[table];
      if (wr.valid) {
        const unsigned index = 512*table + wr.row;
        d.itt.at(index) = wr.clearUseful ? q.itt[index] & ~(1ull << 38) : wr.entry;
      }
      if (read) {
        const unsigned row = aheadIndex(readBase, readFold, ittHistory[table], 10, 511);
        if (wr.valid && ((row ^ wr.row) & 1) == 0) d.rawRead.ittSuppressed |= 1u << table;
        else d.rawRead.itt[table] = q.itt[512*table + row];
      }
    }
  }
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 14 outputs:
    //   fetch_address hold_n out_alt_pred out_blk_id out_pcpn out_pred_dir predict_next_fetch_address s2_base_pc
    //   u_brq__rec_wr_addr u_brq__rec_wr_data u_spec__h_ck u_spec__h_push_bits u_spec__r_ck u_spec__r_val
    using namespace bpu_glue_v;
    const auto& s2 = q.s2;
    const auto& set = q.mainReadBank ? q.mainBank1 : q.mainBank0;
    const int way = lookup(set, hashTag(s2.base, 10, FTB_S1_TAG_W));
    t.mainHit = way < 0 ? nullptr : &set.way[way];
    const bool self = !s2.aheadValid && q.selfValid;
    auto ahead = self ? selectAhead(q.selfRaw, true, s2.base, s2.base, s2.ck.w, 82, 0, true, q.useAlt) : s2.ahead;
    const auto ras = ras_ck_t{s2.ck.w, 0};
    out.out_pred_dir = out.out_alt_pred = 0;
    out.out_pcpn = 0x924924924924ull; // sixteen base-provider (TN) lanes
    t.final = predict<true>(s2.base, t.mainHit, s2.aheadValid || self, ahead, ras.cnt() != 0, ras.top(), &out);
    t.diff = s2.valid && predictionDiffers(t.final, s2.guess);
    out.fetch_address = q.pc;
    out.hold_n = q.s1.valid && q.s1.sequential;
    out.out_blk_id = q.blockId;
    out.predict_next_fetch_address = t.final.next;
    out.s2_base_pc = s2.base;
    out.u_brq__rec_wr_addr = q.blockId & ((1u << FTB_REC_W) - 1);
    packRecord(q, ahead, self, t.mainHit, way, out);
    out.u_spec__h_ck = histCk(s2.ck);
    out.u_spec__h_push_bits = t.final.symbol;
    out.u_spec__r_ck = rasCk(s2.ck);
    out.u_spec__r_val = t.final.rasValue;
    // <<< END OF YOUR STATE OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_0(const In_0& in, const Q& q, Tmp& t, Out_0& out) {
    // >>> YOUR PHASE 0 OUTPUTS: write exactly these 22 outputs:
    //   icache_read_valid override_squash_n override_valid s2_wr_req u_brq__rec_wr_en u_spec__g0_h_bits
    //   u_spec__g0_h_en u_spec__g0_r_op u_spec__g0_r_val u_spec__h_mode u_spec__h_push_en u_spec__hr_ck
    //   u_spec__hr_mode u_spec__hr_push_bits u_spec__hr_push_n u_spec__issue u_spec__r_mode u_spec__r_op
    //   u_spec__rr_ck u_spec__rr_mode u_spec__rr_op u_spec__rr_val
    //   inputs that become readable at this phase (47):
    //     actual_dir alt_pred base_pc blk_id br_type icache_read_ready next_rf_blk pcpn pd_flush pd_hbits pd_hn
    //     pd_nb_pc pd_nb_valid pd_ras_op pd_ras_val pd_valid pred_dir refetch refetch_address refetch_pd rf_blk
    //     rf_is_rvc rf_pc rf_type rf_valid rst_n target u_brq__commit_tq_free u_brq__commit_upd_free
    //     u_brq__upd_ah_key_base u_brq__upd_ah_key_ex_fh u_brq__upd_ah_meta u_brq__upd_ah_self0 u_brq__upd_ah_v
    //     u_brq__upd_br u_brq__upd_en u_brq__upd_ex_fh u_brq__upd_ftb1_meta u_brq__upd_pc u_brq__upd_prev_base
    //     u_brq__upd_start u_spec__spec_ck u_spec__spec_ex_fh u_spec__spec_ras_nonempty u_spec__spec_ras_top
    //     upd_is_rvc upd_valid
    using namespace bpu_glue_v;
    t.delivered = q.s2.valid && !in.refetch;
    t.override = t.delivered && t.diff;
    t.issue = !in.refetch && !t.override && in.icache_read_ready;
    t.aheadValid = !in.refetch && q.aheadKey.valid;
    t.ahead = selectAhead(q.aheadRaw, t.aheadValid, q.aheadKey.base, q.pc,
                          in.u_spec__spec_ex_fh.w, 0, q.prevBase, false, q.useAlt);
    const auto& micro = q.micro[hashSet(q.pc, 6)];
    const int way = lookup(micro, hashTag(q.pc, 6, FTB_S0_TAG_W));
    t.guess = predict<false>(q.pc, way < 0 ? nullptr : &micro.way[way], t.aheadValid, t.ahead,
                             in.u_spec__spec_ras_nonempty, in.u_spec__spec_ras_top);

    out.icache_read_valid = out.u_spec__issue = t.issue;
    out.override_valid = t.override;
    out.override_squash_n = t.override && q.s1.valid;
    out.s2_wr_req = out.u_brq__rec_wr_en = t.delivered;
    out.u_spec__g0_h_bits = t.guess.symbol;
    out.u_spec__g0_h_en = t.guess.taken;
    out.u_spec__g0_r_op = t.guess.rasOp;
    out.u_spec__g0_r_val = t.guess.rasValue;
    out.u_spec__h_mode = out.u_spec__r_mode = t.override ? M_CK : M_HOLD;
    out.u_spec__h_push_en = t.override && t.final.taken;
    out.u_spec__r_op = t.override ? t.final.rasOp : 0;

    t.pdRestore = in.refetch && in.refetch_pd && in.pd_valid && in.pd_flush && q.pdCount;
    const auto& repair = q.repairRead;
    const uint64_t diff = in.rf_pc - repair.base;
    t.repair = in.refetch && !t.pdRestore && in.rf_valid && repair.valid && repair.id == in.rf_blk &&
               repair.epoch == q.epoch && (diff == ~1ull || (diff < 32 && !(diff & 1)));
    const auto& ck = t.repair ? repair.ck : q.pd[q.pdHead].ck;
    out.u_spec__hr_ck = histCk(ck);
    out.u_spec__rr_ck = rasCk(ck);
    out.u_spec__hr_mode = out.u_spec__rr_mode = (t.pdRestore || t.repair) ? M_CK : M_ARCH;
    if (t.pdRestore) {
      out.u_spec__hr_push_n = in.pd_hn;
      out.u_spec__hr_push_bits = in.pd_hbits;
      out.u_spec__rr_op = in.pd_ras_op;
      out.u_spec__rr_val = in.pd_ras_val;
    } else if (t.repair) {
      const uint64_t next = in.rf_pc + (in.rf_is_rvc ? 2 : 4);
      out.u_spec__hr_push_n = in.rf_type != BR_DIRECT || in.refetch_address != next;
      out.u_spec__hr_push_bits = historySymbol(in.rf_pc, in.refetch_address);
      out.u_spec__rr_op = rasOp(in.rf_type);
      out.u_spec__rr_val = next;
    } else {
      out.u_spec__hr_push_n = out.u_spec__hr_push_bits = out.u_spec__rr_op = out.u_spec__rr_val = 0;
    }
    // <<< END OF YOUR PHASE 0 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_next(const In& in, const Q& q, const Tmp& t, D& d) {
    // >>> YOUR NEXT STATE: d == q on entry; write only the registers that change (arrays: d.a.at(i) = v); read q, not d
    using namespace bpu_glue_v;
    const bool pop = in.pd_valid && q.pdCount;
    const bool push = t.delivered && q.pdCount - pop < PQ_DEPTH;
    if (push) d.pd.at(q.pdTail) = {q.s2.ck, q.s2.base};
    if (!in.rst_n || in.refetch) {
      d.pdHead = d.pdTail = d.pdCount = 0;
    } else {
      d.pdHead = (q.pdHead + pop) & (PQ_DEPTH - 1);
      d.pdTail = (q.pdTail + push) & (PQ_DEPTH - 1);
      d.pdCount = q.pdCount - pop + push;
    }
    d.resetActive = !in.rst_n;
    if (!in.rst_n) {
      // SRAMs clear one row across all banks per reset edge. Read data holds.
      const unsigned sweep = q.sweep;
      d.sweep = (sweep + 1) & 511;
      // A fresh model is already zero. During a later reset, rows stay
      // zero after their first sweep pass because reset owns the write ports.
      if (q.hasRun && q.clearedRows < 512) {
        d.clearedRows = q.clearedRows + 1;
        d.main.at(2*sweep) = {};
        d.main.at(2*sweep + 1) = {};
        for (unsigned table = 0; table < EX_TN; ++table)
          for (unsigned bank = 0; bank < BPU_AH_TAGE_BANKS; ++bank)
            d.tage.at(EX_TAGE_SETS*table + BPU_AH_TAGE_BANKS*sweep + bank) = 0;
        if (q.clearedRows < 256) {
          for (unsigned table = 0; table < NITT; ++table)
            for (unsigned bank = 0; bank < BPU_ITT_BANKS; ++bank)
              d.itt.at(FTB_ITT_N*table + BPU_ITT_BANKS*(sweep & 255) + bank) = 0;
          d.repairs.at(sweep & 255) = {};
        }
      }
      if (q.hasRun && !q.resetActive) {
        for (unsigned set = 0; set < FTB_S0_SETS; ++set) {
          d.micro.at(set) = {};
          d.microPlru.at(set) = 0;
        }
        for (unsigned set = 0; set < FTB_S1_SETS; ++set) d.mainPlru.at(set) = 0;
      }
      if (q.s1.valid) d.mainReadBank = hashSet(q.s1.base, 10) & 1;
      d.pc = d.prevBase = d.blockId = d.epoch = 0;
      d.s1 = d.s2 = {};
      // Metadata flops have no reset, unlike the prediction blocks.
      d.s1.ahead = t.ahead;
      d.s2.ahead = q.s1.ahead;
      d.launchKey.valid = d.aheadKey.valid = d.selfValid = false;
      d.selfRaw = {};
      d.buffered.valid = d.activeClear.valid = d.pendingClear.valid = false;
      d.tageBypass.valid = d.tageBypass.next = d.mainBypass.valid = d.mainBypass.next = 0;
      d.lfsr = 8;
      d.useAlt = 0x7777777777777777ull;
      d.trainCount = d.agePending = d.ageSlot = d.ageRow = 0;
      d.rawRead.tageSuppressed = d.rawRead.ittSuppressed = 0;
      return;
    }

    d.hasRun = true;
    d.clearedRows = 0;
    const unsigned rfRead = in.next_rf_blk & (FTB_RF_REC_N - 1);
    const unsigned rfWrite = q.blockId & (FTB_RF_REC_N - 1);
    if (t.delivered) {
      const Q::Repair record{q.s2.ck, q.s2.base, q.blockId, q.epoch, true};
      d.repairs.at(rfWrite) = record;
      d.repairRead = rfRead == rfWrite ? record : q.repairs[rfRead];
      d.blockId = (q.blockId + 1) & ((1u << FTB_BLK_ID_W) - 1);
    } else d.repairRead = q.repairs[rfRead];

    const auto& pd = q.pd[q.pdHead];
    const Q::Clear clear{pd.base, in.pd_nb_pc, in.pd_valid && in.pd_nb_valid && q.pdCount};
    const auto branch = u_brq__upd_br(in.u_brq__upd_br);
    const auto training = mainTraining(in, q, branch);
    stepMain(q, training, clear, d);
    stepMicro(in, q, t, training, branch.actual_dir(), clear, d);
    stepAhead(in, q, t, training, branch, d);

    d.s2 = q.s1;
    d.s2.valid = q.s1.valid && !in.refetch && !t.override;
    d.s1 = {q.pc, q.prevBase, q.aheadKey, in.u_spec__spec_ck, t.guess, t.ahead, t.issue, d.s2.valid, t.aheadValid};
    d.selfValid = d.s2.valid && !q.s1.aheadValid && q.launchKey.valid && q.launchKey.base == q.s1.base;
    if (d.selfValid) d.selfRaw = q.rawRead;

    if (in.refetch) {
      d.pc = in.refetch_address;
      if (!t.pdRestore && !t.repair) d.epoch = (q.epoch + 1) & ((1u << EPOCH_W) - 1);
      d.launchKey.valid = d.aheadKey.valid = false;
      d.prevBase = 0;
    } else if (t.override) {
      d.pc = t.final.next;
      d.prevBase = q.s2.base;
      d.aheadKey.valid = false;
    } else if (in.icache_read_ready) {
      d.pc = t.guess.next;
      d.prevBase = q.pc;
      d.aheadKey = q.launchKey;
      d.aheadRaw = q.rawRead;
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
static_assert(std::is_same_v<bpu_glue::In, bpu_glue_In> && std::is_same_v<bpu_glue::Out, bpu_glue_Out> && bpu_glue::kFrameV3, "bpu_glue: the generated frame was changed");
