// llmcpp::DArr<T, N> (2026-11-24): a register array (queue, table, SRAM) that the frame copies cheaply. Reads are
// q.a[i] (const, no bookkeeping); writes are d.a.at(i) = v (marks entry i). The frame's two sync points -- d = q before
// ph_next and q = d in seq(), each inside an llmcpp::DArrSync scope -- copy only the marked entries and clear the marks,
// so a cycle costs O(entries written), not O(array size). Copy construction is deleted: a model cannot take a whole copy
// of its state (Q next = q) by accident. Under LLMCPP_DEPS_PROBE (the composer's dependency probes) it is a plain array,
// so the optimizer sees only the model's logic.
// Measured (GPT tile, 2026-11-24): whole-array copies were 75% of the time; ICache/BTB/BIM/PTW as DArr: -21..24%.
#pragma once
#include <cstdint>
#include <cstring>
namespace llmcpp {
inline bool darr_sync = false;   // (a plain global: the simulator is single-threaded, and a thread_local costs a call per access on macOS)
inline bool darr_hold = false;   // (parallel tick: the caller keeps darr_sync on for the whole edge; DArrSync scopes then leave it alone)
#ifdef LLMCPP_DEPS_PROBE
struct DArrSync {};
template <class T, int N> struct DArr {
  T v[N]{};   // (zero, as the normal DArr constructor; ESBMC leaves arrays without one undefined)
  T& at(int i) { return v[i]; }
  const T& operator[](int i) const { return v[i]; }
  static constexpr int size() { return N; }
};
#else
struct DArrSync { DArrSync() { if (!darr_hold) darr_sync = true; } ~DArrSync() { if (!darr_hold) darr_sync = false; } };
template <class T, int N> struct DArr {
  static constexpr int W = (N + 63) / 64;   // dirty words
  static constexpr int S = (W + 63) / 64;   // summary words: bit w set <=> dirty[w] may be nonzero
  T v[N]{};   // (zero, as the normal DArr constructor; ESBMC leaves arrays without one undefined)
  mutable uint64_t dirty[W];
  mutable uint64_t sum[S];
  DArr() { std::memset((void*)v, 0, sizeof v); std::memset(dirty, 0, sizeof dirty); std::memset(sum, 0, sizeof sum); }
  DArr(const DArr&) = delete;   // no whole copies of state
  T& at(int i) { dirty[i >> 6] |= 1ull << (i & 63); sum[i >> 12] |= 1ull << ((i >> 6) & 63); return v[i]; }
  const T& operator[](int i) const { return v[i]; }
  DArr& operator=(const DArr& o) {   // copies only the entries marked on either side: O(entries written), not O(N)
    if (this == &o) return *this;
    for (int s = 0; s < S; s++) {
      uint64_t sm = sum[s] | o.sum[s];
      while (sm) {
        const int w = s * 64 + __builtin_ctzll(sm); sm &= sm - 1;
        uint64_t m = dirty[w] | o.dirty[w];
        while (m) { const int i = w * 64 + __builtin_ctzll(m); m &= m - 1; std::memcpy((void*)&v[i], (const void*)&o.v[i], sizeof(T)); }
        if (darr_sync) { dirty[w] = 0; o.dirty[w] = 0; } else dirty[w] |= o.dirty[w];
      }
      if (darr_sync) { sum[s] = 0; o.sum[s] = 0; } else sum[s] |= o.sum[s];
    }
    return *this;
  }
  static constexpr int size() { return N; }
};
#endif
}  // namespace llmcpp
