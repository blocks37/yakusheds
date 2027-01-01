"""Los errores hallados en el programa anterior, convertidos en pruebas de YakuSheds. No llama al motor.

Cada caso lleva el número del registro de incidentes (INC). Guarda pruebas/casos/v5_errores.json.

    python pruebas/referencia/errores_heredados.py
"""
import json
import math
import pathlib

import numpy as np
from scipy import stats

from nuevos import CASOS, caso, crecidas, lista

g = np.random.default_rng(2027)


def rio(anios, semilla):
    """Caudal diario inventado, con temporada alta de varios meses: pasa semanas sobre el umbral, como los ríos de la sierra."""
    r = np.random.default_rng(semilla)
    n = int(anios * 365.25)
    d = np.arange(n)
    base = 60 + 190 * np.clip(np.sin(2 * np.pi * (d - 20) / 365.25), 0, None)**1.5
    q = np.zeros(n)
    for i in range(1, n):
        q[i] = .86 * q[i - 1] + (r.gamma(.6, 70) if r.random() < (.35 if base[i] > 80 else .03) else 0)
    return np.round(base + q, 1)


# INC-01: dos crecidas independientes no se unen, y una sola no se cuenta varias veces
for sem, u, sep, caida in ((1, 300, 7, .75), (2, 340, 7, .75), (3, 320, 5, .6), (4, 300, 10, .75)):
    x = rio(24, sem)
    p = crecidas(list(x), u, sep, caida)
    e = np.array([v for _, v in p]) - u
    lam = len(p) / (len(x) / 365.25)
    m = e.mean()
    b1 = np.sort(e) @ np.arange(len(e)) / (len(e) * (len(e) - 1))
    l2 = 2 * b1 - m
    k = m / l2 - 2
    a = (1 + k) * m
    D = stats.genpareto(-k, u, a)
    caso("est.pot", {"inicio": 20000901, "serie": lista(x), "umbral": u, "separacion": sep, "caida": 100 * caida, "ajuste": "momentos_l", "periodos": [2, 20, 100], "remuestreos": 0},
         {"picos": len(p), "tasa": lam, "alfa": a, "k": k} | {f"T{T}": D.ppf(1 - 1 / (lam * T)) for T in (2, 20, 100)}, nota="INC-01")

# INC-05: la autocorrelación respeta los años que faltan
def factor(t, rho):
    t = np.asarray(t, float)
    R = rho**np.abs(t[:, None] - t[None, :])
    i, j = np.triu_indices(len(t), 1)
    num = R[np.ix_(j, j)] - R[np.ix_(i, j)] - R[np.ix_(j, i)] + R[np.ix_(i, i)]
    w = np.sqrt(2 - 2 * R[i, j])
    n = len(t)
    return 2 / math.pi * np.arcsin(np.clip(num / np.outer(w, w), -1, 1)).sum() / (n * (n - 1) * (2 * n + 5) / 18)


for n, rho, quita in ((40, .45, 0), (45, .5, 9), (60, .6, 14), (34, .0, 4)):
    z = np.zeros(n)
    for i in range(n):
        z[i] = (rho * z[i - 1] if i else 0) + g.normal()
    t = np.arange(1980, 1980 + n)
    q = np.ones(n, bool)
    q[g.choice(np.arange(1, n - 1), quita, replace=False)] = False
    t, x = t[q], np.round(50 + 8 * z + .15 * np.arange(n), 3)[q]
    m = len(t)
    S = np.sign(x[None, :] - x[:, None])[np.triu_indices(m, 1)].sum()
    V = m * (m - 1) * (2 * m + 5) / 18
    d = x - x.mean()
    s = np.diff(t) == 1
    r1 = (d[1:] * d[:-1])[s].mean() / (d @ d / m)
    i, j = np.triu_indices(m, 1)
    e = x - np.median((x[j] - x[i]) / (t[j] - t[i])) * t
    e = e - e.mean()
    r1d = (e[1:] * e[:-1])[s].mean() / (e @ e / m)
    ro = max(0, (r1d + 2 / m) / (1 - 4 / m))
    f = factor(t, ro) if ro > 0 else 1
    Z = (S - np.sign(S)) / math.sqrt(V)
    caso("est.tendencia", {"serie": [[int(a), float(b)] for a, b in zip(t, x)], "significancia": 5},
         {"s": S, "z": Z, "r1": r1, "r1d": r1d, "rho": ro, "factor": f, "z_ar1": Z / math.sqrt(f), "p_ar1": 2 * stats.norm.sf(abs(Z) / math.sqrt(f))}, nota="INC-05")
    if ro > 0:  # otra vía: simular series sin tendencia con esa autocorrelación y medir la varianza de S
        C = ro**np.abs(t[:, None] - t[None, :]).astype(float)
        y = (np.linalg.cholesky(C) @ g.standard_normal((m, 40000))).T
        i, j = np.triu_indices(m, 1)
        v = np.sign(y[:, j] - y[:, i]).sum(1).var() / V
        assert abs(v / f - 1) < .03, (v, f)

(pathlib.Path(__file__).resolve().parent.parent / "casos" / "v5_errores.json").write_text(json.dumps(CASOS, ensure_ascii=False, separators=(",", ":")) + "\n", encoding="utf-8")
print(len(CASOS), "casos")
