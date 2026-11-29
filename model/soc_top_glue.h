// soc_top_glue model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module soc_top__glue (the module soc_top with its child units cut out; their ports are the child__port fields), cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/soc_top_glue_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/soc_top_glue_ports.h"
#include "gen/soc_top_glue_views.h"   // named views of the packed ports (tools/port_views.py)
struct soc_top_glue {
  using In = soc_top_glue_In; using Out = soc_top_glue_Out; using Care = soc_top_glue_Care; using Out_S = soc_top_glue_Out_S;
  static constexpr bool kFrameV3 = true;
  struct Q {
      // >>> YOUR REGISTERS: small registers as plain fields (default 0); every array as llmcpp::DArr<Elem, N> (read q.a[i], write d.a.at(i) = v)
      // Saturates when the SRAM sweep is complete, encoding the sticky done bit.
      uint16_t sweep_cycles{};
      // <<< END OF YOUR REGISTERS
  };
  using D = Q;
  struct Tmp {
      // >>> YOUR PER-CYCLE VALUES: reset every cycle before ph_state; written by a phase, read by later phases / ph_next
      // <<< END OF YOUR PER-CYCLE VALUES
  };
    // >>> YOUR HELPERS: static functions shared by the phases
    static constexpr unsigned kSramSweepCycles = 4100;  // ttg_sram_pkg::SRAM_SWEEP_CYCLES
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 16 outputs:
    //   init_done u_core__interrupt_inject_software_irq_pending u_core__interrupt_inject_software_irq_pending_valid
    //   u_core__rst_n u_mem__mmio_arready u_mem__mmio_awready u_mem__mmio_bid u_mem__mmio_bresp u_mem__mmio_bvalid
    //   u_mem__mmio_rdata u_mem__mmio_rid u_mem__mmio_rlast u_mem__mmio_rresp u_mem__mmio_rvalid u_mem__mmio_wready
    //   u_mem__rst_n
    const bool sweep_done = q.sweep_cycles == kSramSweepCycles;
    out.init_done = sweep_done;
    out.u_core__rst_n = sweep_done;
    out.u_mem__rst_n = sweep_done;

    // No software IRQ injection at this level.
    out.u_core__interrupt_inject_software_irq_pending = 0;
    out.u_core__interrupt_inject_software_irq_pending_valid = 0;

    // u_mem has EXT_MMIO_EN disabled; all external MMIO inputs are tied low.
    out.u_mem__mmio_arready = 0;
    out.u_mem__mmio_awready = 0;
    out.u_mem__mmio_bid = 0;
    out.u_mem__mmio_bresp = 0;
    out.u_mem__mmio_bvalid = 0;
    out.u_mem__mmio_rdata = 0;
    out.u_mem__mmio_rid = 0;
    out.u_mem__mmio_rlast = 0;
    out.u_mem__mmio_rresp = 0;
    out.u_mem__mmio_rvalid = 0;
    out.u_mem__mmio_wready = 0;
    // <<< END OF YOUR STATE OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_next(const In& in, const Q& q, const Tmp& t, D& d) {
    // >>> YOUR NEXT STATE: d == q on entry; write only the registers that change (arrays: d.a.at(i) = v); read q, not d
    if (!in.rst_n) {
      d.sweep_cycles = 0;
    } else if (q.sweep_cycles < kSramSweepCycles) {
      d.sweep_cycles = q.sweep_cycles + 1;
    }
    // <<< END OF YOUR NEXT STATE
  }
  // one cycle as the composed tile runs it (the unit check uses this): in/out/q/d/t are the members below
  In in; Out out; Q q, d; Tmp t;
  void cycle() {
    t = Tmp{}; ph_state(q, t, out);
    { llmcpp::DArrSync s_; d = q; }
    ph_next(in, q, t, d);
  }
  void seq() { llmcpp::DArrSync s_; q = d; }
  // >>> OPTIONAL care rule: payload outputs compared only while their valid is set (never valids/readies/control)
  // static void care(const Out& ref, Care& c) { if (!ref.x_valid) c.x_bits_y = false; }
  // <<< END OF OPTIONAL care rule
};
static_assert(std::is_same_v<soc_top_glue::In, soc_top_glue_In> && std::is_same_v<soc_top_glue::Out, soc_top_glue_Out> && soc_top_glue::kFrameV3, "soc_top_glue: the generated frame was changed");
