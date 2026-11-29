// axi_llc_glue model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module axi_llc__glue (the module axi_llc with its child units cut out; their ports are the child__port fields), cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/axi_llc_glue_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/axi_llc_glue_ports.h"
#include "gen/axi_llc_glue_views.h"   // named views of the packed ports (tools/port_views.py)
struct axi_llc_glue {
  using In = axi_llc_glue_In; using Out = axi_llc_glue_Out; using Care = axi_llc_glue_Care; using Out_S = axi_llc_glue_Out_S;
  using In_0 = axi_llc_glue_In_0; using Out_0 = axi_llc_glue_Out_0;
  using In_1 = axi_llc_glue_In_1; using Out_1 = axi_llc_glue_Out_1;
  using In_2 = axi_llc_glue_In_2; using Out_2 = axi_llc_glue_Out_2;
  static constexpr bool kFrameV3 = true;
  struct Q {
      // >>> YOUR REGISTERS: small registers as plain fields (default 0); every array as llmcpp::DArr<Elem, N> (read q.a[i], write d.a.at(i) = v)
      // <<< END OF YOUR REGISTERS
  };
  using D = Q;
  struct Tmp {
      // >>> YOUR PER-CYCLE VALUES: reset every cycle before ph_state; written by a phase, read by later phases / ph_next
      // <<< END OF YOUR PER-CYCLE VALUES
  };
    // >>> YOUR HELPERS: static functions shared by the phases
    // Unpacked ports put element 0 at the MSB; core vectors put lane 0 at the LSB.
    // Reverse the lane order in either direction, preserving all bits within a lane.
    template <unsigned Lanes, unsigned Bits, class Word>
    static Word reverse_lanes(Word src) {
      constexpr Word mask = (Word{1} << Bits) - 1;
      Word dst = 0;
      for (unsigned lane = 0; lane < Lanes; ++lane) {
        const Word value = (src >> (lane * Bits)) & mask;
        dst |= value << ((Lanes - 1 - lane) * Bits);
      }
      return dst;
    }

    template <unsigned Bits, int Width>
    static void reverse_wide_lanes(llmcpp::BV<Width>& dst, const llmcpp::BV<Width>& src) {
      static_assert(Width % Bits == 0 && (Bits == 32 || Bits % 64 == 0));
      if constexpr (Bits == 32) {
        // Reversing 32-bit lanes also swaps the two halves of each reversed word.
        for (unsigned i = 0; i < Width / 64; ++i)
          dst.w[i] = reverse_lanes<2, 32>(src.w[Width / 64 - 1 - i]);
      } else {
        constexpr unsigned words_per_lane = Bits / 64;
        constexpr unsigned lanes = Width / Bits;
        for (unsigned lane = 0; lane < lanes; ++lane)
          for (unsigned word = 0; word < words_per_lane; ++word)
            dst.w[lane * words_per_lane + word] =
                src.w[(lanes - 1 - lane) * words_per_lane + word];
      }
    }
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 0 outputs:
    //   (none)
    // <<< END OF YOUR STATE OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_0(const In_0& in, const Q& q, Tmp& t, Out_0& out) {
    // >>> YOUR PHASE 0 OUTPUTS: write exactly these 32 outputs:
    //   hz_mshr_id hz_mshr_is_pf hz_mshr_is_write hz_mshr_line hz_mshr_master hz_mshr_valid hz_rresp_fresh
    //   hz_rresp_id hz_rresp_valid hz_wctx_line hz_wctx_valid hz_wresp_line hz_wresp_valid u_core__rd_addr
    //   u_core__rd_byp u_core__rd_id u_core__rd_size u_core__rd_v u_core__wr_addr u_core__wr_byp u_core__wr_data
    //   u_core__wr_id u_core__wr_ready u_core__wr_size u_core__wr_strb u_core__wr_v up_rd_resp_data up_rd_resp_id
    //   up_rd_resp_valid up_wr_resp_id up_wr_resp_resp up_wr_resp_valid
    //   inputs that become readable at this phase (47):
    //     mem_rd_resp_data mem_rd_resp_id mem_rd_resp_valid mem_wr_resp mem_wr_resp_valid rst_n u_core__hz_lk_addr
    //     u_core__hz_lk_id u_core__hz_lk_is_pf u_core__hz_lk_is_write u_core__hz_lk_master u_core__hz_lk_valid
    //     u_core__hz_ms_id u_core__hz_ms_is_pf u_core__hz_ms_is_write u_core__hz_ms_line u_core__hz_ms_master
    //     u_core__hz_ms_valid u_core__hz_rr_fresh u_core__hz_wc_line u_core__hz_wc_valid u_core__hz_wr_line
    //     u_core__mrd_addr u_core__mrd_size u_core__mwr_addr u_core__mwr_id u_core__mwr_v u_core__rr_data
    //     u_core__rr_id u_core__rr_valid u_core__wr_resp_code u_core__wr_resp_id u_core__wr_resp_valid up_rd_addr
    //     up_rd_bypass up_rd_dcache_pc_hash up_rd_id up_rd_size up_rd_valid up_wr_addr up_wr_bypass up_wr_data
    //     up_wr_id up_wr_resp_ready up_wr_size up_wr_strb up_wr_valid
    using namespace axi_llc_glue_v;

    // Upstream requests and write-response readiness, packed for the core.
    out.u_core__rd_addr = reverse_lanes<NR, 32>(in.up_rd_addr);
    out.u_core__rd_byp = reverse_lanes<NR, 1>(in.up_rd_bypass);
    out.u_core__rd_id = reverse_lanes<NR, 4>(in.up_rd_id);
    out.u_core__rd_size = reverse_lanes<NR, 8>(in.up_rd_size);
    out.u_core__rd_v = reverse_lanes<NR, 1>(in.up_rd_valid);

    out.u_core__wr_addr = reverse_lanes<NW, 32>(in.up_wr_addr);
    out.u_core__wr_byp = reverse_lanes<NW, 1>(in.up_wr_bypass);
    reverse_wide_lanes<512>(out.u_core__wr_data, in.up_wr_data);
    out.u_core__wr_id = reverse_lanes<NW, 4>(in.up_wr_id);
    out.u_core__wr_ready = reverse_lanes<NW, 1>(in.up_wr_resp_ready);
    out.u_core__wr_size = reverse_lanes<NW, 8>(in.up_wr_size);
    out.u_core__wr_strb = reverse_lanes<NW, 64>(in.up_wr_strb);
    out.u_core__wr_v = reverse_lanes<NW, 1>(in.up_wr_valid);

    // Responses are unpacked even on cycles when valid is low.
    reverse_wide_lanes<512>(out.up_rd_resp_data, in.u_core__rr_data);
    out.up_rd_resp_id = reverse_lanes<NR, 4>(in.u_core__rr_id);
    out.up_rd_resp_valid = reverse_lanes<NR, 1>(in.u_core__rr_valid);
    out.up_wr_resp_id = reverse_lanes<NW, 4>(in.u_core__wr_resp_id);
    out.up_wr_resp_resp = reverse_lanes<NW, 2>(in.u_core__wr_resp_code);
    out.up_wr_resp_valid = reverse_lanes<NW, 1>(in.u_core__wr_resp_valid);

    // Hazard tracking uses the same unpacked ordering as the responses.
    out.hz_rresp_fresh = reverse_lanes<NR, 1>(in.u_core__hz_rr_fresh);
    out.hz_rresp_id = out.up_rd_resp_id;
    out.hz_rresp_valid = out.up_rd_resp_valid;
    out.hz_wctx_line = reverse_lanes<NW, 32>(in.u_core__hz_wc_line);
    out.hz_wctx_valid = reverse_lanes<NW, 1>(in.u_core__hz_wc_valid);
    out.hz_wresp_line = reverse_lanes<NW, 32>(in.u_core__hz_wr_line);
    out.hz_wresp_valid = out.up_wr_resp_valid;

    out.hz_mshr_id = reverse_lanes<NMSHR, 4>(in.u_core__hz_ms_id);
    out.hz_mshr_is_pf = reverse_lanes<NMSHR, 1>(in.u_core__hz_ms_is_pf);
    out.hz_mshr_is_write = reverse_lanes<NMSHR, 1>(in.u_core__hz_ms_is_write);
    reverse_wide_lanes<32>(out.hz_mshr_line, in.u_core__hz_ms_line);
    out.hz_mshr_master = reverse_lanes<NMSHR, 2>(in.u_core__hz_ms_master);
    out.hz_mshr_valid = reverse_lanes<NMSHR, 1>(in.u_core__hz_ms_valid);
    // <<< END OF YOUR PHASE 0 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_1(const In_1& in, const Q& q, Tmp& t, Out_1& out) {
    // >>> YOUR PHASE 1 OUTPUTS: write exactly these 2 outputs:
    //   u_core__rd_ready up_wr_req_ready
    //   inputs that become readable at this phase (5):
    //     u_core__mwr_data u_core__mwr_size u_core__mwr_strb u_core__wr_rdy up_rd_resp_ready
    out.u_core__rd_ready = reverse_lanes<axi_llc_glue_v::NR, 1>(in.up_rd_resp_ready);
    out.up_wr_req_ready = reverse_lanes<axi_llc_glue_v::NW, 1>(in.u_core__wr_rdy);
    // <<< END OF YOUR PHASE 1 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_2(const In_2& in, const Q& q, Tmp& t, Out_2& out) {
    // >>> YOUR PHASE 2 OUTPUTS: write exactly these 1 outputs:
    //   up_rd_req_ready
    //   inputs that become readable at this phase (6):
    //     mem_pf_allow mem_rd_req_ready mem_wr_req_ready u_core__mrd_id u_core__mrd_v u_core__rd_rdy
    out.up_rd_req_ready = reverse_lanes<axi_llc_glue_v::NR, 1>(in.u_core__rd_rdy);
    // <<< END OF YOUR PHASE 2 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_next(const In& in, const Q& q, const Tmp& t, D& d) {
    // >>> YOUR NEXT STATE: d == q on entry; write only the registers that change (arrays: d.a.at(i) = v); read q, not d
    // <<< END OF YOUR NEXT STATE
  }
  // one cycle as the composed tile runs it (the unit check uses this): in/out/q/d/t are the members below
  In in; Out out; Q q, d; Tmp t;
  void cycle() {
    t = Tmp{}; ph_state(q, t, out);
    ph_0(in, q, t, out);
    ph_1(in, q, t, out);
    ph_2(in, q, t, out);
    { llmcpp::DArrSync s_; d = q; }
    ph_next(in, q, t, d);
  }
  void seq() { llmcpp::DArrSync s_; q = d; }
  // >>> OPTIONAL care rule: payload outputs compared only while their valid is set (never valids/readies/control)
  // static void care(const Out& ref, Care& c) { if (!ref.x_valid) c.x_bits_y = false; }
  // <<< END OF OPTIONAL care rule
};
static_assert(std::is_same_v<axi_llc_glue::In, axi_llc_glue_In> && std::is_same_v<axi_llc_glue::Out, axi_llc_glue_Out> && axi_llc_glue::kFrameV3, "axi_llc_glue: the generated frame was changed");
