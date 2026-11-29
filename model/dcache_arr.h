// dcache_arr model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module dcache_arr, cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/dcache_arr_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/dcache_arr_ports.h"
#include "gen/dcache_arr_views.h"   // named views of the packed ports (tools/port_views.py)
struct dcache_arr {
  using In = dcache_arr_In; using Out = dcache_arr_Out; using Care = dcache_arr_Care; using Out_S = dcache_arr_Out_S;
  using In_0 = dcache_arr_In_0; using Out_0 = dcache_arr_Out_0;
  static constexpr bool kFrameV3 = true;
  struct Q {
      // >>> YOUR REGISTERS: small registers as plain fields (default 0); every array as llmcpp::DArr<Elem, N> (read q.a[i], write d.a.at(i) = v)
    // dcache_pkg::WAYS is DCACHE_WAYS_NUM (4); the generated WAYS
    // constant does not match the elaborated four-way ports.
    static constexpr int kWays = 4;
    static constexpr int kBanks = dcache_arr_v::BANKS;
    static constexpr int kRows = dcache_arr_v::ROWS;
    static constexpr int kSets = kBanks * kRows;
    using Line = llmcpp::BV<dcache_arr_v::LINE_BITS>;

    struct BankRead {
      llmcpp::BV<kWays * dcache_arr_v::LINE_BITS> lines;
      llmcpp::u128 tags;
    };
    llmcpp::DArr<Line, kSets * kWays> lines;
    llmcpp::DArr<uint32_t, kSets * kWays> tags;
    llmcpp::DArr<BankRead, kBanks> read;

    // One four-way mask each for valid, dirty and prefetch, low to high.
    llmcpp::DArr<uint16_t, kSets> flags;
    llmcpp::DArr<uint8_t, kSets> plru;
    bool control_live{};
    unsigned sweep_row{};
    unsigned written_rows{};
      // <<< END OF YOUR REGISTERS
  };
  using D = Q;
  struct Tmp {
      // >>> YOUR PER-CYCLE VALUES: reset every cycle before ph_state; written by a phase, read by later phases / ph_next
    uint8_t slot_set[dcache_arr_v::NSLOT];
    uint8_t control_row[dcache_arr_v::BANKS];
      // <<< END OF YOUR PER-CYCLE VALUES
  };
    // >>> YOUR HELPERS: static functions shared by the phases
    static constexpr int kWays = Q::kWays;
    static constexpr int kBanks = Q::kBanks;
    static constexpr int kSets = Q::kSets;
    static constexpr int kSlots = dcache_arr_v::NSLOT;
    static constexpr int kStores = dcache_arr_v::NST;
    static constexpr int kWords = dcache_arr_v::LINE_BITS / dcache_arr_v::DW;
    static constexpr int kTagBits = dcache_arr_v::TAG_W;
    static constexpr unsigned kWayMask = (1u << kWays) - 1;
    static constexpr int kDirtyShift = kWays;
    static constexpr int kPrefetchShift = 2 * kWays;

    static inline unsigned bank_of(unsigned set) { return set % kBanks; }
    static inline unsigned row_of(unsigned set) { return set / kBanks; }
    static inline unsigned set_at(unsigned bank, unsigned row) { return row * kBanks + bank; }
    static inline unsigned entry_at(unsigned set, unsigned way) { return set * kWays + way; }
    static inline unsigned line_offset(unsigned way) { return (kWays - 1 - way) * kWords; }

    static inline unsigned touch_plru(unsigned bits, unsigned way) {
      const unsigned child = way < 2 ? 2 : 4;
      return (bits & ~(1u | child)) | (way < 2) | ((way & 1) ? 0 : child);
    }

    struct FlagEdits {
      struct Edit { unsigned set, flags; };
      Edit edits[dcache_arr_v::NLD + kStores + 1];
      unsigned count = 0;

      // Several ports can update different bits of one set on the same edge.
      void update(const Q& q, unsigned set, unsigned clear, unsigned bits) {
        unsigned i = 0;
        for (; i < count; ++i) if (edits[i].set == set) break;
        if (i == count) {
          edits[count++] = {set, q.flags[set]};
        }
        edits[i].flags = (edits[i].flags & ~clear) | bits;
      }
    };

    struct StorePort {
      unsigned set, way;
    };

    struct StorePatch {
      uint64_t mask[kWords]{};
      uint64_t data[kWords];
      unsigned words = 0;

      void add(unsigned word, uint64_t value, unsigned strobe) {
        if (!strobe) return;
        uint64_t bytes = ~0ull;
        if (strobe != 0xff) {
          bytes = 0;
          for (unsigned p = strobe; p; p &= p - 1) {
            bytes |= 0xffull << (8 * __builtin_ctz(p));
          }
        }
        if (words & (1u << word)) data[word] = (data[word] & ~bytes) | (value & bytes);
        else data[word] = value & bytes;
        mask[word] |= bytes;
        words |= 1u << word;
      }
    };
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 0 outputs:
    //   (none)
    // <<< END OF YOUR STATE OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_0(const In_0& in, const Q& q, Tmp& t, Out_0& out) {
    // >>> YOUR PHASE 0 OUTPUTS: write exactly these 9 outputs:
    //   fs_dirty fs_line fs_plru fs_tag fs_valid rd_data rd_pf rd_tag rd_valid
    //   inputs that become readable at this phase (15):
    //     fs_en fs_set fw_data fw_dirty fw_pf fw_set fw_tag rd_addr rd_en rst_n sw_data sw_l2 sw_set sw_strb sw_word
    using namespace dcache_arr_v;
    if (in.fs_en) t.control_row[bank_of(in.fs_set)] = row_of(in.fs_set);
    uint8_t slot_word[kSlots];
    for (unsigned slot = 0; slot < kSlots; ++slot) {
      const unsigned addr = rd_addr(in.rd_addr, slot);
      const unsigned set = (addr >> OFF_W) & (kSets - 1);
      t.slot_set[slot] = set;
      slot_word[slot] = (addr >> SB_OFF) & (kWords - 1);
      if (in.rd_en & (1u << slot)) t.control_row[bank_of(set)] |= row_of(set);
    }

    // All requesters see their bank outputs, even when not requesting.
    // A bank without an enabled S2 requester reads control row zero.
    const unsigned fill_bank = bank_of(in.fs_set);
    const unsigned fill_control = set_at(fill_bank, t.control_row[fill_bank]);
    const unsigned fill_flags = q.flags[fill_control];
    out.fs_valid = fill_flags & kWayMask;
    out.fs_dirty = (fill_flags >> kDirtyShift) & kWayMask;
    out.fs_plru = q.plru[fill_control];
    out.fs_tag = q.read[fill_bank].tags;
    out.fs_line = q.read[fill_bank].lines;

    out.rd_valid = 0;
    out.rd_pf = 0;
    // Each tag group contributes a 64-bit output word plus eight bits
    // carried into the next word. Pack from the least significant slot.
    constexpr unsigned tag_tail = kWays * kTagBits - 64;
    uint64_t tag_carry = 0;
    for (unsigned port = 0; port < kSlots; ++port) {
      const unsigned slot = kSlots - 1 - port;
      const unsigned bank = bank_of(t.slot_set[slot]);
      const unsigned flags = q.flags[set_at(bank, t.control_row[bank])];
      out.rd_valid |= (flags & kWayMask) << (port * kWays);
      out.rd_pf |= (flags >> kPrefetchShift) << (port * kWays);

      const auto& read = q.read[bank];
      const unsigned shift = port * tag_tail;
      const uint64_t tags_lo = read.tags;
      out.rd_tag.w[port] = tag_carry | (tags_lo << shift);
      tag_carry = read.tags >> (64 - shift);
      const unsigned word = slot_word[slot];
      for (unsigned way = 0; way < kWays; ++way) {
        out.rd_data.w[port * kWays + kWays - 1 - way] = read.lines.w[line_offset(way) + word];
      }
    }
    out.rd_tag.w[kSlots] = tag_carry;
    // <<< END OF YOUR PHASE 0 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_next(const In& in, const Q& q, const Tmp& t, D& d) {
    // >>> YOUR NEXT STATE: d == q on entry; write only the registers that change (arrays: d.a.at(i) = v); read q, not d
    using namespace dcache_arr_v;
    if (!in.rst_n) {
      if (q.control_live) {
        for (unsigned set = 0; set < kSets; ++set) {
          if (q.flags[set]) d.flags.at(set) = 0;
          if (q.plru[set]) d.plru.at(set) = 0;
        }
        d.control_live = false;
      }
      // Every SRAM sweeps the same row. Skip rows still at their initial value;
      // the held read data is not reset by the SRAM sweep.
      const unsigned row = q.sweep_row;
      if (q.written_rows & (1u << row)) {
        for (unsigned bank = 0; bank < kBanks; ++bank) {
          const unsigned set = set_at(bank, row);
          for (unsigned way = 0; way < kWays; ++way) {
            const unsigned entry = entry_at(set, way);
            d.lines.at(entry) = {};
            d.tags.at(entry) = 0;
          }
        }
        d.written_rows = q.written_rows & ~(1u << row);
      }
      d.sweep_row = (row + 1) % Q::kRows;
      return;
    }

    unsigned launch = 0;
    uint8_t launch_row[kBanks]{};
    if (in.s1_fs_en) {
      const unsigned bank = bank_of(in.s1_fs_set);
      launch = 1u << bank;
      launch_row[bank] = row_of(in.s1_fs_set);
    }
    for (unsigned ports = in.s1_rd_en; ports; ports &= ports - 1) {
      const unsigned slot = __builtin_ctz(ports);
      const unsigned set = s1_rd_set(in.s1_rd_set, slot);
      const unsigned bank = bank_of(set);
      launch |= 1u << bank;
      launch_row[bank] |= row_of(set);
    }
    for (unsigned banks = launch; banks; banks &= banks - 1) {
      const unsigned bank = __builtin_ctz(banks);
      const unsigned set = set_at(bank, launch_row[bank]);
      auto& read = d.read.at(bank);
      llmcpp::u128 tags = 0;
      for (unsigned way = 0; way < kWays; ++way) {
        const unsigned entry = entry_at(set, way);
        const auto& line = q.lines[entry];
        for (unsigned word = 0; word < kWords; ++word) {
          read.lines.w[line_offset(way) + word] = line.w[word];
        }
        tags = (tags << kTagBits) | q.tags[entry];
      }
      read.tags = tags;
    }
    // Patch only the bytes that a concurrent write forwards to a new read.
    const auto forwarding = [&](unsigned set) {
      const unsigned bank = bank_of(set);
      return (launch & (1u << bank)) && launch_row[bank] == row_of(set);
    };

    if (!(in.pfc_en | in.sw_en | in.lu_en | in.fw_en)) return;
    d.control_live = true;
    FlagEdits controls;
    for (unsigned ports = in.pfc_en; ports; ports &= ports - 1) {
      const unsigned slot = __builtin_ctz(ports);
      const unsigned pf_bit = 1u << (kPrefetchShift + pfc_way<uint64_t>(in.pfc_way, slot));
      controls.update(q, t.slot_set[slot], pf_bit, 0);
    }

    StorePort stores[kStores];
    for (unsigned ports = in.sw_en; ports; ports &= ports - 1) {
      const unsigned port = __builtin_ctz(ports);
      const unsigned set = sw_set<uint64_t>(in.sw_set, port);
      const unsigned way = sw_way<uint64_t>(in.sw_way, port);
      stores[port] = {set, way};
      controls.update(q, set, 0, 1u << (kDirtyShift + way));
    }
    unsigned written_rows = q.written_rows;
    for (unsigned pending = in.sw_en; pending;) {
      const unsigned first = __builtin_ctz(pending);
      const unsigned bank = bank_of(stores[first].set);
      const unsigned way = stores[first].way;
      unsigned group = 1u << first;
      unsigned set = stores[first].set;
      for (unsigned ports = pending & (pending - 1); ports; ports &= ports - 1) {
        const unsigned port = __builtin_ctz(ports);
        if (stores[port].way == way && bank_of(stores[port].set) == bank) {
          group |= 1u << port;
          set = stores[port].set;
        }
      }
      pending &= ~group;
      // The fill overrides the entire data write port for its bank and way.
      if (in.fw_en && bank_of(in.fw_set) == bank && in.fw_way == way) continue;

      // Same-bank/way stores merge their bytes in port order. The last
      // port supplies the SRAM write row even if its strobe is zero.
      StorePatch patch;
      for (; group; group &= group - 1) {
        const unsigned port = __builtin_ctz(group);
        patch.add(sw_word<uint64_t>(in.sw_word, port), sw_data(in.sw_data, port), sw_strb<uint64_t>(in.sw_strb, port));
        const auto second = sw_l2(in.sw_l2, port);
        if (const unsigned strobe = second.strb()) patch.add(second.word(), second.data(), strobe);
      }
      if (!patch.words) continue;
      const unsigned entry = entry_at(set, way);
      auto& line = d.lines.at(entry);
      auto* read = forwarding(set) ? &d.read.at(bank) : nullptr;
      written_rows |= 1u << row_of(set);
      for (unsigned words = patch.words; words; words &= words - 1) {
        const unsigned word = __builtin_ctz(words);
        const uint64_t value = (q.lines[entry].w[word] & ~patch.mask[word]) | patch.data[word];
        line.w[word] = value;
        if (read) read->lines.w[line_offset(way) + word] = value;
      }
    }

    for (unsigned ports = in.lu_en; ports; ports &= ports - 1) {
      const unsigned slot = __builtin_ctz(ports);
      const unsigned set = t.slot_set[slot];
      const unsigned bank = bank_of(set);
      const unsigned base = set_at(bank, t.control_row[bank]);
      d.plru.at(set) = touch_plru(q.plru[base], lu_way<uint64_t>(in.lu_way, slot));
    }
    if (in.fw_en) {
      const unsigned set = in.fw_set;
      const unsigned way = in.fw_way;
      const unsigned bank = bank_of(set);
      const unsigned entry = entry_at(set, way);
      const unsigned flags = 1u | (in.fw_dirty << kDirtyShift) | (in.fw_pf << kPrefetchShift);
      const unsigned clear = 1u | (1u << kDirtyShift) | (1u << kPrefetchShift);
      controls.update(q, set, clear << way, flags << way);
      const unsigned base = set_at(bank, t.control_row[bank]);
      d.plru.at(set) = touch_plru(q.plru[base], way);

      d.tags.at(entry) = in.fw_tag;
      d.lines.at(entry) = in.fw_data;
      written_rows |= 1u << row_of(set);
      if (forwarding(set)) {
        auto& read = d.read.at(bank);
        const unsigned shift = (kWays - 1 - way) * kTagBits;
        const llmcpp::u128 mask = (1u << kTagBits) - 1;
        const llmcpp::u128 tag = in.fw_tag;
        read.tags = (read.tags & ~(mask << shift)) | (tag << shift);
        for (unsigned word = 0; word < kWords; ++word) {
          read.lines.w[line_offset(way) + word] = in.fw_data.w[word];
        }
      }
    }
    d.written_rows = written_rows;
    for (unsigned i = 0; i < controls.count; ++i) {
      const auto& edit = controls.edits[i];
      if (edit.flags != q.flags[edit.set]) d.flags.at(edit.set) = edit.flags;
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
static_assert(std::is_same_v<dcache_arr::In, dcache_arr_In> && std::is_same_v<dcache_arr::Out, dcache_arr_Out> && dcache_arr::kFrameV3, "dcache_arr: the generated frame was changed");
