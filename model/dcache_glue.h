// dcache_glue model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module dcache__glue (the module dcache with its child units cut out; their ports are the child__port fields), cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/dcache_glue_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/dcache_glue_ports.h"
#include "gen/dcache_glue_views.h"   // named views of the packed ports (tools/port_views.py)
struct dcache_glue {
  using In = dcache_glue_In; using Out = dcache_glue_Out; using Care = dcache_glue_Care; using Out_S = dcache_glue_Out_S;
  using In_0 = dcache_glue_In_0; using Out_0 = dcache_glue_Out_0;
  using In_1 = dcache_glue_In_1; using Out_1 = dcache_glue_Out_1;
  using In_2 = dcache_glue_In_2; using Out_2 = dcache_glue_Out_2;
  using In_3 = dcache_glue_In_3; using Out_3 = dcache_glue_Out_3;
  using In_4 = dcache_glue_In_4; using Out_4 = dcache_glue_Out_4;
  static constexpr bool kFrameV3 = true;
  struct Q {
      // >>> YOUR REGISTERS: small registers as plain fields (default 0); every array as llmcpp::DArr<Elem, N> (read q.a[i], write d.a.at(i) = v)
    using Line = llmcpp::BV<dcache_glue_v::LINE_BITS>;
    struct StoreWord {
      uint64_t data;
      uint8_t word, strb;
    };
    struct StoreData {
      StoreWord first, second;
    };
    struct LoadResponse {
      uint64_t data;
      uint32_t id, addr;
      uint8_t replay;
      bool retry;
    };
    struct StoreResponse {
      StoreData payload;
      uint32_t id, addr;
      uint8_t replay;
    };
    struct Writeback {
      Line data;
      uint32_t line;
    };
    llmcpp::DArr<Writeback, dcache_glue_v::WB_N> wb;
    uint8_t wb_head{}, wb_count{};
    bool wb_sent{};

    llmcpp::DArr<LoadResponse, dcache_glue_v::NLD> load;
    llmcpp::DArr<StoreResponse, dcache_glue_v::NST> store;
    uint8_t pending{};
    bool fill_pending{};
    uint32_t fill_line{};
      // <<< END OF YOUR REGISTERS
  };
  using D = Q;
  struct Tmp {
      // >>> YOUR PER-CYCLE VALUES: reset every cycle before ph_state; written by a phase, read by later phases / ph_next
    uint32_t addr[dcache_glue_v::NSLOT];
    unsigned granted, raw, pending, load_probe;
    unsigned hit, byp_hit, store_busy, store_merge;
    uint8_t way[dcache_glue_v::NSLOT];
    uint8_t byp_idx[dcache_glue_v::NLD], merge_idx[dcache_glue_v::NST];
    unsigned wb_head, wb_count, wb_tail;
    bool wb_sent, wb_push;
    uint32_t evict_line;
    unsigned victim;
    bool fill, fill_pending;
    uint32_t fill_line;
    unsigned load_forward, store_forward;
    uint64_t load_data[dcache_glue_v::NLD];
    uint8_t load_replay[dcache_glue_v::NLD], store_replay[dcache_glue_v::NST];
    unsigned load_retry;
      // <<< END OF YOUR PER-CYCLE VALUES
  };
    // >>> YOUR HELPERS: static functions shared by the phases
    static constexpr unsigned load_mask = (1u << dcache_glue_v::NLD) - 1;
    static constexpr unsigned wb_mask = dcache_glue_v::WB_N - 1;
    static constexpr unsigned set_mask = (1u << dcache_glue_v::SET_W) - 1;

    static inline unsigned line_addr(uint32_t addr) {
      return addr >> dcache_glue_v::OFF_W;
    }
    static inline unsigned word_idx(uint32_t addr) {
      return (addr >> dcache_glue_v::SB_OFF) & ((1u << dcache_glue_v::WORD_W) - 1);
    }
    static inline unsigned byte_addr(uint32_t line) {
      return line << dcache_glue_v::OFF_W;
    }

    // A line has word 0 at the LSB; an unpacked AXI word array has it at the MSB.
    static inline void reverse_axi_words(Q::Line& dst, const Q::Line& src) {
      constexpr unsigned limbs = dcache_glue_v::LINE_BITS / 64;
      for (unsigned i = 0; i < limbs; ++i) {
        const uint64_t v = src.w[limbs - 1 - i];
        dst.w[i] = (v << 32) | (v >> 32);
      }
    }

    static inline int youngest_wb(const Q& q, const Tmp& t, unsigned line) {
      for (unsigned age = t.wb_count; age; --age) {
        const unsigned idx = (t.wb_head + age - 1) & wb_mask;
        if (q.wb[idx].line == line) return idx;
      }
      return -1;
    }

    template<class Inputs>
    static inline void capture_store(const Inputs& in, unsigned i, uint32_t addr,
                                     Q::StoreData& payload) {
      using namespace dcache_glue_v;
      const auto second = u_s1__slot_l2(in.u_s1__slot_l2, i);
      payload.first.word = word_idx(addr);
      payload.first.strb = (in.u_s1__slot_strb >> ((NST - 1 - i) * SBW)) & ((1u << SBW) - 1);
      payload.first.data = u_s1__slot_data(in.u_s1__slot_data, i);
      payload.second.word = second.word();
      payload.second.strb = second.strb();
      payload.second.data = second.data();
    }

    static inline void merge_word(Q::Line& line, const Q::StoreWord& store) {
      if (!store.strb) return;
      // Spread the eight strobe bits to the low bit of each byte, then fill those bytes.
      uint64_t mask = store.strb;
      mask = (mask | (mask << 28)) & 0x0000000f0000000full;
      mask = (mask | (mask << 14)) & 0x0003000300030003ull;
      mask = ((mask | (mask << 7)) & 0x0101010101010101ull) * 0xff;
      auto& data = line.w[store.word];
      data = (data & ~mask) | (store.data & mask);
    }

    static inline void merge_store(Q::Line& line, const Q::StoreData& store) {
      merge_word(line, store.first);
      merge_word(line, store.second);
    }

    template<class Inputs>
    static inline void merge_slot(Q::Line& line, const Inputs& in, unsigned i, uint32_t addr) {
      Q::StoreData payload;
      capture_store(in, i, addr, payload);
      merge_store(line, payload);
    }

    static inline void read_victim(Q::Line& line, const In_1& in, unsigned victim) {
      constexpr unsigned limbs = dcache_glue_v::LINE_BITS / 64;
      const unsigned offset = (dcache_glue_v::WAYS - 1 - victim) * limbs;
      for (unsigned i = 0; i < limbs; ++i) line.w[i] = in.u_arr__fs_line.w[offset + i];
    }
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 0 outputs:
    //   (none)
    // <<< END OF YOUR STATE OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_0(const In_0& in, const Q& q, Tmp& t, Out_0& out) {
    // >>> YOUR PHASE 0 OUTPUTS: write exactly these 26 outputs:
    //   ld_resp_id ld_resp_valid ld_retry_busy st_resp_id st_resp_valid st_retry_busy u_arr__fs_set u_arr__fw_data
    //   u_arr__fw_dirty u_arr__fw_set u_arr__fw_tag u_arr__rd_en u_arr__sw_set u_arr__sw_word u_mshr__ax_resp_data
    //   u_mshr__fill_id u_mshr__find_en u_mshr__find_line u_mshr__find_pf u_mshr__req_line u_mshr__req_nofill
    //   u_mshr__req_pf u_mshr__req_word u_pf__acc_line u_s1__blocked u_s1__mrg_word
    //   inputs that become readable at this phase (32):
    //     cpu_phase0 mshr_resp_data mshr_resp_valid rst_n u_pf__head_line u_pf__head_llc u_pf__head_valid
    //     u_pf__pf_xq_llc u_pf__pf_xq_v u_pf__pf_xq_va u_s1__icache_req_s2 u_s1__retry_busy u_s1__retry_issue
    //     u_s1__s2f_data u_s1__s2f_dirty u_s1__s2f_id u_s1__s2f_line u_s1__s2f_pf u_s1__s2f_valid u_s1__slot_addr
    //     u_s1__slot_data u_s1__slot_id u_s1__slot_l2 u_s1__slot_pc u_s1__slot_perf_replay u_s1__slot_pf
    //     u_s1__slot_pf_llc u_s1__slot_replayed u_s1__slot_strb u_s1__slot_va u_s1__slot_valid wb_resp_valid
    using namespace dcache_glue_v;
    t.granted = in.u_s1__slot_valid & ~in.u_s1__slot_replayed;
    t.raw = in.u_s1__slot_valid & ~in.u_s1__slot_pf &
            ~(in.u_s1__slot_replayed & in.u_s1__retry_issue);
    t.pending = q.pending | t.raw;
    t.load_probe = (1u << in.u_s1__icache_req_s2) & load_mask;
    out.u_s1__blocked = t.pending;
    const unsigned publish = in.cpu_phase0 ? t.pending : 0;

    // AXI responses retire the old head before this tick's lookups.
    const bool pop = in.wb_resp_valid && q.wb_count;
    t.wb_head = (q.wb_head + pop) & wb_mask;
    t.wb_count = q.wb_count - pop;
    t.wb_tail = (t.wb_head + t.wb_count) & wb_mask;

    out.u_arr__rd_en = out.u_mshr__find_en = t.granted;
    out.u_mshr__find_pf = out.u_mshr__req_pf = in.u_s1__slot_pf;
    out.u_mshr__req_nofill = in.u_s1__slot_pf & in.u_s1__slot_pf_llc;
    out.u_arr__fs_set = out.u_arr__fw_set = in.u_s1__s2f_line & set_mask;
    out.u_arr__fw_tag = in.u_s1__s2f_line >> SET_W;
    out.u_arr__fw_data = in.u_s1__s2f_data;
    out.u_arr__fw_dirty = in.u_s1__s2f_dirty;
    out.u_mshr__fill_id = in.u_s1__s2f_id;
    reverse_axi_words(out.u_mshr__ax_resp_data, in.mshr_resp_data);

    out.u_mshr__find_line = {};
    out.u_pf__acc_line = out.ld_resp_id = out.st_resp_id = 0;
    out.ld_resp_valid = out.st_resp_valid = out.ld_retry_busy = out.st_retry_busy = 0;
    out.u_arr__sw_set = out.u_arr__sw_word = 0;
    for (unsigned i = 0; i < NSLOT; ++i) {
      t.addr[i] = u_s1__slot_addr(in.u_s1__slot_addr, i);
      u_mshr__find_line_set(out.u_mshr__find_line, i, line_addr(t.addr[i]));
    }
    for (unsigned i = 0; i < NLD; ++i) {
      const unsigned bit = 1u << i;
      u_pf__acc_line_set(out.u_pf__acc_line, i, line_addr(t.addr[i]));
      ld_resp_id_set(out.ld_resp_id, i, (t.raw & bit) ?
                     u_s1__slot_id(in.u_s1__slot_id, i) : q.load[i].id);
      out.ld_resp_valid |= !!(publish & bit) << (NLD - 1 - i);
      out.ld_retry_busy |= !!(in.u_s1__retry_busy & bit) << (NLD - 1 - i);
    }
    for (unsigned i = 0; i < NST; ++i) {
      const unsigned slot = NLD + i;
      const unsigned bit = 1u << slot;
      st_resp_id_set(out.st_resp_id, i, (t.raw & bit) ?
                     u_s1__slot_id(in.u_s1__slot_id, slot) : q.store[i].id);
      out.st_resp_valid |= !!(publish & bit) << (NST - 1 - i);
      out.st_retry_busy |= !!(in.u_s1__retry_busy & bit) << (NST - 1 - i);
      out.u_arr__sw_set = (out.u_arr__sw_set << SET_W) | (line_addr(t.addr[slot]) & set_mask);
      out.u_arr__sw_word = (out.u_arr__sw_word << WORD_W) | word_idx(t.addr[slot]);
    }
    out.u_mshr__req_line = out.u_mshr__find_line;
    out.u_s1__mrg_word = out.u_mshr__req_word = out.u_arr__sw_word;
    // <<< END OF YOUR PHASE 0 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_1(const In_1& in, const Q& q, Tmp& t, Out_1& out) {
    // >>> YOUR PHASE 1 OUTPUTS: write exactly these 15 outputs:
    //   u_arr__fw_en u_arr__fw_way u_arr__lu_way u_arr__pfc_en u_arr__pfc_way u_arr__sw_way u_mshr__fill_done
    //   u_pf__acc_miss u_pf__acc_pf_hit u_pf__acc_valid u_pf__fill_valid u_s1__s2_fill_valid wb_req_addr wb_req_data
    //   wb_req_valid
    //   inputs that become readable at this phase (13):
    //     mshr_req_accepted mshr_req_accepted_id mshr_resp_id u_arr__fs_dirty u_arr__fs_line u_arr__fs_plru
    //     u_arr__fs_tag u_arr__fs_valid u_arr__rd_data u_arr__rd_pf u_arr__rd_tag u_arr__rd_valid wb_req_accepted
    using namespace dcache_glue_v;
    // A fill picks the first invalid way, otherwise the tree-PLRU victim.
    // A matching tag redirects the array write, but not the eviction decision.
    const unsigned invalid = (1u << WAYS) - 1 - in.u_arr__fs_valid;
    const unsigned plru = in.u_arr__fs_plru;
    t.victim = invalid ? __builtin_ctz(invalid) :
                         ((plru & 1) ? 2 + (plru >> 2) : ((plru >> 1) & 1));
    out.u_arr__fw_way = t.victim;
    const unsigned fill_tag = in.u_s1__s2f_line >> SET_W;
    for (unsigned ways = in.u_arr__fs_valid; ways; ways &= ways - 1) {
      const unsigned w = __builtin_ctz(ways);
      if (u_arr__fs_tag(in.u_arr__fs_tag, w) == fill_tag) {
        out.u_arr__fw_way = w;
        break;
      }
    }
    const bool dirty_victim = (in.u_arr__fs_valid & in.u_arr__fs_dirty) & (1u << t.victim);
    t.fill = in.u_s1__s2f_valid && (!dirty_victim || t.wb_count < WB_N);
    t.wb_push = t.fill && dirty_victim;
    out.u_arr__fw_en = out.u_mshr__fill_done = out.u_pf__fill_valid =
        out.u_s1__s2_fill_valid = t.fill;

    t.wb_sent = !in.wb_resp_valid && (in.wb_req_accepted || q.wb_sent);
    if (t.wb_count) {
      for (unsigned slots = t.granted; slots; slots &= slots - 1) {
        const unsigned i = __builtin_ctz(slots);
        const int idx = youngest_wb(q, t, line_addr(t.addr[i]));
        if (idx < 0) continue;
        if (i < NLD) {
          t.byp_idx[i] = idx;
          t.byp_hit |= 1u << i;
        } else if (idx == t.wb_head && t.wb_sent) {
          t.store_busy |= 1u << (i - NLD);
        } else {
          t.merge_idx[i - NLD] = idx;
          t.store_merge |= 1u << (i - NLD);
        }
      }
    }

    out.wb_req_valid = !t.wb_sent && (t.wb_count || t.wb_push);
    if (t.wb_push) {
      t.evict_line = (u_arr__fs_tag(in.u_arr__fs_tag, t.victim) << SET_W) |
                     (in.u_s1__s2f_line & set_mask);
    }
    const auto& head = q.wb[t.wb_head];
    if (t.wb_push && !t.wb_count) {
      Q::Line evict_data;
      read_victim(evict_data, in, t.victim);
      out.wb_req_addr = byte_addr(t.evict_line);
      reverse_axi_words(out.wb_req_data, evict_data);
    } else {
      out.wb_req_addr = byte_addr(head.line);
      if (t.store_merge) {
        Q::Line req_data = head.data;
        for (unsigned stores = t.store_merge; stores; stores &= stores - 1) {
          const unsigned i = __builtin_ctz(stores);
          if (t.merge_idx[i] == t.wb_head) merge_slot(req_data, in, i, t.addr[NLD + i]);
        }
        reverse_axi_words(out.wb_req_data, req_data);
      } else {
        reverse_axi_words(out.wb_req_data, head.data);
      }
    }

    // Array hit ways are observable even for slots that were not granted.
    out.u_arr__lu_way = 0;
    for (unsigned valid = in.u_arr__rd_valid; valid;) {
      const unsigned offset = (__builtin_ctz(valid) / WAYS) * WAYS;
      constexpr unsigned way_mask = (1u << WAYS) - 1;
      unsigned ways = (valid >> offset) & way_mask;
      valid &= ~(way_mask << offset);
      const unsigned i = NSLOT - 1 - offset / WAYS;
      const unsigned tag = t.addr[i] >> (OFF_W + SET_W);
      for (; ways; ways &= ways - 1) {
        const unsigned w = __builtin_ctz(ways);
        if (u_arr__rd_tag(in.u_arr__rd_tag, i * WAYS + w) == tag) {
          t.hit |= 1u << i;
          t.way[i] = w;
          out.u_arr__lu_way |= w << ((NSLOT - 1 - i) * 2);
          break;
        }
      }
    }
    out.u_arr__pfc_way = out.u_arr__lu_way >> (2 * NST);
    out.u_arr__sw_way = out.u_arr__lu_way & ((1u << (2 * NST)) - 1);

    const unsigned demand = t.granted & load_mask &
        ~(in.u_s1__slot_pf | in.u_s1__slot_perf_replay | t.byp_hit);
    unsigned miss = 0, pf_hit = 0;
    for (unsigned slots = demand; slots; slots &= slots - 1) {
      const unsigned i = __builtin_ctz(slots);
      const unsigned bit = 1u << i;
      if (u_s1__slot_id(in.u_s1__slot_id, i) >> 31) continue;
      if (t.hit & bit) {
        if (in.u_arr__rd_pf & (1u << ((NSLOT - 1 - i) * WAYS + t.way[i]))) pf_hit |= bit;
      } else if (!(t.load_probe & bit)) {
        miss |= bit;
      }
    }
    out.u_pf__acc_miss = miss;
    out.u_arr__pfc_en = out.u_pf__acc_pf_hit = pf_hit;
    out.u_pf__acc_valid = miss | pf_hit;
    // <<< END OF YOUR PHASE 1 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_2(const In_2& in, const Q& q, Tmp& t, Out_2& out) {
    // >>> YOUR PHASE 2 OUTPUTS: write exactly these 13 outputs:
    //   ld_resp_data ld_resp_replay ld_resp_retry mshr_fill mshr_fill_addr st_resp_replay u_arr__lu_en u_arr__sw_en
    //   u_mshr__req_pc_hash u_mshr__req_valid u_s1__fr_data u_s1__fr_dirty u_s1__mrg_en
    //   inputs that become readable at this phase (12):
    //     pf_xans_llc pf_xq_pop u_mshr__ax_resp_ready u_mshr__find_hit u_mshr__fr_data u_mshr__fr_dirty
    //     u_mshr__fr_id u_mshr__fr_line u_mshr__fr_pf u_mshr__fr_valid u_mshr__free u_mshr__release_event
    using namespace dcache_glue_v;
    const unsigned find = in.u_mshr__find_hit;
    const unsigned normal_load = t.granted & load_mask & ~in.u_s1__slot_pf;
    const unsigned load_miss = normal_load & ~(t.byp_hit | t.hit);
    unsigned free = in.u_mshr__free;
    unsigned load_alloc = 0;
    for (unsigned slots = load_miss & ~(t.load_probe | find); slots && free; slots &= slots - 1) {
      load_alloc |= 1u << __builtin_ctz(slots);
      --free;
    }
    const auto same_fill = [&](unsigned line) {
      return (in.u_mshr__fr_valid && in.u_mshr__fr_line == line) ||
             (in.u_s1__s2f_valid && in.u_s1__s2f_line == line);
    };
    const auto forwardable = [&](unsigned bit, unsigned replay, uint32_t addr) {
      return in.u_mshr__fr_valid && (t.pending & bit) && (replay & 2) &&
             line_addr(addr) == in.u_mshr__fr_line;
    };

    // Publish the captured response, or the older payload if there is no new response.
    // Pending miss loads see the returning line before this tick's store merges.
    out.ld_resp_retry = out.ld_resp_replay = 0;
    for (unsigned i = 0; i < NLD; ++i) {
      const unsigned bit = 1u << i;
      const auto& old = q.load[i];
      const bool capture = t.raw & bit;
      const uint32_t addr = capture ? t.addr[i] : old.addr;
      unsigned replay = old.replay;
      bool retry = old.retry;
      uint64_t data = old.data;
      if (capture) {
        replay = REPLAY_CONFLICT;
        retry = in.u_s1__slot_replayed & bit;
        data = 0;
        if (normal_load & bit) {
          if (t.byp_hit & bit) {
            replay = REPLAY_HIT;
            data = q.wb[t.byp_idx[i]].data.w[word_idx(addr)];
          } else if (t.hit & bit) {
            replay = REPLAY_HIT;
            data = u_arr__rd_data(in.u_arr__rd_data, i * WAYS + t.way[i]);
          } else if (t.load_probe & bit) {
            retry = (find & bit) || same_fill(line_addr(addr));
          } else {
            replay = ((find | load_alloc) & bit) ? REPLAY_MSHR_HIT : REPLAY_MSHR_FULL;
          }
        }
      }
      if (forwardable(bit, replay, addr)) {
        replay = REPLAY_HIT;
        data = in.u_mshr__fr_data.w[word_idx(addr)];
        t.load_forward |= bit;
      }
      t.load_replay[i] = replay;
      t.load_data[i] = data;
      t.load_retry |= retry << i;
      out.ld_resp_replay = (out.ld_resp_replay << 2) | replay;
      out.ld_resp_retry = (out.ld_resp_retry << 1) | retry;
      out.ld_resp_data.w[NLD - 1 - i] = data;
    }

    // Demand stores consume the remaining MSHRs before prefetch probes.
    unsigned store_req = 0, store_write = 0, store_to_fill = 0;
    out.st_resp_replay = 0;
    out.u_s1__fr_data = in.u_mshr__fr_data;
    for (unsigned i = 0; i < NST; ++i) {
      const unsigned slot = NLD + i;
      const unsigned bit = 1u << slot;
      const unsigned store_bit = 1u << i;
      const auto& old = q.store[i];
      const bool capture = t.raw & bit;
      const uint32_t addr = capture ? t.addr[slot] : old.addr;
      unsigned replay = old.replay;
      if (capture) {
        replay = REPLAY_CONFLICT;
        if (t.granted & bit) {
          if (in.u_mshr__fr_valid && line_addr(addr) == in.u_mshr__fr_line) {
            store_to_fill |= store_bit;
            replay = REPLAY_HIT;
          } else if (t.hit & bit) {
            store_write |= store_bit;
            replay = REPLAY_HIT;
          } else if (t.store_merge & store_bit) {
            replay = REPLAY_HIT;
          } else if (!(t.store_busy & store_bit)) {
            if ((find & bit) || free) {
              if (!(find & bit)) --free;
              store_req |= bit;
              replay = REPLAY_HIT;
            } else {
              replay = REPLAY_MSHR_FULL;
            }
          }
        }
      }
      if (forwardable(bit, replay, addr)) {
        if (capture) merge_slot(out.u_s1__fr_data, in, i, addr);
        else merge_store(out.u_s1__fr_data, old.payload);
        replay = REPLAY_HIT;
        t.store_forward |= store_bit;
      }
      t.store_replay[i] = replay;
      out.st_resp_replay = (out.st_resp_replay << 2) | replay;
    }
    out.u_s1__fr_dirty = in.u_mshr__fr_dirty || t.store_forward;
    out.u_arr__sw_en = store_write;
    out.u_s1__mrg_en = store_to_fill;
    out.u_arr__lu_en = (store_write << NLD) | (normal_load & t.hit & ~t.byp_hit);

    out.u_mshr__req_valid = store_req | load_alloc;
    out.u_mshr__req_pc_hash = 0;
    for (unsigned slots = load_alloc; slots; slots &= slots - 1) {
      const unsigned i = __builtin_ctz(slots);
      if (!(u_s1__slot_id(in.u_s1__slot_id, i) >> 31)) {
        const uint32_t pc = u_s1__slot_pc(in.u_s1__slot_pc, i);
        u_mshr__req_pc_hash_set(out.u_mshr__req_pc_hash, i,
                               ((pc >> 1) ^ (pc >> 13) ^ (pc >> 21)) & 0xfff);
      }
    }
    if (free) {
      // Probe candidates are not filtered by slot_replayed in the RTL.
      for (unsigned slots = in.u_s1__slot_valid & in.u_s1__slot_pf & ~(t.byp_hit | t.hit | find);
           slots; slots &= slots - 1) {
        const unsigned i = __builtin_ctz(slots);
        if (!same_fill(line_addr(t.addr[i]))) out.u_mshr__req_valid |= 1u << i;
      }
    }

    const bool release = in.u_mshr__release_event;
    t.fill_pending = t.fill || release || q.fill_pending;
    t.fill_line = t.fill ? in.u_s1__s2f_line : (release ? 0 : q.fill_line);
    out.mshr_fill = in.cpu_phase0 && t.fill_pending;
    out.mshr_fill_addr = byte_addr(t.fill_line);
    // <<< END OF YOUR PHASE 2 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_3(const In_3& in, const Q& q, Tmp& t, Out_3& out) {
    // >>> YOUR PHASE 3 OUTPUTS: write exactly these 1 outputs:
    //   mshr_req_addr
    //   inputs that become readable at this phase (9):
    //     pf_xans_line pf_xans_v u_mshr__ax_req_id u_mshr__ax_req_line u_mshr__ax_req_pc_hash u_mshr__ax_req_valid
    //     u_s1__s1_fs_en u_s1__s1_fs_set u_s1__same_fill
    out.mshr_req_addr = byte_addr(in.u_mshr__ax_req_line);
    // <<< END OF YOUR PHASE 3 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_4(const In_4& in, const Q& q, Tmp& t, Out_4& out) {
    // >>> YOUR PHASE 4 OUTPUTS: write exactly these 2 outputs:
    //   u_s1__ld_req_valid u_s1__st_req_valid
    //   inputs that become readable at this phase (13):
    //     icache_req ld_req_addr ld_req_id ld_req_pc ld_req_replay ld_req_va ld_req_valid st_req_addr st_req_data
    //     st_req_id st_req_l2 st_req_strb st_req_valid
    using namespace dcache_glue_v;
    out.u_s1__ld_req_valid = 0;
    out.u_s1__st_req_valid = 0;
    for (unsigned i = 0; i < NLD; ++i) {
      out.u_s1__ld_req_valid |= ((in.ld_req_valid >> (NLD - 1 - i)) & 1u) << i;
    }
    for (unsigned i = 0; i < NST; ++i) {
      out.u_s1__st_req_valid |= ((in.st_req_valid >> (NST - 1 - i)) & 1u) << i;
    }
    // <<< END OF YOUR PHASE 4 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_next(const In& in, const Q& q, const Tmp& t, D& d) {
    // >>> YOUR NEXT STATE: d == q on entry; write only the registers that change (arrays: d.a.at(i) = v); read q, not d
    using namespace dcache_glue_v;
    d.wb_head = in.rst_n ? t.wb_head : 0;
    d.wb_count = in.rst_n ? t.wb_count + t.wb_push : 0;
    d.wb_sent = in.rst_n && t.wb_sent;

    // Writeback entries themselves are not reset. Coalesce merges to the same
    // entry so we can start with the old line once and apply the ports in order.
    unsigned merges = t.store_merge;
    while (merges) {
      const unsigned first = __builtin_ctz(merges);
      const unsigned idx = t.merge_idx[first];
      auto& line = d.wb.at(idx).data;
      line = q.wb[idx].data;
      for (unsigned ports = merges; ports; ports &= ports - 1) {
        const unsigned i = __builtin_ctz(ports);
        if (t.merge_idx[i] != idx) continue;
        merge_slot(line, in, i, t.addr[NLD + i]);
        merges &= ~(1u << i);
      }
    }
    if (t.wb_push) {
      auto& entry = d.wb.at(t.wb_tail);
      entry.line = t.evict_line;
      read_victim(entry.data, in, t.victim);
    }

    // Reset and publication clear validity, not payloads. Forwarding can
    // update an older payload even if no new slot responds this tick.
    const bool keep = in.rst_n && !in.cpu_phase0;
    d.pending = keep ? t.pending : 0;
    d.fill_pending = keep && t.fill_pending;
    d.fill_line = t.fill_line;
    for (unsigned slots = (t.raw & load_mask) | t.load_forward; slots; slots &= slots - 1) {
      const unsigned i = __builtin_ctz(slots);
      auto& resp = d.load.at(i);
      resp.replay = t.load_replay[i];
      resp.data = t.load_data[i];
      if (t.raw & (1u << i)) {
        resp.id = u_s1__slot_id(in.u_s1__slot_id, i);
        resp.addr = t.addr[i];
        resp.retry = (t.load_retry >> i) & 1;
      }
    }
    for (unsigned stores = (t.raw >> NLD) | t.store_forward; stores; stores &= stores - 1) {
      const unsigned i = __builtin_ctz(stores);
      const unsigned slot = NLD + i;
      auto& resp = d.store.at(i);
      resp.replay = t.store_replay[i];
      if (t.raw & (1u << slot)) {
        resp.id = u_s1__slot_id(in.u_s1__slot_id, slot);
        resp.addr = t.addr[slot];
        capture_store(in, i, resp.addr, resp.payload);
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
static_assert(std::is_same_v<dcache_glue::In, dcache_glue_In> && std::is_same_v<dcache_glue::Out, dcache_glue_Out> && dcache_glue::kFrameV3, "dcache_glue: the generated frame was changed");
