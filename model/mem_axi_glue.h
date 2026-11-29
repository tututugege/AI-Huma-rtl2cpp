// mem_axi_glue model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module mem_axi__glue (the module mem_axi with its child units cut out; their ports are the child__port fields), cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/mem_axi_glue_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/mem_axi_glue_ports.h"
#include "gen/mem_axi_glue_views.h"   // named views of the packed ports (tools/port_views.py)
struct mem_axi_glue {
  using In = mem_axi_glue_In; using Out = mem_axi_glue_Out; using Care = mem_axi_glue_Care; using Out_S = mem_axi_glue_Out_S;
  using In_0 = mem_axi_glue_In_0; using Out_0 = mem_axi_glue_Out_0;
  using In_1 = mem_axi_glue_In_1; using Out_1 = mem_axi_glue_Out_1;
  using In_2 = mem_axi_glue_In_2; using Out_2 = mem_axi_glue_Out_2;
  using In_3 = mem_axi_glue_In_3; using Out_3 = mem_axi_glue_Out_3;
  static constexpr bool kFrameV3 = true;
  struct Q {
      // >>> YOUR REGISTERS: small registers as plain fields (default 0); every array as llmcpp::DArr<Elem, N> (read q.a[i], write d.a.at(i) = v)
    // CPU-port adapter: sticky handshakes during a cycle, then a published view.
    // Only ICache exports ready or response ID. Peripheral writes accept ID zero.
    bool icache_ready_acc{};
    uint8_t accepted_acc{};
    uint8_t icache_accepted_id_acc{};
    uint8_t peripheral_read_accepted_id_acc{};

    bool icache_ready{};
    uint8_t accepted{};
    uint8_t response_valid{};
    uint8_t icache_accepted_id{};
    uint8_t icache_response_id{};
      // <<< END OF YOUR REGISTERS
  };
  using D = Q;
  struct Tmp {
      // >>> YOUR PER-CYCLE VALUES: reset every cycle before ph_state; written by a phase, read by later phases / ph_next
    bool icache_response_ready{};
      // <<< END OF YOUR PER-CYCLE VALUES
  };
    // >>> YOUR HELPERS: static functions shared by the phases
  // AXI master indices. In packed ports master zero is the most significant lane.
  static constexpr unsigned kICacheRead = 0, kDCacheRead = 1, kPeripheralRead = 3;
  static constexpr unsigned kWriteback = 0, kPeripheralWrite = 1;
  static constexpr unsigned kLineBytesMinusOne = mem_axi_glue_v::DCACHE_WORD_NUM * 4 - 1;

  // The CPU adapter tracks only the three phase0-gated masters.
  static constexpr unsigned kICacheChannel = 1, kPeripheralReadChannel = 2, kPeripheralWriteChannel = 4;
  static constexpr unsigned cpu_channels(bool icache, bool peripheral_read, bool peripheral_write) {
    return (icache ? kICacheChannel : 0) | (peripheral_read ? kPeripheralReadChannel : 0) |
           (peripheral_write ? kPeripheralWriteChannel : 0);
  }

  template<int LaneBits>
  static constexpr auto pack_reads(uint32_t icache, uint32_t dcache, uint32_t peripheral) {
    using Packed = std::conditional_t<LaneBits == 32, llmcpp::u128, unsigned>;
    const Packed high = icache, middle = dcache;
    // Read master 2 is unused.
    return (high << (3 * LaneBits)) | (middle << (2 * LaneBits)) | peripheral;
  }

  template<int LaneBits>
  static constexpr auto pack_writes(uint64_t writeback, uint64_t peripheral) {
    using Packed = std::conditional_t<LaneBits == 64, llmcpp::u128, uint64_t>;
    const Packed high = writeback;
    return (high << LaneBits) | peripheral;
  }

  // AXI places word 0 at the low end of a line; CPU unpacked arrays place it
  // at the high end of the packed port. The same reversal works in both directions.
  static void reverse_line_words(uint64_t* dst, const uint64_t* src) {
    constexpr int limbs = mem_axi_glue_v::DCACHE_WORD_NUM / 2;
    for (int i = 0; i < limbs; ++i) {
      const uint64_t pair = src[limbs - 1 - i];
      dst[i] = (pair << 32) | (pair >> 32);
    }
  }
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 10 outputs:
    //   mem_req_accepted mem_req_accepted_id mem_req_ready mem_resp_id mem_resp_valid pa_rd_accepted
    //   pa_rd_resp_valid pa_wr_accepted pa_wr_resp_valid u_axi__m_wr_id
    out.mem_req_ready = q.icache_ready;
    out.mem_req_accepted = (q.accepted & kICacheChannel) != 0;
    out.mem_req_accepted_id = q.icache_accepted_id;
    out.mem_resp_valid = (q.response_valid & kICacheChannel) != 0;
    out.mem_resp_id = q.icache_response_id;
    out.pa_rd_accepted = (q.accepted & kPeripheralReadChannel) != 0;
    out.pa_rd_resp_valid = (q.response_valid & kPeripheralReadChannel) != 0;
    out.pa_wr_accepted = (q.accepted & kPeripheralWriteChannel) != 0;
    out.pa_wr_resp_valid = (q.response_valid & kPeripheralWriteChannel) != 0;
    out.u_axi__m_wr_id = 0;
    // <<< END OF YOUR STATE OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_0(const In_0& in, const Q& q, Tmp& t, Out_0& out) {
    // >>> YOUR PHASE 0 OUTPUTS: write exactly these 10 outputs:
    //   mem_resp_data mshr_resp_data mshr_resp_id mshr_resp_valid pa_rd_resp_data u_axi__m_wr_bypass
    //   u_axi__m_wr_resp_ready u_axi__m_wr_size u_axi__m_wr_strb wb_resp_valid
    //   inputs that become readable at this phase (35):
    //     d_arready d_awready d_bid d_bresp d_bvalid d_rdata d_rid d_rvalid d_wready pa_rd_addr pa_rd_resp_ready
    //     pa_rd_size pa_rd_valid pa_wr_addr pa_wr_resp_ready pa_wr_size pa_wr_valid pa_wr_wdata pa_wr_wstrb phase0
    //     phase_last rst_n u_axi__d_arid u_axi__d_bready u_axi__d_rready u_axi__d_wdata u_axi__d_wlast
    //     u_axi__d_wstrb u_axi__d_wvalid u_axi__m_rd_resp_data u_axi__m_rd_resp_id u_axi__m_rd_resp_valid
    //     u_axi__m_wr_resp_id u_axi__m_wr_resp_resp u_axi__m_wr_resp_valid
    using namespace mem_axi_glue_v;
    constexpr unsigned limbs_per_line = DCACHE_WORD_NUM / 2;
    const auto* response = in.u_axi__m_rd_resp_data.w;
    reverse_line_words(out.mem_resp_data.w, response + (3 - kICacheRead) * limbs_per_line);
    reverse_line_words(out.mshr_resp_data.w, response + (3 - kDCacheRead) * limbs_per_line);
    out.pa_rd_resp_data = response[0] & 0xffffffffull;
    out.mshr_resp_id = u_axi__m_rd_resp_id<uint64_t>(in.u_axi__m_rd_resp_id, kDCacheRead);
    out.mshr_resp_valid = u_axi__m_rd_resp_valid<uint64_t>(in.u_axi__m_rd_resp_valid, kDCacheRead);
    out.wb_resp_valid = u_axi__m_wr_resp_valid<uint64_t>(in.u_axi__m_wr_resp_valid, kWriteback);

    const bool tick0 = in.phase0;
    out.u_axi__m_wr_bypass = pack_writes<1>(0, tick0);
    out.u_axi__m_wr_resp_ready = pack_writes<1>(1, tick0 && in.pa_wr_resp_ready);
    out.u_axi__m_wr_size = pack_writes<8>(kLineBytesMinusOne, tick0 ? in.pa_wr_size : 0);
    out.u_axi__m_wr_strb = pack_writes<64>(~0ull, tick0 ? in.pa_wr_wstrb : 0);
    // <<< END OF YOUR PHASE 0 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_1(const In_1& in, const Q& q, Tmp& t, Out_1& out) {
    // >>> YOUR PHASE 1 OUTPUTS: write exactly these 3 outputs:
    //   mshr_req_accepted mshr_req_accepted_id wb_req_accepted
    //   inputs that become readable at this phase (3):
    //     u_axi__m_rd_accepted u_axi__m_rd_accepted_id u_axi__m_wr_accepted
    using namespace mem_axi_glue_v;
    out.mshr_req_accepted = u_axi__m_rd_accepted<uint64_t>(in.u_axi__m_rd_accepted, kDCacheRead);
    out.mshr_req_accepted_id = u_axi__m_rd_accepted_id<uint64_t>(in.u_axi__m_rd_accepted_id, kDCacheRead);
    out.wb_req_accepted = u_axi__m_wr_accepted<uint64_t>(in.u_axi__m_wr_accepted, kWriteback);
    // <<< END OF YOUR PHASE 1 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_2(const In_2& in, const Q& q, Tmp& t, Out_2& out) {
    // >>> YOUR PHASE 2 OUTPUTS: write exactly these 3 outputs:
    //   u_axi__m_wr_addr u_axi__m_wr_data u_axi__m_wr_valid
    //   inputs that become readable at this phase (9):
    //     mshr_resp_ready u_axi__d_araddr u_axi__d_arlen u_axi__d_awaddr u_axi__d_awid u_axi__d_awlen wb_req_addr
    //     wb_req_data wb_req_valid
    const bool tick0 = in.phase0;
    out.u_axi__m_wr_valid = pack_writes<1>(in.wb_req_valid, tick0 && in.pa_wr_valid);
    out.u_axi__m_wr_addr = pack_writes<32>(in.wb_req_addr, tick0 ? in.pa_wr_addr : 0);

    constexpr unsigned limbs_per_line = mem_axi_glue_v::DCACHE_WORD_NUM / 2;
    auto* data = out.u_axi__m_wr_data.w;
    data[0] = tick0 ? in.pa_wr_wdata : 0;
    for (unsigned i = 1; i < limbs_per_line; ++i) data[i] = 0;
    reverse_line_words(data + limbs_per_line, in.wb_req_data.w);
    // <<< END OF YOUR PHASE 2 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_3(const In_3& in, const Q& q, Tmp& t, Out_3& out) {
    // >>> YOUR PHASE 3 OUTPUTS: write exactly these 6 outputs:
    //   u_axi__m_rd_addr u_axi__m_rd_bypass u_axi__m_rd_id u_axi__m_rd_resp_ready u_axi__m_rd_size u_axi__m_rd_valid
    //   inputs that become readable at this phase (12):
    //     mem_req_addr mem_req_bypass mem_req_id mem_req_total_size mem_req_valid mem_resp_ready mshr_req_addr
    //     mshr_req_id mshr_req_pc_hash mshr_req_valid u_axi__d_arvalid u_axi__d_awvalid
    const bool tick0 = in.phase0;
    t.icache_response_ready = tick0 && in.mem_resp_ready;
    out.u_axi__m_rd_valid = pack_reads<1>(tick0 && in.mem_req_valid, in.mshr_req_valid, tick0 && in.pa_rd_valid);
    out.u_axi__m_rd_resp_ready = pack_reads<1>(t.icache_response_ready, in.mshr_resp_ready, tick0 && in.pa_rd_resp_ready);
    out.u_axi__m_rd_bypass = pack_reads<1>(tick0 && in.mem_req_bypass, 0, tick0);
    out.u_axi__m_rd_addr = pack_reads<32>(tick0 ? in.mem_req_addr : 0, in.mshr_req_addr, tick0 ? in.pa_rd_addr : 0);
    out.u_axi__m_rd_size = pack_reads<8>(tick0 ? in.mem_req_total_size : 0, kLineBytesMinusOne, tick0 ? in.pa_rd_size : 0);
    out.u_axi__m_rd_id = pack_reads<4>(tick0 ? in.mem_req_id : 0, in.mshr_req_id, 0);
    // <<< END OF YOUR PHASE 3 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_next(const In& in, const Q& q, const Tmp& t, D& d) {
    // >>> YOUR NEXT STATE: d == q on entry; write only the registers that change (arrays: d.a.at(i) = v); read q, not d
    using namespace mem_axi_glue_v;
    if (!in.rst_n) {
      d = {};
      return;
    }

    // ICache uses the normal acceptance handshake at the configured 1:1 clock ratio.
    constexpr bool same_clock = AXI_SUBSYSTEM_FREQ_DIV == 1;
    const bool icache_accept = same_clock ? u_axi__m_rd_accepted<uint64_t>(in.u_axi__m_rd_accepted, kICacheRead)
                                         : u_axi__m_rd_acc_new<uint64_t>(in.u_axi__m_rd_acc_new, kICacheRead);
    const bool peripheral_read_accept = u_axi__m_rd_acc_new<uint64_t>(in.u_axi__m_rd_acc_new, kPeripheralRead);
    const bool peripheral_write_accept = u_axi__m_wr_acc_new<uint64_t>(in.u_axi__m_wr_acc_new, kPeripheralWrite);
    const auto accepted_now = cpu_channels(icache_accept, peripheral_read_accept, peripheral_write_accept);
    const auto accepted = accepted_now | (in.phase0 ? 0 : q.accepted_acc);
    const bool icache_ready = in.u_axi__m_rd0_req_ready || (!in.phase0 && q.icache_ready_acc);

    // Keep the last accepted ID, even across cycles with no acceptance.
    auto icache_accepted_id = q.icache_accepted_id_acc;
    auto peripheral_read_accepted_id = q.peripheral_read_accepted_id_acc;
    if (icache_accept) {
      icache_accepted_id = same_clock ? u_axi__m_rd_accepted_id<uint64_t>(in.u_axi__m_rd_accepted_id, kICacheRead)
                                     : u_axi__m_rd_acc_new_id<uint64_t>(in.u_axi__m_rd_acc_new_id, kICacheRead);
      d.icache_accepted_id_acc = icache_accepted_id;
    }
    if (peripheral_read_accept) {
      peripheral_read_accepted_id = u_axi__m_rd_acc_new_id<uint64_t>(in.u_axi__m_rd_acc_new_id, kPeripheralRead);
      d.peripheral_read_accepted_id_acc = peripheral_read_accepted_id;
    }
    d.accepted_acc = accepted;
    d.icache_ready_acc = icache_ready;
    if (!in.phase_last) return;

    // Publish the final tick's response, excluding responses to requests just
    // accepted in this CPU cycle. ICache also suppresses a response on pop.
    const auto icache_response_id = u_axi__m_rd_resp_id<uint64_t>(in.u_axi__m_rd_resp_id, kICacheRead);
    const auto hidden = cpu_channels(icache_response_id == icache_accepted_id,
                                    u_axi__m_rd_resp_id<uint64_t>(in.u_axi__m_rd_resp_id, kPeripheralRead) == peripheral_read_accepted_id,
                                    u_axi__m_wr_resp_id<uint64_t>(in.u_axi__m_wr_resp_id, kPeripheralWrite) == 0);
    const auto valid = cpu_channels(u_axi__m_rd_resp_valid<uint64_t>(in.u_axi__m_rd_resp_valid, kICacheRead),
                                   u_axi__m_rd_resp_valid<uint64_t>(in.u_axi__m_rd_resp_valid, kPeripheralRead),
                                   u_axi__m_wr_resp_valid<uint64_t>(in.u_axi__m_wr_resp_valid, kPeripheralWrite));
    const auto suppressed = (accepted & hidden) | (t.icache_response_ready ? kICacheChannel : 0);
    d.response_valid = valid & ~suppressed;
    d.icache_response_id = icache_response_id;
    d.accepted = accepted;
    d.icache_accepted_id = icache_accepted_id;
    d.icache_ready = icache_ready;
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
static_assert(std::is_same_v<mem_axi_glue::In, mem_axi_glue_In> && std::is_same_v<mem_axi_glue::Out, mem_axi_glue_Out> && mem_axi_glue::kFrameV3, "mem_axi_glue: the generated frame was changed");
