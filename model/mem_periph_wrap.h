// mem_periph_wrap model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module mem_periph_wrap, cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/mem_periph_wrap_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/mem_periph_wrap_ports.h"
#include "gen/mem_periph_wrap_views.h"   // named views of the packed ports (tools/port_views.py)
struct mem_periph_wrap {
  using In = mem_periph_wrap_In; using Out = mem_periph_wrap_Out; using Care = mem_periph_wrap_Care; using Out_S = mem_periph_wrap_Out_S;
  using In_0 = mem_periph_wrap_In_0; using Out_0 = mem_periph_wrap_Out_0;
  using In_1 = mem_periph_wrap_In_1; using Out_1 = mem_periph_wrap_Out_1;
  static constexpr bool kFrameV3 = true;
  struct Q {
      // >>> YOUR REGISTERS: small registers as plain fields (default 0); every array as llmcpp::DArr<Elem, N> (read q.a[i], write d.a.at(i) = v)
    enum class Access : uint8_t { Idle, Send, Wait, Reply };

    uint64_t rdata{};
    uint64_t hold_rdata{};
    uint32_t addr{};
    uint32_t packed_wdata{};
    Access access{};
    uint8_t func3{};
    uint8_t size{};                    // Number of transfer bytes minus one.
    bool write{};
    bool hold_ready{};
    bool hold_is_mmio{};
      // <<< END OF YOUR REGISTERS
  };
  using D = Q;
  struct Tmp {
      // >>> YOUR PER-CYCLE VALUES: reset every cycle before ph_state; written by a phase, read by later phases / ph_next
    bool idle{};
    bool accept{};
      // <<< END OF YOUR PER-CYCLE VALUES
  };
    // >>> YOUR HELPERS: static functions shared by the phases
    static uint64_t extend_sign(uint64_t value, uint64_t sign_bit) {
      return (value ^ sign_bit) - sign_bit;
    }

    static uint64_t format_read(uint32_t word, uint8_t func3) {
      switch (func3) {
        case 0: return extend_sign(word & 0xffu, 0x80u);       // LB
        case 1: return extend_sign(word & 0xffffu, 0x8000u);   // LH
        case 4: return word & 0xffu;                          // LBU
        case 5: return word & 0xffffu;                        // LHU
        case 6: return word;                                  // LWU
        default: return extend_sign(word, 0x80000000u);       // LW and fallback
      }
    }
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 41 outputs:
    //   mmio_araddr mmio_arburst mmio_arcache mmio_arid mmio_arlen mmio_arlock mmio_arprot mmio_arqos mmio_arregion
    //   mmio_arsize mmio_arvalid mmio_awaddr mmio_awburst mmio_awcache mmio_awid mmio_awlen mmio_awlock mmio_awprot
    //   mmio_awqos mmio_awregion mmio_awsize mmio_awvalid mmio_bready mmio_rready mmio_wdata mmio_wlast mmio_wstrb
    //   mmio_wvalid pa_rd_addr pa_rd_resp_ready pa_rd_size pa_rd_valid pa_wr_addr pa_wr_resp_ready pa_wr_size
    //   pa_wr_valid pa_wr_wdata pa_wr_wstrb peripheral_resp_is_mmio peripheral_resp_mmio_rdata peripheral_resp_ready
    // EXT_MMIO_EN is disabled for this instance.
    out.mmio_araddr = 0;
    out.mmio_arburst = 0;
    out.mmio_arcache = 0;
    out.mmio_arid = 0;
    out.mmio_arlen = 0;
    out.mmio_arlock = 0;
    out.mmio_arprot = 0;
    out.mmio_arqos = 0;
    out.mmio_arregion = 0;
    out.mmio_arsize = 0;
    out.mmio_arvalid = 0;
    out.mmio_awaddr = 0;
    out.mmio_awburst = 0;
    out.mmio_awcache = 0;
    out.mmio_awid = 0;
    out.mmio_awlen = 0;
    out.mmio_awlock = 0;
    out.mmio_awprot = 0;
    out.mmio_awqos = 0;
    out.mmio_awregion = 0;
    out.mmio_awsize = 0;
    out.mmio_awvalid = 0;
    out.mmio_bready = 0;
    out.mmio_rready = 0;
    out.mmio_wdata = 0;
    out.mmio_wlast = 0;
    out.mmio_wstrb = 0;
    out.mmio_wvalid = 0;

    t.idle = q.access == Q::Access::Idle;
    const bool send = q.access == Q::Access::Send;
    const bool wait = q.access == Q::Access::Wait;
    out.pa_rd_valid = send && !q.write;
    out.pa_wr_valid = send && q.write;
    out.pa_rd_resp_ready = wait && !q.write;
    out.pa_wr_resp_ready = wait && q.write;

    // Both channels expose the last accepted request, even when inactive.
    out.pa_rd_addr = out.pa_wr_addr = q.addr;
    out.pa_rd_size = out.pa_wr_size = q.size;
    out.pa_wr_wstrb = (2u << q.size) - 1;
    out.pa_wr_wdata = q.packed_wdata;
    out.peripheral_resp_ready = q.hold_ready;
    out.peripheral_resp_is_mmio = q.hold_is_mmio;
    out.peripheral_resp_mmio_rdata = q.hold_rdata;
    // <<< END OF YOUR STATE OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_0(const In_0& in, const Q& q, Tmp& t, Out_0& out) {
    // >>> YOUR PHASE 0 OUTPUTS: write exactly these 2 outputs:
    //   env_rd_addr env_rd_func3
    //   inputs that become readable at this phase (22):
    //     ax_pa_rd_acc ax_pa_rd_rv ax_pa_wr_acc ax_pa_wr_rv env_modeled env_rdata mmio_arready mmio_awready mmio_bid
    //     mmio_bresp mmio_bvalid mmio_rdata mmio_rid mmio_rlast mmio_rresp mmio_rvalid mmio_wready phase0 req_addr
    //     req_func3 req_wdata rst_n
    out.env_rd_addr = in.req_addr;
    out.env_rd_func3 = in.req_func3;
    // <<< END OF YOUR PHASE 0 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_1(const In_1& in, const Q& q, Tmp& t, Out_1& out) {
    // >>> YOUR PHASE 1 OUTPUTS: write exactly these 1 outputs:
    //   env_rd_en
    //   inputs that become readable at this phase (3):
    //     ax_pa_rd_data req_is_mmio req_wen
    t.accept = t.idle && in.req_is_mmio;
    // The combinational environment lookup is not gated by phase0 or reset.
    out.env_rd_en = t.accept && in.env_modeled && !in.req_wen;
    // <<< END OF YOUR PHASE 1 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_next(const In& in, const Q& q, const Tmp& t, D& d) {
    // >>> YOUR NEXT STATE: d == q on entry; write only the registers that change (arrays: d.a.at(i) = v); read q, not d
    if (!in.rst_n) {
      d = Q{};
      return;
    }
    if (!in.phase0) return;

    using Access = Q::Access;
    // The wrapper captures the controller response before the controller advances.
    d.hold_ready = t.idle;
    d.hold_is_mmio = q.access == Access::Reply;
    d.hold_rdata = q.rdata;

    switch (q.access) {
      case Access::Idle:
        if (t.accept) {
          const unsigned size_code = in.req_func3 & 3u;
          const unsigned size = size_code < 2 ? size_code : 3;
          const uint32_t mask = 0xffffffffu >> (8 * (3 - size));
          d.addr = in.req_addr;
          d.func3 = in.req_func3;
          d.write = in.req_wen;
          d.size = size;
          d.packed_wdata = in.req_wdata & mask;
          if (in.env_modeled) {
            d.access = Access::Reply;
            d.rdata = in.req_wen ? 0 : in.env_rdata;
          } else {
            d.access = Access::Send;
            d.rdata = 0;
          }
        }
        break;
      case Access::Send:
        if (q.write ? in.ax_pa_wr_acc : in.ax_pa_rd_acc) d.access = Access::Wait;
        break;
      case Access::Wait:
        if (q.write ? in.ax_pa_wr_rv : in.ax_pa_rd_rv) {
          d.access = Access::Reply;
          d.rdata = q.write ? 0 : format_read(in.ax_pa_rd_data, q.func3);
        }
        break;
      case Access::Reply:
        // Only the reply flag expires; its data stays visible until replaced.
        d.access = Access::Idle;
        break;
    }
    // <<< END OF YOUR NEXT STATE
  }
  // one cycle as the composed tile runs it (the unit check uses this): in/out/q/d/t are the members below
  In in; Out out; Q q, d; Tmp t;
  void cycle() {
    t = Tmp{}; ph_state(q, t, out);
    ph_0(in, q, t, out);
    ph_1(in, q, t, out);
    { llmcpp::DArrSync s_; d = q; }
    ph_next(in, q, t, d);
  }
  void seq() { llmcpp::DArrSync s_; q = d; }
  // >>> OPTIONAL care rule: payload outputs compared only while their valid is set (never valids/readies/control)
  // static void care(const Out& ref, Care& c) { if (!ref.x_valid) c.x_bits_y = false; }
  // <<< END OF OPTIONAL care rule
};
static_assert(std::is_same_v<mem_periph_wrap::In, mem_periph_wrap_In> && std::is_same_v<mem_periph_wrap::Out, mem_periph_wrap_Out> && mem_periph_wrap::kFrameV3, "mem_periph_wrap: the generated frame was changed");
