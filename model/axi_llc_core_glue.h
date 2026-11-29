// axi_llc_core_glue model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module axi_llc_core__glue (the module axi_llc_core with its child units cut out; their ports are the child__port fields), cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/axi_llc_core_glue_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/axi_llc_core_glue_ports.h"
#include "gen/axi_llc_core_glue_views.h"   // named views of the packed ports (tools/port_views.py)
struct axi_llc_core_glue {
  using In = axi_llc_core_glue_In; using Out = axi_llc_core_glue_Out; using Care = axi_llc_core_glue_Care; using Out_S = axi_llc_core_glue_Out_S;
  using In_0 = axi_llc_core_glue_In_0; using Out_0 = axi_llc_core_glue_Out_0;
  using In_1 = axi_llc_core_glue_In_1; using Out_1 = axi_llc_core_glue_Out_1;
  using In_2 = axi_llc_core_glue_In_2; using Out_2 = axi_llc_core_glue_Out_2;
  using In_3 = axi_llc_core_glue_In_3; using Out_3 = axi_llc_core_glue_Out_3;
  using In_4 = axi_llc_core_glue_In_4; using Out_4 = axi_llc_core_glue_Out_4;
  static constexpr bool kFrameV3 = true;
  struct Q {
      // >>> YOUR REGISTERS: small registers as plain fields (default 0); every array as llmcpp::DArr<Elem, N> (read q.a[i], write d.a.at(i) = v)
    struct Lookup {
      uint32_t addr{};
      uint16_t pch{};
      uint8_t size{}, master{}, id{};
      bool valid{}, issued{}, write{}, prefetch{}, bypass{};
    } lookup;

    struct ReadResponse {
      llmcpp::BV<512> data{};
      uint8_t id{};
    };
    struct ResponseQueue { unsigned head{}, count{}; };
    llmcpp::DArr<ResponseQueue, axi_llc_core_glue_v::NR> read_queue;
    llmcpp::DArr<ReadResponse, axi_llc_core_glue_v::NR * axi_llc_core_glue_v::RQC> read_data;
    unsigned read_fresh{}, read_rr{}, write_rr{};

    struct WriteRequest {
      llmcpp::BV<512> data{};
      uint64_t strb{};
      uint32_t addr{};
      uint8_t size{}, id{};
      bool bypass{};
    };
    struct WritePort {
      WriteRequest ctx;
      llmcpp::BV<512> commit_data{};
      uint32_t victim_addr{}, resp_line{};
      uint8_t way{}, resp_id{}, resp_code{}, mem_code{};
      unsigned valid{}, head{}, tail{};
      bool active{}, lookup_pending{}, committed{}, commit_pending{}, victim_wait{};
      bool mem_issued{}, mem_done{}, resp_valid{};
    };
    llmcpp::DArr<WritePort, axi_llc_core_glue_v::NW> writer;
    llmcpp::DArr<WriteRequest, axi_llc_core_glue_v::NW * axi_llc_core_glue_v::WQD> write_queue;

    struct Victim {
      llmcpp::BV<512> data{};
      uint32_t addr{};
    };
    Victim writeback;
    bool wb_valid{}, wb_issued{}, wb_forward{}, wb_owned{};
    unsigned wb_writer{}, wb_owner{};
    llmcpp::DArr<Victim, axi_llc_core_glue_v::VQD> victims;
    unsigned victim_valid{}, victim_head{}, victim_tail{};
      // <<< END OF YOUR REGISTERS
  };
  using D = Q;
  struct Tmp {
      // >>> YOUR PER-CYCLE VALUES: reset every cycle before ph_state; written by a phase, read by later phases / ph_next
    struct VictimCycle {
      unsigned remaining{}, bypass_grant{}, bypass_response{};
      uint32_t send_addr{}, next_addr{};
      bool keep{}, load{}, pop{}, send{}, busy{}, commit{};
      bool park_slot{}, push{}, next_valid{}, clear_owner{};
    } victim;
    struct WriteCycle {
      Q::WriteRequest incoming;
      unsigned queued{};
      uint32_t next_victim_addr{};
      bool fill{}, pop{}, push{}, respond{}, keep_response{}, mem_done{}, candidate{};
      bool active{}, committed{}, commit_pending{}, victim_wait{}, capture_pending{};
      bool context_hazard{};
    } write[axi_llc_core_glue_v::NW];
    struct ReadCycle {
      unsigned remaining{};
      bool pop{}, lookup{}, bypass{}, refill{};
    } read[axi_llc_core_glue_v::NR];
    unsigned read_busy{}, read_grant{}, write_rr{}, write_launch{};
    bool refill_write{}, refill_path{}, refill_committed{}, table_busy{}, issue{};
      // <<< END OF YOUR PER-CYCLE VALUES
  };
    // >>> YOUR HELPERS: static functions shared by the phases
    using Line = llmcpp::BV<512>;
    using TableWrite = llmcpp::BV<579>;
    static constexpr unsigned Readers = axi_llc_core_glue_v::NR;
    static constexpr unsigned Writers = axi_llc_core_glue_v::NW;
    static constexpr unsigned ResponseDepth = axi_llc_core_glue_v::RQC;
    static constexpr unsigned RequestDepth = axi_llc_core_glue_v::WQD;
    static constexpr unsigned VictimDepth = axi_llc_core_glue_v::VQD;

    static bool bit(uint64_t mask, unsigned index) { return (mask >> index) & 1; }
    static uint32_t line_of(uint32_t addr) { return addr & ~63u; }
    static unsigned set_of(uint32_t addr) {
      return (addr >> 6) & ((1u << axi_llc_core_glue_v::SB) - 1);
    }
    static unsigned pick(unsigned requests, unsigned start) {
      const unsigned after = requests & (~0u << start);
      const unsigned pool = after ? after : requests;
      return pool & -pool;
    }
    static unsigned index_of(unsigned grant) { return grant ? __builtin_ctz(grant) : 0; }

    // These interfaces are packed SV vectors: writer/MSHR zero is at the LSB.
    template<int W>
    static uint32_t addr_at(const llmcpp::BV<W>& packed, unsigned index) {
      return packed.w[index / 2] >> (32 * (index % 2));
    }
    static uint32_t addr_at(uint64_t packed, unsigned index) { return packed >> (32 * index); }
    template<int W>
    static bool mshr_hit(unsigned valid, const llmcpp::BV<W>& addresses, uint32_t line) {
      for (unsigned p = valid; p; p &= p - 1)
        if (addr_at(addresses, __builtin_ctz(p)) == line) return true;
      return false;
    }
    template<int W>
    static void put_line(llmcpp::BV<W>& packed, unsigned index, const Line& data) {
      for (unsigned word = 0; word < 8; ++word) packed.w[8 * index + word] = data.w[word];
    }
    template<int W>
    static Line get_line(const llmcpp::BV<W>& packed, unsigned index) {
      Line data;
      for (unsigned word = 0; word < 8; ++word) data.w[word] = packed.w[8 * index + word];
      return data;
    }
    static bool queued_victim_hit(const Q& q, unsigned valid, uint32_t line) {
      for (unsigned p = valid; p; p &= p - 1)
        if (q.victims[__builtin_ctz(p)].addr == line) return true;
      return false;
    }
    static bool current_victim_hit(const In_1& in, const Q& q, uint32_t line) {
      if (q.wb_valid && q.writeback.addr == line) return true;
      for (unsigned w = 0; w < Writers; ++w)
        if (q.writer[w].victim_wait && q.writer[w].victim_addr == line) return true;
      return mshr_hit(in.u_mshr__vh_cur, in.u_mshr__vh_addr_cur, line) ||
             queued_victim_hit(q, q.victim_valid, line);
    }
    static const Q::WriteRequest& front_write(const Q& q, const Tmp& t, unsigned w) {
      const auto& port = q.writer[w];
      return port.valid ? q.write_queue[w * RequestDepth + port.head] : t.write[w].incoming;
    }
    static const Q::WriteRequest& visible_write(const Q& q, const Tmp& t, unsigned w) {
      return t.write[w].fill ? front_write(q, t, w) : q.writer[w].ctx;
    }
    static Line merge_line(Line base, unsigned offset, const Line& data, uint64_t strb, unsigned size) {
      const unsigned limit = size + 1 < 64 - offset ? size + 1 : 64 - offset;
      if (limit < 64) strb &= (1ull << limit) - 1;
      for (; strb; strb &= strb - 1) {
        const unsigned byte = __builtin_ctzll(strb);
        const unsigned dst = offset + byte;
        const unsigned shift = 8 * (dst % 8);
        const uint64_t value = (data.w[byte / 8] >> (8 * (byte % 8))) & 255;
        base.w[dst / 8] = (base.w[dst / 8] & ~(255ull << shift)) | (value << shift);
      }
      return base;
    }
    static Line read_payload(uint32_t addr, const Line& data) {
      Line response{};
      const unsigned offset = (addr & 60) / 4;
      for (unsigned w = 0; w + offset / 2 < 8; ++w) {
        const unsigned src = w + offset / 2;
        response.w[w] = data.w[src];
        if (offset & 1) {
          response.w[w] >>= 32;
          if (src + 1 < 8) response.w[w] |= data.w[src + 1] << 32;
        }
      }
      return response;
    }
    static void table_write(TableWrite& packed, bool enable, uint32_t addr, unsigned way,
                            const Line& data, bool dirty, bool prefetch) {
      packed = {};
      const auto tw = axi_llc_core_glue_v::u_tables__tw_w(packed);
      tw.line_en(enable);
      tw.set(set_of(addr));
      tw.way(way);
      tw.tag(addr >> (6 + axi_llc_core_glue_v::SB));
      tw.dirty(dirty);
      tw.pf(prefetch);
      // The line straddles the 64-bit words, starting at bit 48.
      for (unsigned w = 0; w < 8; ++w)
        axi_llc_core_glue_v::pv_put(tw.w, 48 + 64 * w, 64, data.w[w]);
    }
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 32 outputs:
    //   hz_lk_addr hz_lk_id hz_lk_is_pf hz_lk_is_write hz_lk_master hz_lk_valid hz_rr_fresh hz_wc_line hz_wc_valid
    //   hz_wr_line rr_data rr_id rr_valid u_bingo__trig_pch u_mshr__a_addr u_mshr__a_bypass u_mshr__a_id
    //   u_mshr__a_master u_mshr__a_size u_mshr__lk_line u_mshr__lk_set u_mshr__own_addr u_mshr__own_idx
    //   u_resolve__bypass u_resolve__is_pf u_resolve__is_write u_resolve__laddr u_resolve__lk_master
    //   u_tables__rd_set wr_resp_code wr_resp_id wr_resp_valid
    const auto& lk = q.lookup;
    out.hz_lk_addr = out.u_mshr__a_addr = out.u_resolve__laddr = lk.addr;
    out.hz_lk_id = out.u_mshr__a_id = lk.id;
    out.hz_lk_master = out.u_mshr__a_master = out.u_resolve__lk_master = lk.master;
    out.hz_lk_is_pf = out.u_resolve__is_pf = lk.prefetch;
    out.hz_lk_is_write = out.u_resolve__is_write = lk.write;
    out.hz_lk_valid = lk.valid;
    out.u_mshr__a_bypass = out.u_resolve__bypass = lk.bypass;
    out.u_mshr__a_size = lk.size;
    out.u_bingo__trig_pch = lk.pch;
    out.u_mshr__lk_line = line_of(lk.addr);
    out.u_mshr__lk_set = out.u_tables__rd_set = set_of(lk.addr);
    out.u_mshr__own_idx = q.wb_owner;
    out.u_mshr__own_addr = q.writeback.addr;

    out.rr_valid = out.rr_id = 0;
    out.hz_rr_fresh = q.read_fresh;
    for (unsigned r = 0; r < Readers; ++r) {
      const auto& queue = q.read_queue[r];
      const auto& head = q.read_data[r * ResponseDepth + queue.head];
      out.rr_valid |= (queue.count != 0) << r;
      out.rr_id |= head.id << (4 * r);
      put_line(out.rr_data, r, head.data);
    }
    t.read_busy = out.rr_valid;

    out.hz_wc_line = out.hz_wr_line = 0;
    out.hz_wc_valid = out.wr_resp_valid = out.wr_resp_id = out.wr_resp_code = 0;
    for (unsigned w = 0; w < Writers; ++w) {
      const auto& port = q.writer[w];
      const uint64_t ctx_line = line_of(port.ctx.addr), resp_line = port.resp_line;
      out.hz_wc_line |= ctx_line << (32 * w);
      out.hz_wr_line |= resp_line << (32 * w);
      out.hz_wc_valid |= port.active << w;
      out.wr_resp_valid |= port.resp_valid << w;
      out.wr_resp_id |= port.resp_id << (4 * w);
      out.wr_resp_code |= port.resp_code << (2 * w);
    }
    // <<< END OF YOUR STATE OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_0(const In_0& in, const Q& q, Tmp& t, Out_0& out) {
    // >>> YOUR PHASE 0 OUTPUTS: write exactly these 11 outputs:
    //   mwr_addr mwr_id mwr_v u_bop__fill_line u_bop__fill_pf u_mshr__own_resp u_resolve__act
    //   u_resolve__mshr_line_hit u_resolve__reserved u_resolve__tbl_busy2 u_resolve__vwb_busy2
    //   inputs that become readable at this phase (47):
    //     mrr_data mrr_id mrr_v mwr_resp_code mwr_resp_v rd_dcache_pch rst_n u_bingo__q_empty u_bingo__q_head_line
    //     u_mshr__bad_resp u_mshr__cs_idx u_mshr__cs_v u_mshr__e_addr u_mshr__e_bypass u_mshr__e_id u_mshr__e_is_pf
    //     u_mshr__e_is_write u_mshr__e_master u_mshr__e_rcomm u_mshr__e_rdata u_mshr__e_way u_mshr__free_any_cur
    //     u_mshr__hz_id u_mshr__hz_is_pf u_mshr__hz_is_write u_mshr__hz_line u_mshr__hz_master u_mshr__hz_valid
    //     u_mshr__ml_line_cur u_mshr__ml_vld_cur u_mshr__mrd_addr u_mshr__mrd_size u_mshr__pf_alloc_ok_q
    //     u_mshr__resp_eid u_mshr__resp_master u_mshr__resp_want u_mshr__rsv_mask u_mshr__vh_addr_cur u_mshr__vh_cur
    //     u_resolve__alloc_is_write u_tables__lk_d u_tables__lk_line u_tables__lk_ok u_tables__lk_pf
    //     u_tables__lk_repl u_tables__lk_t u_tables__lk_v
    auto& v = t.victim;
    const bool response = in.mwr_resp_v && q.wb_valid && q.wb_issued;
    v.keep = q.wb_valid && !response;
    v.commit = response && q.wb_forward;
    const auto& head = q.victims[q.victim_head];
    const bool head_valid = bit(q.victim_valid, q.victim_head);
    v.pop = response && !q.wb_forward && !q.wb_owned && head_valid && head.addr == q.writeback.addr;
    v.remaining = q.victim_valid & ~(unsigned{v.pop} << q.victim_head);

    unsigned bypass_requests = 0, bypass_owners = 0;
    unsigned reserved = in.u_mshr__rsv_mask;
    for (unsigned w = 0; w < Writers; ++w) {
      const auto& port = q.writer[w];
      if (port.active && port.ctx.bypass && !port.mem_done) {
        if (port.mem_issued) bypass_owners |= 1u << w;
        else bypass_requests |= 1u << w;
      }
      if (port.commit_pending && set_of(port.ctx.addr) == set_of(q.lookup.addr) &&
          line_of(port.ctx.addr) != line_of(q.lookup.addr)) reserved |= 1u << port.way;
    }
    if (in.mwr_resp_v && !response) v.bypass_response = pick(bypass_owners, 0);
    // A free slot loads from the old queue head, even on a tick that pops it.
    v.load = !v.keep && head_valid && !bypass_owners;
    v.busy = v.keep || v.load;
    v.send = v.load || (v.keep && !q.wb_issued && !bypass_owners);
    v.send_addr = v.load ? head.addr : q.writeback.addr;
    v.bypass_grant = v.busy ? 0 : pick(bypass_requests, q.write_rr);

    out.mwr_v = v.send || v.bypass_grant;
    out.mwr_addr = 0;
    out.mwr_id = 0;
    if (v.send) out.mwr_addr = v.send_addr;
    else if (v.bypass_grant) {
      const auto& ctx = q.writer[index_of(v.bypass_grant)].ctx;
      out.mwr_addr = ctx.addr;
      out.mwr_id = ctx.id;
    }
    out.u_mshr__own_resp = response && !q.wb_forward && q.wb_owned;
    out.u_resolve__act = q.lookup.valid && q.lookup.issued && in.u_tables__lk_ok;
    out.u_resolve__mshr_line_hit = mshr_hit(in.u_mshr__ml_vld_cur, in.u_mshr__ml_line_cur, line_of(q.lookup.addr));
    out.u_resolve__reserved = reserved;
    out.u_resolve__tbl_busy2 = v.commit;
    out.u_resolve__vwb_busy2 = v.busy;
    out.u_bop__fill_line = in.u_mshr__e_addr >> 6;
    out.u_bop__fill_pf = in.u_mshr__e_is_pf;
    // <<< END OF YOUR PHASE 0 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_1(const In_1& in, const Q& q, Tmp& t, Out_1& out) {
    // >>> YOUR PHASE 1 OUTPUTS: write exactly these 7 outputs:
    //   mwr_data mwr_size mwr_strb u_resolve__wdata u_resolve__wsize u_resolve__wstrb wr_rdy
    //   inputs that become readable at this phase (26):
    //     rd_addr rd_byp rd_id rd_size rd_v u_bop__p_addr u_mshr__vh_s2 u_resolve__alloc_is_pf
    //     u_resolve__alloc_vdirty u_resolve__bingo_evict_reg u_resolve__bop_trig_line u_resolve__enq_data
    //     u_resolve__enq_v u_resolve__pick_way u_resolve__vict_addr u_resolve__vict_data u_resolve__vu_go
    //     u_resolve__vu_way wr_addr wr_byp wr_data wr_id wr_ready wr_size wr_strb wr_v
    const auto& v = t.victim;
    unsigned eligible = 0;
    for (unsigned p = v.busy ? 0 : in.wr_v; p; p &= p - 1) {
      const unsigned w = __builtin_ctz(p);
      if (q.writer[w].valid != (1u << RequestDepth) - 1 &&
          !current_victim_hit(in, q, line_of(addr_at(in.wr_addr, w)))) eligible |= 1u << w;
    }
    const unsigned grant = pick(eligible, q.write_rr);
    out.wr_rdy = grant;
    t.write_rr = grant ? (index_of(grant) + 1) % Writers : q.write_rr;

    for (unsigned w = 0; w < Writers; ++w) {
      auto& step = t.write[w];
      const auto& port = q.writer[w];
      const bool accept = bit(grant, w);
      if (accept) {
        step.incoming.addr = addr_at(in.wr_addr, w);
        step.incoming.data = get_line(in.wr_data, w);
        step.incoming.strb = in.wr_strb >> (64 * w);
        step.incoming.size = (in.wr_size >> (8 * w)) & 255;
        step.incoming.id = (in.wr_id >> (4 * w)) & 15;
        step.incoming.bypass = bit(in.wr_byp, w);
      }
      const bool commit = v.commit && q.wb_writer == w;
      step.keep_response = port.resp_valid && !bit(in.wr_ready, w);
      if (!v.busy && !port.active && !step.keep_response && (port.valid || accept)) {
        const uint32_t line = line_of(front_write(q, t, w).addr);
        bool blocked = mshr_hit(in.u_mshr__vh_s2, in.u_mshr__vh_addr_cur, line);
        for (unsigned other = 0; other < Writers && !blocked; ++other) {
          const auto& peer = q.writer[other];
          blocked = peer.victim_wait && !(v.commit && q.wb_writer == other) && peer.victim_addr == line;
        }
        step.fill = !blocked;
      }
      step.pop = step.fill && port.valid;
      step.push = accept && !(step.fill && !port.valid);
      step.queued = (port.valid & ~(unsigned{step.pop} << port.head)) | (unsigned{step.push} << port.tail);
      step.mem_done = port.mem_done || bit(v.bypass_response, w);
      step.respond = port.active && !step.keep_response &&
                     (port.ctx.bypass ? step.mem_done : (port.committed || commit));
      step.candidate = (port.lookup_pending && !step.respond) || step.fill;
    }
    const unsigned w = q.lookup.master % Writers;
    const auto& ctx = visible_write(q, t, w);
    out.u_resolve__wdata = ctx.data;
    out.u_resolve__wstrb = t.write[w].respond ? 0 : ctx.strb;
    out.u_resolve__wsize = t.write[w].respond ? 0 : ctx.size;

    if (v.send) {
      out.mwr_data = v.load ? q.victims[q.victim_head].data : q.writeback.data;
      out.mwr_strb = ~0ull;
      out.mwr_size = 63;
    } else if (v.bypass_grant) {
      const unsigned owner = index_of(v.bypass_grant);
      const auto& payload = visible_write(q, t, owner);
      out.mwr_data = payload.data;
      out.mwr_strb = t.write[owner].respond ? 0 : payload.strb;
      out.mwr_size = t.write[owner].respond ? 0 : payload.size;
    } else {
      out.mwr_data = {};
      out.mwr_strb = 0;
      out.mwr_size = 0;
    }
    // <<< END OF YOUR PHASE 1 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_2(const In_2& in, const Q& q, Tmp& t, Out_2& out) {
    // >>> YOUR PHASE 2 OUTPUTS: write exactly these 2 outputs:
    //   u_mshr__resp_acc u_resolve__acc_a
    //   inputs that become readable at this phase (8):
    //     rd_ready u_resolve__alloc_go u_resolve__bingo_evict u_resolve__cdone_set u_resolve__cpend_set
    //     u_resolve__cpend_vwait u_resolve__forw_go u_resolve__vu_data
    t.refill_path = in.u_mshr__cs_v && !in.u_mshr__e_rcomm && !in.u_mshr__e_bypass;
    t.refill_committed = in.u_mshr__cs_v && !t.refill_path;
    const bool refill_response = t.refill_committed && !in.u_mshr__e_is_pf;
    const unsigned lk_master = q.lookup.master;
    const unsigned mem_master = in.u_mshr__resp_master;
    const unsigned refill_master = in.u_mshr__e_master;
    const unsigned need = t.read_busy | (unsigned{in.u_resolve__enq_v} << lk_master) |
                          (unsigned{in.u_mshr__resp_want} << mem_master) |
                          (unsigned{refill_response} << refill_master);
    for (unsigned p = need; p; p &= p - 1) {
      const unsigned r = __builtin_ctz(p);
      auto& step = t.read[r];
      const unsigned count = q.read_queue[r].count;
      step.pop = count && !bit(q.read_fresh, r) && bit(in.rd_ready, r);
      unsigned used = count - step.pop;
      step.lookup = in.u_resolve__enq_v && r == lk_master && used < ResponseDepth;
      used += step.lookup;
      step.bypass = in.u_mshr__resp_want && r == mem_master && used < ResponseDepth;
      used += step.bypass;
      step.refill = refill_response && r == refill_master && used < ResponseDepth;
      step.remaining = used + step.refill;
    }
    out.u_resolve__acc_a = t.read[lk_master].lookup;
    out.u_mshr__resp_acc = t.read[mem_master].bypass;
    // <<< END OF YOUR PHASE 2 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_3(const In_3& in, const Q& q, Tmp& t, Out_3& out) {
    // >>> YOUR PHASE 3 OUTPUTS: write exactly these 4 outputs:
    //   u_bop__fill_v u_mshr__free_go u_mshr__rcomm_go u_tables__tw
    //   inputs that become readable at this phase (15):
    //     mrd_ready mwr_ready u_mshr__e_vaddr u_mshr__e_vdata u_mshr__e_vdirty u_mshr__e_vdone u_mshr__ml_line_d
    //     u_mshr__mrd_id u_mshr__mrd_v u_mshr__vh_addr_d u_resolve__bop_trig u_resolve__bop_trig_pf u_resolve__done
    //     u_resolve__retry u_resolve__tw
    auto& v = t.victim;
    const auto lookup_tw = axi_llc_core_glue_v::u_resolve__tw(in.u_resolve__tw);
    const bool lookup_write = lookup_tw.line_en() || lookup_tw.repl_en();
    const bool table_taken = v.commit || lookup_write;
    const bool victim_taken = v.busy || in.u_resolve__forw_go;
    bool park = false;
    bool refill_ok = t.refill_path;
    if (refill_ok && in.u_mshr__e_vdirty && !in.u_mshr__e_vdone) {
      const uint32_t addr = in.u_mshr__e_vaddr;
      const auto& lk = q.lookup;
      bool waiting = lk.valid && lk.write && lk.issued && !lk.bypass && line_of(lk.addr) == addr;
      for (unsigned w = 0; w < Writers && !waiting; ++w) {
        const auto& port = q.writer[w];
        waiting = port.commit_pending && line_of(port.ctx.addr) == addr;
      }
      const bool parked = (v.busy && !(v.keep && q.wb_forward) && v.send_addr == addr) ||
                          queued_victim_hit(q, v.remaining, addr);
      const bool needs_slot = !waiting && !parked;
      refill_ok = !waiting && !(needs_slot && victim_taken && v.remaining == ~0u);
      park = refill_ok && needs_slot;
    }
    v.park_slot = park && !victim_taken;
    v.push = park && victim_taken;
    v.next_valid = victim_taken || v.park_slot;
    v.next_addr = in.u_resolve__forw_go ? in.u_resolve__vict_addr :
                  v.park_slot ? in.u_mshr__e_vaddr : v.send_addr;

    const bool table_refill = refill_ok && !table_taken;
    const bool refill_read = table_refill && !in.u_mshr__e_is_write;
    t.refill_write = table_refill && in.u_mshr__e_is_write;
    t.table_busy = table_taken || table_refill;
    v.clear_owner = t.refill_committed && (in.u_mshr__e_is_pf || t.read[in.u_mshr__e_master].refill);
    out.u_bop__fill_v = out.u_mshr__rcomm_go = refill_read;
    out.u_mshr__free_go = v.clear_owner || t.refill_write;

    if (v.commit) {
      const auto& port = q.writer[q.wb_writer];
      table_write(out.u_tables__tw, true, port.ctx.addr, port.way, port.commit_data, true, false);
    } else if (lookup_write) {
      out.u_tables__tw = in.u_resolve__tw;
    } else {
      const uint32_t addr = in.u_mshr__e_addr;
      const bool write = in.u_mshr__e_is_write;
      if (write) {
        const unsigned w = in.u_mshr__e_master % Writers;
        const auto& ctx = visible_write(q, t, w);
        const Line data = merge_line(in.u_mshr__e_rdata, addr & 63, ctx.data,
                                     t.write[w].respond ? 0 : ctx.strb, ctx.size);
        table_write(out.u_tables__tw, table_refill, addr, in.u_mshr__e_way, data, true, false);
      } else {
        table_write(out.u_tables__tw, table_refill, addr, in.u_mshr__e_way,
                    in.u_mshr__e_rdata, false, in.u_mshr__e_is_pf);
      }
    }
    // <<< END OF YOUR PHASE 3 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_4(const In_4& in, const Q& q, Tmp& t, Out_4& out) {
    // >>> YOUR PHASE 4 OUTPUTS: write exactly these 3 outputs:
    //   rd_rdy u_bop__lk_free_pf u_tables__rd_req
    //   inputs that become readable at this phase (5):
    //     u_mshr__free_any_d u_mshr__has_master_d u_mshr__ml_vld_d u_mshr__pf_alloc_ok_d u_mshr__vh_d
    const bool lookup_free = !q.lookup.valid || in.u_resolve__done;
    unsigned launch_candidates = 0;
    for (unsigned w = 0; w < Writers; ++w) {
      auto& step = t.write[w];
      const auto& port = q.writer[w];
      const bool commit = t.victim.commit && q.wb_writer == w;
      const bool done = t.refill_write && in.u_mshr__e_master % Writers == w;
      const bool resolving = q.lookup.master % Writers == w;
      const bool lookup_done = resolving && in.u_resolve__cdone_set;
      step.capture_pending = resolving && in.u_resolve__cpend_set;
      step.active = step.fill || (port.active && !step.respond);
      step.committed = !step.respond && ((port.committed && !step.fill) || lookup_done || commit || done);
      step.commit_pending = !step.respond && ((port.commit_pending && !commit && !done) || step.capture_pending);
      step.victim_wait = !step.respond && ((port.victim_wait && !commit) ||
                                          (step.capture_pending && in.u_resolve__cpend_vwait));
      step.next_victim_addr = step.capture_pending ? in.u_resolve__vict_addr : port.victim_addr;
      const bool bypass = step.fill ? front_write(q, t, w).bypass : port.ctx.bypass;
      step.context_hazard = step.active && !(bypass ? (step.mem_done && !step.fill) : step.committed);
      launch_candidates |= step.candidate << w;
    }
    t.write_launch = lookup_free ? pick(launch_candidates, t.write_rr) : 0;
    if (t.write_launch) t.write_rr = (index_of(t.write_launch) + 1) % Writers;

    const auto victim_hit = [&](uint32_t line) {
      const auto& v = t.victim;
      if (v.next_valid && v.next_addr == line) return true;
      if (mshr_hit(in.u_mshr__vh_d, in.u_mshr__vh_addr_d, line)) return true;
      for (unsigned w = 0; w < Writers; ++w)
        if (t.write[w].victim_wait && t.write[w].next_victim_addr == line) return true;
      unsigned queued = v.remaining;
      if (v.push) {
        if (in.u_mshr__e_vaddr == line) return true;
        queued &= ~(1u << q.victim_tail);
      }
      return queued_victim_hit(q, queued, line);
    };
    const auto write_hit = [&](uint32_t line) {
      for (unsigned w = 0; w < Writers; ++w) {
        if (bit(in.wr_v & ~in.wr_byp, w) && line_of(addr_at(in.wr_addr, w)) == line) return true;
        const auto& step = t.write[w];
        const auto& port = q.writer[w];
        if (step.context_hazard && line_of(visible_write(q, t, w).addr) == line) return true;
        for (unsigned p = step.queued; p; p &= p - 1) {
          const unsigned slot = __builtin_ctz(p);
          const auto& entry = step.push && slot == port.tail ? step.incoming : q.write_queue[w * RequestDepth + slot];
          if (line_of(entry.addr) == line) return true;
        }
      }
      return false;
    };
    const auto mshr_match = [&](uint32_t line) {
      return mshr_hit(in.u_mshr__ml_vld_d, in.u_mshr__ml_line_d, line);
    };

    const bool open = lookup_free && !t.write_launch;
    unsigned eligible = 0;
    if (open && in.u_mshr__free_any_d) {
      const unsigned other_than_dcache = ((1u << Readers) - 1) & ~(1u << 1);
      const unsigned blocked = t.read_busy | (in.u_mshr__has_master_d & other_than_dcache & ~in.rd_byp);
      for (unsigned p = in.rd_v & ~blocked; p; p &= p - 1) {
        const unsigned r = __builtin_ctz(p);
        if (t.read[r].remaining) continue;
        const uint32_t line = line_of(addr_at(in.rd_addr, r));
        if (!write_hit(line) && !victim_hit(line) && !mshr_match(line)) eligible |= 1u << r;
      }
    }
    t.read_grant = pick(eligible, q.read_rr);
    out.rd_rdy = t.read_grant;
    out.u_bop__lk_free_pf = open && !t.read_grant;

    const auto& lk = q.lookup;
    const uint32_t lk_line = line_of(lk.addr);
    t.issue = lk.valid && !lk.issued && !t.table_busy && !victim_hit(lk_line) && (lk.prefetch || !mshr_match(lk_line));
    out.u_tables__rd_req = t.issue;
    // <<< END OF YOUR PHASE 4 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_next(const In& in, const Q& q, const Tmp& t, D& d) {
    // >>> YOUR NEXT STATE: d == q on entry; write only the registers that change (arrays: d.a.at(i) = v); read q, not d
    const bool reset = !in.rst_n;
    const auto& lk = q.lookup;
    const unsigned writer = index_of(t.write_launch);
    const unsigned reader = index_of(t.read_grant);
    const bool prefetch = in.u_bop__p_launch;
    const bool stay = !in.u_resolve__done;
    auto& next = d.lookup;
    next.valid = !reset && ((lk.valid && stay) || t.write_launch || t.read_grant || prefetch);
    next.issued = !reset && ((lk.issued && !in.u_resolve__retry && stay) || t.issue);
    next.write = !reset && ((lk.write && stay) || t.write_launch);
    next.prefetch = !reset && ((lk.prefetch && stay) || prefetch);
    next.bypass = !reset && ((lk.bypass && stay) || (t.read_grant & in.rd_byp) ||
                             (t.write_launch && visible_write(q, t, writer).bypass));
    if (t.write_launch) {
      const auto& req = visible_write(q, t, writer);
      next.addr = req.addr;
      next.size = req.size;
      next.id = req.id;
      next.master = writer;
      next.pch = 0;
    } else if (t.read_grant) {
      next.addr = addr_at(in.rd_addr, reader);
      next.size = (in.rd_size >> (8 * reader)) & 255;
      next.id = (in.rd_id >> (4 * reader)) & 15;
      next.master = reader;
      next.pch = reader == 1 ? in.rd_dcache_pch : 0;
    } else if (prefetch) {
      next.addr = in.u_bop__p_addr;
      next.size = 63;
      next.id = next.master = next.pch = 0;
    }
    d.read_rr = reset ? 0 : t.read_grant ? (reader + 1) % Readers : q.read_rr;
    d.write_rr = reset ? 0 : t.write_rr;

    unsigned fresh = 0;
    for (unsigned r = 0; r < Readers; ++r) {
      const auto& step = t.read[r];
      const auto& queue = q.read_queue[r];
      const unsigned count = reset ? 0 : step.remaining;
      if (!step.pop && count == queue.count && !step.lookup && !step.bypass && !step.refill) continue;
      const unsigned head = (queue.head + step.pop) % ResponseDepth;
      const unsigned old_count = queue.count - step.pop;
      if (step.pop || count != queue.count) d.read_queue.at(r) = {head, count};
      // A pop shifts all RTL slots, including stale payloads, and zeros the tail.
      // Rotating the head gives the same behavior without copying the other slots.
      if (step.pop && step.remaining < ResponseDepth) d.read_data.at(r * ResponseDepth + queue.head) = {};
      unsigned append = head + old_count;
      const auto enqueue = [&](const Line& data, unsigned id) {
        auto& entry = d.read_data.at(r * ResponseDepth + append % ResponseDepth);
        entry.data = data;
        entry.id = id;
        ++append;
      };
      if (step.lookup) enqueue(in.u_resolve__enq_data, lk.id);
      if (step.bypass) enqueue(in.mrr_data, in.u_mshr__resp_eid);
      if (step.refill) {
        if (in.u_mshr__e_bypass) enqueue(in.u_mshr__e_rdata, in.u_mshr__e_id);
        else enqueue(read_payload(in.u_mshr__e_addr, in.u_mshr__e_rdata), in.u_mshr__e_id);
      }
      if (step.remaining && (step.pop || !old_count)) fresh |= 1u << r;
    }
    d.read_fresh = reset ? 0 : fresh;

    const auto& v = t.victim;
    const bool forward = in.u_resolve__forw_go;
    const bool clear = v.clear_owner && v.keep && q.wb_owned && q.wb_owner == in.u_mshr__cs_idx;
    d.wb_valid = !reset && v.next_valid;
    d.wb_issued = !reset && !forward && !v.park_slot && ((v.keep && q.wb_issued) || (v.send && in.mwr_ready));
    d.wb_forward = !reset && (forward || (q.wb_forward && !v.load && !v.park_slot));
    d.wb_owned = !reset && (v.park_slot || (q.wb_owned && !clear && !v.load && !forward));
    if (forward || v.park_slot || v.load) {
      d.writeback.addr = v.next_addr;
      d.writeback.data = forward ? in.u_resolve__vict_data : v.park_slot ? in.u_mshr__e_vdata : q.victims[q.victim_head].data;
    }
    if (forward) d.wb_writer = lk.master % Writers;
    if (v.park_slot) d.wb_owner = in.u_mshr__cs_idx;
    if (v.push) {
      auto& entry = d.victims.at(q.victim_tail);
      entry.addr = in.u_mshr__e_vaddr;
      entry.data = in.u_mshr__e_vdata;
    }
    d.victim_valid = reset ? 0 : v.remaining | (unsigned{v.push} << q.victim_tail);
    d.victim_head = reset ? 0 : (q.victim_head + v.pop) % VictimDepth;
    d.victim_tail = reset ? 0 : (q.victim_tail + v.push) % VictimDepth;

    for (unsigned w = 0; w < Writers; ++w) {
      const auto& step = t.write[w];
      const auto& port = q.writer[w];
      const bool mem_response = bit(v.bypass_response, w);
      const bool mem_issue = bit(v.bypass_grant, w) && in.mwr_ready;
      const unsigned code = port.ctx.bypass ? (mem_response ? in.mwr_resp_code : port.mem_code) : 0;
      const bool pending = !step.respond && step.candidate && !bit(t.write_launch, w);
      const bool issued = !step.respond && !step.fill && (port.mem_issued || mem_issue);
      const bool mem_done = !step.respond && !step.fill && step.mem_done;
      const bool response = step.keep_response || step.respond;
      if (step.push) d.write_queue.at(w * RequestDepth + port.tail) = step.incoming;
      if (!(reset || step.fill || step.respond || step.capture_pending || step.push || step.pop ||
            code != port.mem_code || pending != port.lookup_pending || issued != port.mem_issued ||
            mem_done != port.mem_done || response != port.resp_valid || step.committed != port.committed ||
            step.commit_pending != port.commit_pending || step.victim_wait != port.victim_wait)) continue;

      auto& dst = d.writer.at(w);
      dst.active = !reset && step.active;
      dst.lookup_pending = !reset && pending;
      dst.committed = !reset && step.committed;
      dst.commit_pending = !reset && step.commit_pending;
      dst.victim_wait = !reset && step.victim_wait;
      dst.mem_issued = !reset && issued;
      dst.mem_done = !reset && mem_done;
      dst.resp_valid = !reset && response;
      dst.valid = reset ? 0 : step.queued;
      dst.head = reset ? 0 : (port.head + step.pop) % RequestDepth;
      dst.tail = reset ? 0 : (port.tail + step.push) % RequestDepth;
      dst.mem_code = code;
      if (step.fill) dst.ctx = front_write(q, t, w);
      if (step.capture_pending) {
        dst.way = in.u_resolve__pick_way;
        dst.victim_addr = step.next_victim_addr;
        dst.commit_data = visible_write(q, t, w).data;
      }
      if (step.respond) {
        dst.ctx.strb = 0;
        dst.resp_id = port.ctx.id;
        dst.resp_line = line_of(port.ctx.addr);
        dst.resp_code = code;
      }
      // Bypass is a resettable control bit; the rest of the context payload is not.
      dst.ctx.bypass = !reset && !step.respond && (step.fill ? front_write(q, t, w).bypass : port.ctx.bypass);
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
static_assert(std::is_same_v<axi_llc_core_glue::In, axi_llc_core_glue_In> && std::is_same_v<axi_llc_core_glue::Out, axi_llc_core_glue_Out> && axi_llc_core_glue::kFrameV3, "axi_llc_core_glue: the generated frame was changed");
