// Unit check for a skeleton-v3 model: replay a unit dump of the verified Verilator assembly (rtl_vlasm.py ASM_DUMP:
// per cycle the unit's final inputs and its outputs) through the model, one cycle() + seq() per cycle, outputs poisoned
// before each cycle (an output a phase forgets to write is garbage), compared on value (care rule) and width.
// build: clang++ -std=c++20 -O2 -I. -DMODEL=<Name> -include <Name>.h unitcheck.cpp -o check_<Name>
// run:   check_<Name> DUMP.uio.zst [MAX_CYCLES]      -> "<Name>: N cycles, M failing"
#include <cstdlib>
#include <string>
#include <vector>
#define XSTR(x) STR(x)
#define STR(x) #x
#define CAT(a, b) CAT_(a, b)
#define CAT_(a, b) a##b
template <class M> concept HasObs = requires { typename M::Obs; };
template <class M> static int check_obs(M& m, const uint32_t* outw, llmcpp::Report& r) {
  if constexpr (HasObs<M>) { typename M::Obs ref{}; CAT(MODEL, _load_obs)(outw, ref); return CAT(MODEL, _cmp_obs)(ref, m.obs, r); }
  else return 0;
}
template <class M> static void apply_care(const typename M::Out& ref, typename M::Care& c) {
  if constexpr (llmcpp::HasCare<M, typename M::Out, typename M::Care>) M::care(ref, c);
}
int main(int argc, char** argv) {
  using M = MODEL;
  if (argc < 2) { std::fprintf(stderr, "usage: %s DUMP.uio.zst [MAX_CYCLES]\n", argv[0]); return 2; }
  long maxc = argc > 2 ? std::atol(argv[2]) : -1;
  std::string cmd = std::string("zstd -dc ") + argv[1];
  FILE* f = popen(cmd.c_str(), "r"); if (!f) { std::perror("zstd"); return 2; }
  uint32_t h[3];
  if (std::fread(h, 4, 3, f) != 3 || h[0] != 0x334f4955u) { std::fprintf(stderr, "%s: not a unit dump\n", argv[1]); return 2; }
  if ((int)h[1] != CAT(MODEL, _IN_WORDS) || (int)h[2] != CAT(MODEL, _OUT_WORDS)) { std::fprintf(stderr, "dump has %u+%u words, model %d+%d: wrong unit\n", h[1], h[2], CAT(MODEL, _IN_WORDS), CAT(MODEL, _OUT_WORDS)); return 2; }
  std::vector<uint32_t> buf(h[1] + h[2] + 1);
  static M m;   // (static: large models)
  llmcpp::Report r; long cyc = 0, badcyc = 0, first = -1;
  while ((maxc < 0 || cyc < maxc) && std::fread(buf.data(), 4, h[1] + h[2], f) == h[1] + h[2]) {
    r.cycle = cyc;
    typename M::In in{}; CAT(MODEL, _load_in)(buf.data(), in);
#ifdef JUNK_IN
    { static uint64_t jr = 0x9e3779b97f4a7c15ull; CAT(MODEL, _junk_in)(in, jr); }   // (payloads with valid 0 -> garbage)
#endif
    m.in = in;
    typename M::Out ref{}; CAT(MODEL, _load_out)(buf.data() + h[1], ref);
#ifndef PERSIST
    llmcpp::poison(m.out);   // (PERSIST: outputs keep last cycle's values, as in the composed chip; a model may skip unchanged ones)
#endif
    m.cycle();
    typename M::Care care;
    apply_care<M>(ref, care);
#if defined(RELAX_OUT) && defined(PERSIST)
    const typename M::Out keep_out = m.out;   // (the model's own stale payloads must survive the compare)
#endif
#ifdef RELAX_OUT
    CAT(MODEL, _relax)(ref, m.out, care);   // (payloads whose reference valid is 0: not compared)
#endif
    int bad = CAT(MODEL, _cmp)(ref, m.out, care, r) + check_obs(m, buf.data() + h[1], r);
#if defined(RELAX_OUT) && defined(PERSIST)
    m.out = keep_out;
#endif
    if (bad) { badcyc++; if (first < 0) first = cyc; }
    m.seq(); cyc++;
  }
  pclose(f);
  std::printf("%s: %ld cycles, %ld mismatching outputs in %ld cycles (first at %ld), %d failing\n", XSTR(MODEL), cyc, r.count, badcyc, first, badcyc ? 1 : 0);
  return badcyc ? 1 : 0;
}
