// Runtime for skeleton-v3 models (scripts/rtl_skel3.py): port value types, dump loaders, the width rule, mismatch
// reports. Ports up to 64 bits are plain unsigned integers, up to 128 bits llmcpp::u128, wider llmcpp::BV<W>.
#pragma once
#include "fp_soft.h"   // softfloat (FP units)
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <type_traits>
#include "llmcpp_darr.h"
namespace llmcpp {
#ifdef LLM_REF
inline constexpr bool kRef = true;    // P route: fast helpers replaced by their reference twins
#else
inline constexpr bool kRef = false;
#endif
using u128 = unsigned __int128;
// a port wider than 128 bits: little-endian 64-bit words (bit i of the port = bit i%64 of w[i/64])
template <int W> struct BV {
  uint64_t w[(W + 63) / 64] = {};
  bool operator==(const BV& o) const { for (int i = 0; i < (W + 63) / 64; i++) if (w[i] != o.w[i]) return false; return true; }
  bool operator!=(const BV& o) const { return !(*this == o); }
  bool bit(int i) const { return (w[i >> 6] >> (i & 63)) & 1; }
  uint64_t get(int off, int n) const { uint64_t v = 0; for (int i = 0; i < n; i++) v |= (uint64_t)bit(off + i) << i; return v; }   // n <= 64
  void set(int off, int n, uint64_t v) { for (int i = 0; i < n; i++) { int b = off + i; w[b >> 6] = (w[b >> 6] & ~(1ull << (b & 63))) | (((v >> i) & 1) << (b & 63)); } }
};
// a port value from its 32-bit words (a unit dump stores each port in ceil(width/32) little-endian words)
template <class T> inline void load(const uint32_t* w, int width, T& x) {
  if constexpr (std::is_same_v<T, u128>) { x = 0; for (int i = (width + 31) / 32 - 1; i >= 0; i--) x = (x << 32) | w[i]; }
  else { uint64_t v = w[0]; if (width > 32) v |= (uint64_t)w[1] << 32; x = (T)v; }
}
template <int W> inline void load(const uint32_t* w, int, BV<W>& x) { x = BV<W>{}; for (int i = 0; i < (W + 31) / 32; i++) x.w[i / 2] |= (uint64_t)w[i] << (32 * (i & 1)); }
// the width rule: a model output never holds bits above its port width
template <class T> inline bool fits(const T& v, int width) {
  if constexpr (std::is_same_v<T, u128>) return width >= 128 || (v >> width) == 0;
  else return width >= (int)(8 * sizeof(T)) || ((uint64_t)v >> width) == 0;
}
template <int W> inline bool fits(const BV<W>& v, int) { return W % 64 == 0 || (v.w[(W - 1) / 64] >> (W % 64)) == 0; }
template <class T> inline uint64_t lo64(const T& v) { return (uint64_t)v; }
template <int W> inline uint64_t lo64(const BV<W>& v) { return v.w[0]; }
template <class T> inline void poison(T& x) { std::memset((void*)&x, 0xA5, sizeof x); }   // garbage: an output not written this cycle
struct Report {
  long cycle = 0, count = 0; int shown = 0, limit = 20;
  template <class A, class B> void mismatch(const char* unit, const char* port, const A& ref, const B& got) {
    count++;
    if (shown++ < limit) std::printf("cycle %ld: %s.%s ref %llx model %llx\n", cycle, unit, port, (unsigned long long)lo64(ref), (unsigned long long)lo64(got));
  }
};
template <class M, class O, class C> concept HasCare = requires(const O& o, C& c) { M::care(o, c); };
}  // namespace llmcpp
namespace llmcpp {
// a port value into 32-bit words, masked to the port width (the composer's wire slots)
template <class T> inline void store(const T& x, uint32_t* w, int width) {
  const int n = (width + 31) / 32;
  if constexpr (std::is_same_v<T, u128>) { for (int i = 0; i < n; i++) w[i] = (uint32_t)(x >> (32 * i)); }
  else { const uint64_t v = (uint64_t)x; w[0] = (uint32_t)v; if (n > 1) w[1] = (uint32_t)(v >> 32); }
  if (width % 32) w[n - 1] &= (1u << (width % 32)) - 1;
}
template <int W> inline void store(const BV<W>& x, uint32_t* w, int width) {
  const int n = (width + 31) / 32;
  for (int i = 0; i < n; i++) w[i] = (uint32_t)(x.w[i / 2] >> (32 * (i & 1)));
  if (width % 32) w[n - 1] &= (1u << (width % 32)) - 1;
}
}  // namespace llmcpp
