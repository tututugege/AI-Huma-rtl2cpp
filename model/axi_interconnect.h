// axi_interconnect model, skeleton v3. Generated frame (scripts/rtl_skel3.py): edit ONLY between the >>> and <<< markers.
// Behaviour: the SV module axi_interconnect, cycle-exact on every output, every cycle.
// The phases are the unit's contract in the composed tile: each runs once per cycle in this order; ph_<k> sees only
// the inputs ready by then (its In_<k> type) and writes only its own outputs. Same-cycle dependencies: gen/axi_interconnect_deps.txt
#pragma once
#include "llmcpp3_rt.h"
#include "gen/axi_interconnect_ports.h"
#include "gen/axi_interconnect_views.h"   // named views of the packed ports (tools/port_views.py)
struct axi_interconnect {
  using In = axi_interconnect_In; using Out = axi_interconnect_Out; using Care = axi_interconnect_Care; using Out_S = axi_interconnect_Out_S;
  using In_0 = axi_interconnect_In_0; using Out_0 = axi_interconnect_Out_0;
  using In_1 = axi_interconnect_In_1; using Out_1 = axi_interconnect_Out_1;
  using In_2 = axi_interconnect_In_2; using Out_2 = axi_interconnect_Out_2;
  using In_3 = axi_interconnect_In_3; using Out_3 = axi_interconnect_Out_3;
  using In_4 = axi_interconnect_In_4; using Out_4 = axi_interconnect_Out_4;
  using In_5 = axi_interconnect_In_5; using Out_5 = axi_interconnect_Out_5;
  static constexpr bool kFrameV3 = true;
  struct Q {
      // >>> YOUR REGISTERS: small registers as plain fields (default 0); every array as llmcpp::DArr<Elem, N> (read q.a[i], write d.a.at(i) = v)
      struct Request {
        uint32_t addr{};
        uint8_t size{}, id{};
        bool bypass{};
      };
      struct ReadSlot {
        Request req;
        uint16_t pcHash{};
      };
      struct WriteSlot {
        Request req;
        llmcpp::BV<512> data;
        uint64_t strobe{};
      };
      static constexpr unsigned Reads = axi_interconnect_v::NR;
      static constexpr unsigned Writes = axi_interconnect_v::NW;
      static constexpr unsigned Pending = axi_interconnect_v::NM;
      llmcpp::DArr<ReadSlot, Reads> readSlots;
      llmcpp::DArr<WriteSlot, Writes> writeSlots;
      unsigned readQueued{}, writeQueued{}, readReady{}, writeReady{};
      struct Dispatch {
        ReadSlot read;
        llmcpp::BV<512> data;
        uint64_t strobe{};
        unsigned port{}, cursor{}; // Combined read/write port index
        bool valid{};
      } stage;
      struct Accept {
        unsigned read{}, write{}; // Masks indexed by master
        uint64_t ids{};           // Packed port order
      } accepted, sticky;

      // LLC response registers and the write-response delay FIFO for each master.
      unsigned readResponseValid{}, writeResponseValid{};
      uint64_t readResponseIds{};
      llmcpp::DArr<llmcpp::BV<512>, Reads> readResponseData;
      struct WriteReply { uint8_t id{}, status{}; };
      struct WriteReplies {
        WriteReply output, head, tail;
        unsigned count{};
      };
      llmcpp::DArr<WriteReplies, Writes> writeReplies;

      struct ReadAddress {
        uint32_t addr{}; // Original, before DDR beat alignment
        unsigned slot{}, axiId{};
        bool twoBeats{}, valid{};
      } ar;
      Request lastRead;
      bool lastReadValid{};
      struct PendingRead {
        llmcpp::BV<512> data;
        uint32_t addr{};
        unsigned axiId{}, received{};
        bool twoBeats{};
      };
      llmcpp::DArr<PendingRead, Pending> pending;
      unsigned pendingValid{}, pendingComplete{};

      struct DdrWrite {
        llmcpp::BV<512> data;
        uint64_t strobe{};
        uint32_t addr{}; // Aligned issue address
        unsigned axiId{}, sent{};
        bool twoBeats{}, active{}, addressPending{}, dataDone{};
      } write;
      uint8_t bStatus{};
      bool bPulse{};
      // <<< END OF YOUR REGISTERS
  };
  using D = Q;
  struct Tmp {
      // >>> YOUR PER-CYCLE VALUES: reset every cycle before ph_state; written by a phase, read by later phases / ph_next
      unsigned stageRead{}, stageWrite{}, arId{}, completeSlot{};
      unsigned readResponseReady{}, writeResponseReady{};
      unsigned readCandidate{}, readCapture{}, writePick{}, writeAccept{};
      unsigned dispatchPort{}, preemptedRead{};
      bool popStage{}, dispatch{};
      bool arFresh{}, awFresh{}, arFire{}, awFire{}, wFireReady{}, wLast{}, bReady{};
      uint32_t awAddr{};
      bool awTwoBeats{};
      // <<< END OF YOUR PER-CYCLE VALUES
  };
    // >>> YOUR HELPERS: static functions shared by the phases
    static constexpr unsigned Reads = Q::Reads, Writes = Q::Writes;
    static constexpr unsigned Ports = Reads + Writes;
    static constexpr unsigned ReadMask = (1u << Reads) - 1;
    static constexpr unsigned WriteMask = (1u << Writes) - 1;
    static constexpr unsigned DcacheRead = 1u << axi_interconnect_v::MASTER_DCACHE_R;
    static constexpr unsigned DcacheWrite = 1u << axi_interconnect_v::MASTER_DCACHE_W;

    static inline unsigned bit(unsigned i) { return 1u << i; }
    static inline unsigned first(unsigned mask) { return __builtin_ctz(mask); }
    static inline unsigned lowBit(unsigned mask) { return mask & (0u - mask); }
    // Scalar masks use master 0 at the LSB internally, but at the MSB on the port.
    static inline unsigned readMask(unsigned mask) {
      return ((mask & 1) << 3) | ((mask & 2) << 1) | ((mask & 4) >> 1) | ((mask & 8) >> 3);
    }
    static inline unsigned writeMask(unsigned mask) { return ((mask & 1) << 1) | ((mask & 2) >> 1); }
    static inline uint32_t line(uint32_t addr) { return addr & ~63u; }
    static inline uint32_t ddrAddress(uint32_t addr, bool twoBeats) {
      return twoBeats ? addr : addr & ~31u;
    }

    // The wide payload ports consist of whole cache lines (eight words per port).
    template<unsigned N, int W>
    static inline void putLine(llmcpp::BV<W>& bus, unsigned port, const llmcpp::BV<512>& data) {
      for (unsigned word = 0; word < 8; ++word) bus.w[8 * (N - 1 - port) + word] = data.w[word];
    }
    template<unsigned N, int W>
    static inline void getLine(llmcpp::BV<512>& data, const llmcpp::BV<W>& bus, unsigned port) {
      for (unsigned word = 0; word < 8; ++word) data.w[word] = bus.w[8 * (N - 1 - port) + word];
    }
    template<bool Left>
    static inline void shiftBytes(llmcpp::BV<512>& dst, const llmcpp::BV<512>& src, unsigned bytes) {
      if (!bytes) { dst = src; return; }
      const int whole = bytes >> 3;
      const unsigned shift = (bytes & 7) * 8;
      for (int i = 0; i < 8; ++i) {
        const int j = Left ? i - whole : i + whole;
        const int adjacent = Left ? j - 1 : j + 1;
        uint64_t word = 0;
        if (j >= 0 && j < 8) word = Left ? src.w[j] << shift : src.w[j] >> shift;
        if (shift && adjacent >= 0 && adjacent < 8)
          word |= Left ? src.w[adjacent] >> (64 - shift) : src.w[adjacent] << (64 - shift);
        dst.w[i] = word;
      }
    }

    static inline bool ddrReadOnLine(const Q& q, uint32_t wanted) {
      if (q.ar.valid && line(q.ar.addr) == wanted) return true;
      for (unsigned p = q.pendingValid & ~q.pendingComplete; p; p &= p - 1)
        if (line(q.pending[first(p)].addr) == wanted) return true;
      return false;
    }

    static inline bool readIdBusy(const In_4& in, const Q& q, unsigned master, unsigned id) {
      using namespace axi_interconnect_v;
      if (master == 0 && (q.pendingValid & bit(id))) return true;
      if ((q.readResponseValid & bit(master)) && m_rd_resp_id(q.readResponseIds, master) == id) return true;
      if (hz_rresp_valid(uint64_t{in.hz_rresp_valid}, master) && hz_rresp_id(uint64_t{in.hz_rresp_id}, master) == id) return true;
      if (in.hz_lookup_valid && !in.hz_lookup_is_pf && in.hz_lookup_master == master && in.hz_lookup_id == id)
        return true;
      for (unsigned p = in.hz_mshr_valid & ~in.hz_mshr_is_pf; p; p &= p - 1) {
        const unsigned slot = Q::Pending - 1 - first(p);
        if (hz_mshr_master(uint64_t{in.hz_mshr_master}, slot) == master && hz_mshr_id(in.hz_mshr_id, slot) == id)
          return true;
      }
      return false;
    }

    static inline bool writeBlocked(const In_4& in, const Q& q, const Tmp& t, uint32_t wanted) {
      using namespace axi_interconnect_v;
      if ((t.stageRead && line(q.stage.read.req.addr) == wanted) ||
          (in.hz_lookup_valid && !in.hz_lookup_is_write && line(in.hz_lookup_addr) == wanted) ||
          (in.lo_mem_rd_req_valid && line(in.lo_mem_rd_req_addr) == wanted)) return true;
      for (unsigned p = in.m_rd_valid; p; p &= p - 1)
        if (line(m_rd_addr(in.m_rd_addr, Reads - 1 - first(p))) == wanted) return true;
      for (unsigned p = q.readQueued; p; p &= p - 1)
        if (line(q.readSlots[first(p)].req.addr) == wanted) return true;
      // Bypass MSHRs may store an unaligned address: compare it without rounding.
      for (unsigned p = in.hz_mshr_valid & ~in.hz_mshr_is_write; p; p &= p - 1)
        if (hz_mshr_line(in.hz_mshr_line, Q::Pending - 1 - first(p)) == wanted) return true;
      return ddrReadOnLine(q, wanted);
    }

    static inline void advanceDispatch(const In& in, const Q& q, const Tmp& t, D& d) {
      using namespace axi_interconnect_v;
      unsigned rdQueued = q.readQueued | t.preemptedRead;
      unsigned wrQueued = q.writeQueued;
      if (t.preemptedRead) d.readSlots.at(first(t.preemptedRead)) = q.stage.read;
      if (t.dispatch) {
        const unsigned port = t.dispatchPort;
        d.stage.port = port;
        d.stage.cursor = (port + 1) % Ports;
        d.stage.valid = true;
        if (port < Reads) {
          rdQueued &= ~bit(port);
          d.stage.read = q.readSlots[port];
          d.stage.data = {};
          d.stage.strobe = 0;
        } else {
          const unsigned w = port - Reads;
          wrQueued &= ~bit(w);
          const auto& slot = q.writeSlots[w];
          d.stage.read.req = slot.req;
          d.stage.read.pcHash = 0;
          d.stage.data = slot.data;
          d.stage.strobe = slot.strobe;
        }
      } else if (t.popStage) {
        d.stage = {};
        d.stage.cursor = q.stage.cursor;
      }

      // Write acceptance is reported even if the selected master's capture slot is busy.
      const unsigned wrCapture = t.writeAccept & ~wrQueued;
      if (wrCapture) {
        const unsigned m = first(wrCapture);
        auto& slot = d.writeSlots.at(m);
        slot.req.addr = m_wr_addr(in.m_wr_addr, m);
        slot.req.size = m_wr_size(uint64_t{in.m_wr_size}, m);
        slot.req.id = m_wr_id(uint64_t{in.m_wr_id}, m);
        slot.req.bypass = m_wr_bypass(uint64_t{in.m_wr_bypass}, m);
        slot.strobe = m_wr_strb(in.m_wr_strb, m);
        getLine<Writes>(slot.data, in.m_wr_data, m);
      }
      uint64_t acceptedIds = 0;
      for (unsigned p = t.readCapture; p; p &= p - 1) {
        const unsigned m = first(p);
        auto& slot = d.readSlots.at(m);
        const unsigned id = m_rd_id(uint64_t{in.m_rd_id}, m);
        slot.req.addr = m_rd_addr(in.m_rd_addr, m);
        slot.req.size = m_rd_size(uint64_t{in.m_rd_size}, m);
        slot.req.id = id;
        slot.req.bypass = m_rd_bypass(uint64_t{in.m_rd_bypass}, m);
        slot.pcHash = m == MASTER_DCACHE_R ? in.m_rd_dcache_pc_hash : 0;
        m_rd_accepted_id_set(acceptedIds, m, id);
      }
      d.readQueued = rdQueued | t.readCapture;
      d.writeQueued = wrQueued | wrCapture;
      const Q::Accept accepted{t.readCapture, t.writeAccept, acceptedIds};
      d.accepted = accepted;
      if (in.phase0) d.sticky = accepted;
      else {
        d.sticky.read = q.sticky.read | t.readCapture;
        d.sticky.write = q.sticky.write | t.writeAccept;
        for (unsigned p = t.readCapture; p; p &= p - 1) {
          const unsigned m = first(p);
          m_rd_accepted_id_set(d.sticky.ids, m, m_rd_id(uint64_t{in.m_rd_id}, m));
        }
      }
      if (in.phase0) d.readReady = t.readCandidate & ~(q.readReady | DcacheRead);
      const unsigned wrUpdate = in.phase0 ? WriteMask : DcacheWrite;
      d.writeReady = (q.writeReady & ~wrUpdate) | (t.writePick & ~q.writeReady & wrUpdate);
    }

    static inline void advanceResponses(const In& in, const Q& q, const Tmp& t, D& d) {
      using namespace axi_interconnect_v;
      const unsigned take = t.readResponseReady & readMask(in.lo_rd_resp_valid);
      const unsigned clear = q.readResponseValid & readMask(in.m_rd_resp_ready);
      d.readResponseValid = (q.readResponseValid & ~clear) | take;
      for (unsigned p = take; p; p &= p - 1) {
        const unsigned m = first(p);
        m_rd_resp_id_set(d.readResponseIds, m, lo_rd_resp_id(uint64_t{in.lo_rd_resp_id}, m));
        getLine<Reads>(d.readResponseData.at(m), in.lo_rd_resp_data, m);
      }
      for (unsigned p = clear; p; p &= p - 1) {
        const unsigned m = first(p);
        m_rd_resp_id_set(d.readResponseIds, m, 0);
        d.readResponseData.at(m) = {};
      }

      const unsigned wrPush = t.writeResponseReady & writeMask(in.lo_wr_resp_valid);
      const unsigned wrClear = q.writeResponseValid & writeMask(in.m_wr_resp_ready);
      const unsigned occupied = q.writeResponseValid & ~wrClear;
      d.writeResponseValid = occupied;
      for (unsigned m = 0; m < Writes; ++m) {
        const auto& replies = q.writeReplies[m];
        const unsigned mask = bit(m);
        const bool pop = replies.count && !(occupied & mask);
        const bool push = wrPush & mask;
        if (!(pop || push || (wrClear & mask))) continue;
        auto& next = d.writeReplies.at(m);
        unsigned count = replies.count;
        if (pop) {
          d.writeResponseValid |= mask;
          next.output = replies.head;
          if (--count) next.head = replies.tail;
        } else if (wrClear & mask) next.output = {};
        if (push) {
          auto& entry = count ? next.tail : next.head;
          entry.id = lo_wr_resp_id(uint64_t{in.lo_wr_resp_id}, m);
          entry.status = lo_wr_resp_resp(uint64_t{in.lo_wr_resp_resp}, m);
          ++count;
        }
        next.count = count;
      }
    }

    static inline void advanceDdrRead(const In& in, const Q& q, const Tmp& t, D& d) {
      if (t.arFresh) {
        d.lastRead.addr = in.lo_mem_rd_req_addr;
        d.lastRead.size = in.lo_mem_rd_req_size;
        d.lastRead.id = in.lo_mem_rd_req_id;
        d.lastReadValid = true;
      } else if (!in.lo_mem_rd_req_valid) d.lastReadValid = false;

      const unsigned release = q.pendingComplete ? bit(t.completeSlot) : 0;
      unsigned pushed = 0;
      unsigned complete = q.pendingComplete & ~release;
      if (t.arFire) {
        const unsigned slot = q.ar.valid ? q.ar.slot : in.lo_mem_rd_req_id;
        if (!(release & bit(slot))) {
          pushed = bit(slot);
          complete &= ~pushed;
          const bool twoBeats = q.ar.valid ? q.ar.twoBeats : in.lo_mem_rd_req_size >= 32;
          auto& entry = d.pending.at(slot);
          entry.addr = q.ar.valid ? q.ar.addr : in.lo_mem_rd_req_addr;
          entry.axiId = t.arId;
          entry.twoBeats = twoBeats;
          entry.received = 0;
          entry.data = {};
          // A slave beat may coincide with the AR handshake.
          if (in.d_rvalid && in.d_rid == t.arId) {
            for (unsigned i = 0; i < 4; ++i) entry.data.w[i] = in.d_rdata.w[i];
            entry.received = 1;
            if (!twoBeats) complete |= pushed;
          }
        }
        d.ar.valid = false;
      } else if (t.arFresh) {
        d.ar = {in.lo_mem_rd_req_addr, in.lo_mem_rd_req_id, t.arId, in.lo_mem_rd_req_size >= 32, true};
      }
      d.pendingValid = (q.pendingValid | pushed) & ~release;
      if (release) d.pending.at(t.completeSlot) = {};
      if (in.d_rvalid) {
        for (unsigned p = q.pendingValid & ~(q.pendingComplete | pushed); p; p &= p - 1) {
          const unsigned slot = first(p);
          const auto& entry = q.pending[slot];
          if (entry.axiId != in.d_rid) continue;
          auto& next = d.pending.at(slot);
          for (unsigned i = 0; i < 4; ++i) next.data.w[4 * entry.received + i] = in.d_rdata.w[i];
          next.received = entry.received + 1;
          if (!entry.twoBeats || entry.received) complete |= bit(slot);
        }
      }
      d.pendingComplete = complete;
    }

    static inline void advanceDdrWrite(const In& in, const Q& q, const Tmp& t, D& d) {
      if (t.awFresh) {
        auto& write = d.write;
        write.addr = t.awAddr;
        write.axiId = in.lo_mem_wr_req_id;
        write.twoBeats = t.awTwoBeats;
        write.active = true;
        write.addressPending = !t.awFire;
        write.dataDone = false;
        write.sent = 0;
        const unsigned offset = t.awTwoBeats ? 0 : in.lo_mem_wr_req_addr & 31;
        shiftBytes<true>(write.data, in.lo_mem_wr_req_data, offset);
        write.strobe = in.lo_mem_wr_req_strb << offset;
      } else if (t.awFire) d.write.addressPending = false;

      if (t.wFireReady && in.d_wready) {
        d.write.sent = q.write.sent + 1;
        d.write.dataDone = t.wLast;
      }
      const bool bFire = t.bReady && in.d_bvalid;
      d.bPulse = bFire;
      if (bFire) {
        d.write = {};
        d.bStatus = in.d_bresp;
      } else if (q.bPulse) d.bStatus = 0;
    }
    // <<< END OF YOUR HELPERS
  static inline __attribute__((always_inline)) void ph_state(const Q& q, Tmp& t, Out_S& out) {
    // >>> YOUR STATE OUTPUTS: from q only (no inputs); write exactly these 32 outputs:
    //   d_arid d_bready d_rready d_wdata d_wlast d_wstrb d_wvalid li_mem_rd_resp_data li_mem_rd_resp_id
    //   li_mem_rd_resp_valid li_mem_wr_resp li_mem_wr_resp_valid li_rd_addr li_rd_bypass li_rd_dcache_pc_hash
    //   li_rd_id li_rd_size li_rd_valid li_wr_addr li_wr_bypass li_wr_data li_wr_id li_wr_resp_ready li_wr_size
    //   li_wr_strb li_wr_valid m_rd_resp_data m_rd_resp_id m_rd_resp_valid m_wr_resp_id m_wr_resp_resp
    //   m_wr_resp_valid
    using namespace axi_interconnect_v;
    if (q.stage.valid) {
      if (q.stage.port < Reads) t.stageRead = bit(q.stage.port);
      else t.stageWrite = bit(q.stage.port - Reads);
    }
    const auto& req = q.stage.read.req;
    out.li_rd_dcache_pc_hash = q.stage.read.pcHash;
    out.li_rd_valid = readMask(t.stageRead);
    out.li_wr_valid = writeMask(t.stageWrite);
    out.li_rd_addr = 0;
    uint64_t rdIds = 0, rdSizes = 0, rdBypass = 0;
    out.li_wr_addr = 0;
    uint64_t wrIds = 0, wrSizes = 0, wrBypass = 0;
    out.m_rd_resp_id = q.readResponseIds;
    out.m_rd_resp_valid = readMask(q.readResponseValid);
    out.m_wr_resp_valid = writeMask(q.writeResponseValid);
    uint64_t wrRespIds = 0, wrRespStatus = 0;
    for (unsigned m = 0; m < Reads; ++m) {
      li_rd_addr_set(out.li_rd_addr, m, req.addr);
      li_rd_id_set(rdIds, m, req.id);
      li_rd_size_set(rdSizes, m, req.size);
      li_rd_bypass_set(rdBypass, m, req.bypass);
      putLine<Reads>(out.m_rd_resp_data, m, q.readResponseData[m]);
    }
    for (unsigned m = 0; m < Writes; ++m) {
      li_wr_addr_set(out.li_wr_addr, m, req.addr);
      li_wr_id_set(wrIds, m, req.id);
      li_wr_size_set(wrSizes, m, req.size);
      li_wr_bypass_set(wrBypass, m, req.bypass);
      putLine<Writes>(out.li_wr_data, m, q.stage.data);
      const auto& reply = q.writeReplies[m];
      m_wr_resp_id_set(wrRespIds, m, reply.output.id);
      m_wr_resp_resp_set(wrRespStatus, m, reply.output.status);
      if (!(q.writeResponseValid & bit(m)) && reply.count < 2) t.writeResponseReady |= bit(m);
    }
    out.li_rd_id = rdIds;
    out.li_rd_size = rdSizes;
    out.li_rd_bypass = rdBypass;
    out.li_wr_id = wrIds;
    out.li_wr_size = wrSizes;
    out.li_wr_bypass = wrBypass;
    out.m_wr_resp_id = wrRespIds;
    out.m_wr_resp_resp = wrRespStatus;
    out.li_wr_strb = (llmcpp::u128{q.stage.strobe} << 64) | q.stage.strobe;
    out.li_wr_resp_ready = writeMask(t.writeResponseReady);

    if (q.ar.valid) t.arId = q.ar.axiId;
    else {
      unsigned used = 0;
      for (unsigned p = q.pendingValid; p; p &= p - 1) used |= bit(q.pending[first(p)].axiId);
      const unsigned free = ((1u << Q::Pending) - 1) & ~used;
      t.arId = free ? first(free) : 0;
    }
    out.d_arid = t.arId;
    out.d_rready = 1;
    // The RTL selects slot zero for the data mux even when no response is complete.
    t.completeSlot = q.pendingComplete ? first(q.pendingComplete) : 0;
    const auto& response = q.pending[t.completeSlot];
    out.li_mem_rd_resp_valid = q.pendingComplete != 0;
    out.li_mem_rd_resp_id = t.completeSlot;
    shiftBytes<false>(out.li_mem_rd_resp_data, response.data, response.twoBeats ? 0 : response.addr & 31);

    const auto& write = q.write;
    t.wLast = write.sent == (write.twoBeats ? 1 : 0);
    t.wFireReady = write.active && !write.addressPending && !write.dataDone;
    t.bReady = write.active && write.dataDone && !q.bPulse;
    out.d_wlast = t.wLast;
    out.d_wvalid = t.wFireReady;
    out.d_bready = t.bReady;
    const unsigned half = write.sent & 1;
    for (unsigned i = 0; i < 4; ++i) out.d_wdata.w[i] = write.data.w[4 * half + i];
    out.d_wstrb = write.strobe >> (32 * half);
    out.li_mem_wr_resp_valid = q.bPulse;
    out.li_mem_wr_resp = q.bStatus;
    // <<< END OF YOUR STATE OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_0(const In_0& in, const Q& q, Tmp& t, Out_0& out) {
    // >>> YOUR PHASE 0 OUTPUTS: write exactly these 3 outputs:
    //   m_rd_accepted m_rd_accepted_id m_wr_accepted
    //   inputs that become readable at this phase (22):
    //     d_arready d_awready d_bid d_bresp d_bvalid d_rdata d_rid d_rvalid d_wready hz_lookup_addr hz_lookup_id
    //     hz_lookup_is_pf hz_lookup_is_write hz_lookup_master hz_lookup_valid m_wr_bypass m_wr_id m_wr_resp_ready
    //     m_wr_size m_wr_strb phase0 rst_n
    using namespace axi_interconnect_v;
    if (in.phase0) {
      out.m_rd_accepted = readMask((q.sticky.read & ~DcacheRead) | (q.accepted.read & DcacheRead));
      uint64_t ids = q.sticky.ids;
      m_rd_accepted_id_set(ids, MASTER_DCACHE_R, m_rd_accepted_id(q.accepted.ids, MASTER_DCACHE_R));
      out.m_rd_accepted_id = ids;
      out.m_wr_accepted = writeMask((q.sticky.write & ~DcacheWrite) | (q.accepted.write & DcacheWrite));
    } else {
      out.m_rd_accepted = readMask(q.accepted.read);
      out.m_rd_accepted_id = q.accepted.ids;
      out.m_wr_accepted = writeMask(q.accepted.write);
    }
    // <<< END OF YOUR PHASE 0 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_1(const In_1& in, const Q& q, Tmp& t, Out_1& out) {
    // >>> YOUR PHASE 1 OUTPUTS: write exactly these 4 outputs:
    //   d_araddr d_arlen d_awid li_rd_resp_ready
    //   inputs that become readable at this phase (20):
    //     hz_mshr_id hz_mshr_is_pf hz_mshr_is_write hz_mshr_line hz_mshr_master hz_mshr_valid hz_rresp_fresh
    //     hz_rresp_id hz_rresp_valid lo_mem_rd_req_addr lo_mem_rd_req_size lo_mem_wr_req_addr lo_mem_wr_req_id
    //     lo_mem_wr_req_valid lo_rd_resp_data lo_rd_resp_id lo_rd_resp_valid lo_wr_resp_id lo_wr_resp_resp
    //     lo_wr_resp_valid
    const bool twoBeats = q.ar.valid ? q.ar.twoBeats : in.lo_mem_rd_req_size >= 32;
    out.d_araddr = ddrAddress(q.ar.valid ? q.ar.addr : in.lo_mem_rd_req_addr, twoBeats);
    out.d_arlen = twoBeats;
    out.d_awid = q.write.addressPending ? q.write.axiId : in.lo_mem_wr_req_id;
    t.readResponseReady = ~(q.readResponseValid | readMask(in.hz_rresp_fresh)) & ReadMask;
    out.li_rd_resp_ready = readMask(t.readResponseReady);
    // <<< END OF YOUR PHASE 1 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_2(const In_2& in, const Q& q, Tmp& t, Out_2& out) {
    // >>> YOUR PHASE 2 OUTPUTS: write exactly these 2 outputs:
    //   d_awaddr d_awlen
    //   inputs that become readable at this phase (4):
    //     lo_mem_wr_req_data lo_mem_wr_req_size lo_mem_wr_req_strb lo_wr_req_ready
    t.awTwoBeats = q.write.addressPending ? q.write.twoBeats : in.lo_mem_wr_req_size >= 32;
    t.awAddr = q.write.addressPending ? q.write.addr : ddrAddress(in.lo_mem_wr_req_addr, t.awTwoBeats);
    out.d_awaddr = t.awAddr;
    out.d_awlen = t.awTwoBeats;
    // <<< END OF YOUR PHASE 2 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_3(const In_3& in, const Q& q, Tmp& t, Out_3& out) {
    // >>> YOUR PHASE 3 OUTPUTS: write exactly these 4 outputs:
    //   d_arvalid d_awvalid li_mem_rd_req_ready li_mem_wr_req_ready
    //   inputs that become readable at this phase (6):
    //     lo_mem_rd_req_id lo_mem_rd_req_valid m_rd_dcache_pc_hash m_wr_addr m_wr_data m_wr_valid
    // A previously seen request may still see ready, but must not issue a duplicate AR.
    const uint32_t readLine = line(in.lo_mem_rd_req_addr);
    out.li_mem_rd_req_ready = !q.ar.valid &&
        (!in.lo_mem_rd_req_valid || !q.write.active || line(q.write.addr) != readLine);
    const auto& last = q.lastRead;
    const bool seen = q.lastReadValid && last.addr == in.lo_mem_rd_req_addr &&
        last.size == in.lo_mem_rd_req_size && last.id == in.lo_mem_rd_req_id;
    t.arFresh = in.lo_mem_rd_req_valid && out.li_mem_rd_req_ready && !seen;
    out.d_arvalid = q.ar.valid || t.arFresh;
    t.arFire = out.d_arvalid && in.d_arready;

    const uint32_t writeLine = line(in.lo_mem_wr_req_addr);
    out.li_mem_wr_req_ready = !q.write.active && !q.bPulse &&
        (!in.lo_mem_wr_req_valid || (!(t.arFresh && readLine == writeLine) && !ddrReadOnLine(q, writeLine)));
    t.awFresh = in.lo_mem_wr_req_valid && out.li_mem_wr_req_ready;
    out.d_awvalid = q.write.addressPending || t.awFresh;
    t.awFire = out.d_awvalid && in.d_awready;
    // <<< END OF YOUR PHASE 3 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_4(const In_4& in, const Q& q, Tmp& t, Out_4& out) {
    // >>> YOUR PHASE 4 OUTPUTS: write exactly these 6 outputs:
    //   li_pf_allow m_rd0_req_ready m_rd3_req_ready m_rd_acc_new_id m_wr1_req_ready m_wr_acc_new
    //   inputs that become readable at this phase (6):
    //     m_rd_addr m_rd_bypass m_rd_id m_rd_resp_ready m_rd_size m_rd_valid
    using namespace axi_interconnect_v;
    out.li_pf_allow = !(in.m_rd_valid || in.m_wr_valid || q.readQueued || q.writeQueued || q.stage.valid);
    out.m_rd_acc_new_id = in.m_rd_id;
    for (unsigned p = readMask(in.m_rd_valid) & ~(q.readQueued | t.stageRead); p; p &= p - 1) {
      const unsigned m = first(p);
      if (!readIdBusy(in, q, m, m_rd_id(uint64_t{in.m_rd_id}, m))) t.readCandidate |= bit(m);
    }
    out.m_rd0_req_ready = t.readCandidate & 1;
    out.m_rd3_req_ready = (t.readCandidate >> 3) & 1;

    for (unsigned p = writeMask(in.m_wr_valid); p; p &= p - 1) {
      const unsigned m = first(p);
      if (!writeBlocked(in, q, t, line(m_wr_addr(in.m_wr_addr, m)))) {
        t.writePick = bit(m);
        break;
      }
    }
    t.writeAccept = t.writePick & q.writeReady;
    out.m_wr_acc_new = writeMask(t.writeAccept);
    out.m_wr1_req_ready = ((t.writePick | q.writeReady) >> 1) & 1;
    // <<< END OF YOUR PHASE 4 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_5(const In_5& in, const Q& q, Tmp& t, Out_5& out) {
    // >>> YOUR PHASE 5 OUTPUTS: write exactly these 1 outputs:
    //   m_rd_acc_new
    //   inputs that become readable at this phase (1):
    //     lo_rd_req_ready
    // Try to drain the shared stage, then preempt a stalled read or dispatch round-robin.
    t.popStage = (t.stageRead & readMask(in.lo_rd_req_ready)) || (t.stageWrite & writeMask(in.lo_wr_req_ready));
    if (!q.stage.valid || t.popStage) {
      const unsigned queued = q.readQueued | (q.writeQueued << Reads);
      if (queued) {
        const unsigned afterCursor = queued & (~0u << q.stage.cursor);
        t.dispatch = true;
        t.dispatchPort = first(afterCursor ? afterCursor : queued);
      }
    } else if (t.stageRead && !(t.stageRead & q.readQueued)) {
      unsigned eligible = q.writeQueued;
      for (unsigned p = eligible; p; p &= p - 1) {
        const unsigned w = first(p);
        if (line(q.writeSlots[w].req.addr) == line(q.stage.read.req.addr)) eligible &= ~bit(w);
      }
      if (eligible) {
        const unsigned preferred = eligible & bit(q.stage.cursor % Writes);
        t.dispatch = true;
        t.dispatchPort = Reads + first(preferred ? preferred : eligible);
        t.preemptedRead = t.stageRead;
      }
    }
    // Candidates had both their slot and their stage port free at the start of the cycle.
    t.readCapture = t.readCandidate & (q.readReady | DcacheRead);
    out.m_rd_acc_new = readMask(t.readCapture);
    // <<< END OF YOUR PHASE 5 OUTPUTS
  }
  static inline __attribute__((always_inline)) void ph_next(const In& in, const Q& q, const Tmp& t, D& d) {
    // >>> YOUR NEXT STATE: d == q on entry; write only the registers that change (arrays: d.a.at(i) = v); read q, not d
    if (!in.rst_n) {
      // Invalid capture slots are overwritten on reuse and have no observable payload.
      d.stage = {};
      d.readQueued = d.writeQueued = d.readReady = d.writeReady = 0;
      d.accepted = d.sticky = {};
      for (unsigned p = q.readResponseValid; p; p &= p - 1) d.readResponseData.at(first(p)) = {};
      for (unsigned m = 0; m < Writes; ++m) d.writeReplies.at(m) = {};
      d.readResponseValid = d.writeResponseValid = d.readResponseIds = 0;
      for (unsigned p = q.pendingValid; p; p &= p - 1) d.pending.at(first(p)) = {};
      d.pendingValid = d.pendingComplete = 0;
      d.ar = {};
      d.lastReadValid = false;
      d.write = {};
      d.bPulse = false;
      d.bStatus = 0;
      return;
    }
    advanceDispatch(in, q, t, d);
    advanceResponses(in, q, t, d);
    advanceDdrRead(in, q, t, d);
    advanceDdrWrite(in, q, t, d);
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
    ph_5(in, q, t, out);
    { llmcpp::DArrSync s_; d = q; }
    ph_next(in, q, t, d);
  }
  void seq() { llmcpp::DArrSync s_; q = d; }
  // >>> OPTIONAL care rule: payload outputs compared only while their valid is set (never valids/readies/control)
  // static void care(const Out& ref, Care& c) { if (!ref.x_valid) c.x_bits_y = false; }
  // <<< END OF OPTIONAL care rule
};
static_assert(std::is_same_v<axi_interconnect::In, axi_interconnect_In> && std::is_same_v<axi_interconnect::Out, axi_interconnect_Out> && axi_interconnect::kFrameV3, "axi_interconnect: the generated frame was changed");
