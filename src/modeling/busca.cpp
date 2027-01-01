// YakuSheds · Algoritmos de búsqueda, escritos desde sus artículos. Las evaluaciones se reparten entre núcleos; el azar no, para que el resultado se repita.
#include "busca.h"
#include <mutex>
#include "../core/hilos.h"
namespace ys {
namespace {
struct Marcha {
  const Fun& f;
  const Vec &lo, &hi;
  int tope;
  const Contexto& ctx;
  Busqueda r;
  Azar g;
  Vec evalua(const std::vector<Vec>& X) {
    ctx.informa(std::min(.99, (double)r.n / tope));
    Vec v(X.size());
    en_paralelo((int)X.size(), [&](int a, int b) {
      for (int i = a; i < b; i++) {
        v[i] = f(X[i]);
        if (std::isnan(v[i])) v[i] = -1e30;
      }
    }, 1);
    for (size_t i = 0; i < X.size(); i++) {
      r.n++;
      if (v[i] > r.v) r.v = v[i], r.x = X[i], r.avance.push_back({r.n, r.v});
    }
    return v;
  }
  Vec azar() {
    Vec x(lo.size());
    for (size_t k = 0; k < x.size(); k++) x[k] = lo[k] + (hi[k] - lo[k]) * g.u();
    return x;
  }
  std::vector<Vec> inicio(int n) {
    auto U = hipercubo(n, (int)lo.size(), g);
    for (auto& u : U)
      for (size_t k = 0; k < u.size(); k++) u[k] = lo[k] + (hi[k] - lo[k]) * u[k];
    return U;
  }
};

// DE/current-to-best/1/bin, con F al azar (Storn y Price, 1997). Una sola población a veces se queda en un óptimo falso:
// se buscan varias por separado, y la mitad mejor de cada una sigue junta hasta el final.
void diferencial(Marcha& m) {
  const int n = m.lo.size(), NP = std::clamp(8 * n, 32, 96);
  auto sigue = [&](std::vector<Vec>& X, Vec& V, int hasta) {
    while (m.r.n < hasta) {
      const int b = std::max_element(V.begin(), V.end()) - V.begin();
      std::vector<Vec> Y = X;
      for (int i = 0; i < NP; i++) {
        int p, q;
        do p = m.g.entero(NP);
        while (p == i);
        do q = m.g.entero(NP);
        while (q == i || q == p);
        const double F = .5 + .4 * m.g.u();
        const int fijo = m.g.entero(n);
        for (int k = 0; k < n; k++)
          if (k == fijo || m.g.u() < .9) {
            double y = X[i][k] + F * (X[b][k] - X[i][k]) + F * (X[p][k] - X[q][k]);
            if (y < m.lo[k]) y = m.lo[k] + m.g.u() * (X[i][k] - m.lo[k]);
            if (y > m.hi[k]) y = m.hi[k] - m.g.u() * (m.hi[k] - X[i][k]);
            Y[i][k] = y;
          }
      }
      Vec W = m.evalua(Y);
      for (int i = 0; i < NP; i++)
        if (W[i] >= V[i]) X[i] = Y[i], V[i] = W[i];
    }
  };
  const int I = m.tope >= 40 * NP ? 3 : 1;
  std::vector<Vec> X;
  Vec V;
  for (int c = 0; c < I; c++) {
    auto A = m.inicio(NP);
    Vec B = m.evalua(A);
    if (I > 1) sigue(A, B, int(m.tope * .6 * (c + 1) / I));
    std::vector<int> o(NP);
    std::iota(o.begin(), o.end(), 0);
    std::stable_sort(o.begin(), o.end(), [&](int a, int b) { return B[a] > B[b]; });
    for (int i = 0; i < NP / I + (c < NP % I); i++) X.push_back(A[o[i]]), V.push_back(B[o[i]]);
  }
  sigue(X, V, m.tope);
}

void sce(Marcha& m) {  // Duan, Sorooshian y Gupta (1992, 1994)
  const int n = m.lo.size(), P = std::max(4, std::min(n, 8)), M = 2 * n + 1, Q = n + 1;
  auto X = m.inicio(P * M);
  Vec V = m.evalua(X);
  while (m.r.n < m.tope) {
    std::vector<int> o(X.size());
    std::iota(o.begin(), o.end(), 0);
    std::stable_sort(o.begin(), o.end(), [&](int a, int b) { return V[a] > V[b]; });
    std::vector<Vec> X2;
    Vec V2;
    for (int i : o) X2.push_back(X[i]), V2.push_back(V[i]);
    X = X2, V = V2;
    Vec mn = m.hi, mx = m.lo;
    for (auto& x : X)
      for (int k = 0; k < n; k++) mn[k] = std::min(mn[k], x[k]), mx[k] = std::max(mx[k], x[k]);
    double an = 0;
    for (int k = 0; k < n; k++) an += std::log(std::max(1e-300, (mx[k] - mn[k]) / (m.hi[k] - m.lo[k]))) / n;
    if (std::exp(an) < 1e-6) break;  // la población ya se juntó
    // Cada complejo evoluciona por su cuenta: en paralelo, con su propio azar
    std::vector<std::uint64_t> sem(P);
    for (auto& s : sem) s = (std::uint64_t)(m.g.u() * 9e15);
    std::vector<int> cuenta(P, 0);
    en_paralelo(P, [&](int a0, int b0) {
      for (int p = a0; p < b0; p++) {
        Azar g(sem[p]);
        std::vector<int> I(M);
        for (int j = 0; j < M; j++) I[j] = p + j * P;
        std::vector<std::pair<double, Vec>> C;
        for (int i : I) C.push_back({V[i], X[i]});
        auto ordena = [&] { std::stable_sort(C.begin(), C.end(), [](auto& a, auto& b) { return a.first > b.first; }); };
        auto ev = [&](const Vec& x) {
          cuenta[p]++;
          double v = m.f(x);
          return std::isnan(v) ? -1e30 : v;
        };
        for (int be = 0; be < M; be++) {
          std::vector<int> L;  // subcomplejo con probabilidad trapezoidal
          while ((int)L.size() < Q) {
            const int j = std::min(M - 1, (int)(M + .5 - std::sqrt((M + .5) * (M + .5) - M * (M + 1) * g.u())));
            if (std::find(L.begin(), L.end(), j) == L.end()) L.push_back(j);
          }
          std::sort(L.begin(), L.end());
          const int w = L.back();
          Vec c(n, 0);
          for (int j = 0; j + 1 < Q; j++)
            for (int k = 0; k < n; k++) c[k] += C[L[j]].second[k] / (Q - 1);
          Vec y(n);
          bool dentro = true;
          for (int k = 0; k < n; k++) y[k] = 2 * c[k] - C[w].second[k], dentro &= y[k] >= m.lo[k] && y[k] <= m.hi[k];
          auto mut = [&] {
            for (int k = 0; k < n; k++) y[k] = mn[k] + (mx[k] - mn[k]) * g.u();
          };
          if (!dentro) mut();
          double v = ev(y);
          if (v <= C[w].first) {
            for (int k = 0; k < n; k++) y[k] = (c[k] + C[w].second[k]) / 2;
            v = ev(y);
            if (v <= C[w].first) mut(), v = ev(y);
          }
          C[w] = {v, y};
          ordena();
        }
        for (int j = 0; j < M; j++) V[I[j]] = C[j].first, X[I[j]] = C[j].second;
      }
    }, 1);
    for (int c : cuenta) m.r.n += c;
    const int b = std::max_element(V.begin(), V.end()) - V.begin();
    if (V[b] > m.r.v) m.r.v = V[b], m.r.x = X[b], m.r.avance.push_back({m.r.n, m.r.v});
    m.ctx.informa(std::min(.99, (double)m.r.n / m.tope));
  }
}

// Cruce y mutación de Deb y Agrawal para números reales
void hijos(const Vec& a, const Vec& b, Vec& p, Vec& q, const Vec& lo, const Vec& hi, Azar& g, double ec, double em) {
  const int n = a.size();
  p = a, q = b;
  if (g.u() < .9)
    for (int k = 0; k < n; k++) {
      if (g.u() > .5 || std::fabs(a[k] - b[k]) < 1e-14) continue;
      const double y1 = std::min(a[k], b[k]), y2 = std::max(a[k], b[k]), u = g.u();
      auto beta = [&](double d) {
        const double al = 2 - std::pow(1 + 2 * d / (y2 - y1), -(ec + 1));
        return u <= 1 / al ? std::pow(u * al, 1 / (ec + 1)) : std::pow(1 / (2 - u * al), 1 / (ec + 1));
      };
      double c1 = .5 * (y1 + y2 - beta(y1 - lo[k]) * (y2 - y1)), c2 = .5 * (y1 + y2 + beta(hi[k] - y2) * (y2 - y1));
      c1 = std::clamp(c1, lo[k], hi[k]), c2 = std::clamp(c2, lo[k], hi[k]);
      if (g.u() < .5) std::swap(c1, c2);
      p[k] = c1, q[k] = c2;
    }
  for (Vec* x : {&p, &q})
    for (int k = 0; k < n; k++)
      if (g.u() < 1.0 / n) {
        const double r = hi[k] - lo[k], d1 = ((*x)[k] - lo[k]) / r, d2 = (hi[k] - (*x)[k]) / r, u = g.u();
        const double d = u < .5 ? std::pow(2 * u + (1 - 2 * u) * std::pow(1 - d1, em + 1), 1 / (em + 1)) - 1 : 1 - std::pow(2 * (1 - u) + 2 * (u - .5) * std::pow(1 - d2, em + 1), 1 / (em + 1));
        (*x)[k] = std::clamp((*x)[k] + d * r, lo[k], hi[k]);
      }
}

void genetico(Marcha& m) {  // con números reales, torneo de dos y los mejores pasan siempre
  const int n = m.lo.size(), NP = std::clamp(10 * n, 40, 100) / 2 * 2;
  auto X = m.inicio(NP);
  Vec V = m.evalua(X);
  while (m.r.n < m.tope) {
    auto tor = [&] {
      int a = m.g.entero(NP), b = m.g.entero(NP);
      return V[a] >= V[b] ? a : b;
    };
    std::vector<Vec> Y;
    while ((int)Y.size() < NP) {
      Vec p, q;
      hijos(X[tor()], X[tor()], p, q, m.lo, m.hi, m.g, 5, 20);
      Y.push_back(p), Y.push_back(q);
    }
    Vec W = m.evalua(Y);
    for (int i = 0; i < NP; i++) X.push_back(Y[i]), V.push_back(W[i]);
    std::vector<int> o(X.size());
    std::iota(o.begin(), o.end(), 0);
    std::stable_sort(o.begin(), o.end(), [&](int a, int b) { return V[a] > V[b]; });
    std::vector<Vec> X2;
    Vec V2;
    for (int i = 0; i < NP; i++) X2.push_back(X[o[i]]), V2.push_back(V[o[i]]);
    X = X2, V = V2;
  }
}

void enjambre(Marcha& m) {  // Kennedy y Eberhart (1995) con el factor de Clerc y Kennedy (2002)
  const int n = m.lo.size(), NP = std::clamp(8 * n, 30, 80);
  auto X = m.inicio(NP);
  std::vector<Vec> U(NP, Vec(n, 0)), B = X;
  Vec V = m.evalua(X);
  while (m.r.n < m.tope) {
    for (int i = 0; i < NP; i++) {
      int l = i;  // vecinos en anillo: el enjambre no se queda en el primer máximo
      for (int d = -2; d <= 2; d++)
        if (V[(i + d + NP) % NP] > V[l]) l = (i + d + NP) % NP;
      for (int k = 0; k < n; k++) {
        U[i][k] = .72984 * (U[i][k] + 2.05 * m.g.u() * (B[i][k] - X[i][k]) + 2.05 * m.g.u() * (B[l][k] - X[i][k]));
        X[i][k] += U[i][k];
        if (X[i][k] < m.lo[k]) X[i][k] = m.lo[k], U[i][k] *= -.5;
        if (X[i][k] > m.hi[k]) X[i][k] = m.hi[k], U[i][k] *= -.5;
      }
    }
    Vec W = m.evalua(X);
    for (int i = 0; i < NP; i++)
      if (W[i] >= V[i]) V[i] = W[i], B[i] = X[i];
  }
}
}  // namespace

std::vector<Vec> hipercubo(int n, int k, Azar& g) {
  std::vector<Vec> X(n, Vec(k));
  std::vector<int> o(n);
  for (int j = 0; j < k; j++) {
    std::iota(o.begin(), o.end(), 0);
    for (int i = n - 1; i > 0; i--) std::swap(o[i], o[g.entero(i + 1)]);
    for (int i = 0; i < n; i++) X[i][j] = (o[i] + g.u()) / n;
  }
  return X;
}

Busqueda busca(const std::string& a, const Fun& f, const Vec& lo, const Vec& hi, int ev, const Contexto& ctx) {
  Marcha m{f, lo, hi, ev, ctx, {}, Azar(ctx.semilla)};
  if (a == "sce") sce(m);
  else if (a == "ga") genetico(m);
  else if (a == "pso") enjambre(m);
  else diferencial(m);
  m.r.avance.push_back({m.r.n, m.r.v});
  return m.r;
}

std::vector<Solucion> nsga2(const std::function<Vec(const Vec&)>& f, const Vec& lo, const Vec& hi, int NP, int G, const Contexto& ctx) {  // Deb y otros (2002)
  Azar g(ctx.semilla);
  NP = NP / 2 * 2;
  auto ev = [&](std::vector<Solucion>& S) {
    en_paralelo((int)S.size(), [&](int a, int b) {
      for (int i = a; i < b; i++) {
        S[i].f = f(S[i].x);
        for (double& v : S[i].f)
          if (std::isnan(v)) v = -1e30;
      }
    }, 1);
  };
  auto domina = [](const Vec& a, const Vec& b) {
    bool m = false;
    for (size_t i = 0; i < a.size(); i++) {
      if (a[i] < b[i]) return false;
      m |= a[i] > b[i];
    }
    return m;
  };
  std::vector<int> rango;
  Vec hueco;
  auto clasifica = [&](std::vector<Solucion>& S) {
    const int n = S.size();
    rango.assign(n, 0), hueco.assign(n, 0);
    std::vector<int> c(n, 0);
    std::vector<std::vector<int>> d(n);
    std::vector<int> F;
    for (int i = 0; i < n; i++) {
      for (int j = 0; j < n; j++)
        if (domina(S[i].f, S[j].f)) d[i].push_back(j);
        else if (domina(S[j].f, S[i].f)) c[i]++;
      if (!c[i]) F.push_back(i);
    }
    for (int r = 0; !F.empty(); r++) {
      for (size_t o = 0; o < S[0].f.size(); o++) {
        std::sort(F.begin(), F.end(), [&](int a, int b) { return S[a].f[o] < S[b].f[o]; });
        const double w = S[F.back()].f[o] - S[F[0]].f[o];
        hueco[F[0]] = hueco[F.back()] = INF;
        for (size_t i = 1; i + 1 < F.size(); i++) hueco[F[i]] += w > 0 ? (S[F[i + 1]].f[o] - S[F[i - 1]].f[o]) / w : 0;
      }
      std::vector<int> Q;
      for (int i : F) {
        rango[i] = r;
        for (int j : d[i])
          if (!--c[j]) Q.push_back(j);
      }
      F = Q;
    }
  };
  std::vector<Solucion> S;
  for (auto& u : hipercubo(NP, (int)lo.size(), g)) {
    for (size_t k = 0; k < u.size(); k++) u[k] = lo[k] + (hi[k] - lo[k]) * u[k];
    S.push_back({u, {}});
  }
  ev(S);
  clasifica(S);
  for (int t = 0; t < G; t++) {
    ctx.informa((double)t / G);
    auto tor = [&] {
      int a = g.entero(NP), b = g.entero(NP);
      return rango[a] < rango[b] || (rango[a] == rango[b] && hueco[a] > hueco[b]) ? a : b;
    };
    std::vector<Solucion> H;
    while ((int)H.size() < NP) {
      Solucion p, q;
      hijos(S[tor()].x, S[tor()].x, p.x, q.x, lo, hi, g, 15, 20);
      H.push_back(p), H.push_back(q);
    }
    ev(H);
    S.insert(S.end(), H.begin(), H.end());
    clasifica(S);
    std::vector<int> o(S.size());
    std::iota(o.begin(), o.end(), 0);
    std::stable_sort(o.begin(), o.end(), [&](int a, int b) { return rango[a] != rango[b] ? rango[a] < rango[b] : hueco[a] > hueco[b]; });
    std::vector<Solucion> N;
    for (int i = 0; i < NP; i++) N.push_back(S[o[i]]);
    S = N;
    clasifica(S);
  }
  std::vector<Solucion> R;
  for (int i = 0; i < NP; i++)
    if (!rango[i]) R.push_back(S[i]);
  std::sort(R.begin(), R.end(), [](auto& a, auto& b) { return a.f[0] > b.f[0]; });
  return R;
}

Morris morris(const Fun& f, int k, int R, const Contexto& ctx) {  // Morris (1991); μ* de Campolongo y otros (2007)
  Azar g(ctx.semilla);
  const int P = 4;
  const double D = P / (2.0 * (P - 1));
  std::vector<Vec> X;
  std::vector<std::vector<int>> O;
  for (int r = 0; r < R; r++) {
    Vec x(k);
    for (double& v : x) v = g.entero(P / 2) / (P - 1.0);
    std::vector<int> o(k);
    std::iota(o.begin(), o.end(), 0);
    for (int i = k - 1; i > 0; i--) std::swap(o[i], o[g.entero(i + 1)]);
    std::vector<double> s(k);
    for (int i = 0; i < k; i++) {
      s[i] = g.u() < .5 ? 1 : -1;
      if (s[i] < 0) x[i] += D;
    }
    X.push_back(x);
    for (int i : o) x[i] += s[i] * D, X.push_back(x);
    O.push_back(o);
  }
  Vec Y(X.size());
  std::atomic<int> h{0};
  const int lote = std::max(1, (int)X.size() / 40);
  for (int a = 0; a < (int)X.size(); a += lote) {
    ctx.informa((double)a / X.size());
    en_paralelo(std::min(lote, (int)X.size() - a), [&](int u, int v) {
      for (int i = u; i < v; i++) Y[a + i] = f(X[a + i]);
    }, 1);
  }
  std::vector<Vec> E(k);
  for (int r = 0; r < R; r++)
    for (int j = 0; j < k; j++) {
      const int i = O[r][j], a = r * (k + 1) + j;
      E[i].push_back((Y[a + 1] - Y[a]) / (X[a + 1][i] - X[a][i]));
    }
  Morris m;
  for (auto& e : E) {
    double s = 0;
    for (double v : e) s += std::fabs(v) / R;
    m.mu.push_back(media(e)), m.mu_abs.push_back(s), m.sigma.push_back(desviacion(e));
  }
  return m;
}

Sobol sobol(const Fun& f, int k, int n, const Contexto& ctx) {  // Saltelli y otros (2010); Jansen (1999) para el total
  Azar g(ctx.semilla);
  auto Q = hipercubo(n, 2 * k, g);
  std::vector<Vec> Y(k + 2, Vec(n));
  for (int m = 0; m < k + 2; m++) {
    ctx.informa((double)m / (k + 2));
    en_paralelo(n, [&](int a, int b) {
      Vec x(k);
      for (int i = a; i < b; i++) {
        for (int j = 0; j < k; j++) x[j] = Q[i][m == 1 || m - 2 == j ? j + k : j];
        Y[m][i] = f(x);
      }
    });
  }
  Sobol r;
  auto idx = [&](const std::vector<int>& I, Vec& s1, Vec& st) {
    double mu = 0, v = 0;
    for (int i : I) mu += (Y[0][i] + Y[1][i]) / (2.0 * I.size());
    for (int i : I) v += (std::pow(Y[0][i] - mu, 2) + std::pow(Y[1][i] - mu, 2)) / (2.0 * I.size());
    s1.assign(k, 0), st.assign(k, 0);
    for (int j = 0; j < k; j++) {
      for (int i : I) s1[j] += (Y[1][i] - mu) * (Y[j + 2][i] - Y[0][i]) / I.size(), st[j] += std::pow(Y[0][i] - Y[j + 2][i], 2) / (2.0 * I.size());
      s1[j] = v > 0 ? s1[j] / v : 0, st[j] = v > 0 ? st[j] / v : 0;
    }
    return std::pair<double, double>{mu, v};
  };
  std::vector<int> I(n);
  std::iota(I.begin(), I.end(), 0);
  std::tie(r.media, r.varianza) = idx(I, r.s1, r.st);
  std::vector<Vec> b1(k), bt(k);
  for (int b = 0; b < 200; b++) {
    for (int& i : I) i = g.entero(n);
    Vec a, c;
    idx(I, a, c);
    for (int j = 0; j < k; j++) b1[j].push_back(a[j]), bt[j].push_back(c[j]);
  }
  for (int j = 0; j < k; j++) r.s1_err.push_back(1.96 * desviacion(b1[j])), r.st_err.push_back(1.96 * desviacion(bt[j]));
  return r;
}
}  // namespace ys
