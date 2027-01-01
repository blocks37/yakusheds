"""Segunda implementación de los métodos de YakuSheds, en Python con SciPy.

No llama al motor: vuelve a programar cada método desde su fuente y guarda datos y resultados
esperados en pruebas/casos/*.json. Las pruebas en C++ y en Python comparan el motor con esos casos.

    python pruebas/referencia/genera.py
"""
import calendar
import json
import math
import pathlib
import random

import numpy as np
from scipy import integrate, optimize, special, stats

AQUI = pathlib.Path(__file__).resolve().parent.parent / "casos"
CASOS = []
rng = random.Random(2026)
g = np.random.default_rng(2026)
U = rng.uniform


def caso(metodo, datos, espera, tol=1e-6, nota=""):
    CASOS.append(dict(metodo=metodo, datos=datos, espera={k: float(v) for k, v in espera.items() if math.isfinite(v)}, tol=tol, nota=nota))


def med(v):
    return {"v": v, "origen": "medido"}


def lmom(x):
    x = np.sort(np.asarray(x, float))
    n = len(x)
    b = [sum(math.comb(i, r) * x[i] for i in range(n)) / n / math.comb(n - 1, r) for r in range(4)]
    return b[0], 2 * b[1] - b[0], 6 * b[2] - 6 * b[1] + b[0], 20 * b[3] - 30 * b[2] + 12 * b[1] - b[0]


# ------------------------------------------------------------------ Estadística
def estadistica():
    for _ in range(6):
        x = [round(U(5, 300), 2) for _ in range(rng.randint(12, 45))]
        l, n, s = lmom(x), len(x), np.std(x, ddof=1)
        caso("est.descriptiva", {"serie": x}, {
            "media": np.mean(x), "desviacion": s, "cv": s / np.mean(x), "asimetria": stats.skew(x, bias=False),
            "curtosis": n**3 * np.mean((x - np.mean(x))**4) / ((n - 1) * (n - 2) * (n - 3) * s**4),
            "mediana": np.median(x), "q1": np.percentile(x, 25), "q3": np.percentile(x, 75),
            "l1": l[0], "l2": l[1], "t3": l[2] / l[1], "t4": l[3] / l[1]})
    for k in range(6):
        s = [[1980 + i, round(U(5, 30) + .3 * i, k % 2)] for i in range(35) if not (k > 3 and i in (4, 5, 17))]
        t, x = np.array(s).T
        n = len(x)
        S = sum(np.sign(x[j] - x[i]) for i in range(n) for j in range(i + 1, n))
        _, c = np.unique(x, return_counts=True)
        V = (n * (n - 1) * (2 * n + 5) - sum(q * (q - 1) * (2 * q + 5) for q in c)) / 18
        Z = (S - np.sign(S)) / V**.5
        l = stats.linregress(t, x)
        caso("est.tendencia", {"serie": s, "significancia": 5}, {
            "s": S, "z": Z, "p": 2 * stats.norm.sf(abs(Z)), "pendiente": l.slope, "t": l.slope / l.stderr, "p_t": l.pvalue,
            "sen": np.median([(x[j] - x[i]) / (t[j] - t[i]) for i in range(n) for j in range(i + 1, n)])})
    for k in range(5):
        s = [[1980 + i, round(U(5, 30) + (6 if i > 14 else 0), 2)] for i in range(32)]
        x = np.array(s)[:, 1]
        n = len(x)
        d = {"serie": s, "corte": "dado", "anio": 1994}
        a, b = x[:14], x[14:]
        t, w = stats.ttest_ind(a, b), stats.ttest_ind(a, b, equal_var=False)
        K = max(abs(sum(np.sign(x[i] - x[j]) for i in range(q) for j in range(q, n))) for q in range(1, n))
        caso("est.cambio", d, {
            "t": t.statistic, "p_t": t.pvalue, "welch": w.statistic, "p_welch": w.pvalue, "f": a.var(ddof=1) / b.var(ddof=1),
            "f_inf": stats.f.ppf(.025, 13, 17), "f_sup": stats.f.ppf(.975, 13, 17), "pettitt_k": K,
            "pettitt_p": min(1, 2 * math.exp(-6 * K * K / (n**3 + n * n)))})
    for T, n in ((100, 50), (25, 10), (500, 100)):
        R = 100 * (1 - (1 - 1 / T)**n)
        caso("est.riesgo", {"buscar": "riesgo", "vida": n, "T": T}, {"riesgo": R})
        caso("est.riesgo", {"buscar": "periodo", "vida": n, "riesgo": R}, {"T": T})
    x = np.array([.4, .7, 1.1, 1.5, 2., 2.6])
    y = np.array([1.2, 3.9, 10.4, 20.3, 38.1, 66.9])
    for f, (tx, ty) in {"lineal": (x, y), "potencial": (np.log(x), np.log(y)), "exponencial": (x, np.log(y)), "logaritmica": (np.log(x), y)}.items():
        l = stats.linregress(tx, ty)
        caso("est.regresion", {"datos": np.c_[x, y].tolist(), "forma": f},
             {"a": math.exp(l.intercept) if f in ("potencial", "exponencial") else l.intercept, "b": l.slope, "r2_ajuste": l.rvalue**2})
    for _ in range(4):
        o = g.gamma(2, 8, 60)
        s = o * g.uniform(.7, 1.2, 60) + 1
        r = np.corrcoef(o, s)[0, 1]
        al, be = s.std() / o.std(), s.mean() / o.mean()
        ga = (s.std() / s.mean()) / (o.std() / o.mean())
        rm = math.sqrt(np.mean((o - s)**2))
        caso("est.desempeno", {"series": np.c_[o, s].tolist()}, {
            "nse": 1 - np.sum((o - s)**2) / np.sum((o - o.mean())**2), "kge": 1 - math.sqrt((r - 1)**2 + (al - 1)**2 + (be - 1)**2),
            "kge2012": 1 - math.sqrt((r - 1)**2 + (ga - 1)**2 + (be - 1)**2), "r2": r * r, "rmse": rm, "mae": np.mean(abs(o - s)),
            "pbias": 100 * (o.sum() - s.sum()) / o.sum(), "rsr": rm / o.std()})


def ajusta(f, m, x):
    """Parámetros de una distribución de SciPy congelada (o la función cuantil) para cada método."""
    x = np.asarray(x, float)
    S, mu = x.std(ddof=1), x.mean()
    L = lmom(x)
    if f in ("lognormal", "log_gumbel"):
        q = ajusta({"lognormal": "normal", "log_gumbel": "gumbel"}[f], m, np.log(x))
        return dict(ppf=lambda p: np.exp(q["ppf"](p)), cdf=lambda v: q["cdf"](np.log(v)), logpdf=lambda v: q["logpdf"](np.log(v)) - np.log(v))
    if f == "log_pearson3":
        q = ajusta("pearson3", m, np.log10(x))
        return dict(ppf=lambda p: 10**q["ppf"](p), cdf=lambda v: q["cdf"](np.log10(v)), logpdf=lambda v: q["logpdf"](np.log10(v)) - np.log(v * math.log(10)))
    if f == "normal":
        d = stats.norm(mu, {"momentos": S, "momentos_l": L[1] * math.sqrt(math.pi), "verosimilitud": x.std()}[m])
    elif f == "gumbel":
        if m == "verosimilitud":
            u, a = stats.gumbel_r.fit(x)
        else:
            a = S * math.sqrt(6) / math.pi if m == "momentos" else L[1] / math.log(2)
            u = mu - np.euler_gamma * a
        d = stats.gumbel_r(u, a)
    elif f == "gamma":
        if m == "momentos":
            k = (mu / S)**2
        elif m == "verosimilitud":
            k = stats.gamma.fit(x, floc=0)[0]
        else:
            k = optimize.brentq(lambda a: special.gamma(a + .5) / (math.sqrt(math.pi) * special.gamma(a + 1)) - L[1] / L[0], .05, 150, xtol=1e-13)
        d = stats.gamma(k, scale=mu / k)
    elif f == "pearson3":
        if m == "momentos":
            d = stats.pearson3(stats.skew(x, bias=False), mu, S)
        else:
            t3 = L[2] / L[1]
            a = optimize.brentq(lambda a: 6 * special.betainc(a, 2 * a, 1 / 3) - 3 - abs(t3), 1e-3, 1e6, xtol=1e-12)
            s = L[1] * math.sqrt(math.pi) * math.exp(.5 * math.log(a) + special.gammaln(a) - special.gammaln(a + .5))
            d = stats.pearson3(math.copysign(2 / math.sqrt(a), t3), L[0], s)
    elif f == "gev":
        G = special.gamma
        if m == "momentos":
            g3 = stats.skew(x, bias=False)

            def sk(c):
                a, b, e = G(1 + c), G(1 + 2 * c), G(1 + 3 * c)
                return math.copysign(1, c) * (-e + 3 * a * b - 2 * a**3) / (b - a * a)**1.5 - g3
            cc = np.r_[np.linspace(-.3325, -1e-5, 800), np.linspace(1e-5, 3, 900)]
            vv = np.array([sk(c) for c in cc])
            j = int(np.where(np.sign(vv[:-1]) != np.sign(vv[1:]))[0][0])
            k = optimize.brentq(sk, cc[j], cc[j + 1], xtol=1e-14)
            a = S * abs(k) / math.sqrt(G(1 + 2 * k) - G(1 + k)**2)
            u = mu - a * (1 - G(1 + k)) / k
        else:
            t3 = L[2] / L[1]
            k = optimize.brentq(lambda c: 2 * (1 - 3**-c) / (1 - 2**-c) - 3 - t3, -.9, 3.0001, xtol=1e-14)
            a = L[1] * k / ((1 - 2**-k) * G(1 + k))
            u = L[0] - a * (1 - G(1 + k)) / k
            if m == "verosimilitud":
                nl = lambda q: stats.genextreme.nnlf((q[0], q[1], abs(q[2])), x)
                o = optimize.minimize(nl, (k, u, a), method="Nelder-Mead", options=dict(xatol=1e-11, fatol=1e-13, maxiter=20000, maxfev=20000))
                o = optimize.minimize(nl, o.x, method="Nelder-Mead", options=dict(xatol=1e-11, fatol=1e-13, maxiter=20000, maxfev=20000))
                k, u, a = o.x
        d = stats.genextreme(k, u, a)
    return dict(ppf=d.ppf, cdf=d.cdf, logpdf=d.logpdf)


NPAR = dict(normal=2, lognormal=2, gumbel=2, log_gumbel=2, gamma=2, gev=3, pearson3=3, log_pearson3=3)


def frecuencia():
    for f in NPAR:
        for m in ("momentos_l", "momentos", "verosimilitud"):
            if m == "verosimilitud" and f in ("pearson3", "log_pearson3"):
                continue
            for i in range(4):
                x = np.round(stats.genextreme.rvs(-.08, 60, 18, size=35, random_state=g), 2)
                q = ajusta(f, m, x)
                xs, n = np.sort(x), len(x)
                F = q["cdf"](xs)
                k = np.arange(1, n + 1)
                ll = q["logpdf"](x).sum()
                e = {f"T{T}": q["ppf"](1 - 1 / T) for T in (2, 10, 100, 500)}
                e |= dict(ks=max(max(k / n - F), max(F - (k - 1) / n)), ad=-n - np.sum((2 * k - 1) * (np.log(F) + np.log(1 - F[::-1]))) / n,
                          aic=2 * NPAR[f] - 2 * ll, bic=NPAR[f] * math.log(n) - 2 * ll)
                caso("est.ajuste", {"serie": [[1980 + j, float(v)] for j, v in enumerate(x)], "distribucion": f, "ajuste": m, "periodos": [2, 10, 100, 500],
                                    "confianza": 90, "remuestreos": 0}, e, tol=2e-5 if (f, m) == ("gev", "verosimilitud") else 1e-6)


# ------------------------------------------------------------------ Meteorología
def Ra(lat, J):
    p, dr, de = math.radians(lat), 1 + .033 * math.cos(2 * math.pi * J / 365), .409 * math.sin(2 * math.pi * J / 365 - 1.39)
    ws = math.acos(max(-1, min(1, -math.tan(p) * math.tan(de))))
    return 24 * 60 / math.pi * .082 * dr * (ws * math.sin(p) * math.sin(de) + math.cos(p) * math.cos(de) * math.sin(ws)), 24 / math.pi * ws


e0 = lambda T: .6108 * math.exp(17.27 * T / (T + 237.3))


def penman(lat, J, z, tx, tn, ea, u2, Rs):
    ra, _ = Ra(lat, J)
    T, es = (tx + tn) / 2, (e0(tx) + e0(tn)) / 2
    gm = .665e-3 * 101.3 * ((293 - .0065 * z) / 293)**5.26
    D = 4098 * e0(T) / (T + 237.3)**2
    q = max(.33, min(Rs / ((.75 + 2e-5 * z) * ra), 1))
    Rn = .77 * Rs - 4.903e-9 * ((tx + 273.16)**4 + (tn + 273.16)**4) / 2 * (.34 - .14 * math.sqrt(ea)) * (1.35 * q - .35)
    return (.408 * D * Rn + gm * 900 / (T + 273) * u2 * (es - ea)) / (D + gm * (1 + .34 * u2)), Rn, 1.26 * D / (D + gm) * Rn / 2.45


def meteorologia():
    for k in range(18):
        lat, J, z, tx, tn, u, zu = round(U(-18, 45), 3), rng.randint(1, 365), round(U(0, 4500)), round(U(18, 34), 1), round(U(-2, 14), 1), round(U(.5, 6), 2), rng.choice([2, 10])
        ra, N = Ra(lat, J)
        d = dict(lat=lat, J=J, z=z, tmax=tx, tmin=tn, viento=u, z_viento=zu, humedad=["max_min", "media", "rocio"][k % 3], radiacion=["horas_sol", "medida", "temperatura"][(k // 3) % 3])
        if k % 3 == 0:
            d |= dict(hr_max=(a := round(U(70, 98))), hr_min=(b := round(U(20, 50))))
            ea = (e0(tn) * a + e0(tx) * b) / 200
        elif k % 3 == 1:
            d |= dict(hr_media=(a := round(U(35, 80))))
            ea = (e0(tx) + e0(tn)) / 2 * a / 100
        else:
            d |= dict(t_rocio=(a := round(U(-4, 8), 1)))
            ea = e0(a)
        if d["radiacion"] == "horas_sol":
            d["horas_sol"] = round(U(1, 9), 1)
            Rs = (.25 + .5 * d["horas_sol"] / N) * ra
        elif d["radiacion"] == "medida":
            Rs = d["rs"] = round(U(8, .7 * ra), 2)
        else:
            d["krs"] = .16
            Rs = min(.16 * math.sqrt(tx - tn) * ra, (.75 + 2e-5 * z) * ra)
        u2 = u if zu == 2 else u * 4.87 / math.log(67.8 * zu - 5.42)
        E, Rn, _ = penman(lat, J, z, tx, tn, ea, u2, Rs)
        caso("met.eto_diaria", d, {"eto": E, "rn": Rn, "ra": ra, "horas": N, "ea": ea, "u2": u2, "hargreaves": .0023 * ((tx + tn) / 2 + 17.8) * math.sqrt(tx - tn) * .408 * ra})
    dias = [calendar.monthrange(2023, m + 1)[1] for m in range(12)]
    for lat, z, base in ((-11.4, 3200, 9.5), (-13.5, 3900, 6.), (-5.2, 60, 25.5)):
        c = [[round(base + 6 + 1.5 * math.cos((m - 1) / 6 * math.pi), 1), round(base - 5 + 2.5 * math.cos((m - 1) / 6 * math.pi), 1), round(65 + 14 * math.cos((m - 1) / 6 * math.pi)), 1.9, round(6.5 - 2 * math.cos((m - 1) / 6 * math.pi), 1)] for m in range(12)]
        s = dict(pm=0, hs=0, pt=0, turc=0, th=0)
        t = [(a + b) / 2 for a, b, *_ in c]
        I = sum(max(v / 5, 0)**1.514 for v in t)
        a_ = 6.75e-7 * I**3 - 7.71e-5 * I**2 + .01792 * I + .49239
        for m, (tx, tn, hr, u, n) in enumerate(c):
            J = int(30.4 * (m + 1) - 15)
            ra, N = Ra(lat, J)
            Rs = (.25 + .5 * n / N) * ra
            E, _, P = penman(lat, J, z, tx, tn, hr / 100 * (e0(tx) + e0(tn)) / 2, u, Rs)
            s["pm"] += E * dias[m]
            s["pt"] += P * dias[m]
            s["hs"] += dias[m] * .0023 * (t[m] + 17.8) * math.sqrt(tx - tn) * .408 * ra
            s["turc"] += dias[m] * .013 * t[m] / (t[m] + 15) * (Rs * 23.8846 + 50) * (1 + (50 - hr) / 70 if hr < 50 else 1)
            s["th"] += (16 * (10 * t[m] / I)**a_ if t[m] < 26.5 else -415.85 + 32.24 * t[m] - .43 * t[m]**2) * N / 12 * dias[m] / 30
        caso("met.eto_mensual", dict(lat=lat, z=z, clima=c), s)
    import pandas as pd
    for ini, n, m0 in (("1981-01-01", 5000, 9), ("1999-10-15", 4200, 1)):
        x = np.round(np.where(g.random(n) < .4, g.exponential(6, n), 0), 1)
        x[g.random(n) < .03] = np.nan
        x[800:1000] = np.nan
        s = pd.Series(x, pd.date_range(ini, periods=n))
        y = s.index.year - (s.index.month < m0)
        dias = {k: (pd.Timestamp(k + 1, m0, 1) - pd.Timestamp(k, m0, 1)).days for k in set(y)}
        mx = s.groupby(y).max()[[k for k, c in s.groupby(y).count().items() if c / dias[k] >= .9]]
        L = [None if np.isnan(v) else float(v) for v in x]
        f = int(ini.replace("-", ""))
        caso("met.maximos", dict(inicio=f, serie=L, mes_inicio=m0, minimo=90), dict(anios=len(mx), media=mx.mean(), mayor=mx.max()))
        r = s.resample("MS")
        dm = r.mean().index.days_in_month
        q = (r.mean() * dm).where(r.count() / dm >= .9)
        a = q.groupby(q.index.year).agg(lambda v: v.sum() if v.count() == 12 else np.nan).dropna()
        caso("met.mensual", dict(inicio=f, serie=L, operacion="suma", minimo=90), dict(anual=a.mean(), anios=len(a)))
    v = [[80, 800], [144, 1200], [95, 1010]]
    caso("met.faltantes", dict(metodo="razon_normal", normal=950, vecinas=v), {"lluvia": 950 / 3 * sum(p / n for p, n in v)})
    v = [[10, 1], [20, 2], [13, 3.3]]
    caso("met.faltantes", dict(metodo="distancia_inversa", exponente=2, vecinas=v), {"lluvia": sum(p / q**2 for p, q in v) / sum(1 / q**2 for _, q in v)})
    s = [[2000 + i, round(U(500, 700) * (1.2 if i > 5 else 1)), round(U(600, 750))] for i in range(14)]
    a = np.array(s, float)
    m1, m2 = a[:6, 1].sum() / a[:6, 2].sum(), a[6:, 1].sum() / a[6:, 2].sum()
    caso("met.doble_masa", dict(anual=s, quiebre=2005), dict(m1=m1, m2=m2, factor=m2 / m1))
    i = [[80, 100, 50], [100, 120, 37], [120, 150, 9]]
    caso("met.lluvia_media", dict(metodo="isoyetas", isoyetas=i), {"lluvia": sum((a + b) / 2 * c for a, b, c in i) / 96})
    from shapely.geometry import MultiPoint, Point, Polygon
    from shapely.ops import voronoi_diagram
    for k in range(6):
        xy = [[0, 0], [11000, 0], [11000, 6000], [5000, 10000], [0, 8000]] if k < 4 else [[0, 0], [9000, 0], [9000, 9000], [6000, 9000], [6000, 3000], [3000, 3000], [3000, 9000], [0, 9000]]
        e = [[round(U(0, 11000)), round(U(0, 10000)), round(U(50, 200), 1)] for _ in range(6)]
        p = Polygon(xy)
        pts = [Point(a, b) for a, b, _ in e]
        V = voronoi_diagram(MultiPoint(pts), envelope=p.buffer(50000))
        s = sum(P * next(z for z in V.geoms if z.contains(q)).intersection(p).area for q, (_, _, P) in zip(pts, e))
        caso("met.thiessen", dict(contorno=xy, estaciones=e), {"lluvia": s / p.area, "area": p.area / 1e6})
    d = [[T, D, round(230 * T**.2 / (D + 7)**.66 * U(.96, 1.04), 2)] for T in (2, 10, 50) for D in (10, 20, 30, 60, 120, 180)]
    a = np.array(d)

    def aj(b):
        X = np.c_[np.ones(len(a)), np.log(a[:, 0]), -np.log(a[:, 1] + b)]
        c = np.linalg.lstsq(X, np.log(a[:, 2]), rcond=None)[0]
        return ((X @ c - np.log(a[:, 2]))**2).sum(), c
    c = aj(0)[1]
    caso("met.idf_ajuste", dict(datos=d, ecuacion="potencial"), dict(K=math.exp(c[0]), m=c[1], n=c[2]))
    o = optimize.minimize_scalar(lambda b: aj(b)[0], bounds=(0, 60), method="bounded", options=dict(xatol=1e-10))
    c = aj(o.x)[1]
    caso("met.idf_ajuste", dict(datos=d, ecuacion="sherman"), dict(K=math.exp(c[0]), m=c[1], n=c[2], b=o.x), tol=1e-4)
    D = [10, 30, 60, 300, 1440]
    caso("met.idf", dict(origen_lluvia="dyck_peschke", p24=[[2, 20], [100, 42]], duraciones=D), {"i_max": 42 * (10 / 1440)**.25 * 6})
    caso("met.idf", dict(origen_lluvia="iila", a_iila=med(12), k_iila=med(.553), n_iila=med(.254), b_iila=.4, periodos=[100], duraciones=[60]), {"i_max": 12 * (1 + .553 * 2) * 1.4**(.254 - 1)})
    caso("met.idf", dict(origen_lluvia="iila", a_iila=med(12), k_iila=med(.553), n_iila=med(.254), b_iila=.4, periodos=[100], duraciones=[300]), {"i_max": 12 * (1 + .553 * 2) * 5**(.254 - 1)})
    caso("met.idf", dict(origen_lluvia="ecuacion", K=med(230), m=.2, b=5, n=.65, periodos=[50], duraciones=[45]), {"i_max": 230 * 50**.2 / 50**.65})
    for P, D, dt, n in ((60, 24, 30, .25), (42, 6, 15, .4)):
        N = int(D * 60 / dt)
        p = P * np.diff((np.arange(N + 1) / N)**n)
        caso("met.tormenta", dict(lluvia=P, forma="bloques", exponente=n, duracion=D, dt=dt), dict(total=P, mayor=p.max(), intensidad=p.max() * 60 / dt, hora=((N - 1) // 2 + 1) * dt / 60))
    P = [[120, 90], [135, 82], [128, 85], [45, 78], [12, 74], [3, 68], [2, 72], [8, 80], [25, 88], [48, 95], [60, 97], [95, 94]]
    for m in ("lineal", "exponencial"):
        R, r, E, X, F = 100., 60., 0, 0, 0
        for p, e in P:
            w = p - e
            if w >= 0:
                n = min(R, r + w)
                X += r + w - n
                q = e
            else:
                n = max(0, r + w) if m == "lineal" else r * math.exp(w / R)
                q = min(e, p + r - n)
            E += q
            F += e - q
            r = n
        caso("met.balance_suelo", dict(meses=P, capacidad=med(100), inicial=60, agotamiento=m), dict(etr=E, exceso=X, deficit=F, reserva=r))
    for k, ix in ((3, "spi"), (6, "spi"), (3, "spei"), (12, "spei")):
        n = 360
        b = np.array([55 * (1 + math.cos(2 * math.pi * (i % 12 - 1) / 12)) for i in range(n)])
        x = np.round(b * g.gamma(4, .25, n), 1) if ix == "spi" else np.round(b * g.gamma(4, .25, n) - 60, 1)
        m0 = 9
        a = np.array([np.nan if i < k - 1 else x[i - k + 1:i + 1].sum() for i in range(n)])
        z = np.full(n, np.nan)
        for m in range(12):
            I = [i for i in range(n) if (m0 - 1 + i) % 12 == m and np.isfinite(a[i])]
            w = a[I]
            if ix == "spi":
                p = w[w > 0]
                k_, _, s = stats.gamma.fit(p, floc=0)
                H = 1 - len(p) / len(w) + len(p) / len(w) * stats.gamma.cdf(w, k_, scale=s)
            else:
                l = lmom(w)
                q = -l[2] / l[1]
                al = l[1] * math.sin(q * math.pi) / (q * math.pi)
                xi = l[0] - al * (1 / q - math.pi / math.sin(q * math.pi))
                H = stats.genlogistic.cdf(0, 1) * 0 + 1 / (1 + (np.maximum(1 - q * (w - xi) / al, 1e-300))**(1 / q))
            z[I] = np.clip(stats.norm.ppf(H), -3.09, 3.09)
        ev, i = [], 0
        while i < n:
            if np.isfinite(z[i]) and z[i] < 0:
                j = i
                while j < n and z[j] < 0:
                    j += 1
                if z[i:j].min() <= -1:
                    ev.append((j - i, -z[i:j].sum()))
                i = j
            else:
                i += 1
        ok = np.isfinite(z)
        caso("met.sequia", dict(serie=x.tolist(), mes_inicial=m0, indice=ix, distribucion="propia", escala=k, umbral=1), dict(eventos=len(ev), duracion_max=max(e[0] for e in ev), severidad_max=max(e[1] for e in ev), ultimo=z[-1], meses_secos=100 * (z[ok] <= -1).mean()), tol=1e-5)


# ------------------------------------------------------------------ Hidrología
def lamina(P, cn, l=.2):
    S = 25400 / cn - 254
    return (P - l * S)**2 / (P - l * S + S) if P > l * S else 0.


HU = [0, .03, .1, .19, .31, .47, .66, .82, .93, .99, 1, .99, .93, .86, .78, .68, .56, .46, .39, .33, .28, .207, .147, .107, .077, .055, .04, .029, .021, .015, .011, .005, 0]
TT = [i / 10 for i in range(21)] + [2.2, 2.4, 2.6, 2.8, 3, 3.2, 3.4, 3.6, 3.8, 4, 4.5, 5]


def hidrologia():
    for _ in range(5):
        A = U(1, 900)
        P = 2 * math.sqrt(math.pi * A) * U(1.15, 2.2)
        L = math.sqrt(A) * U(1.1, 2.5)
        r = np.sort(np.roots([1, -P / 2, A]).real)
        caso("hid.forma", dict(area=A, perimetro=P, largo=L), dict(kc=P / math.sqrt(4 * math.pi * A), rc=4 * math.pi * A / P**2, kf=A / L**2, re=math.sqrt(4 * A / math.pi) / L, rect_l=r[1], rect_b=r[0]))
        z, b = 1000., []
        for _ in range(7):
            w = z + U(50, 400)
            b.append([z, w, U(1, 40)])
            z = w
        B = np.array(b)
        a = B[:, 2]
        zm = ((B[:, 0] + B[:, 1]) / 2 @ a) / a.sum()
        caso("hid.hipsometria", dict(franjas=b), dict(media=zm, mediana=np.interp(a.sum() / 2, np.r_[0, np.cumsum(a)], np.r_[B[0, 0], B[:, 1]]), integral=(zm - B[0, 0]) / (B[-1, 1] - B[0, 0]), area=a.sum()))
        s, z, p = 0., 500., [[0., 500.]]
        for _ in range(8):
            s += U(200, 3000)
            z += U(5, 200)
            p.append([s, z])
        s, z = np.array(p).T
        L = s[-1]
        caso("hid.cauce", dict(perfil=p), dict(taylor=100 * (L / np.sum(np.diff(s) / np.sqrt(np.diff(z) / np.diff(s))))**2, simple=100 * (z[-1] - z[0]) / L, compensada=200 * np.trapezoid(z - z[0], s) / L**2, s1085=100 * (np.interp(.85 * L, s, z) - np.interp(.1 * L, s, z)) / (.75 * L)))
    r = np.array([[64, 40], [15, 22], [4, 11], [1, 8.]])
    caso("hid.red", dict(area=80, ordenes=r.tolist()), dict(dd=r[:, 1].sum() / 80, fc=84 / 80, ct=.8, rb=np.mean(r[:-1, 0] / r[1:, 0]), es=1000 * 80 / (4 * 81)))
    for _ in range(8):
        A, L, S, Hm, Y, cn, c = U(1, 600), U(1, 50), U(.005, .12), U(100, 1800), U(5, 60), U(55, 90), U(.1, .8)
        ft = 1 / .3048
        caso("hid.tc", dict(area=A, longitud=L, desnivel=1000 * L * S, altura_media=Hm, pendiente_cuenca=Y, nc=med(cn), c_faa=c), dict(
            kirpich=.0078 * (L * 1000 * ft)**.77 * S**-.385 / 60, temez=.3 * (L / S**.25)**.76, california=(11.9 * (L / 1.609344)**3 / (L * 1000 * S * ft))**.385,
            bransby=14.6 * L * A**-.1 * S**-.2 / 60, giandotti=(4 * math.sqrt(A) + 1.5 * L) / (.8 * math.sqrt(Hm)), scs=(L * 1000 * ft)**.8 * ((1000 / cn - 10) + 1)**.7 / (1900 * Y**.5) / .6,
            faa=1.8 * (1.1 - c) * (L * 1000 * ft)**.5 / (100 * S)**(1 / 3) / 60, pasini=.108 * (A * L)**(1 / 3) / S**.5, ventura=.1272 * (A / S)**.5, pilgrim=.76 * A**.38))
    H = dict(seca=lambda c: 4.2 * c / (10 - .058 * c), media=lambda c: c, humeda=lambda c: 23 * c / (10 + .13 * c))
    for k in range(9):
        P, cn, h, l = U(10, 150), U(50, 95), list(H)[k % 3], (.2, .05)[k % 2]
        caso("hid.numero_curva", dict(lluvia=P, cubierta="una", nc=med(cn), humedad=h, **{"lambda": l}), dict(q=lamina(P, H[h](cn), l)))
    z = [[12, 68], [30, 79], [8, 91]]
    caso("hid.numero_curva", dict(lluvia=60, cubierta="zonas", zonas=med(z), humedad="media", **{"lambda": .2}), dict(q=sum(a * lamina(60, c) for a, c in z) / 50))
    for f0, fc, k, p in ((45, 6, 2.5, [4, 9, 18, 11, 5, 2]), (80, 10, 4, [2, 2, 30, 0, 12, 25, 6]), (30, 12, 1, [3, 3, 3, 9, 9, 4])):
        # integración numérica fina del tiempo equivalente
        F, tp, n, dt = 0., 0., 60000, .5
        for P in p:
            i, h = P / dt, dt / n
            for _ in range(n):
                f = fc + (f0 - fc) * math.exp(-k * tp)
                if i >= f:
                    tm = tp + h / 2
                    F += (fc + (f0 - fc) * math.exp(-k * tm)) * h
                    tp += h
                else:
                    F += i * h
                    fm = fc + (f0 - fc) * math.exp(-k * (tp + i * h / f / 2))
                    tp += i * h / fm
        caso("hid.horton", dict(lluvias=p, dt=30, f0=med(f0), fc=med(fc), k=med(k)), dict(infiltra=F, escurre=sum(p) - F), tol=2e-5)
    for K, ps, dh, p in ((6.5, 166.8, .34, [4, 9, 18, 11, 5, 2]), (3.4, 88.9, .31, [4, 9, 18, 0, 11, 5, 2]), (10.9, 110.1, .247, [20, 25, 6, 2, 15])):
        B, F, dt = ps * dh, 0., .5
        for P in p:
            i = P / dt
            s = integrate.solve_ivp(lambda t, y: [min(i, K * (1 + B / max(y[0], 1e-12)))], (0, dt), [F], rtol=1e-11, atol=1e-12, max_step=dt / 4000)
            F = s.y[0, -1]
        caso("hid.green_ampt", dict(lluvias=p, dt=30, K=med(K), psi=med(ps), dtheta=med(dh)), dict(infiltra=F), tol=2e-5)
    caso("hid.infiltracion_simple", dict(ecuacion="philip", tiempo=1.7, sorptividad=med(25), A=med(4)), dict(F=25 * 1.7**.5 + 6.8, f=12.5 / 1.7**.5 + 4))
    caso("hid.infiltracion_simple", dict(ecuacion="kostiakov", tiempo=2.3, k_kost=med(28), a_kost=med(.55), f0_kost=3), dict(F=28 * 2.3**.55 + 6.9, f=.55 * 28 * 2.3**-.45 + 3))
    p = np.array([4, 9, 18, 11, 5, 2.])
    f = optimize.brentq(lambda q: np.maximum(p - q * .5, 0).sum() - 18, 0, 100, xtol=1e-13)
    caso("hid.indice_phi", dict(lluvias=p.tolist(), dt=30, escorrentia=18), dict(phi=f, escurre=18))
    caso("hid.racional", dict(zonas=med([[.3, .45], [.2, .7]]), intensidad=48), dict(q=(.3 * .45 + .2 * .7) * 1e6 * .048 / 3600))
    caso("hid.fuller", dict(caudal_dia=46.1, area=375.354), dict(q=46.1 * (1 + 2.66 * 375.354**-.3)))
    for _ in range(5):
        A, L, S, cn, P, k = U(2, 700), U(3, 45), U(1, 9), U(60, 92), U(40, 150), U(8, 12)
        t = .3 * (L / (S / 100)**.25)**.76
        Pd = P * (1 - math.log10(A) / 15)
        P0 = 5000 / cn - 50
        I = Pd / 24 * k**((28**.1 - t**.1) / (28**.1 - 1))
        C = (Pd / P0 - 1) * (Pd / P0 + 23) / (Pd / P0 + 11)**2 if Pd > P0 else 0
        caso("hid.temez", dict(area=A, longitud=L, pendiente=S, lluvia=P, nc=med(cn), torrencialidad=med(k)), dict(q=C * I * A * (1 + t**1.25 / (t**1.25 + 14)) / 3.6, c=C, i=I, tc=t))
    for A, tc, dt in ((375.354, 6.905, 30), (42, 3.1, 10), (5, .8, 5)):
        D = dt / 60
        Tp = D / 2 + .6 * tc
        u = np.interp(np.arange(1, int(5 * Tp / D) + 2) * D / Tp, TT, HU)
        u *= A / 3.6 / D / u.sum()
        caso("hid.hu_scs", dict(area=A, tc=med(tc), dt=dt), dict(qp=.208 * A / Tp, tp=Tp, u_max=u.max(), volumen=1))
        R = .7 * tc
        a = lambda x: 0. if x <= 0 else 1. if x >= 1 else 1.414213562 * x**1.5 if x <= .5 else 1 - 1.414213562 * (1 - x)**1.5
        n = int((tc + 14 * R) / D) + 2
        S = integrate.solve_ivp(lambda t, y: [(a(t / tc) - y[0]) / R], (0, n * D), [0.], rtol=1e-10, atol=1e-12, max_step=D / 8, t_eval=np.arange(n + 1) * D).y[0]
        caso("hid.hu_clark", dict(area=A, tc=med(tc), R=med(R), dt=dt), dict(u_max=np.diff(S).max() / D * A / 3.6), tol=2e-5)
        S = stats.gamma.cdf(np.arange(4000) * D, 3.2, scale=tc / 5)
        caso("hid.hu_nash", dict(area=A, n=med(3.2), k=med(tc / 5), dt=dt), dict(u_max=np.diff(S).max() / D * A / 3.6, t_iuh=2.2 * tc / 5, retardo=3.2 * tc / 5))
    pe, uh = np.array([5, 12, 8.]), np.array([.8, 2.1, 3, 1.9, 1, .4])
    q = np.convolve(pe, uh)
    caso("hid.convolucion", dict(exceso=pe.tolist(), hu=uh.tolist(), dt=60, base=2), dict(q=q.max() + 2, v=q.sum() * 3600, t=q.argmax() + 1))
    # crecida completa con un orden de operaciones distinto: la escorrentía por diferencias de la lámina acumulada
    for A, tc, cn, dt, D, n in ((375.354107, 6.905, 75, 30, 24, .25), (60, 2.2, 82, 10, 12, .35)):
        T = [2, 5, 10, 25, 50, 100, 200, 500]
        P = [16.856, 20.352, 22.667, 25.592, 27.762, 29.9161999397, 32.062, 34.893] if A > 100 else [30, 41, 48, 58, 66, 74, 83, 95]
        N, h, e = int(D * 60 / dt), dt / 60, {}
        pos, c = [], (N - 1) // 2
        for k in range(N):
            for q in ((c + k, c - k) if k else (c,)):
                if 0 <= q < N:
                    pos.append(q)
        Tp = h / 2 + .6 * tc
        u = np.interp(np.arange(1, int(5 * Tp / h) + 2) * h / Tp, TT, HU)
        u *= A / 3.6 / h / u.sum()
        for t_, p in zip(T, P):
            b = np.zeros(N)
            b[pos] = np.sort(np.diff(p * (np.arange(N + 1) / N)**n))[::-1]
            x = np.diff([lamina(v, cn) for v in np.r_[0, np.cumsum(b)]])
            q = np.convolve(x, u)
            e[f"Q{t_}"] = q.max()
        caso("hid.crecida", dict(area=A, lluvias=[list(v) for v in zip(T, P)], forma="bloques", exponente=n, duracion=D, dt=dt, nc=med(cn), tc=med(tc), reduccion="ninguna", base=0, **{"lambda": .2}), e | dict(volumen=x.sum() * A * 1000, hora=(q.argmax() + 1) * h, tp=Tp))
    I = [22, 23, 35, 71, 103, 111, 109, 100, 86, 71, 59, 47, 39, 32, 28, 24, 22]
    for K, X, dt in ((12, .2, 6), (12, .1, 6), (15, .3, 10)):
        O, S = [I[0]], K * I[0]
        for j in range(1, len(I)):  # continuidad y S = K[XI + (1 − X)O], sin usar C0, C1, C2
            o = (S + dt * (I[j] + I[j - 1]) / 2 - dt * O[-1] / 2 - K * X * I[j]) / (K * (1 - X) + dt / 2)
            S += dt * (I[j] + I[j - 1] - o - O[-1]) / 2
            O.append(o)
        caso("hid.muskingum", dict(entrada=I, dt=dt, K=med(K), X=med(X)), dict(q=max(O), retraso=(int(np.argmax(O)) - 5) * dt))
    c = np.array([[0, 0, 0], [.5, 25000, 3], [1, 52000, 8.5], [1.5, 82000, 15.6], [2, 115000, 24], [2.5, 151000, 33.5], [3, 190000, 44]])
    I = [0, 4, 12, 25, 34, 30, 22, 15, 9, 5, 2, 0, 0, 0]
    h, O = [0.], []
    for j in range(1, len(I)):
        f = lambda x: np.interp(x, c[:, 0], c[:, 1]) - np.interp(h[-1], c[:, 0], c[:, 1]) - 900 * (I[j] + I[j - 1] - np.interp(x, c[:, 0], c[:, 2]) - np.interp(h[-1], c[:, 0], c[:, 2]))
        h.append(0. if f(0) >= 0 else optimize.brentq(f, 0, 3, xtol=1e-13))
    caso("hid.embalse", dict(curva=c.tolist(), entrada=I, dt=.5, nivel_inicial=0), dict(q=np.interp(max(h), c[:, 0], c[:, 2]), nivel=max(h)))
    z, a = np.array([4210, 4212, 4214, 4216, 4218, 4220.]), np.array([0, 1.4, 3.9, 7.2, 11.8, 17.5]) * 1e4
    caso("hid.cota_volumen", dict(areas=np.c_[z, a / 1e4].tolist(), formula="trapecio", cota=4217), dict(volumen=np.trapezoid(a, z), v_cota=np.trapezoid(a[:4], z[:4]) + (a[3] + a[4]) / 2))
    v = np.r_[0, np.cumsum(2 / 3 * (a[1:] + a[:-1] + np.sqrt(a[1:] * a[:-1])))]
    caso("hid.cota_volumen", dict(areas=np.c_[z, a / 1e4].tolist(), formula="cono", cota=4217), dict(volumen=v[-1], v_cota=(v[3] + v[4]) / 2))
    q = np.round(g.lognormal(2, .5, 365), 3)
    s = np.sort(q)[::-1]
    caso("hid.duracion", dict(caudales=q.tolist(), persistencias=[50, 75, 95]), {f"Q{p}": np.interp(p / 100, np.arange(1, 366) / 366, s) for p in (50, 75, 95)} | dict(medio=q.mean()))
    r = np.array([[0, 8.2], [10, 6.9], [20, 5.7], [30, 4.8], [45, 3.7], [60, 2.8]])
    l = stats.linregress(r[:, 0], np.log(r[:, 1]))
    caso("hid.recesion", dict(recesion=r.tolist()), dict(alfa=-l.slope, q0=math.exp(l.intercept), volumen=86400 * math.exp(l.intercept) / -l.slope / 1e6))
    b = [.8 * q[0]]
    for v in q[1:]:
        b.append(min(v, (.2 * .98 * b[-1] + .02 * .8 * v) / (1 - .98 * .8)))
    caso("hid.caudal_base", dict(caudales=q.tolist(), a=med(.98), bfi=med(.8)), dict(bfi=sum(b) / q.sum(), base=np.mean(b)))
    for s in (6, 18, 45):
        t = math.atan(s / 100)
        be = math.sin(t) / .0896 / (3 * math.sin(t)**.8 + .56)
        LS = (60 / 22.13)**(be / (1 + be)) * (10.8 * math.sin(t) + .03 if s < 9 else 16.8 * math.sin(t) - .5)
        caso("hid.rusle", dict(R=med(1200), K=med(.035), longitud=60, pendiente=s, C=med(.15), P=1), dict(LS=LS, A=1200 * .035 * LS * .15))
    caso("hid.musle", dict(volumen=647906, caudal=15.43, K=med(.035), LS=4.2, C=med(.15), P=1), dict(Y=11.8 * (647906 * 15.43)**.56 * .035 / .1317 * 4.2 * .15))


# ------------------------------------------------------------------ Agua subterránea y modelos
def subterranea():
    caso("sub.darcy", dict(K=med(12), i=.008, area=4000, porosidad=.2), dict(q=12 * .008 * 4000 / 86.4, v_real=.48))
    caso("sub.thiem", dict(acuifero="confinado", caudal=25, espesor=30, r1=20, s1=2.4, r2=80, s2=1.1), dict(T=2160 * math.log(4) / (2 * math.pi * 1.3)))
    caso("sub.thiem", dict(acuifero="libre", caudal=25, espesor=30, r1=20, s1=2.4, r2=80, s2=1.1), dict(K=2160 * math.log(4) / (math.pi * (28.9**2 - 27.6**2))))
    W = lambda u: integrate.quad(lambda x: math.exp(-x) / x, u, u + 60, epsabs=1e-13, limit=400)[0]
    for T, S, r, t in ((500, 2e-4, 100, 24), (80, .05, 30, 5), (1200, 1e-3, 400, 200)):
        u = r * r * S / (4 * T * t / 24)
        caso("sub.theis", dict(caudal=25, T=med(T), S=med(S), r=r, tiempo=t), dict(u=u, W=W(u), s=2160 / (4 * math.pi * T) * W(u)))
    t = np.array([1, 2, 4, 8, 15, 30, 60, 120, 240, 480, 1000.])
    s = np.round(2160 / (4 * math.pi * 430) * special.exp1(60**2 * 3e-4 / (4 * 430 * t / 1440)) + g.normal(0, .006, 11), 3)
    o = optimize.least_squares(lambda p: 2160 / (4 * math.pi * math.exp(p[0])) * special.exp1(3600 * math.exp(p[1]) / (4 * math.exp(p[0]) * t / 1440)) - s, [math.log(300), math.log(1e-3)], xtol=1e-15, ftol=1e-15, gtol=1e-15)
    caso("sub.bombeo", dict(metodo="theis", caudal=25, r=60, lecturas=np.c_[t, s].tolist()), dict(T=math.exp(o.x[0]), S=math.exp(o.x[1])), tol=1e-5)
    k = t >= 30
    l = stats.linregress(np.log10(t[k] / 1440), s[k])
    T = math.log(10) * 2160 / (4 * math.pi * l.slope)
    caso("sub.bombeo", dict(metodo="cooper_jacob", caudal=25, r=60, lecturas=np.c_[t, s].tolist(), desde=30), dict(T=T, S=4 * math.exp(-np.euler_gamma) * T * 10**(-l.intercept / l.slope) / 3600, ds=l.slope))
    r = np.array([[1, 2.28], [2, 2.07], [5, 1.79], [10, 1.57], [20, 1.36], [60, 1.02], [120, .81], [300, .55], [600, .39], [1200, .25]])
    l = stats.linregress(np.log10((1440 + r[:, 0]) / r[:, 0]), r[:, 1])
    caso("sub.recuperacion", dict(caudal=25, bombeo=1440, lecturas=r.tolist()), dict(T=math.log(10) * 2160 / (4 * math.pi * l.slope), ds=l.slope))
    caso("sub.recarga", dict(subidas=[.35, .62, .18, .41], sy=med(.12)), dict(recarga=1560 * .12))


def gr4j(P, E, X1, X2, X3, X4):
    """GR4J con los hidrogramas unitarios por convolución, no por colas."""
    s1 = lambda t: np.clip(t / X4, 0, 1)**2.5
    s2 = lambda t: np.where(t <= X4, .5 * np.clip(t / X4, 0, 1)**2.5, 1 - .5 * np.clip(2 - t / X4, 0, 1)**2.5)
    S, pr = .3 * X1, np.zeros(len(P))
    for i, (p, e) in enumerate(zip(P, E)):
        t = math.tanh(abs(p - e) / X1)
        if p >= e:
            ps = X1 * (1 - (S / X1)**2) * t / (1 + S / X1 * t)
            S += ps
            pr[i] = p - e - ps
        else:
            S -= S * (2 - S / X1) * t / (1 + (1 - S / X1) * t)
        pc = S * (1 - (1 + (4 * S / (9 * X1))**4)**-.25)
        S -= pc
        pr[i] += pc
    n = len(P)
    q9 = np.convolve(.9 * pr, np.diff(s1(np.arange(0, 60.))))[:n]
    q1 = np.convolve(.1 * pr, np.diff(s2(np.arange(0, 60.))))[:n]
    R, Q = .5 * X3, np.zeros(n)
    for i in range(n):
        F = X2 * (R / X3)**3.5
        R = max(0, R + q9[i] + F)
        q = R * (1 - (1 + (R / X3)**4)**-.25)
        R -= q
        Q[i] = q + max(0, q1[i] + F)
    return Q


def modelos():
    n = 900
    E = np.round(2.6 + .9 * np.sin(2 * np.pi * (np.arange(n) - 80) / 365.25), 2)
    m = np.maximum(0, np.cos(2 * np.pi * (np.arange(n) - 45) / 365.25))
    P = np.round(np.where(g.random(n) < .08 + .6 * m, g.exponential(1.5 + 8 * m), 0), 1)
    for X in ((320, -.6, 70, 1.8), (120, 1.4, 40, .7), (900, -3, 160, 4.3)):
        q = gr4j(P, E, *X)
        o = np.round(gr4j(P, E, 300, -.5, 80, 2) * 60 / 86.4 * g.uniform(.85, 1.15, n), 4)
        k = slice(365, None)
        s = q[k] * 60 / 86.4
        r = np.corrcoef(o[k], s)[0, 1]
        caso("mod.gr4j", dict(series=np.c_[P, E, o].tolist(), area=60, X1=med(X[0]), X2=med(X[1]), X3=med(X[2]), X4=med(X[3]), calentamiento=365), dict(
            medio=s.mean(), nse=1 - ((s - o[k])**2).sum() / ((o[k] - o[k].mean())**2).sum(), kge=1 - math.sqrt((r - 1)**2 + (s.std() / o[k].std() - 1)**2 + (s.mean() / o[k].mean() - 1)**2), pbias=100 * (o[k].sum() - s.sum()) / o[k].sum()))


if __name__ == "__main__":
    for nombre, f in dict(estadistica=estadistica, frecuencia=frecuencia, meteorologia=meteorologia, hidrologia=hidrologia, subterranea=subterranea, modelos=modelos).items():
        CASOS.clear()
        f()
        (AQUI / f"{nombre}.json").write_text(json.dumps(CASOS, ensure_ascii=False), encoding="utf-8")
        print(f"{nombre:14s} {len(CASOS):4d} casos, {sum(len(c['espera']) for c in CASOS):5d} valores")
