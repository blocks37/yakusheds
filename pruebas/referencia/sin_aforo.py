"""Segunda implementación de los métodos para cuencas sin aforos (0.4). No llama al motor.

GR2M y GR4J salen de la biblioteca hydrogr; Témez y Lutz Scholz se vuelven a programar desde sus ecuaciones.
Guarda pruebas/casos/v4_sin_aforo.json.

    python pruebas/referencia/sin_aforo.py
"""
import json
import math
import pathlib

import numpy as np
import pandas as pd
from hydrogr import ModelGr2m, ModelGr4j

AQUI = pathlib.Path(__file__).resolve().parent.parent / "casos"
g = np.random.default_rng(404)
D = [31, 28.25, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31]
med = lambda v: {"v": v, "origen": "medido"}
CASOS = []


def caso(metodo, datos, espera, tol=1e-6, nota="", tol_abs=None):
    c = dict(metodo=metodo, datos=datos, espera={k: float(v) for k, v in espera.items()}, tol=tol, nota=nota)
    if tol_abs:
        c["tol_abs"] = {k: tol_abs for k in espera}
    CASOS.append(c)


def lluvia_mes(n, m0):
    pm = np.array([118, 124, 112, 52, 14, 5, 4, 9, 28, 55, 62, 96]) * g.uniform(.5, 1.8)
    em = np.array([98, 88, 96, 92, 88, 80, 84, 92, 98, 106, 104, 100]) * g.uniform(.8, 1.3)
    k = (np.arange(n) + m0 - 1) % 12
    return np.round(pm[k] * np.exp(.3 * g.normal(size=n)), 1), np.round(em[k], 1)


def resumen(q, p, area, m0, w):
    d = np.array([D[(m0 - 1 + i) % 12] for i in range(len(q))])
    k = area / 86.4 / d
    return {"medio": (q * k * d)[w:].sum() / d[w:].sum(), "coef": q[w:].sum() / p[w:].sum()}


# ---------- GR2M, con hydrogr. Arranca con el almacén de tránsito casi vacío; con 72 meses de calentamiento ya no importa
for _ in range(6):
    n, m0, w = int(g.integers(120, 260)), int(g.integers(1, 13)), 72
    p, e = lluvia_mes(n, m0)
    x1, x2, area = round(float(g.uniform(150, 1200)), 1), round(float(g.uniform(.5, 1.2)), 3), round(float(g.uniform(50, 3000)), 1)
    f = pd.date_range("1990-01-01", periods=n, freq="MS")
    df = pd.DataFrame({"precipitation": p, "evapotranspiration": e}, index=f)
    q = ModelGr2m({"X1": x1, "X2": x2}).run(df)["flow"].to_numpy()
    caso("mod.gr2m", {"meses": [[float(a), float(b), None] for a, b in zip(p, e)], "area": area, "X1": med(x1), "X2": med(x2), "mes_inicial": m0, "calentamiento": w}, resumen(q, p, area, m0, w), 1e-6, "hydrogr")


# ---------- Témez, desde las ecuaciones
def temez(p, e, hm, c, im, a, m0):
    h, vol, qs = hm / 2, 0.0, []
    for i, (pi, ei) in enumerate(zip(p, e)):
        t = D[(m0 - 1 + i) % 12]
        deficit = hm - h
        umbral = c * deficit
        exced = (pi - umbral) ** 2 / (pi + deficit + ei - 2 * umbral) if pi > umbral else 0.0
        h = max(0.0, h + pi - exced - ei)
        inf = im * exced / (exced + im) if exced > 0 else 0.0
        # Acuífero: descarga α·V. La recarga entra a mitad del mes
        nuevo = vol * math.exp(-a * t) + inf * math.exp(-a * t / 2)
        qs.append(exced - inf + vol + inf - nuevo)
        vol = nuevo
    return np.array(qs)


for _ in range(6):
    n, m0, w = int(g.integers(60, 200)), int(g.integers(1, 13)), 12
    p, e = lluvia_mes(n, m0)
    hm, c, im, a = (round(float(v), 4) for v in (g.uniform(60, 400), g.uniform(.1, .9), g.uniform(30, 300), g.uniform(.002, .05)))
    area = round(float(g.uniform(50, 3000)), 1)
    caso("mod.temez", {"meses": [[float(x), float(y), None] for x, y in zip(p, e)], "area": area, "Hmax": med(hm), "C": med(c), "Imax": med(im), "alfa": med(a), "mes_inicial": m0, "calentamiento": w}, resumen(temez(p, e, hm, c, im, a, m0), p, area, m0, w), 1e-6, "ecuaciones de Témez (1977)")


# ---------- Lutz Scholz
POL = {1: [-.018, -.0185, .001105, -1204e-8, 144e-9, -285e-12], 2: [-.0213, .1358, -.002296, 4349e-8, -89e-9, -879e-13], 3: [-.028, .2756, -.004103, 5534e-8, 124e-9, -142e-11]}
LIM = {1: (177.8, 120.6), 2: (152.4, 86.4), 3: (127.0, 59.7)}
GUARDA = {"cusco": [0, 5, 35, 40, 20, 0], "huancavelica": [10, 0, 35, 30, 20, 5], "junin": [10, 0, 25, 30, 30, 5], "cajamarca": [25, -5, 0, 20, 25, 35]}
AGOTA = {"muy_rapido": .034, "rapido": .030, "medio": .026, "lento": .023}


def efectiva(c, p):
    lim, resta = LIM[c]
    return p - resta if p > lim else min(max(np.polynomial.polynomial.polyval(p, POL[c]), 0), p)


for i in range(10):
    p, e = lluvia_mes(12, 1)
    area, R = round(float(g.uniform(50, 3000)), 1), float(g.integers(10, 130))
    region, ag = list(GUARDA)[i % 4], list(AGOTA)[i % 4]
    P, E = p.sum(), e.sum()
    turc, mision, deficit = 1 - 1 / math.sqrt(1 + (P / E) ** 2), 3.16e12 * P ** -.571 * E ** -3.686, 1 - (-1380 + .872 * P + 1.032 * E) / P
    modo = ["turc", "mision", "propio"][i % 3]
    C = {"turc": turc, "mision": mision, "propio": .38}[modo]
    if not 0 < C < 1:
        modo, C = "propio", .38
    tot = {c: sum(efectiva(c, x) for x in p) for c in (1, 2, 3)}
    meta = C * P
    if meta <= tot[1]:
        pesos = {1: meta / tot[1]}
    elif meta <= tot[2]:
        b = (meta - tot[1]) / (tot[2] - tot[1]); pesos = {1: 1 - b, 2: b}
    elif meta <= tot[3]:
        b = (meta - tot[2]) / (tot[3] - tot[2]); pesos = {2: 1 - b, 3: b}
    else:
        pesos = {3: meta / tot[3]}
    pe = np.array([min(x, sum(v * efectiva(c, x) for c, v in pesos.items())) for x in p])
    a = -.00252 * math.log(area) + AGOTA[ag]
    dias = np.cumsum([D[m] for m in range(3, 9)])
    bi = np.exp(-a * dias)
    guarda = np.zeros(12)
    for k, v in enumerate(GUARDA[region]):
        guarda[(9 + k) % 12] = min(v / 100 * R, pe[(9 + k) % 12])
    total = max(0, guarda.sum())
    sale = np.zeros(12); sale[3:9] = total * bi / bi.sum()
    cm = np.maximum(0, pe + sale - guarda)
    X = np.column_stack([np.ones(12), np.roll(cm, 1), pe])
    B, *_ = np.linalg.lstsq(X, cm, rcond=None)
    r2 = 1 - ((cm - X @ B) ** 2).sum() / ((cm - cm.mean()) ** 2).sum()
    m0 = int(g.integers(1, 13))
    serie, _ = lluvia_mes(60, m0)
    q, qs = cm[(m0 - 2) % 12], []
    for x in serie:
        q = max(0, B[0] + B[1] * q + B[2] * min(x, sum(v * efectiva(c, x) for c, v in pesos.items())))
        qs.append(q)
    ds = np.array([D[(m0 - 1 + k) % 12] for k in range(60)])
    datos = {"anio": [[float(x), float(y)] for x, y in zip(p, e)], "area": area, "coeficiente": modo, "agotamiento": ag, "retencion": R, "region": region, "lluvia": [float(x) for x in serie], "mes_inicial": m0, "azar": "no"}
    if modo == "propio":
        datos["C"] = C
    caso("mod.lutz_scholz", datos, {"C": C, "C_turc": turc, "C_mision": mision, "C_deficit": deficit, "medio": cm.sum() * area / 86.4 / 365.25, "guarda": total, "a_usado": a, "B1": B[0], "B2": B[1], "B3": B[2], "r2": r2, "medio_ext": (np.array(qs) * area / 86.4).sum() / ds.sum()}, 1e-6, "programado aparte")


# ---------- Caudal sin aforo, con cuencas vecinas: GR4J de hydrogr y cuantiles con pesos
def cuantil(v, w, p):
    o = np.argsort(v); c = np.cumsum(np.array(w)[o]) / np.sum(w)
    return np.array(v)[o][np.searchsorted(c, p - 1e-12)]


for _ in range(4):
    n, sp, area = 1826, 730, round(float(g.uniform(100, 2000)), 1)
    t = np.arange(n)
    m = np.maximum(0, np.cos(2 * np.pi * (t - 45) / 365.25))
    p = np.where(g.uniform(size=n) < .08 + .6 * m, np.round(-(1.5 + 7 * m) * np.log(g.uniform(size=n)), 1), 0)
    e = np.round(3 + .4 * np.sin(2 * np.pi * (t - 260) / 365.25), 2)
    V = [[round(float(x), 2) for x in (g.uniform(100, 900), g.uniform(-2, 1), g.uniform(30, 250), g.uniform(1.1, 2.8), g.uniform(.3, 1))] for _ in range(5)]
    # Se repiten los dos primeros años antes de empezar
    df = pd.DataFrame({"precipitation": np.r_[p[:sp], p], "evapotranspiration": np.r_[e[:sp], e]}, index=pd.date_range("1999-01-01", periods=n + sp))
    qs = []
    for v in V:
        x = dict(zip(("X1", "X2", "X3", "X4"), v))
        qs.append(ModelGr4j(x).run(df)["flow"].to_numpy()[sp:].mean() * area / 86.4)
    pesos = [v[4] for v in V]
    P, E = p.sum() / n * 365.25, e.sum() / n * 365.25
    caso("mod.sin_aforo", {"series": [[float(a), float(b)] for a, b in zip(p, e)], "inicio": 20010101, "area": area, "saber": "vecinas", "vecinas": V, "ganancia": 10, "muestras": 2000, "calentamiento": sp},
         {"medio_lo": cuantil(qs, pesos, .1), "medio_hi": cuantil(qs, pesos, .9), "aridez": E / P, "q_turc": (P - P / math.sqrt(1 + (P / E) ** 2)) / 365.25 * area / 86.4, "q_fu": (P - P * (1 + E / P - (1 + (E / P) ** 2.6) ** (1 / 2.6))) / 365.25 * area / 86.4}, 1e-6, "hydrogr")

(AQUI / "v4_sin_aforo.json").write_text(json.dumps(CASOS, ensure_ascii=False, separators=(",", ":")) + "\n", encoding="utf-8")
print(len(CASOS), "casos")
