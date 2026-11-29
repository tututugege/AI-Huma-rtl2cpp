// icache_glue model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module icache__glue (the module icache with its child units cut out; their ports are the child__port fields), cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/icache_glue_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/icache_glue_ports.h"
#include "gen/icache_glue_views.h"   // named views of the packed ports (tools/port_views.py)
struct icache_glue {
  using In = icache_glue_In; using Out = icache_glue_Out; using Care = icache_glue_Care; using Out_S = icache_glue_Out_S;
  using In_0 = icache_glue_In_0; using Out_0 = icache_glue_Out_0;
  using In_1 = icache_glue_In_1; using Out_1 = icache_glue_Out_1;
  using In_2 = icache_glue_In_2; using Out_2 = icache_glue_Out_2;
  using In_3 = icache_glue_In_3; using Out_3 = icache_glue_Out_3;
  static constexpr bool kFrameV3 = true;
  struct Q {
      // >>> YOUR REGISTERS: small registers as plain fields (default 0); every array as llmcpp::DArr<Elem, N> (read q.a[i], write d.a.at(i) = v)
    struct FetchStage {
      uint64_t pc{};
      bool valid{}, from_sram{}, page_fault{}, single_word{};
      bool b_hit{}, b_straddle{}, b_tail{};
      uint8_t a_len{}, b_words{};
    } fetch;
    llmcpp::BV<icache_glue_v::IC_LINE_W> bypass_line{};
    bool first_cycle{};

    struct SlotAddress {
      uint32_t pa{};
      uint8_t index{};
    };
    llmcpp::DArr<SlotAddress, icache_glue_v::FDIP_N> slots;
    uint8_t active{}, issued{}, canceled{};  // One bit per FDIP transaction ID.
    bool sending{};
    uint8_t send_slot{};

    struct Probe {
      uint32_t pa{};
      uint8_t index{};
      bool busy{}, retry{}, canceled{};
    } probe;

    bool fill_valid{};
    uint8_t fill_index{};
    uint32_t fill_tag{};
    llmcpp::BV<icache_glue_v::IC_LINE_W> fill_line{};

    llmcpp::DArr<uint64_t, icache_glue_v::FDIP_Q> queue;  // Virtual line numbers.
    uint8_t queue_head{}, queue_count{};
      // <<< END OF YOUR REGISTERS
  };
  using D = Q;
  struct Tmp {
      // >>> YOUR PER-CYCLE VALUES: reset every cycle before ph_state; written by a phase, read by later phases / ph_next
    bool prefetch_accept{}, prefetch_response{}, capture_fill{}, drain_fill{};
    llmcpp::BV<icache_glue_v::IC_LINE_W> incoming_fill;
    uint8_t peek_index{};
    uint32_t peek_pa{};

    uint8_t active{}, issued{}, canceled{}, send_slot{};
    bool sending{}, allocate_slot{}, pop_queue{};
    Q::Probe probe;
      // <<< END OF YOUR PER-CYCLE VALUES
  };
    // >>> YOUR HELPERS: static functions shared by the phases
    static constexpr unsigned line_bits = icache_glue_v::IC_OFF_W;
    static constexpr unsigned line_bytes = 1u << line_bits;
    static constexpr unsigned page_bits = 12;
    static constexpr unsigned page_line_bits = page_bits - line_bits;
    static constexpr unsigned page_line_mask = (1u << page_line_bits) - 1;
    static constexpr unsigned queue_mask = icache_glue_v::FDIP_Q - 1;
    static constexpr unsigned slot_mask = (1u << icache_glue_v::FDIP_N) - 1;
    static constexpr unsigned fdip_id_base = icache_glue_v::FDIP_TX_BASE;
    static constexpr unsigned fetch_lanes = icache_glue_v::FETCH_WIDTH;
    static constexpr unsigned halfwords_per_line = icache_glue_v::IC_HALVES;

    static inline bool is_fdip_id(unsigned id) {
      return id - fdip_id_base < icache_glue_v::FDIP_N;
    }

    // Packed SRAM/bypass lines are low-address first in the low bits;
    // the public unpacked lane arrays put lane zero in the high bits.
    static inline uint64_t reverse_halfwords(uint64_t word) {
      constexpr uint64_t low_halves = 0x0000ffff0000ffffull;
      const uint64_t pairs = ((word & low_halves) << 16) | ((word >> 16) & low_halves);
      return (pairs << 32) | (pairs >> 32);
    }

    static inline uint16_t fetch_halfword(const In_0& in, const Q& q, unsigned index) {
      const auto& f = q.fetch;
      const unsigned word = index / 4;
      uint64_t data = 0;
      if (!f.from_sram) data = q.bypass_line.w[word];
      else if (index >= fetch_lanes) data = in.u_arr__hi_rdata.w[word - fetch_lanes / 4];
      else if (!(f.pc & (line_bytes / 2))) data = in.u_arr__lo_rdata.w[word];
      return data >> (16 * (index % 4));
    }

    static inline bool page_has_next_line(uint64_t pc) {
      return ((pc >> line_bits) & page_line_mask) != page_line_mask;
    }

    static inline bool duplicate_pa(const In_3& in, const Q& q, unsigned active, uint32_t pa) {
      const uint32_t line = pa >> line_bits;
      if (in.u_ctl__demand_miss_txv && in.u_ctl__demand_miss_line == line) return true;
      if (q.fill_valid && ((q.fill_tag << page_line_bits) | (q.fill_index & page_line_mask)) == line) return true;
      for (; active; active &= active - 1) {
        if (q.slots[__builtin_ctz(active)].pa == pa) return true;
      }
      return false;
    }
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 10 outputs:
    //   b_a_len b_actual_n fetch_single_word u_arr__fdip_peek_index u_arr__fdip_w_index u_arr__fdip_w_line
    //   u_arr__fdip_w_tag u_ctl__dc_probe_busy u_ctl__fdip_fb_busy u_itlb__peek_fdip_vaddr
    out.b_a_len = q.fetch.a_len;
    out.b_actual_n = q.fetch.b_words;
    out.fetch_single_word = q.fetch.single_word;

    const uint64_t head_line = q.queue[q.queue_head];
    t.peek_index = q.probe.busy ? q.probe.index : (head_line & ((1u << icache_glue_v::IC_IDX_W) - 1));
    out.u_itlb__peek_fdip_vaddr = head_line << line_bits;
    out.u_arr__fdip_peek_index = t.peek_index;
    out.u_ctl__dc_probe_busy = q.probe.busy;
    out.u_ctl__fdip_fb_busy = q.fill_valid;
    out.u_arr__fdip_w_index = q.fill_index;
    out.u_arr__fdip_w_tag = q.fill_tag;
    out.u_arr__fdip_w_line = q.fill_line;
    // <<< END OF YOUR STATE OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_0(const In_0& in, const Q& q, Tmp& t, Out_0& out) {
    // >>> YOUR PHASE 0 OUTPUTS: write exactly these 16 outputs:
    //   b_half b_hit b_is_straddle b_is_tail fetch_half fetch_pc fetch_up16 ic_inflight inst_valid page_fault_inst
    //   read_complete u_arr__rd_b_need u_arr__rd_pc_hi u_ctl__mem_req_accepted u_ctl__mem_req_ready
    //   u_ctl__mem_resp_valid
    //   inputs that become readable at this phase (41):
    //     csr_status_mstatus_mpp csr_status_mstatus_mprv csr_status_mstatus_mxr csr_status_mstatus_sum
    //     csr_status_privilege csr_status_satp dc_resp_data dc_resp_miss dc_resp_retry dc_resp_valid fdip_s2_clear
    //     fdip_s2_en fdip_s2_va fence_i fetch_address itlb_flush mem_req_accepted mem_req_accepted_id mem_req_ready
    //     mem_resp_id mem_resp_valid refetch rst_n u_arr__hi_rdata u_arr__lo_rdata u_ctl__arr_rd_index
    //     u_ctl__arr_rd_pc u_ctl__demand_dc_busy u_ctl__demand_idle_req u_ctl__demand_miss_line
    //     u_ctl__demand_miss_txv u_ctl__icache_ready u_ctl__inv_all u_ctl__mem_req_addr u_ctl__mem_req_bypass
    //     u_ctl__mem_req_id u_ctl__mem_req_total_size u_ctl__mmu_req_vtag u_ctl__r_req_valid_o u_ctl__tw_index
    //     u_ctl__tw_tag
    const bool accept = in.mem_req_accepted && is_fdip_id(in.mem_req_accepted_id);
    const bool raw_response = in.mem_resp_valid && is_fdip_id(in.mem_resp_id);
    const unsigned response_bit = 1u << (in.mem_resp_id & 1);
    t.prefetch_accept = accept;
    t.prefetch_response = raw_response && (q.active & q.issued & response_bit) && !q.fill_valid;
    t.capture_fill = t.prefetch_response && !(q.canceled & response_bit) && !in.fence_i;
    out.u_ctl__mem_req_accepted = in.mem_req_accepted && !accept;
    out.u_ctl__mem_req_ready = in.mem_req_ready && (!q.sending || accept);
    out.u_ctl__mem_resp_valid = in.mem_resp_valid && !raw_response;

    const uint64_t rd_pc = in.u_ctl__arr_rd_pc;
    out.u_arr__rd_pc_hi = (rd_pc & (line_bytes / 2)) != 0;
    out.u_arr__rd_b_need = out.u_arr__rd_pc_hi && page_has_next_line(rd_pc);
    for (unsigned w = 0; w < fetch_lanes / 4; ++w)
      out.b_half.w[fetch_lanes / 4 - 1 - w] = reverse_halfwords(in.u_arr__lo_rdata.w[w]);

    const auto& f = q.fetch;
    const bool valid = f.valid && !in.refetch;
    out.read_complete = valid;
    out.ic_inflight = f.valid + in.u_ctl__r_req_valid_o;
    out.b_hit = valid && f.b_hit && f.b_words != 0;
    out.b_is_straddle = valid && f.b_straddle;
    out.b_is_tail = valid && f.b_tail;
    out.fetch_pc = valid ? f.pc : 0;

    const unsigned base = (f.pc & (line_bytes - 1)) / 2;
    const unsigned remaining = halfwords_per_line - base;
    const unsigned lanes = !valid ? 0 : f.single_word ? 2 :
                           remaining < fetch_lanes ? remaining : fetch_lanes;
    out.inst_valid = (1u << lanes) - 1;
    out.page_fault_inst = f.page_fault ? out.inst_valid : 0;
    out.fetch_up16 = 0;

    constexpr uint64_t nop_group = icache_glue_v::INST_NOP_LO * 0x0001000100010001ull;
    out.fetch_half = {{nop_group, nop_group, nop_group, nop_group}};
    if (!lanes || f.page_fault) return;
    if (f.single_word) {
      // Unlike normal fetch, the second halfword wraps at the end of a line.
      icache_glue_v::fetch_half_set(out.fetch_half, 0, fetch_halfword(in, q, base));
      icache_glue_v::fetch_half_set(out.fetch_half, 1,
          fetch_halfword(in, q, (base + 1) & (halfwords_per_line - 1)));
      return;
    }

    const auto* low = f.from_sram ? in.u_arr__lo_rdata.w : q.bypass_line.w;
    const auto* high = f.from_sram ? in.u_arr__hi_rdata.w : q.bypass_line.w + fetch_lanes / 4;
    const auto line_word = [&](unsigned word) {
      return word < fetch_lanes / 4 ? low[word] : high[word - fetch_lanes / 4];
    };
    const unsigned shift = (base % 4) * 16;
    const unsigned groups = (lanes + 3) / 4;
    for (unsigned group = 0; group < groups; ++group) {
      const unsigned word = base / 4 + group;
      uint64_t window = line_word(word) >> shift;
      if (shift) {
        // Pad with NOPs only when the four-lane window reaches past the line.
        const uint64_t following = word + 1 < halfwords_per_line / 4
            ? line_word(word + 1) : nop_group;
        window |= following << (64 - shift);
      }
      out.fetch_half.w[fetch_lanes / 4 - 1 - group] = reverse_halfwords(window);
    }
    if (base < halfwords_per_line - fetch_lanes)
      out.fetch_up16 = high[base / 4] >> shift;
    // <<< END OF YOUR PHASE 0 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_1(const In_1& in, const Q& q, Tmp& t, Out_1& out) {
    // >>> YOUR PHASE 1 OUTPUTS: write exactly these 3 outputs:
    //   ptw_walk_flush u_arr__fdip_we u_ctl__mem_resp_data
    //   inputs that become readable at this phase (16):
    //     mem_resp_data ptw_walk_req_ready ptw_walk_resp_fault ptw_walk_resp_leaf_level ptw_walk_resp_leaf_perm
    //     ptw_walk_resp_leaf_ppn ptw_walk_resp_valid ptw_walk_resp_vpn req_valid u_ctl__arr_data_rd_en
    //     u_ctl__arr_rd_en u_ctl__demand_mem_req_step0 u_ctl__mmu_req_valid u_ctl__resp_single_word u_ctl__tw_we
    //     u_itlb__ptw_flush
    out.ptw_walk_flush = in.u_itlb__ptw_flush || q.first_cycle;
    t.drain_fill = q.fill_valid && !in.fence_i && !in.u_ctl__tw_we && !in.u_ctl__demand_idle_req;
    out.u_arr__fdip_we = t.drain_fill;

    // Reverse the 32-bit unpacked response words into line order, two per limb.
    constexpr unsigned limbs = icache_glue_v::IC_LINE_W / 64;
    for (unsigned w = 0; w < limbs; ++w) {
      const uint64_t pair = in.mem_resp_data.w[limbs - 1 - w];
      out.u_ctl__mem_resp_data.w[w] = (pair << 32) | (pair >> 32);
    }
    if (t.capture_fill) t.incoming_fill = out.u_ctl__mem_resp_data;
    // <<< END OF YOUR PHASE 1 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_2(const In_2& in, const Q& q, Tmp& t, Out_2& out) {
    // >>> YOUR PHASE 2 OUTPUTS: write exactly these 1 outputs:
    //   u_arr__fdip_peek_tag
    //   inputs that become readable at this phase (20):
    //     invalidate u_arr__first_invalid u_arr__has_invalid u_arr__repl_way u_ctl__arr_cmp_valid
    //     u_ctl__mem_req_valid u_ctl__resp_line u_ctl__resp_pc u_ctl__resp_ppn u_ctl__tw_line u_ctl__tw_way
    //     u_itlb__page_fault u_itlb__peek_fdip_ok u_itlb__peek_fdip_paddr u_itlb__ppn u_itlb__ppn_valid
    //     u_itlb__ptw_req_root_ppn u_itlb__ptw_req_valid u_itlb__ptw_req_vpn u_itlb__ptw_resp_consumed
    t.peek_pa = in.u_itlb__peek_fdip_paddr & ~(line_bytes - 1);
    out.u_arr__fdip_peek_tag = (q.probe.busy ? q.probe.pa : t.peek_pa) >> page_bits;
    // <<< END OF YOUR PHASE 2 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_3(const In_3& in, const Q& q, Tmp& t, Out_3& out) {
    // >>> YOUR PHASE 3 OUTPUTS: write exactly these 8 outputs:
    //   dc_req_addr dc_req_valid mem_req_addr mem_req_bypass mem_req_id mem_req_total_size mem_req_valid
    //   mem_resp_ready
    //   inputs that become readable at this phase (9):
    //     u_arr__b_hit u_arr__fdip_peek_hit u_arr__hit u_ctl__dc_req_addr u_ctl__dc_req_valid u_ctl__f0_from_sram
    //     u_ctl__mem_resp_ready u_ctl__resp_page_fault u_ctl__resp_valid
    // Retire this cycle's bus handshakes before looking for a free slot.
    unsigned active = q.active;
    unsigned issued = q.issued;
    unsigned canceled = q.canceled;
    bool sending = q.sending;
    unsigned send_slot = q.send_slot;
    if (in.fence_i) {
      active &= issued | (sending ? 1u << send_slot : 0);
      canceled |= active;
    }
    if (t.prefetch_accept) {
      const unsigned slot = in.mem_req_accepted_id & 1;
      issued |= 1u << slot;
      if (slot == send_slot) sending = false;
    }
    if (t.prefetch_response) {
      const unsigned slot = in.mem_resp_id & 1;
      const unsigned keep = ~(1u << slot);
      active &= keep;
      issued &= keep;
      canceled &= keep;
      if (slot == send_slot) sending = false;
    }

    auto& probe = t.probe;
    probe = q.probe;
    const bool stop_probe = in.refetch || in.fence_i;
    const bool demand_busy = in.u_ctl__demand_dc_busy;
    const bool can_issue = !sending && !in.u_ctl__demand_mem_req_step0 && active != slot_mask;
    bool launch_probe = false;
    if (q.probe.busy) {
      probe.canceled |= stop_probe;
      if (in.dc_resp_valid) {
        if (!probe.canceled) {
          if (in.dc_resp_retry) {
            if (!demand_busy) probe.retry = true;
          } else if (in.dc_resp_miss && can_issue && !in.u_arr__fdip_peek_hit &&
                     !duplicate_pa(in, q, active, q.probe.pa)) {
            // A DCache probe miss promotes the line to an AXI prefetch.
            send_slot = __builtin_ctz(slot_mask & ~active);
            const unsigned bit = 1u << send_slot;
            active |= bit;
            issued &= ~bit;
            canceled &= ~bit;
            sending = t.allocate_slot = true;
          }
        }
        probe.busy = probe.canceled = false;
      }
    } else if (!stop_probe && !demand_busy) {
      if (probe.retry) {
        probe.retry = false;
        launch_probe = true;
      } else if (can_issue && q.queue_count != 0) {
        // A peek is consumed even when translation or the tag check rejects it.
        t.pop_queue = true;
        if (in.u_itlb__peek_fdip_ok && (t.peek_pa >> 31) && !in.u_arr__fdip_peek_hit &&
            !duplicate_pa(in, q, active, t.peek_pa)) {
          probe.pa = t.peek_pa;
          probe.index = t.peek_index;
          launch_probe = true;
        }
      }
      if (launch_probe) {
        probe.busy = true;
        probe.canceled = false;
      }
    }
    if (stop_probe || demand_busy) probe.retry = false;

    t.active = active;
    t.issued = issued;
    t.canceled = canceled;
    t.sending = sending;
    t.send_slot = send_slot;

    out.dc_req_valid = launch_probe || in.u_ctl__dc_req_valid;
    out.dc_req_addr = launch_probe ? probe.pa : in.u_ctl__dc_req_addr;
    out.mem_resp_ready = in.u_ctl__mem_resp_ready || t.prefetch_response;
    out.mem_req_valid = sending || in.u_ctl__mem_req_valid;
    out.mem_req_addr = sending ? (t.allocate_slot ? q.probe.pa : q.slots[send_slot].pa)
                               : in.u_ctl__mem_req_addr;
    out.mem_req_id = sending ? fdip_id_base + send_slot : in.u_ctl__mem_req_id;
    out.mem_req_total_size = sending ? line_bytes - 1 : in.u_ctl__mem_req_total_size;
    out.mem_req_bypass = !sending && in.u_ctl__mem_req_bypass;
    // <<< END OF YOUR PHASE 3 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_next(const In& in, const Q& q, const Tmp& t, D& d) {
    // >>> YOUR NEXT STATE: d == q on entry; write only the registers that change (arrays: d.a.at(i) = v); read q, not d
    d.first_cycle = !in.rst_n;
    if (!in.rst_n) {
      d.fetch = {};
      d.bypass_line = {};
      d.active = d.issued = d.canceled = 0;
      d.sending = false;
      d.send_slot = 0;
      for (unsigned slot = 0; slot < icache_glue_v::FDIP_N; ++slot) d.slots.at(slot) = {};
      d.probe = {};
      d.fill_valid = false;
      d.fill_index = d.fill_tag = 0;
      d.fill_line = {};
      d.queue_head = d.queue_count = 0;
      for (unsigned i = 0; i < icache_glue_v::FDIP_Q; ++i) d.queue.at(i) = 0;
      return;
    }

    const uint64_t pc = in.u_ctl__resp_pc;
    const unsigned offset = pc & (line_bytes - 1);
    const bool same_page = page_has_next_line(pc);
    const bool straddle = same_page && offset > line_bytes / 2;
    const bool tail = same_page && offset == line_bytes / 2;
    const bool from_sram = in.u_ctl__f0_from_sram;
    const bool b_enable = from_sram && (straddle || tail) &&
                          (in.u_ctl__resp_ppn >> (icache_glue_v::IC_TAG_W - 1));
    const bool valid = !in.invalidate && in.u_ctl__resp_valid;
    const unsigned a_len = straddle ? (line_bytes - offset) / 2 : 0;
    if (in.refetch) {
      d.fetch = {};
    } else {
      d.fetch.pc = pc;
      d.fetch.valid = valid;
      d.fetch.from_sram = from_sram;
      d.fetch.page_fault = in.u_ctl__resp_page_fault;
      d.fetch.single_word = in.u_ctl__resp_single_word;
      d.fetch.b_hit = b_enable && in.u_arr__b_hit;
      d.fetch.b_straddle = b_enable && straddle;
      d.fetch.b_tail = b_enable && tail;
      d.fetch.a_len = a_len;
      d.fetch.b_words = straddle ? ((0u - a_len) & (fetch_lanes - 1)) : tail;
    }
    if (valid && !from_sram) d.bypass_line = in.u_ctl__resp_line;

    d.active = t.active;
    d.issued = t.issued;
    d.canceled = t.canceled;
    d.sending = t.sending;
    d.send_slot = t.send_slot;
    if (t.allocate_slot) {
      auto& slot = d.slots.at(t.send_slot);
      slot.pa = q.probe.pa;
      slot.index = q.probe.index;
    }
    d.probe = t.probe;
    if (t.capture_fill) {
      const auto& slot = q.slots[in.mem_resp_id & 1];
      d.fill_valid = true;
      d.fill_index = slot.index;
      d.fill_tag = slot.pa >> page_bits;
      d.fill_line = t.incoming_fill;
    } else if (in.fence_i || t.drain_fill) {
      d.fill_valid = false;
    }

    // Pop first, then append the Block B miss, apply S2 clear, and append S2.
    // Clears affect the cursor, not the storage (the peek exposes stale entries).
    unsigned head = in.fence_i ? 0 : (q.queue_head + t.pop_queue) & queue_mask;
    unsigned count = in.fence_i ? 0 : q.queue_count - t.pop_queue;
    unsigned write_index = icache_glue_v::FDIP_Q;
    uint64_t write_line = 0;
    const auto enqueue = [&](uint64_t line) {
      for (unsigned k = 0; k < count; ++k) {
        const unsigned i = (head + k) & queue_mask;
        if ((i == write_index ? write_line : q.queue[i]) == line) return;
      }
      if (count == icache_glue_v::FDIP_Q) {
        head = (head + 1) & queue_mask;
        --count;
      }
      write_index = (head + count) & queue_mask;
      write_line = line;
      d.queue.at(write_index) = line;
      ++count;
    };
    if (b_enable && !in.u_arr__b_hit) {
      enqueue((pc + line_bytes) >> line_bits);
    }
    if (in.fdip_s2_clear) head = count = 0;
    if (in.fdip_s2_en) enqueue(in.fdip_s2_va >> line_bits);
    d.queue_head = head;
    d.queue_count = count;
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
static_assert(std::is_same_v<icache_glue::In, icache_glue_In> && std::is_same_v<icache_glue::Out, icache_glue_Out> && icache_glue::kFrameV3, "icache_glue: the generated frame was changed");
