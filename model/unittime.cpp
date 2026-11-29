// time one model on a unit dump: preload up to MAX cycles, then time cycle()+seq() (minus a loop that only loads inputs)
#include <chrono>
#include <cstdlib>
#include <string>
#include <vector>
#define CAT(a, b) CAT_(a, b)
#define CAT_(a, b) a##b
int main(int argc, char** argv) {
  using M = MODEL; long maxc = std::atol(argv[2]);
  FILE* f = popen((std::string("zstd -dc ") + argv[1]).c_str(), "r"); uint32_t h[3]; if (std::fread(h, 4, 3, f) != 3) return 2;
  const int nw = h[1] + h[2]; std::vector<uint32_t> buf; buf.resize((size_t)maxc * nw); long n = 0;
  while (n < maxc && std::fread(buf.data() + (size_t)n * nw, 4, nw, f) == (size_t)nw) n++;
  pclose(f);
  M* m = new M; double best = 1e9, base = 1e9;
  for (int rep = 0; rep < 3; rep++) {
    auto t0 = std::chrono::steady_clock::now();
    for (long c = 0; c < n; c++) { CAT(MODEL, _load_in)(buf.data() + (size_t)c * nw, m->in); asm volatile("" ::: "memory"); }
    auto t1 = std::chrono::steady_clock::now();
    delete m; m = new M;
    for (long c = 0; c < n; c++) { CAT(MODEL, _load_in)(buf.data() + (size_t)c * nw, m->in); m->cycle(); m->seq(); }
    auto t2 = std::chrono::steady_clock::now();
    base = std::min(base, std::chrono::duration<double>(t1 - t0).count()); best = std::min(best, std::chrono::duration<double>(t2 - t1).count());
  }
  std::printf("%.1f %.1f\n", 1e9 * best / n, 1e9 * (best - base) / n);
}
