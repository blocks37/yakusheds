// YakuSheds · Reparte un trabajo entre los núcleos del equipo.
#pragma once
#include <algorithm>
#include <atomic>
#include <exception>
#include <mutex>
#include <thread>
#include <vector>
namespace ys {
inline int nucleos() { return std::clamp((int)std::thread::hardware_concurrency(), 1, 32); }
// Llama f(desde, hasta) en trozos de [0, n). El resultado no debe depender del orden.
template <class F>
void en_paralelo(int n, F f, int trozo = 0) {
  const int h = std::min(nucleos(), std::max(1, n));
  if (trozo <= 0) trozo = std::max(1, n / (h * 8));
  if (h == 1 || n <= trozo) {
    if (n > 0) f(0, n);
    return;
  }
  std::atomic<int> sig{0};
  std::exception_ptr err;
  std::mutex mx;
  auto obra = [&] {
    try {
      for (int a; (a = sig.fetch_add(trozo)) < n;) f(a, std::min(n, a + trozo));
    } catch (...) {
      std::lock_guard<std::mutex> g(mx);
      if (!err) err = std::current_exception();
      sig = n;
    }
  };
  std::vector<std::thread> v;
  for (int i = 1; i < h; i++) v.emplace_back(obra);
  obra();
  for (auto& t : v) t.join();
  if (err) std::rethrow_exception(err);
}
}  // namespace ys
