// icache_ctl model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module icache_ctl, cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/icache_ctl_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/icache_ctl_ports.h"
#include "gen/icache_ctl_views.h"   // named views of the packed ports (tools/port_views.py)
struct icache_ctl {
  using In = icache_ctl_In; using Out = icache_ctl_Out; using Care = icache_ctl_Care; using Out_S = icache_ctl_Out_S;
  using In_0 = icache_ctl_In_0; using Out_0 = icache_ctl_Out_0;
  using In_1 = icache_ctl_In_1; using Out_1 = icache_ctl_Out_1;
  using In_2 = icache_ctl_In_2; using Out_2 = icache_ctl_Out_2;
  using In_3 = icache_ctl_In_3; using Out_3 = icache_ctl_Out_3;
  using In_4 = icache_ctl_In_4; using Out_4 = icache_ctl_Out_4;
  static constexpr bool kFrameV3 = true;
  struct Q {
      // >>> YOUR REGISTERS: small registers as plain fields (default 0); every array as llmcpp::DArr<Elem, N> (read q.a[i], write d.a.at(i) = v)
      struct Control {
        uint64_t req_pc{};
        uint32_t ppn{};
        uint16_t inflight{}, canceled{};  // AXI ID bitmaps
        uint8_t state{}, miss_txid{}, probe_word{}, replace_idx{};
        bool req_valid{}, ifu_ready{}, miss_txv{}, ready_seen{};
        bool probe_inflight{}, probe_done{}, probe_hit{};
      } ctl;
      llmcpp::BV<icache_ctl_v::IC_LINE_W> saved_mem_line;
      // Pack two probe words per entry, in the order of the output line limbs.
      llmcpp::DArr<uint64_t, icache_ctl_v::IC_WORDS / 2> probe_line;
      // <<< END OF YOUR REGISTERS
  };
  using D = Q;
  struct Tmp {
      // >>> YOUR PER-CYCLE VALUES: reset every cycle before ph_state; written by a phase, read by later phases / ph_next
      Q::Control invalidated;
      unsigned drop_mask{};
      uint8_t replace_next{};
      bool idle{}, swap_req{}, swap_wait{}, wait_dc{}, cancel_wait{}, uncache{};
      bool kill{}, probe_issue{}, probe_take{}, probe_write{}, probe_done{}, probe_hit{};
      bool has_req{}, rd_en{}, slot_idle{}, accepted{}, active_resp{}, grant{}, finish{}, send_mem{};
      bool fast{}, translated_slot{}, idle_answer{};
      // <<< END OF YOUR PER-CYCLE VALUES
  };
    // >>> YOUR HELPERS: static functions shared by the phases
    using Control = Q::Control;
    using Line = llmcpp::BV<icache_ctl_v::IC_LINE_W>;
    using State = uint8_t;
    static constexpr State Idle = icache_ctl_v::ic_state_e::IC_IDLE;
    static constexpr State SwapReq = icache_ctl_v::ic_state_e::IC_SWAP_REQ;
    static constexpr State SwapWait = icache_ctl_v::ic_state_e::IC_SWAP_WAIT;
    static constexpr State WaitDC = icache_ctl_v::ic_state_e::IC_WAIT_DC;
    static constexpr State CancelWait = icache_ctl_v::ic_state_e::IC_CANCEL_WAIT;
    static constexpr unsigned kLineShift = icache_ctl_v::IC_OFF_W;
    static constexpr unsigned kPageShift = 12;
    static constexpr unsigned kPageMask = (1u << kPageShift) - 1;
    static constexpr unsigned kLineMask = (1u << kLineShift) - 1;
    static constexpr unsigned kWordShift = 2;
    static constexpr unsigned kIndexMask = (1u << icache_ctl_v::IC_IDX_W) - 1;
    static constexpr unsigned kWayMask = (1u << icache_ctl_v::IC_WAY_W) - 1;
    static constexpr unsigned kWordMask = icache_ctl_v::IC_WORDS - 1;
    static constexpr unsigned kDemandIds = 0xff;  // FDIP owns IDs 8 and 9

    static bool uncacheable(uint32_t ppn) {
      // The low physical GiB is uncached.
      return (ppn >> (icache_ctl_v::IC_TAG_W - 2)) == 0;
    }
    static uint32_t line_address(const Control& r) {
      return (r.ppn << kPageShift) | (r.req_pc & (kPageMask & ~kLineMask));
    }
    static uint32_t probe_address(const Control& r) {
      return line_address(r) | (r.probe_word << kWordShift);
    }
    static bool can_probe(const Control& r, bool busy, bool uncached) {
      return !busy && !uncached && r.req_valid && !r.probe_done && !r.probe_inflight;
    }
    static uint64_t insert_word(uint64_t limb, unsigned word, uint64_t data) {
      const unsigned shift = (word & 1) * icache_ctl_v::IC_WORD_W;
      constexpr uint64_t word_mask = (1ull << icache_ctl_v::IC_WORD_W) - 1;
      return (limb & ~(word_mask << shift)) | ((data & word_mask) << shift);
    }
    static Line memory_line(const Line& bus, bool uncached, uint64_t pc) {
      if (!uncached) return bus;
      Line line;
      const unsigned word = (pc >> kWordShift) & kWordMask;
      line.w[word / 2] = insert_word(0, word, bus.w[0]);
      return line;
    }

    struct Response {
      unsigned drop;
      bool active;
    };
    static Response classify_response(const In_1& in, const Control& r, bool accepted_in_swap_req) {
      if (!in.mem_resp_valid) return {0, false};
      const unsigned id = 1u << in.mem_resp_id;
      const bool in_flight = r.inflight & id;
      if (r.canceled & id) return {id, false};
      // AXI can return the line in the same cycle it accepts the request.
      const bool active = r.miss_txv && in.mem_resp_id == r.miss_txid &&
                          (in_flight || accepted_in_swap_req);
      return {!active && !in_flight ? id : 0, active};
    }
    static void reset_probe(Control& r) {
      r.probe_inflight = r.probe_done = r.probe_hit = false;
      r.probe_word = 0;
    }

    // Cancel the fetch, but keep ownership of an accepted ID until its response
    // drains. A ready pulse without an accept needs one cycle of CancelWait.
    static Control cancel(const Control& r, const In_1& in, bool accepted, unsigned drop_mask) {
      Control next = r;
      const bool swap = r.state == SwapReq || r.state == SwapWait;
      const bool accepted_now = r.state == SwapReq && accepted && r.miss_txv;
      const bool outstanding = r.miss_txv && (r.state == SwapWait || accepted_now);
      const bool late_accept = r.state == CancelWait && r.miss_txv && accepted;
      const unsigned abandoned = ((swap && outstanding) || late_accept) ? 1u << r.miss_txid : 0;
      next.inflight = (r.inflight & ~drop_mask) | abandoned;
      next.canceled = (r.canceled & ~drop_mask) | abandoned;
      next.state = Idle;
      if (r.state != Idle) {
        const bool wait_accept = swap && r.miss_txv && !outstanding &&
                                 (r.ready_seen || (r.state == SwapReq && in.mem_req_ready));
        next.state = wait_accept ? CancelWait : Idle;
        next.miss_txv = next.ready_seen = wait_accept;
        reset_probe(next);
      }
      next.req_valid = false;
      next.ifu_ready = next.state == Idle && !accepted_now;
      return next;
    }

    static void advance(const In_4& in, const Control& r, const Tmp& t, Control& next) {
      next.inflight = r.inflight & ~t.drop_mask;
      next.canceled = r.canceled & ~t.drop_mask;
      bool req_ready;
      if (t.idle) {
        req_ready = !r.req_valid || t.idle_answer;
        if (t.translated_slot && !in.page_fault) {
          next.ppn = in.ppn;
          // Only registered misses allocate. A drop frees its ID for next cycle.
          const unsigned free = ~r.inflight & kDemandIds;
          if (!in.hit && (r.miss_txv || free)) {
            next.state = SwapReq;
            next.miss_txv = true;
            next.miss_txid = r.miss_txv ? r.miss_txid : __builtin_ctz(free);
            next.ready_seen = false;
            reset_probe(next);
          }
        }
      } else {
        const unsigned id = 1u << r.miss_txid;
        req_ready = t.finish || t.cancel_wait;
        if (t.grant) next.replace_idx = t.replace_next;
        if (req_ready) {
          next.state = Idle;
          next.miss_txv = next.ready_seen = false;
          reset_probe(next);
          if (t.finish && r.miss_txv) next.inflight &= ~id;
          if (t.cancel_wait && r.miss_txv && t.accepted) {
            next.inflight |= id;
            next.canceled |= id;
          }
        } else {
          if (t.swap_req && in.mem_req_ready && r.miss_txv) next.ready_seen = true;
          next.probe_inflight = !(r.req_valid && t.uncache) &&
                                 (t.probe_issue || (r.probe_inflight && !t.probe_take));
          next.probe_done = t.probe_done;
          next.probe_hit = t.probe_hit;
          if (r.req_valid && t.uncache) next.probe_word = 0;
          else if (t.probe_write && r.probe_word != kWordMask) next.probe_word = r.probe_word + 1;
          if (t.grant) {
            // Memory won the race; retain its line while the word probe finishes.
            next.state = WaitDC;
            next.miss_txv = next.ready_seen = false;
            next.inflight &= ~id;
          } else if (t.swap_req && t.accepted && !t.active_resp) {
            next.state = SwapWait;
            next.inflight |= id;
          }
        }
      }

      // A fast hit/fault answers the incoming request without filling the slot.
      if (t.idle && t.fast && t.idle_answer) {
        next.req_valid = false;
      } else if (req_ready) {
        next.req_valid = t.slot_idle && in.req_valid_in;
        if (next.req_valid) next.req_pc = in.pc;
      }
      next.ifu_ready = req_ready && !next.req_valid;
    }
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 10 outputs:
    //   demand_idle_req demand_miss_line demand_miss_txv mem_req_addr mem_req_bypass mem_req_id mem_req_total_size
    //   r_req_valid_o tw_index tw_tag
    const auto& r = q.ctl;
    t.idle = r.state == Idle;
    t.swap_req = r.state == SwapReq;
    t.swap_wait = r.state == SwapWait;
    t.wait_dc = r.state == WaitDC;
    t.cancel_wait = r.state == CancelWait;
    t.uncache = uncacheable(r.ppn);
    t.slot_idle = t.idle && !r.req_valid && !r.miss_txv;

    const uint32_t base = line_address(r);
    out.r_req_valid_o = r.req_valid;
    out.demand_idle_req = t.idle && r.req_valid;
    out.demand_miss_txv = r.miss_txv;
    out.demand_miss_line = base >> kLineShift;
    out.mem_req_addr = base | (t.uncache ? r.req_pc & kLineMask : 0);
    out.mem_req_bypass = t.uncache;
    out.mem_req_id = r.miss_txid;
    out.mem_req_total_size = t.uncache ? (1u << kWordShift) - 1 : kLineMask;
    out.tw_index = (r.req_pc >> kLineShift) & kIndexMask;
    out.tw_tag = r.ppn;
    // <<< END OF YOUR STATE OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_0(const In_0& in, const Q& q, Tmp& t, Out_0& out) {
    // >>> YOUR PHASE 0 OUTPUTS: write exactly these 5 outputs:
    //   arr_rd_index arr_rd_pc demand_dc_busy icache_ready mmu_req_vtag
    //   inputs that become readable at this phase (13):
    //     dc_probe_busy dc_resp_data dc_resp_miss dc_resp_retry dc_resp_valid fdip_fb_busy fence_i itlb_flush
    //     mem_req_accepted_id mem_resp_id pc refetch rst_n
    const auto& r = q.ctl;
    t.kill = in.refetch || in.fence_i;
    out.arr_rd_pc = r.req_valid ? r.req_pc : in.pc;
    out.arr_rd_index = (out.arr_rd_pc >> kLineShift) & kIndexMask;
    out.mmu_req_vtag = out.arr_rd_pc >> kPageShift;
    out.icache_ready = t.slot_idle && r.ifu_ready && !in.itlb_flush && !in.fence_i && !in.fdip_fb_busy;

    // Idle and CancelWait are entered with the probe state clear. Neither
    // drives a probe or selects probe data, but CancelWait is still busy.
    if (t.idle || t.cancel_wait) {
      out.demand_dc_busy = t.cancel_wait;
      return;
    }

    // Cached fills probe D-cache a word at a time; an uncached fetch needs no probe.
    const bool skip_probe = r.req_valid && t.uncache;
    t.probe_issue = (!t.kill || !t.wait_dc) && can_probe(r, in.dc_probe_busy, t.uncache);
    t.probe_take = !skip_probe && r.probe_inflight && in.dc_resp_valid;
    const bool completed_word = t.probe_take && !in.dc_resp_retry;
    t.probe_write = completed_word && !in.dc_resp_miss;
    t.probe_hit = !skip_probe && (completed_word ? t.probe_write : r.probe_hit);
    t.probe_done = skip_probe || r.probe_done ||
                   (completed_word && (in.dc_resp_miss || r.probe_word == kWordMask));
    // Issuing a probe already requires !probe_done.
    out.demand_dc_busy = !r.probe_done || r.probe_inflight;
    // <<< END OF YOUR PHASE 0 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_1(const In_1& in, const Q& q, Tmp& t, Out_1& out) {
    // >>> YOUR PHASE 1 OUTPUTS: write exactly these 6 outputs:
    //   arr_data_rd_en arr_rd_en demand_mem_req_step0 mmu_req_valid resp_single_word tw_we
    //   inputs that become readable at this phase (4):
    //     mem_req_accepted mem_req_ready mem_resp_valid req_valid_in
    const auto& r = q.ctl;
    t.has_req = r.req_valid || in.req_valid_in;
    t.rd_en = !in.refetch && t.has_req;
    out.arr_rd_en = t.rd_en;
    out.arr_data_rd_en = !t.kill && t.idle && t.has_req;
    out.mmu_req_valid = !t.kill && (r.req_valid || (t.slot_idle && in.req_valid_in));

    t.accepted = in.mem_req_accepted && in.mem_req_accepted_id == r.miss_txid;
    const auto response = classify_response(in, r, t.swap_req && t.accepted);
    t.active_resp = response.active;
    t.drop_mask = response.drop;
    t.grant = t.active_resp && (t.swap_wait || (t.swap_req && t.accepted));
    t.finish = (t.grant || t.wait_dc) && t.probe_done;
    t.send_mem = !t.kill && t.swap_req && !t.accepted;
    out.demand_mem_req_step0 = t.send_mem;
    out.resp_single_word = t.finish && t.uncache;
    out.tw_we = !t.kill && t.finish && !t.uncache;
    // <<< END OF YOUR PHASE 1 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_2(const In_2& in, const Q& q, Tmp& t, Out_2& out) {
    // >>> YOUR PHASE 2 OUTPUTS: write exactly these 3 outputs:
    //   resp_line tw_line tw_way
    //   inputs that become readable at this phase (4):
    //     first_invalid has_invalid mem_resp_data repl_way
    const auto& r = q.ctl;
    t.replace_next = r.replace_idx;
    if (!t.uncache) {
      if (in.has_invalid) t.replace_next = in.first_invalid;
      else if (t.rd_en) t.replace_next = in.repl_way;
      else t.replace_next = (r.replace_idx + 1) & kWayMask;
    }
    out.tw_way = t.wait_dc ? r.replace_idx : t.replace_next;

    // The bus payload also passes through in idle cycles. A completing probe
    // forwards the current word before that word reaches the line buffer.
    if (t.probe_hit) {
      for (unsigned i = 0; i < icache_ctl_v::IC_WORDS / 2; ++i) out.resp_line.w[i] = q.probe_line[i];
      if (t.probe_write) {
        auto& limb = out.resp_line.w[r.probe_word / 2];
        limb = insert_word(limb, r.probe_word, in.dc_resp_data);
      }
    } else if (t.wait_dc) {
      out.resp_line = q.saved_mem_line;
    } else {
      out.resp_line = memory_line(in.mem_resp_data, t.uncache, r.req_pc);
    }
    out.tw_line = out.resp_line;
    // <<< END OF YOUR PHASE 2 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_3(const In_3& in, const Q& q, Tmp& t, Out_3& out) {
    // >>> YOUR PHASE 3 OUTPUTS: write exactly these 4 outputs:
    //   arr_cmp_valid mem_req_valid resp_pc resp_ppn
    //   inputs that become readable at this phase (4):
    //     invalidate page_fault ppn ppn_valid
    const auto& r = q.ctl;
    t.fast = !r.req_valid && in.req_valid_in && in.ppn_valid;
    t.translated_slot = r.req_valid && in.ppn_valid;
    out.arr_cmp_valid = t.idle && !t.kill && t.has_req && in.ppn_valid && !in.page_fault;
    out.mem_req_valid = !in.invalidate && t.send_mem;
    out.resp_pc = t.idle && t.fast ? in.pc : r.req_pc;
    out.resp_ppn = t.idle ? in.ppn : r.ppn;
    // <<< END OF YOUR PHASE 3 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_4(const In_4& in, const Q& q, Tmp& t, Out_4& out) {
    // >>> YOUR PHASE 4 OUTPUTS: write exactly these 6 outputs:
    //   dc_req_addr dc_req_valid f0_from_sram mem_resp_ready resp_page_fault resp_valid
    //   inputs that become readable at this phase (1):
    //     hit
    const auto& r = q.ctl;
    t.idle_answer = t.idle && (t.fast || t.translated_slot) && (in.page_fault || in.hit);
    out.resp_page_fault = t.idle_answer && in.page_fault;
    out.resp_valid = !t.kill && (t.idle_answer || t.finish);
    out.f0_from_sram = !t.kill && t.idle_answer && !in.page_fault;

    if (in.invalidate) {
      // Invalidate applies a second cancellation to the result of the first
      // evaluation, so its response classification and address use that state.
      Control intermediate = r;
      if (t.kill) intermediate = cancel(r, in, t.accepted, t.drop_mask);
      else advance(in, r, t, intermediate);
      const bool swap_req = intermediate.state == SwapReq;
      const bool swap = swap_req || intermediate.state == SwapWait;
      const bool accepted = in.mem_req_accepted && in.mem_req_accepted_id == intermediate.miss_txid;
      const auto response = classify_response(in, intermediate, swap_req && accepted);
      out.dc_req_valid = swap && can_probe(intermediate, in.dc_probe_busy, uncacheable(intermediate.ppn));
      out.dc_req_addr = probe_address(intermediate);
      out.mem_resp_ready = response.drop != 0;
      t.invalidated = cancel(intermediate, in, accepted, response.drop);
    } else {
      out.dc_req_valid = t.probe_issue;
      out.dc_req_addr = probe_address(r);
      out.mem_resp_ready = t.drop_mask != 0 || (!t.kill && t.grant);
    }
    // <<< END OF YOUR PHASE 4 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_next(const In& in, const Q& q, const Tmp& t, D& d) {
    // >>> YOUR NEXT STATE: d == q on entry; write only the registers that change (arrays: d.a.at(i) = v); read q, not d
    const auto& r = q.ctl;
    if (!in.rst_n) d.ctl = Control{};
    else if (in.invalidate) d.ctl = t.invalidated;
    else if (t.kill) d.ctl = cancel(r, in, t.accepted, t.drop_mask);
    else advance(in, r, t, d.ctl);

    // Reset and the second cancellation affect control only; the first kill
    // is what gates these two line writes.
    if (!t.kill) {
      if (t.grant) d.saved_mem_line = memory_line(in.mem_resp_data, t.uncache, r.req_pc);
      if (t.probe_write && !t.idle && !t.cancel_wait) {
        const unsigned limb = r.probe_word / 2;
        d.probe_line.at(limb) = insert_word(q.probe_line[limb], r.probe_word, in.dc_resp_data);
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
static_assert(std::is_same_v<icache_ctl::In, icache_ctl_In> && std::is_same_v<icache_ctl::Out, icache_ctl_Out> && icache_ctl::kFrameV3, "icache_ctl: the generated frame was changed");
