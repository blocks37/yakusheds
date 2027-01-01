"""Segunda implementación de los métodos de la versión 0.2. No llama al motor.

Usa bibliotecas ajenas siempre que existen (SciPy, lmoments3, hydrogr, climate-indices, SALib, pyet) y, cuando no,
vuelve a programar el método desde su fuente. Guarda pruebas/casos/v2_*.json.

    python pruebas/referencia/nuevos.py
"""
import datetime as dt
import json
import math
import pathlib
import random

import numpy as np
from scipy import optimize, special, stats

AQUI = pathlib.Path(__file__).resolve().parent.parent / "casos"
CASOS = []
med = lambda v: {"v": v, "origen": "medido"}
rng = random.Random(77)
g = np.random.default_rng(77)
U = rng.uniform


ORIGEN = set("a fc s tc R n factor kf f_nieve f_hielo f_radiacion albedo rugosidad porosidad k nc infiltracion sedimento d50 d90 almacenamiento transmisividad k_lecho cl_lluvia cl_agua".split())  # datos que piden decir de dónde salen


def caso(metodo, datos, espera, tol=1e-6, nota="", tol_abs=None):
    if metodo.startswith(("hid.", "mod.", "sub.")) and metodo not in ("hid.reservorio", "hid.balance_cuenca"):
        datos = {k: med(v) if k in ORIGEN and not isinstance(v, (dict, list)) else v for k, v in datos.items()}
    e = {k: float(v) for k, v in espera.items() if v is not None and math.isfinite(v)}
    c = dict(metodo=metodo, datos=datos, espera=e, tol=tol, nota=nota)
    if tol_abs:
        c["tol_abs"] = {k: tol_abs for k in e} if not isinstance(tol_abs, dict) else tol_abs
    CASOS.append(c)


def guarda(n):
    (AQUI / f"v2_{n}.json").write_text(json.dumps(CASOS, ensure_ascii=False, separators=(",", ":")) + "\n", encoding="utf-8")
    print(n, len(CASOS), "casos")
    CASOS.clear()


med = lambda v: {"v": v, "origen": "medido"}
lista = lambda x: [None if v is None or (isinstance(v, float) and math.isnan(v)) else float(v) for v in x]


def crecidas(x, u, sep, caida):
    """Crecidas independientes, por otro camino que el motor: bloques de días sobre el umbral y fusión hasta que nada cambie.

    Hasta la 0.4.0 esta referencia tenía el mismo error que el motor: contaba un pico cada `sep` días aunque el río no hubiera
    bajado del umbral. Por eso la comparación salía bien. El caso del río, en errores_heredados.py, lo descubre."""
    dias = [i for i in range(len(x)) if x[i] is not None and np.isfinite(x[i]) and x[i] > u]
    bloques = []
    for i in dias:
        if bloques and i - bloques[-1][-1] - 1 < sep:
            bloques[-1].append(i)
        else:
            bloques.append([i])
    p = [max(b, key=lambda i: x[i]) for b in bloques]
    sigue = True
    while sigue:
        sigue = False
        for k in range(len(p) - 1):
            if np.nanmin(np.array(x[p[k]:p[k + 1] + 1], float)) >= caida * min(x[p[k]], x[p[k + 1]]):
                p[k:k + 2] = [max(p[k:k + 2], key=lambda i: x[i])]
                sigue = True
                break
    return [(i, x[i]) for i in p]


def extremos():
    import lmoments3 as lm
    from lmoments3 import distr
    # Distribuciones nuevas
    for f, npar, ld in (("weibull", 2, None), ("exponencial", 2, distr.exp), ("pareto", 3, distr.gpa), ("logistica", 3, distr.glo)):
        for m in ("momentos_l", "momentos", "verosimilitud"):
            if npar == 3 and m != "momentos_l":
                continue
            for _ in range(3):
                x = np.round(stats.genextreme.rvs(-.05, 60, 18, size=36, random_state=g), 2)
                l1, l2 = lm.lmom_ratios(list(x), 2)
                if f == "weibull":
                    if m == "momentos_l":
                        k = -math.log(2) / math.log(1 - l2 / l1)
                        D = stats.weibull_min(k, 0, l1 / math.gamma(1 + 1 / k))
                    elif m == "momentos":
                        cv = np.std(x, ddof=1) / x.mean()
                        k = optimize.brentq(lambda q: math.sqrt(math.gamma(1 + 2 / q) / math.gamma(1 + 1 / q)**2 - 1) - cv, .5, 60, xtol=1e-14)
                        D = stats.weibull_min(k, 0, x.mean() / math.gamma(1 + 1 / k))
                    else:
                        D = stats.weibull_min(*(lambda p: (p[0], 0, p[2]))(stats.weibull_min.fit(x, floc=0)))
                elif f == "exponencial":
                    if m == "momentos_l":
                        q = ld.lmom_fit(list(x))
                        D = ld(**q)
                    elif m == "momentos":
                        D = stats.expon(x.mean() - np.std(x, ddof=1), np.std(x, ddof=1))
                    else:
                        D = stats.expon(x.min(), x.mean() - x.min())
                else:
                    D = ld(**ld.lmom_fit(list(x)))
                xs, n, k = np.sort(x), len(x), np.arange(1, len(x) + 1)
                F = D.cdf(xs)
                nc = min(n // 5, max(npar + 2, math.ceil(1 + 3.322 * math.log10(n))))
                o, _ = np.histogram(np.clip(D.cdf(x), 0, 1 - 1e-12), bins=nc, range=(0, 1))
                c2 = ((o - n / nc)**2 / (n / nc)).sum()
                e = {f"T{T}": D.ppf(1 - 1 / T) for T in (2, 10, 100, 500)} | {"ks": max(max(k / n - F), max(F - (k - 1) / n)), "chi": c2, "p_chi": stats.chi2.sf(c2, nc - 1 - npar)}
                caso("est.ajuste", {"serie": [[1980 + j, float(v)] for j, v in enumerate(x)], "distribucion": f, "ajuste": m, "periodos": [2, 10, 100, 500], "confianza": 90, "remuestreos": 0},
                     e, tol=2e-4 if m == "verosimilitud" else 1e-6)
    # Series sobre umbral
    for m in ("momentos_l", "verosimilitud"):
        for u, sep in ((22, 5), (30, 7)):
            n = 7000
            x = np.round(np.where(g.random(n) < .3, g.gamma(.8, 14, n), 0), 1)
            P = crecidas(x, u, sep, .75)
            e = np.array([v for _, v in P]) - u
            lam = len(P) / (n / 365.25)
            if m == "momentos_l":
                l1, l2 = lm.lmom_ratios(list(e), 2)
                k = l1 / l2 - 2
                a = (1 + k) * l1
            else:
                r = optimize.minimize(lambda q: -stats.genpareto.logpdf(e, q[1], 0, math.exp(q[0])).sum(), [math.log(e.mean()), .05], method="Nelder-Mead", options=dict(xatol=1e-11, fatol=1e-13, maxiter=20000))
                a, k = math.exp(r.x[0]), -r.x[1]
            D = stats.genpareto(-k, u, a)
            caso("est.pot", {"inicio": 20000101, "serie": lista(x), "umbral": u, "separacion": sep, "caida": 75, "ajuste": m, "periodos": [2, 20, 100], "remuestreos": 0},
                 {"picos": len(P), "tasa": lam, "alfa": a, "k": k} | {f"T{T}": D.ppf(1 - 1 / (lam * T)) for T in (2, 20, 100)}, tol=1e-6 if m == "momentos_l" else 2e-5)
    # Regional
    for N, het in ((8, 0), (6, .12)):
        S = [np.round(stats.genextreme.rvs(-.1, 40 + 5 * i, (40 + 5 * i) * (.28 + het * (i % 2)), size=25 + 3 * i, random_state=g), 1) for i in range(N)]
        S = [np.abs(s) for s in S]
        L = np.array([lm.lmom_ratios(list(s), 4) for s in S])
        n = np.array([len(s) for s in S])
        R = np.c_[L[:, 1] / L[:, 0], L[:, 2:]]
        reg = (n[:, None] * R).sum(0) / n.sum()
        fam = {"gev": distr.gev, "glo": distr.glo, "gpa": distr.gpa}
        V = math.sqrt((n * (R[:, 0] - reg[0])**2).sum() / n.sum())
        K = distr.kap.lmom_fit(lmom_ratios=[1, reg[0], reg[1], reg[2]])
        sim = []
        for _ in range(3000):
            Q = np.array([(lambda q: [q[1] / q[0], q[2], q[3]])(lm.lmom_ratios(list(distr.kap.ppf(g.random(m), **K)), 4)) for m in n])
            r = (n[:, None] * Q).sum(0) / n.sum()
            sim.append((math.sqrt((n * (Q[:, 0] - r[0])**2).sum() / n.sum()), r[2] - reg[2]))
        sim = np.array(sim)
        for f, D in fam.items():
            q = D.lmom_fit(lmom_ratios=[1, reg[0], reg[1]])
            d = {"datos": [[i + 1, float(v)] for i, s in enumerate(S) for v in s], "distribucion": f, "periodos": [2, 10, 100], "simulaciones": 3000}
            caso("est.regional", d, {"t": reg[0], "t3": reg[1], "t4": reg[2]} | {f"q{T}": D.ppf(1 - 1 / T, **q) for T in (2, 10, 100)}, tol=1e-6)
            t4 = D(**q).lmom_ratios(4)[3] if hasattr(D(**q), "lmom_ratios") else None
            e = {"H1": (V - sim[:, 0].mean()) / sim[:, 0].std(ddof=1)}
            if t4 is not None:
                e["z"] = (t4 - reg[2] + sim[:, 1].mean()) / sim[:, 1].std(ddof=1)
            caso("est.regional", d, e, tol_abs=.15, nota="con simulación: coincide dentro del error de muestreo")
    # Cambia con el tiempo
    for f in ("gumbel", "gev"):
        t = np.arange(1970, 2020)
        x = np.round(35 + .3 * (t - 1970) + stats.genextreme.rvs(-.05, 0, 9, size=50, random_state=g), 1)
        z = (t - t.mean()) / 24.5
        for mod, k in (("fijo", 0), ("media", 1), ("ambas", 2)):
            def par(q, a):
                b = (a - t.mean()) / 24.5
                c = q[2] if f == "gev" else 0
                r = list(q[3 if f == "gev" else 2:]) + [0, 0]
                return q[0] + r[0] * b, np.exp(q[1] + (r[1] if k == 2 else 0) * b), c
            def nl(q):
                m, s, c = par(q, t)
                v = -stats.genextreme.logpdf(x, c, m, s).sum()
                return v if np.isfinite(v) else 1e9
            q = [40, 2.2] + ([.0] if f == "gev" else []) + ([5] if k else []) + ([0] if k == 2 else [])
            for _ in range(6):
                q = optimize.minimize(nl, q, method="Nelder-Mead", options=dict(xatol=1e-10, fatol=1e-12, maxiter=40000, maxfev=40000)).x
            m, s, c = par(q, 2025)
            caso("est.no_estacionario", {"serie": [[int(a), float(b)] for a, b in zip(t, x)], "distribucion": f, "modelo": mod, "anio": 2025, "periodos": [2, 50, 100]},
                 {"L_" + mod: -nl(q)} | {f"T{T}": stats.genextreme.ppf(1 - 1 / T, c, m, s) for T in (2, 50, 100)}, tol=1e-4)
    guarda("extremos")



def serie_mensual(n, lluvia=62, ceros=False):
    i = np.arange(n)
    e = np.cos(2 * np.pi * (i % 12 - 1) / 12)
    p = np.round(np.maximum(0, (lluvia + .92 * lluvia * e) * (1 + .3 * np.sin(i / 27) + .4 * g.normal(size=n))), 1)
    if ceros:
        p[g.uniform(size=n) < .12] = 0
    return p, np.round(95 + 14 * e + 4 * g.normal(size=n), 1)


def clima():
    import pandas as pd
    import pyet
    es = lambda t: .6108 * np.exp(17.27 * t / (t + 237.3))
    # Oudin, con pyet
    for k in range(4):
        lat = [-11.4, -3.5, 8, -16.2][k]
        ix = pd.date_range("2015-01-01", periods=800)
        T = pd.Series(np.round(9 + 6 * np.sin(np.arange(800) / 58) + 2.5 * g.normal(size=800), 1), ix)
        r = pyet.oudin(T, lat=math.radians(lat)) * (2.501 - .002361 * T) / 2.45  # pyet cambia el calor latente con la temperatura; aquí es 2.45
        caso("met.oudin", {"lat": lat, "inicio": 20150101, "tmed": T.tolist()}, {"media": r.mean()}, tol=2e-3, nota="pyet.oudin")
    # Blaney y Criddle
    dm = [31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31]
    for lat in (-11.4, 25, -16, 40):
        N = []
        for m in range(12):
            J = int(30.4 * (m + 1) - 15)
            de = .409 * math.sin(2 * math.pi * J / 365 - 1.39)
            N.append(24 / math.pi * math.acos(-math.tan(math.radians(lat)) * math.tan(de)))
        SN = sum(a * b for a, b in zip(N, dm))
        c, r, s = [], {}, 0
        for m in range(12):
            T, H, n, u = round(U(6, 26), 1), round(U(20, 80)), round(U(3, N[m] - .5), 1), round(U(.5, 5), 1)
            q = n / N[m]
            a = .0043 * H - q - 1.41
            b = .81917 - .0040922 * H + 1.0705 * q + .065649 * u - .0059684 * H * q - .0005967 * H * u
            e = max(0, a + b * (100 * N[m] / SN) * (.46 * T + 8.13))
            c.append([T, H, n, u])
            r[f"m{m + 1}"] = e
            s += e * dm[m]
        caso("met.blaney_criddle", {"lat": lat, "clima": c}, r | {"anual": s})
    # Horaria: FAO-56, ejemplo 19 (N'Diaye): 0.00 mm/h de 2 a 3 y 0.63 mm/h de 14 a 15
    nd = {"lat": 16 + 13 / 60, "lon": -(16.25), "huso": 0, "z": 8, "J": 274, "z_viento": 2, "referencia": "fao56", "nubes": .8}
    caso("met.eto_horaria", nd | {"horas": [[2.5, 28, 90, 1.9, 0], [14.5, 38, 52, 3.3, 2.450]]}, {"h1": 0, "h2": .63}, tol=8e-3, tol_abs={"h1": .005}, nota="FAO-56, ejemplo 19")
    for ref in ("baja", "alta", "fao56"):
        lat, lon, huso, z, J, zw = -13.2, -73.4, -5, 2900, 210, 10
        h = np.arange(24) + .5
        sol = np.maximum(0, np.sin(np.pi * (h - 6) / 12))
        T = np.round(9 + 8 * np.sin(np.pi * (h - 9) / 12), 1)
        H = np.round(60 - 30 * np.sin(np.pi * (h - 9) / 12))
        w = np.round(1 + 3 * sol, 1)
        Rs = np.round(2.9 * sol * (1 - .25 * (h > 15)), 2)
        f = math.radians(lat)
        dr = 1 + .033 * math.cos(2 * math.pi * J / 365)
        de = .409 * math.sin(2 * math.pi * J / 365 - 1.39)
        B = 2 * math.pi * (J - 81) / 364
        Sc = .1645 * math.sin(2 * B) - .1255 * math.cos(B) - .025 * math.sin(B)
        om = np.pi / 12 * ((h + .06667 * (-huso * 15 - -lon) + Sc) - 12)
        ws = math.acos(-math.tan(f) * math.tan(de))
        a1, a2 = np.clip(om - np.pi / 24, -ws, ws), np.clip(om + np.pi / 24, -ws, ws)
        Ra = np.maximum(0, 12 / np.pi * 4.92 * dr * ((a2 - a1) * math.sin(f) * math.sin(de) + math.cos(f) * math.cos(de) * (np.sin(a2) - np.sin(a1))))
        beta = np.arcsin(math.sin(f) * math.sin(de) + math.cos(f) * math.cos(de) * np.cos(om))
        rel = pd.Series(np.where((beta > .3) & (Ra > 0), np.clip(Rs / np.where(Ra > 0, (.75 + 2e-5 * z) * Ra, 1), .3, 1), np.nan)).ffill().fillna(.7).values
        ea = es(T) * H / 100
        Rn = .77 * Rs - 2.042e-10 * np.clip(1.35 * rel - .35, .05, 1) * (.34 - .14 * np.sqrt(ea)) * (T + 273.16)**4
        d_ = Rn > 0
        Cn = 66 if ref == "alta" else 37
        Cd = np.full(24, .34) if ref == "fao56" else np.where(d_, .25, 1.7) if ref == "alta" else np.where(d_, .24, .96)
        G = Rn * (np.where(d_, .04, .2) if ref == "alta" else np.where(d_, .1, .5))
        ga = .000665 * 101.3 * ((293 - .0065 * z) / 293)**5.26
        D = 4098 * es(T) / (T + 237.3)**2
        u2 = w * 4.87 / math.log(67.8 * zw - 5.42)
        E = (.408 * D * (Rn - G) + ga * Cn / (T + 273) * u2 * (es(T) - ea)) / (D + ga * (1 + Cd * u2))
        caso("met.eto_horaria", {"lat": lat, "lon": lon, "huso": huso, "z": z, "J": J, "z_viento": zw, "referencia": ref, "nubes": .7, "horas": np.c_[h, T, H, w, Rs].tolist()},
             {"total": E.sum(), "dia": E.sum(), "h3": E[2], "h13": E[12], "h18": E[17]}, tol=1e-6)
    # Cultivo
    for met, agua in (("simple", "sin"), ("simple", "balance"), ("doble", "balance")):
        for _ in range(2):
            n = 120
            eto = np.round(U(3, 6) + g.normal(size=n) * .5, 1)
            P = np.where(g.uniform(size=n) < .12, np.round(g.uniform(3, 30, n), 1), 0)
            I = np.where(np.arange(n) % 14 == 0, round(U(15, 35)), 0)
            k1, k2, k3, L = (.3, 1.1, .5, [20, 30, 40, 30]) if met == "simple" else (.15, 1.05, .4, [20, 30, 40, 30])
            Kc = np.interp(np.arange(1, n + 1), [L[0], L[0] + L[1], sum(L[:3]), sum(L)], [k1, k2, k2, k3])
            TAW, p, dr0, TEW, REW, fw, alt = 90, .5, 5, 20, 7, .6, .8
            d = {"metodo": met, "k_ini": k1, "k_med": k2, "k_fin": k3, "l_ini": 20, "l_des": 30, "l_med": 40, "l_fin": 30, "agua": agua, "dias": np.c_[eto, P, I].tolist()}
            if agua == "balance":
                d |= {"taw": TAW, "p": p, "dr0": dr0}
            if met == "doble":
                d |= {"tew": TEW, "rew": REW, "fw": fw, "altura": alt}
            Dr, De, et, eta, ev, dp, st = dr0, TEW, 0, 0, 0, 0, 0
            for i in range(n):
                k, Ke, Ks = Kc[i], 0, 1
                if met == "doble":
                    kx = max(1.2, k + .05)
                    hh = max(.05, alt * (k - k1) / (k2 - k1) if k > k1 else 0)
                    fc = min(.99, max(0, ((k - .15) / (kx - .15)))**(1 + .5 * hh)) if k > .15 else 0
                    few = min(1 - fc, fw)
                    De = max(0, De - P[i] - I[i] / fw)
                    kr = 1 if De <= REW else max(0, (TEW - De) / (TEW - REW))
                    Ke = min(kr * (kx - k), few * kx)
                    ev += Ke * eto[i]
                    De = min(TEW, De + Ke * eto[i] / few)
                if agua == "balance":
                    Dr -= P[i] + I[i]
                    if Dr < 0:
                        dp -= Dr
                        Dr = 0
                    pa = min(.8, max(.1, p + .04 * (5 - (k + Ke) * eto[i])))
                    Ks = 1 if Dr <= pa * TAW else max(0, (TAW - Dr) / ((1 - pa) * TAW))
                    Dr = min(TAW, Dr + (Ks * k + Ke) * eto[i])
                st += Ks < 1
                et += (k + Ke) * eto[i]
                eta += (Ks * k + Ke) * eto[i]
            r = {"etc": et, "eta": eta}
            if agua == "balance":
                r |= {"percolacion": dp, "dias_estres": st, "dr_final": Dr}
            if met == "doble":
                r |= {"evaporacion": ev}
            caso("met.cultivo", d, r)
    # Relleno
    for m in ("regresion", "razon", "distancia"):
        for tipo in ("lluvia", "temperatura"):
            n = 90
            b = 60 * (1 + np.cos(2 * np.pi * np.arange(n) / 12)) * (1 + .3 * g.normal(size=n))
            V = np.stack([np.round(np.maximum(0, f * b + 6 * g.normal(size=n)), 1) for f in (.8, 1.2, 1)] + [np.full(n, np.nan)] * 2, 1)
            x = np.round(np.maximum(0, b + 5 * g.normal(size=n)), 1)
            x[[5, 6, 30, 61, 62, 63]] = np.nan
            V[30, 1] = np.nan
            F = pd.DataFrame(V[:, :3])
            X = pd.Series(x)
            R = F.corrwith(X)
            est = np.full(n, np.nan)
            if m == "regresion":
                for k in R.sort_values(ascending=False).index:
                    ok = X.notna() & F[k].notna()
                    s, a = np.polyfit(F[k][ok], X[ok], 1)
                    est = np.where(np.isnan(est), a + s * F[k], est)
                if tipo == "lluvia":
                    est = np.maximum(0, est)
            else:
                w = R**2 if m == "razon" else 1 / np.array([8., 14, 21])**2
                Y = F.copy()
                if m == "razon":
                    for k in F:
                        ok = X.notna() & F[k].notna()
                        # en temperatura se usa la diferencia entre medias propias
                        Y[k] = F[k] * X[ok].mean() / F[k][ok].mean()
                W = Y.notna() * np.asarray(w)
                est = ((Y.fillna(0) * W).sum(axis=1) / W.sum(axis=1)).values
            if m == "razon" and tipo == "temperatura":
                continue
            ok = X.notna().values & ~np.isnan(est)
            caso("met.relleno", {"series": [lista(q) for q in np.c_[x, V]], "metodo": m, "distancias": [8, 14, 21], "tipo": tipo, "r_minimo": .3},
                 {"rellenados": 6, "vacios": 0, "rmse": math.sqrt(np.mean((x - est)[ok]**2)), "sesgo": np.mean((est - x)[ok]), "r": R.max()}, tol=1e-6, tol_abs={"sesgo": 1e-6})
    # Homogeneidad: SNHT y Buishand con pyhomogeneity si está; si no, desde la definición
    for suma in (False, True):
        for salto in (.8, 1):
            n = 45
            y = np.round(600 * (1 + .15 * g.normal(size=n)), 1)
            x = np.round(y * .9 * np.where(np.arange(n) < 20, salto, 1) * (1 + .04 * g.normal(size=n)), 1)
            q = x - y if suma else x / y
            z = (q - q.mean()) / q.std(ddof=1)
            T = np.array([k * z[:k].mean()**2 + (n - k) * z[k:].mean()**2 for k in range(1, n)])
            k = T.argmax() + 1
            S = np.r_[0, np.cumsum(q - q.mean())]
            f = q[k:].mean() - q[:k].mean() if suma else q[k:].mean() / q[:k].mean()
            r = {"t0": T.max(), "anio": 1970 + k - 1, "rango": (S.max() - S.min()) / q.std() / math.sqrt(n), "factor": f}
            pm = []
            for _ in range(4000):
                p = g.permutation(z)
                c = np.cumsum(p)[:-1]
                kk = np.arange(1, n)
                pm.append((c**2 / kk + c**2 / (n - kk)).max())
            r["p"] = (np.array(pm) >= T.max()).mean()
            caso("met.homogeneidad", {"serie": [[1970 + i, float(x[i]), float(y[i])] for i in range(n)], "ajuste": "suma" if suma else "factor", "corregir": "nunca", "simulaciones": 4000}, r, tol=1e-7, tol_abs={"p": .035})
    # Gradiente
    for f in ("lineal", "exponencial"):
        z = np.round(np.sort(g.uniform(800, 4600, 9)))
        v = np.round(60 * np.exp(z / 2400) * (1 + .1 * g.normal(size=9)), 1)
        q = stats.linregress(z, np.log(v) if f == "exponencial" else v)
        fr = np.array([[2000, 3000, 40.], [3000, 4000, 90], [4000, 5200, 60]])
        zz = fr[:, :2].mean(axis=1)
        e = q.intercept + q.slope * zz
        e = np.exp(e) if f == "exponencial" else e
        caso("met.gradiente", {"estaciones": np.c_[z, v].tolist(), "forma": f, "franjas": fr.tolist()},
             {"por_100": 100 * math.expm1(100 * q.slope) if f == "exponencial" else 100 * q.slope, "a": q.intercept, "b": q.slope, "r2": q.rvalue**2, "p": q.pvalue, "media": (e * fr[:, 2]).sum() / fr[:, 2].sum()}, tol=1e-6)
    guarda("clima")


def sequias():
    from climate_indices import indices
    from climate_indices.drought import palmer as pal
    from lmoments3 import distr
    # Índices estandarizados con SciPy
    for ix, dis in (("rdi", "lognormal"), ("sdi", "lognormal"), ("sri", "gamma"), ("sri", "gev"), ("ssi", "empirica"), ("spei", "logistica"), ("spei", "gev"), ("spi", "lognormal")):
        for k in (1, 6):
            n = 432
            p, e = serie_mensual(n)
            x = p - e if ix == "spei" else p + 1
            num = np.convolve(x, np.ones(k))[k - 1:n]
            if ix == "rdi":
                num = num / np.convolve(e, np.ones(k))[k - 1:n]
            z = np.full(n, np.nan)
            for m in range(12):
                I = np.arange(k - 1, n)[(np.arange(k - 1, n)) % 12 == m]
                w = num[I - k + 1]
                if dis == "lognormal":
                    F = stats.norm.cdf((np.log(w) - np.log(w).mean()) / np.log(w).std(ddof=1))
                elif dis == "gamma":
                    a, _, b = stats.gamma.fit(w, floc=0)
                    F = stats.gamma.cdf(w, a, 0, b)
                elif dis == "empirica":
                    F = (stats.rankdata(w) - .44) / (len(w) + .12)
                else:
                    D = distr.gev if dis == "gev" else distr.glo
                    F = D(**D.lmom_fit(w)).cdf(w)
                z[I] = np.clip(stats.norm.ppf(F), -3.09, 3.09)
            d = {"serie": lista(x if ix != "spei" else p), "mes_inicial": 1, "indice": ix, "distribucion": dis, "escala": k, "umbral": 1}
            if ix in ("rdi", "spei"):
                d["etp"] = lista(e)
            caso("met.sequia", d, {"ultimo": z[-1], "meses_secos": 100 * np.nanmean(np.where(np.isnan(z), np.nan, z <= -1))}, tol=1e-4, tol_abs={"meses_secos": .25})
    # Palmer con climate-indices (pulgadas)
    for q in range(5):
        n = 12 * (40 + 5 * q)
        p, e = serie_mensual(n, lluvia=40 + 20 * q)
        awc = [60, 100, 150, 220, 300][q]
        r = pal.pdsi(p / 25.4, e / 25.4, awc / 25.4, 1981, 1981, 1980 + n // 12)
        v, h = np.asarray(r[0]), np.asarray(r[1])
        caso("met.pdsi", {"serie": np.c_[p, e].tolist(), "mes_inicial": 1, "agua": awc, "metodo": "palmer"},
             {"ultimo": v[-1], "minimo": min(0, v.min()), "sequia": 100 * (v <= -2).mean(), "extrema": 100 * (v <= -4).mean()}, tol=1e-6, nota="climate-indices, pdsi")
        r = pal.scpdsi(p / 25.4, e / 25.4, awc / 25.4, 1981, 1981, 1980 + n // 12)
        w = np.asarray(r[0])
        caso("met.pdsi", {"serie": np.c_[p, e].tolist(), "mes_inicial": 1, "agua": awc, "metodo": "calibrado"},
             {"minimo": w.min(), "sequia": 100 * (w <= -2).mean()}, tol=1, tol_abs={"minimo": 2.5, "sequia": 8}, nota="climate-indices, scpdsi: solo cercanía, la calibración no es la misma")
    guarda("sequias")


def procesos():
    from scipy.integrate import solve_ivp
    IN = 25.4
    # Holtan: la ecuación diferencial con pasos muy finos
    for gi, a, sa, sm, fc in ((.6, .4, 45, 80, 4), (1, .8, 25, 60, 2.5), (.3, .3, 70, 90, 6)):
        P, dt = [4, 9, 26, 31, 6, 3, 0, 12], .5
        S, F, n = sa, 0, 40000
        h = dt / n
        for p in P:
            for _ in range(n):
                f = min(p / dt, IN * gi * a * (S / IN)**1.4 + fc) if S > 0 else min(p / dt, fc)
                F += f * h
                S = min(sm, max(0, S - f * h + fc * h))
        caso("hid.holtan", {"lluvias": P, "dt": 30, "gi": gi, "a": a, "sa": sa, "sa_max": sm, "fc": fc}, {"infiltra": F, "escurre": sum(P) - F}, tol=2e-3)
    # Percolación
    for r in (0, 25):
        C = [[45, 95, 1.2, 30], [70, 140, .6, 50], [60, 90, .3, 60]]
        D = [[float(x), float(y)] for x, y in zip(np.round(np.where(g.uniform(size=150) < .35, g.uniform(5, 45, 150), 0), 1), np.round(g.uniform(1, 5, 150), 1))]
        W, sp, sr, se, sx, rec = [c[3] for c in C], 0, 0, 0, 0, 0
        for I, E in D:
            q = I
            for k in range(3):
                W[k] += q
                q = 0
                if W[k] > C[k][1]:
                    s_ = W[k] - C[k][1]
                    W[k] = C[k][1]
                    for m in range(k - 1, -1, -1):
                        c_ = min(s_, C[m][1] - W[m])
                        W[m] += c_
                        s_ -= c_
                    sx += s_
                if W[k] > C[k][0]:
                    q = (W[k] - C[k][0]) * (1 - math.exp(-24 / ((C[k][1] - C[k][0]) / C[k][2])))
                    W[k] -= q
            for k in range(3):
                e = min(W[k], E)
                W[k] -= e
                E -= e
                se += e
            rec = q if r == 0 else rec * math.exp(-1 / r) + (1 - math.exp(-1 / r)) * q
            sp += q
            sr += rec
        caso("hid.percolacion", {"capas": C, "dias": D, "retraso": r}, {"percolacion": sp, "recarga": sr, "et": se, "rechazo": sx, "agua_final": sum(W), "cierre": 0}, tol=1e-8)
    # Gash (1995) y Merriam
    for _ in range(3):
        P = np.round(g.gamma(1.2, 9, 40), 1)
        S, c, R, E, St, pt = U(.5, 2), U(.4, .95), U(1.5, 4), U(.05, .4), .08, .03
        pg = -R * S / E * math.log(1 - E / c / R)
        m, n = P[P < pg], P[P >= pg]
        I = c * m.sum() + c * len(n) * pg + E / R * (n - pg).sum() + c * np.minimum(St, pt * n).sum()
        caso("hid.intercepcion", {"lluvias": lista(P), "metodo": "gash", "s": S, "cobertura": c, "intensidad": R, "evaporacion": E, "s_tronco": St, "p_tronco": pt}, {"p_saturar": pg, "saturan": len(n), "intercepcion": I, "neta": P.sum() - I}, tol=1e-6)
        I = np.minimum(P, c * (S * (1 - np.exp(-P / S)) + .06 * P)).sum()
        caso("hid.intercepcion", {"lluvias": lista(P), "metodo": "merriam", "s": S, "cobertura": c, "k": .06}, {"intercepcion": I})
        x = np.round(g.uniform(0, 9, 8), 1)
        V = 5 * (1 - math.exp(-x.sum() / 5))
        caso("hid.depresiones", {"exceso": lista(x), "dt": 30, "sd": 5}, {"retenido": V, "escurre": x.sum() - V})
    # ModClark: con una sola zona repartida como la curva tiempo-área es Clark; aquí, integración numérica aparte
    for _ in range(2):
        n = 25
        A, L, N, f = np.round(g.uniform(1, 9, n), 2), np.round(g.uniform(0, 22, n), 2), np.round(g.uniform(60, 92, n)), np.round(g.uniform(.7, 1.3, n), 2)
        P, dt, tc, R = [5, 12, 22, 14, 6, 2], .5, 5., 3.2
        h = .005
        T = np.arange(0, 60, h)
        I = np.zeros(len(T))
        ex = 0
        for a, l, nc, k in zip(A, L, N, f):
            S = 25400 / nc - 254
            ac = np.cumsum(np.r_[0, P]) * k
            q = np.where(ac > .2 * S, (ac - .2 * S)**2 / (ac + .8 * S), 0)
            ex += q[-1] * a
            j = np.floor((T + h / 2 - tc * l / L.max()) / dt).astype(int)
            ok = (j >= 0) & (j < len(P))
            I[ok] += np.diff(q)[j[ok]] / dt * a / 3.6
        O = np.zeros(len(T) + 1)
        e = math.exp(-h / R)
        for i in range(len(T)):
            O[i + 1] = O[i] * e + I[i] * (1 - e)
        S = O[::int(dt / h)]
        caso("hid.modclark", {"zonas": np.c_[A, L, N, f].tolist(), "lluvias": P, "dt": 30, "tc": tc, "R": R, "lambda": .2, "base": 3}, {"q": S.max() + 3, "t": S.argmax() * dt, "lamina": ex / A.sum(), "area": A.sum()}, tol=2e-3)
    # Onda con velocidad y difusión fijas: solución exacta (traslado, y Hayami)
    t = np.arange(0, 49)
    Q = 20 + 120 * np.exp(-((t - 9) / 4.)**2)
    Q = np.round(Q, 2)
    c, D, X = 1.6, 900., 30000.
    q = lambda s: np.interp(s, t * 3600, Q, left=Q[0])
    y = [q(k * 3600 - X / c) for k in t]
    caso("hid.onda", {"entrada": lista(Q), "dt": 1, "largo": 30, "modelo": "cinematica", "coeficientes": "fijos", "celeridad": c, "tramos": 300}, {"q": max(y), "retraso": 5}, tol=4e-3, nota="traslado exacto")
    s_ = np.arange(30, 200000, 60.)
    K = X / (2 * np.sqrt(np.pi * D)) * s_**-1.5 * np.exp(-(X - c * s_)**2 / (4 * D * s_))
    y = [Q[0] + (K * (q(k * 3600 - s_) - Q[0])).sum() * 60 for k in t]
    caso("hid.onda", {"entrada": lista(Q), "dt": 1, "largo": 30, "modelo": "difusiva", "coeficientes": "fijos", "celeridad": c, "difusividad": D, "tramos": 300}, {"q": max(y), "retraso": 5}, tol=4e-3, nota="Hayami")
    # Onda difusiva con Manning: continuidad y fricción resueltas con otro método (líneas y BDF)
    b, z, n, S0, L, nx = 30., 2., .035, .002, 18000., 90
    Q = np.array([20, 24, 38, 66, 104, 140, 158, 150, 128, 101, 77, 58, 45, 36, 30, 26, 23, 21, 20, 20, 20, 20, 20, 20], float)
    dx = L / nx
    ar = lambda h: h * (b + z * h)
    kk = lambda h: ar(h)**(5 / 3) / (b + 2 * h * math.sqrt(1 + z * z))**(2 / 3) / n
    N = 2 * nx
    h0 = optimize.brentq(lambda h: kk(h) * math.sqrt(S0) - 20, .01, 20)
    def rhs(s, h):
        hm = (h[1:] + h[:-1]) / 2
        Sf = S0 - np.diff(h) / dx
        q_ = np.r_[np.interp(s, np.arange(24) * 3600, Q), kk(hm) * np.sign(Sf) * np.sqrt(np.abs(Sf)), kk(h[-1]) * math.sqrt(S0)]
        return -np.diff(q_) / dx / (b + 2 * z * h)
    r = solve_ivp(rhs, (0, 23 * 3600), np.full(N, h0), method="LSODA", t_eval=np.arange(24) * 3600., rtol=1e-6, atol=1e-7, lband=1, uband=1)
    H = r.y
    Sf = S0 - (H[nx] - H[nx - 1]) / dx
    o = kk((H[nx] + H[nx - 1]) / 2) * np.sqrt(Sf)
    m = {"entrada": lista(Q), "dt": 1, "largo": 18, "ancho": b, "talud": z, "n": n, "pendiente": S0}
    caso("hid.onda", m | {"modelo": "difusiva", "coeficientes": "manning", "tramos": 200}, {"q": o.max(), "retraso": o.argmax() - 6}, tol=1e-2, nota="líneas y LSODA")
    for v in ("constantes", "variables"):
        caso("hid.muskingum_cunge", m | {"parametros": v, "lateral": 0}, {"q": o.max(), "volumen": 100}, tol=1.5e-2, nota="contra la onda difusiva completa")
    # Muskingum-Cunge con aporte lateral: en régimen permanente sale la entrada más el aporte
    caso("hid.muskingum_cunge", m | {"entrada": [40.] * 60, "parametros": "constantes", "lateral": .5}, {"q": 49}, tol=1e-6)
    guarda("procesos")


def nieve():
    n = 900
    t = np.arange(n)
    e = np.cos(2 * np.pi * (t - 20) / 365)
    P = np.round(np.where(g.uniform(size=n) < .3 + .2 * e, g.gamma(.9, 8, n), 0), 1)
    T = np.round(3 + 4 * e + 2 * g.normal(size=n), 1)
    Z = np.array([[4300, 30.], [4700, 45], [5100, 20], [5400, 5]])
    w = Z[:, 1] / Z[:, 1].sum()
    d = {"dias": np.c_[P, T].tolist(), "z": 4200, "franjas": Z.tolist(), "grad_t": -6.5, "grad_p": 4}
    dz = Z[:, 0] - 4200
    Tb = T[:, None] - .0065 * dz
    Pb = P[:, None] * np.exp(4 / 1e4 * dz)
    # Grados-día con agua retenida (rutina de nieve de HBV)
    S, L = np.zeros(4), np.zeros(4)
    ag, mx, nev = 0, 0, 0
    for i in range(n):
        sn = np.where(Tb[i] < .8, Pb[i], 0)
        S += sn
        m = np.minimum(S, 4.5 * np.maximum(0, Tb[i] - .2))
        h = np.minimum(L, .05 * 4.5 * np.maximum(0, .2 - Tb[i]))
        S += h - m
        L += m - h + Pb[i] - sn
        o = np.maximum(0, L - .1 * S)
        L -= o
        ag += w @ o
        nev += w @ sn
        mx = max(mx, w @ (S + L))
    caso("hid.nieve", d | {"metodo": "grados", "t_nieve": .8, "t_fusion": .2, "factor": 4.5, "recongela": .05}, {"agua": ag, "nevada": nev, "maximo": mx, "cierre": 0}, tol=1e-8)
    # CemaNeige (Valéry et al., 2014), con temperatura media
    fs = np.clip((3 - Tb) / 4, 0, 1)
    G, E = np.zeros(4), np.zeros(4)
    um = .9 * (Pb * fs).mean(axis=0) * 365.25
    ag, mx = 0, 0
    for i in range(n):
        G += Pb[i] * fs[i]
        E = np.minimum(0, .3 * E + .7 * Tb[i])
        pot = np.where((E == 0) & (Tb[i] > 0), np.minimum(3.7 * Tb[i], G), 0)
        m = pot * (.9 * np.minimum(1, G / um) + .1)
        G -= m
        ag += w @ (Pb[i] * (1 - fs[i]) + m)
        mx = max(mx, w @ G)
    caso("hid.nieve", d | {"metodo": "cemaneige", "ctg": .3, "kf": 3.7}, {"agua": ag, "maximo": mx, "cierre": 0}, tol=1e-8)
    # Glaciar: los grados-día se suman con 20001 temperaturas en vez de la fórmula de Calov y Greve
    Z = np.array([[4900, .4], [5000, .8], [5100, 1.2], [5200, 1.1], [5300, .9], [5400, .5]])
    A = Z[:, 1].sum()
    w = Z[:, 1] / A
    for met, sg in (("temperatura", 1.8), ("temperatura", 0), ("radiacion", 1.5)):
        N = 24
        F = np.c_[np.full(N, 30.), np.round(80 + 70 * np.cos(2 * np.pi * (np.arange(N) - 1) / 12)), np.round(2 + .8 * np.cos(2 * np.pi * (np.arange(N) - 1) / 12), 1), np.full(N, 220.)]
        S, b, melt = np.zeros(6), np.zeros(6), 0
        x = stats.norm.ppf((np.arange(20001) + .5) / 20001) * sg
        for D, p, t0, G in F:
            Tz = t0 - .0065 * (Z[:, 0] - 4800)
            pz = p * (1 + .0003 * (Z[:, 0] - 4800))
            V = Tz[:, None] + x
            sn = pz * (V < 1).mean(axis=1)
            dd = D * np.maximum(V, 0).mean(axis=1)
            so = D * (V > 0).mean(axis=1) * G if met == "radiacion" else np.zeros(6)
            S += sn
            pn = 5 * dd + .02 * .25 * so
            m = np.minimum(S, pn)
            S -= m
            hi = np.where(pn > 0, 1 - m / np.where(pn > 0, pn, 1), 0) * (8 * dd + .02 * .65 * so)
            b += sn - m - hi
            melt += w @ (m + hi)
        y = N * 30 / 365.25
        k = np.where((b[:-1] < 0) & (b[1:] >= 0))[0]
        r = {"balance": w @ b / y, "deshielo": melt / y, "aar": 100 * w[b > 0].sum(), "volumen": .034 * A**1.375}
        if len(k):
            k = k[-1]
            r["ela"] = Z[k, 0] + 100 * -b[k] / (b[k + 1] - b[k])
        d = {"pasos": F.tolist(), "z": 4800, "franjas": Z.tolist(), "metodo": met, "f_nieve": 5, "f_hielo": 8, "t_nieve": 1, "sigma": sg, "grad_t": -6.5, "grad_p": 3, "c_volumen": .034, "anios": 20}
        if met == "radiacion":
            d |= {"f_radiacion": .02, "a_nieve": .75, "a_hielo": .35}
        caso("hid.glaciar", d, r, tol=2e-3)
    # Energía: un paso con la superficie a 0 °C se comprueba a mano; la serie, con otro código
    es = lambda T: 610.94 * math.exp((17.625 if T >= 0 else 22.587) * T / (T + (243.04 if T >= 0 else 273.86)))
    def paso(T, H, u, S, Li, W, Ts=None, z=5000., al=.7, z0=.002, zm=2.):
        Pa = 101325 * ((293 - .0065 * z) / 293)**5.26
        K = T + 273.15
        rho = Pa / 287.05 / K
        ea = es(T) * H / 100
        def q(Ts):
            Ri = 9.80665 * zm * (T - Ts) / K / u**2
            f = max(0, 1 - 5 * min(Ri, .2))**2 if Ri >= 0 else (1 - 16 * Ri)**.75
            C = (.41 / math.log(zm / z0))**2 * f
            hh = rho * 1005 * C * u * (T - Ts)
            le = 2.834e6 * rho * .622 / Pa * C * u * (ea - es(min(Ts, -1e-9)))
            return (1 - al) * S + .98 * Li - .98 * 5.670374e-8 * (Ts + 273.15)**4, hh, le
        return q
    M_, S_, W, fr, rows = 0, 0, 300., 0, []
    for i in range(72):
        s = max(0, math.sin(math.pi * (i % 24 - 6) / 12))
        T, H, u, R, Li = round(-2 + 6 * s, 1), round(75 - 25 * s), round(1.5 + 3 * s, 1), round(1000 * s), round(225 + 25 * s)
        rows.append([T, H, u, R, Li, 0])
        q = paso(T, H, u, R, Li, W)
        q0, Ts, m = sum(q(0)), 0, 0
        if q0 < 0:
            Ts = optimize.brentq(lambda x: sum(q(x)), -70, 0, xtol=1e-11)
            fr = 2100 * min(W, 30) * -Ts / 3.337e5
        else:
            m = q0 * 3600 / 3.337e5
            c = min(fr, m)
            fr -= c
            m = min(m - c, W)
        su = -q(Ts)[2] * 3600 / 2.834e6
        W -= m + su
        M_ += m
        S_ += su
    caso("hid.nieve_energia", {"pasos": rows, "paso": 1, "z": 5000, "swe": 300, "albedo": .7, "albedo_cambia": "no", "rugosidad": 2, "z_medida": 2, "nubes": 0, "flujo_suelo": 0, "capa": 30}, {"fusion": M_, "sublimacion": S_, "queda": W}, tol=1e-5)
    # Bofedal
    N = 24
    F = np.c_[np.full(N, 30.), np.round(70 + 66 * np.cos(2 * np.pi * (np.arange(N) - 1) / 12)), np.round(105 + 12 * np.cos(2 * np.pi * (np.arange(N) - 10) / 12))]
    cap, S = 1.2 * 1000 * .35, .6 * 1.2 * 350
    r = dict(sale=0, rebosa=0, et=0)
    for D, p, e in F:
        q = p * (1 + .3 * 350 / 40) + 4 * 86400 * D / 4e5
        for _ in range(30):
            S += q / 30
            r["rebosa"] += max(0, S - cap)
            S = min(S, cap)
            a = min(S, e / 30 * min(1, S / cap / .5))
            S -= a
            r["et"] += a
            o = S - S * math.exp(-1 / 60)
            S -= o
            r["sale"] += o
    caso("hid.bofedal", {"pasos": F.tolist(), "area": 40, "aporte": 350, "c_aporte": .3, "manantial": 4, "profundidad": 1.2, "porosidad": .35, "k": 60, "kc": 1, "inicial": 60}, r | {"guardada": S, "cierre": 0}, tol=1e-7)
    # Qocha y zanja: horas resueltas con pasos de un minuto
    P = np.where(np.arange(200) % 5 == 1, 15. + np.arange(200) % 13, 0) * (np.arange(200) < 110)
    for o in ("qocha", "zanja"):
        A = 12e4
        if o == "qocha":
            Am, H = 6000., 1.8
            V_, esp = Am * H / 2, lambda V: Am * math.sqrt(V / (Am * H / 2)) if V > 0 else 0
            moj, tot = esp, Am
        else:
            V_ = (.4 + .25 * .4) * .4 * 1200
            h_ = lambda V: (-.4 + math.sqrt(.16 + V / 1200)) / .5
            esp = lambda V: (.4 + .5 * h_(V)) * 1200 if V > 0 else 0
            moj = lambda V: (.4 + 2 * h_(V) * math.sqrt(1.0625)) * 1200 if V > 0 else 0
            tot = (.4 + .5 * .4) * 1200
        V, r = 0, dict(infiltrado=0, entra=0, evapora=0, rebosa=0)
        for p in P:
            S = 25400 / 80 - 254
            q = (p - .2 * S)**2 / (p + .8 * S) if p > .2 * S else 0
            en = q / 1000 * (A - tot) + p / 1000 * tot
            r["entra"] += en
            V += en
            r["rebosa"] += max(0, V - V_)
            V = min(V, V_)
            for _ in range(1440):
                if V <= 0:
                    break
                a, b = .012 * moj(V) / 1440, .0036 * esp(V) / 1440
                k = min(1, V / (a + b)) if a + b > 0 else 0
                r["infiltrado"] += a * k
                r["evapora"] += b * k
                V -= (a + b) * k
        d = {"dias": [[float(p), 3.6] for p in P], "obra": o, "aporte": 12, "nc": 80, "infiltracion": 12, "uso": 0}
        d |= {"espejo": .6, "hondura": 1.8, "forma": 1} if o == "qocha" else {"largo": 1200, "ancho": .4, "alto": .4, "talud": .25}
        caso("hid.qocha", d, r | {"capacidad": V_}, tol=2e-2)
    guarda("nieve")


def gestion():
    import pandas as pd
    dm = np.array([31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31])
    c12 = lambda k: np.cos(2 * np.pi * (np.arange(12) - k) / 12)
    # Balance de la cuenca, con Fu
    P, ET, Q, Tr, EP = np.round(70 + 65 * c12(1)), np.round(35 + 25 * c12(1)), np.round(4 + 3 * c12(2), 2), np.full(12, .2), np.round(100 + 10 * c12(1))
    A = 310.
    mm = lambda q: q * dm * 86400 / (A * 1e6) * 1000
    c = P.sum() - ET.sum() - mm(Q).sum() - mm(Tr).sum() - 12
    f = EP.sum() / P.sum()
    caso("hid.balance_cuenca", {"area": A, "meses": np.c_[dm, P, ET, Q, Tr, EP].tolist(), "almacenamiento": 12, "w": 2.6},
         {"q": mm(Q).sum(), "coeficiente": mm(Q).sum() / P.sum(), "cierre": c, "cierre_p": 100 * c / P.sum(), "aridez": f, "et_fu": P.sum() * (1 + f - (1 + f**2.6)**(1 / 2.6)), "rendimiento": (Q * dm).sum() / 365 * 1000 / A}, tol=1e-6)
    # Caudal ecológico, con pandas y scipy
    ix = pd.date_range("1995-01-01", "2014-12-31")
    n = len(ix)
    q = pd.Series(np.round(np.maximum(.2, (5 + 4 * np.cos(2 * np.pi * (ix.dayofyear - 50) / 365)) * np.exp(.3 * pd.Series(g.normal(size=n)).rolling(20, min_periods=1).mean().values)), 3), ix)
    med = q.groupby(q.index.month).mean()
    hum = med >= q.mean()
    e = med * np.where(hum, .10, .15)
    r7 = q.rolling(7).mean().dropna()
    y = np.log10(r7.groupby(r7.index.year).min().values)
    m = {f"m{k}": v for k, v in e.items()} | {"medio": q.mean(), "volumen": (e.values * dm).sum() * .0864, "q95": np.quantile(q, .05), "q7_10": 10**stats.pearson3.ppf(.1, stats.skew(y, bias=False), y.mean(), y.std(ddof=1))}
    caso("hid.caudal_ecologico", {"inicio": 19950101, "caudales": lista(q.values), "parte_avenida": 10, "parte_estiaje": 15}, m, tol=1e-5)
    # Oferta y demanda
    O = np.c_[np.round(5 + 4.5 * c12(1.5), 2), np.full(12, .5), np.full(12, .3), np.round(2 - c12(2), 2), np.full(12, .1), np.zeros(12)]
    v = O * (dm * .0864)[:, None]
    lib = np.maximum(0, v[:, 0] - v[:, 1])
    D = v[:, 2:].sum(axis=1)
    fal = np.maximum(0, D - lib)
    ag = np.clip(lib - v[:, 2], 0, v[:, 3])
    caso("hid.oferta_demanda", {"meses": O.tolist()}, {"oferta": v[:, 0].sum(), "demanda": D.sum(), "falta": fal.sum(), "meses": (fal > 1e-9).sum(), "u_agraria": 100 * ag.sum() / v[:, 3].sum()}, tol=1e-6)
    # Reservorio: cada mes se resuelve con un buscador de raíces; la necesaria, probando capacidades
    C = np.array([[3900, 0, 0], [3905, .35, .7], [3910, .9, 3.8], [3915, 1.6, 10], [3920, 2.4, 20], [3925, 3.1, 33.7], [3930, 3.9, 51]])
    ar = lambda x: np.interp(x, C[:, 2], C[:, 1])
    N = 240
    k = np.arange(N) % 12
    S = np.c_[dm[k], np.round(np.maximum(.3, (4.4 + 4 * c12(1.5)[k]) * (1 + .3 * g.normal(size=N))), 2), np.round(3.1 - 1.1 * c12(1.5)[k], 2), np.full(N, .4), np.round(110 - 15 * c12(1.5)[k])]
    def sim(cap, vm=2., ini=.5, inf=.005, fo=1, fd=1):
        V, o = vm + (cap - vm) * ini, []
        for dd, qe, de, ec, ev in S:
            u = dd * .0864
            E, D_, X = qe * u * fo, de * u * fd, min(ec * u, qe * u * fo)
            def cierre(V2, todo=False):
                per = ev / 1000 * ar((V + V2) / 2) + inf * (V + V2) / 2 * dd / 30.4
                x = V + E - X - per
                Qs = min(max(x - vm, 0), D_)
                rb = max(0, x - Qs - cap)
                return (Qs, rb, x - Qs - rb, per) if todo else x - Qs - rb - V2
            V2 = optimize.brentq(cierre, 0, cap + 1e-9, xtol=1e-13) if cierre(0) > 0 else 0
            Qs, rb, V, per = cierre(V2, True)
            o.append((D_, Qs, rb, V))
        o = np.array(o)
        f = o[:, 0] - o[:, 1] > 1e-6 * o[:, 0]
        return o, f
    o, f = sim(28)
    ini = (np.diff(np.r_[0, f.astype(int)]) == 1).sum()
    r = {"g_tiempo": 100 * (1 - f.mean()), "g_volumen": 100 * o[:, 1].sum() / o[:, 0].sum(), "resiliencia": ini / f.sum(), "vulnerabilidad": 100 * (1 - o[:, 1] / o[:, 0]).max(), "rebosa": o[:, 2].sum(), "minimo": o[:, 3].min()}
    lo, hi = 2., 51.
    for _ in range(30):
        x = (lo + hi) / 2
        lo, hi = (lo, x) if 1 - sim(x)[1].mean() >= .85 else (x, hi)
    r["necesaria"] = hi
    lo, hi = 0., 4.
    for _ in range(30):
        x = (lo + hi) / 2
        lo, hi = (x, hi) if 1 - sim(28, fd=x)[1].mean() >= .85 else (lo, x)
    r["demanda_garantizada"] = 100 * lo
    caso("hid.reservorio", {"curva": C.tolist(), "meses": S.tolist(), "capacidad": 28, "muerto": 2, "inicial": 50, "infiltracion": .5, "regla": "normal", "garantia": 85}, r, tol=1e-5)
    # Gasto sólido
    q = np.round(np.exp(g.uniform(.4, 4.4, 30)), 2)
    s = np.round(5 * q**1.3 * np.exp(.4 * g.normal(size=30)), 1)
    y = np.log(s * q * .0864)
    L = stats.linregress(np.log(q), y)
    e = y - L.intercept - L.slope * np.log(q)
    F1, F2 = np.exp(e).mean(), math.exp((e**2).sum() / 28 / 2)
    Qd = np.round(np.exp(g.normal(2, .8, 1500)), 2)
    for co, F in (("duan", F1), ("ferguson", F2), ("ninguna", 1)):
        w = F * math.exp(L.intercept) * Qd**L.slope
        w2 = np.sort(w)[::-1].cumsum()
        caso("hid.gasto_solido", {"aforos": np.c_[q, s].tolist(), "dato": "concentracion", "correccion": co, "caudales": lista(Qd), "area": 150},
             {"a": math.exp(L.intercept), "b": L.slope, "r2": L.rvalue**2, "duan": F1, "ferguson": F2, "anual": w.mean() * 365.25, "especifico": w.mean() * 2.435, "mitad": 365.25 * (np.searchsorted(w2, w.sum() / 2) + 1) / 1500}, tol=1e-6)
    # Arrastre
    for D50, D90, Q in ((18, 60, 95.), (1.2, 3, 60.)):
        S0, B, n_ = .006 if D50 > 2 else .0008, 25., .035 if D50 > 2 else .025
        h = optimize.brentq(lambda h: math.sqrt(S0) / n_ * (B * h)**(5 / 3) / (B + 2 * h)**(2 / 3) - Q, .01, 30, xtol=1e-13)
        Rh = B * h / (B + 2 * h)
        dm_ = D50 / 1000
        th = 1000 * 9.80665 * Rh * S0 / (1650 * 9.80665 * dm_)
        mu = min(1, (D90 / 1000)**(1 / 6) / 26 / n_)**1.5
        u = math.sqrt(1.65 * 9.80665 * dm_**3) * 2650 * B * 86.4
        r = {"shields": th, "mpm": 8 * max(0, mu * th - .047)**1.5 * u, "wp": 3.97 * max(0, th - .0495)**1.5 * u, "calado": h}
        if D50 < 2:
            ds = dm_ * (1.65 * 9.80665 / 1.1e-6**2)**(1 / 3)
            tc = .3 / (1 + 1.2 * ds) + .055 * (1 - math.exp(-.02 * ds))
            us = math.sqrt(9.80665) * Q / B / h / (18 * math.log10(12 * Rh / (3 * D90 / 1000)))
            X = us**2 / (tc * 1.65 * 9.80665 * dm_) - 1
            r |= {"critico": tc, "vr": .053 * max(0, X)**2.1 / ds**.3 * u}
        caso("hid.arrastre", {"caudales": [Q], "ancho": B, "pendiente": S0, "n": n_, "d50": D50, "d90": D90, "densidad": 2650}, r, tol=1e-6)
    # Colmatación: año por año, con Miller y Gill
    for op, W, K in (("lleno", (416, 1120, 1550), (256, 91, 0)), ("moderado", (561, 1140, 1550), (135, 29, 0))):
        V0, I, G, pc, pm = 28., 140., 320000., .3, .45
        w1, kk = np.dot(W, (pc, pm, .25)), np.dot(K, (pc, pm, .25))
        te = lambda v: v / I / (.012 + 1.02 * v / I)
        V, masa, vida = V0, 0, None
        for a in range(1, 401):
            masa += G * 1.1 * 1.01**(a - 1) * min(1, te(V))
            w = w1 if a == 1 else w1 + .4343 * kk * (a / (a - 1) * math.log(a) - 1)
            V_ = max(0, V0 - masa / w / 1000)
            if vida is None and V_ <= .5 * V0:
                vida = a - 1 + (V - .5 * V0) / (V - V_)
            if a == 40:
                r = {"queda": V_, "perdida": 100 * (1 - V_ / V0)}
            V = V_
        caso("hid.colmatacion", {"capacidad": V0, "entrada": I, "sedimento": G, "fondo": 10, "crece": 1, "arcilla": 30, "limo": 45, "operacion": op, "curva": "media", "anios": 40, "limite": 50}, r | {"vida": vida, "peso": w1, "atrapa": 100 * te(V0)}, tol=1e-6)
    guarda("gestion")


def acuifero():
    from scipy.integrate import solve_ivp
    n = 800
    P = np.round(np.where(g.uniform(size=n) < .4, g.gamma(.9, 14, n), 0), 1)
    E = np.round(3.4 + .5 * np.sin(np.arange(n) / 58), 1)
    I = np.where(np.arange(n) % 40 == 0, 20., 0)
    S = lambda c: 25400 / c - 254
    nc = 76.
    # números de curva seco y húmedo, como en Chow et al. (1988), ec. 5.5.7 y 5.5.8
    n1, n3 = 4.2 * nc / (10 - .058 * nc), 23 * nc / (10 + .13 * nc)
    W, r = 45., dict(recarga=0, escorrentia=0, et=0)
    for p, e, i in zip(P, E, I):
        s_ = np.interp(W / 90, [0, .5, 1], [S(n1), S(nc), S(n3)])
        q = max(0, p - .2 * s_)**2 / (p + .8 * s_)
        W += p - q + i
        a = min(W, .8 * e * min(1, min(W, 90) / 45))
        W -= a
        x = max(0, W - 90)
        W -= x
        r["recarga"] += x
        r["escorrentia"] += q
        r["et"] += a
    caso("sub.recarga_balance", {"metodo": "suelo", "dias": np.c_[P, E, I].tolist(), "nc": nc, "capacidad": 90, "p": .5, "kc": .8, "inicial": 50}, r | {"cierre": 0}, tol=1e-6)
    caso("sub.recarga_balance", {"metodo": "cloruros", "lluvia": 780, "cl_lluvia": .6, "cl_agua": 8, "escorrentia": 100, "cl_rio": .8}, {"recarga": (780 * .6 - 80) / 8})
    # Pozo junto al río: Glover, y Hunt resuelto con la transformada inversa numérica de la ecuación
    x, T, Sy, Q, t = 250., 600., .12, 30., 120.
    caso("sub.rio", {"calculo": "pozo", "almacenamiento": Sy, "transmisividad": T, "distancia": x, "bombeo": Q, "tiempo": t}, {"parte": 100 * special.erfc(math.sqrt(x * x * Sy / 4 / T / t)), "caudal": Q * special.erfc(math.sqrt(x * x * Sy / 4 / T / t))})
    for la in (.5, 5, 200):
        a = la**2 * t / (4 * Sy * T)
        u = math.sqrt(Sy * x * x / (4 * T * t))
        b = math.sqrt(a) + u
        caso("sub.rio", {"calculo": "pozo", "almacenamiento": Sy, "transmisividad": T, "distancia": x, "bombeo": Q, "tiempo": t, "lecho_conductancia": la},
             {"parte": 100 * (special.erfc(u) - math.exp(a + la * x / 2 / T - b * b) * special.erfcx(b))}, tol=1e-3 if la > 100 else 1e-7)
    # Depósito unido al río: ecuación diferencial con LSODA; el segundo caso deja el río colgado
    for bom, h0 in ((85, 103.), (900, 101.)):
        F = np.c_[np.full(36, 30.4), np.round(np.maximum(0, 14 + 18 * np.cos(2 * np.pi * np.arange(36) / 12))), np.full(36, float(bom)), np.full(36, 20.), np.round(102 + .4 * np.cos(2 * np.pi * np.arange(36) / 12), 2)]
        A, C = 24e6, .3 * 6000 * 12 / 1.
        h, x = h0, 0
        for D, R, B, L, hr in F:
            N = (R / 1000 * A) / D + (L - B) * 86.4
            f = lambda t, y: [(N + C * (hr - max(y[0], 100))) / (.12 * A), C * (hr - max(y[0], 100))]
            q = solve_ivp(f, (0, D), [h, x], method="LSODA", rtol=1e-10, atol=1e-6)
            h, x = q.y[:, -1]
        caso("sub.rio", {"calculo": "balance", "almacenamiento": .12, "meses": F.tolist(), "area": 24, "nivel": h0, "nivel_rio": 102, "fondo_lecho": 100, "k_lecho": .3, "largo_rio": 6, "ancho_rio": 12, "espesor_lecho": 1}, {"cambio": h - h0, "rio": x / 1e6}, tol=2e-3)
    # Clark con curva propia: convolución numérica muy fina
    A, tc, R, dt = 80., 4., 3., .5
    ct, ca = np.array([1, 2, 3, 4.]), np.array([10, 45, 70, 80.])
    h = .001
    t = np.arange(0, 60, h)
    at = np.interp(t / tc, np.r_[0, ct / 4], np.r_[0, ca / 80])
    O = np.zeros(len(t))
    e = math.exp(-h / R)
    for i in range(1, len(t)):
        O[i] = O[i - 1] * e + (at[i - 1] + at[i]) / 2 * (1 - e)
    U = np.diff(O[::int(dt / h)]) / dt * A / 3.6
    caso("hid.hu_clark", {"area": A, "tc": tc, "R": R, "dt": 30, "curva": np.c_[ct, ca].tolist()}, {"u_max": U.max(), "t_max": (U.argmax() + 1) * dt}, tol=1e-4)
    guarda("acuifero")


def modelacion():
    """GR5J y GR6J con hydrogr; Sacramento con el Fortran del NWS (NOAA-OWP/sac-sma, compilado aparte); los demás, programados de nuevo."""
    import ctypes
    import os
    import pandas as pd
    from hydrogr import InputDataHandler, ModelGr5j, ModelGr6j
    n = 1500
    t = np.arange(n)
    e_ = np.cos(2 * np.pi * (t - 45) / 365.25)
    P = np.round(np.where(g.uniform(size=n) < .15 + .5 * np.maximum(0, e_), g.gamma(.9, 10, n), 0), 1)
    E = np.round(2.8 - .8 * e_, 2)
    A, k = 250., 250 / 86.4
    base = {"series": [[float(a), float(b), None] for a, b in zip(P, E)], "area": A, "nieve": "no", "calentamiento": 365}
    def da(m, x, q, tol=1e-6, nota=""):
        q = np.asarray(q)
        # se compara la media y, con un «caudal observado» igual al de referencia, el error punto por punto
        d = dict(base, series=[[float(a), float(b), float(c)] for a, b, c in zip(P, E, np.round(q * k, 9))])
        caso("mod." + m, d | {a: med(b) for a, b in x.items()}, {"medio": q[365:].mean() * k, "nse": 1, "rmse": 0}, tol=max(tol, 1e-6), nota=nota, tol_abs={"rmse": max(tol, 1e-6), "nse": max(tol, 1e-6)})
    df = pd.DataFrame({"precipitation": P, "evapotranspiration": E}, index=pd.date_range("2000-01-01", periods=n))
    for x in ({"X1": 320., "X2": -.6, "X3": 70., "X4": 1.8, "X5": .2}, {"X1": 90., "X2": 1.5, "X3": 25., "X4": 3.4, "X5": -.4}):
        da("gr5j", x, ModelGr5j(dict(x)).run(df)["flow"].values, nota="hydrogr")
    for x in ({"X1": 320., "X2": -.6, "X3": 70., "X4": 1.8, "X5": .2, "X6": 10.}, {"X1": 90., "X2": .8, "X3": 25., "X4": 1.2, "X5": .5, "X6": 3.}):
        m = ModelGr6j(dict(x))
        m.set_states({"production_store": .3, "routing_store": .5, "exponential_store": 0., "uh1": np.zeros(20), "uh2": np.zeros(40)})
        da("gr6j", x, m.run(df)["flow"].values, nota="hydrogr")

    def tri(q, B):
        F = lambda u: 2 * min(max(u / B, 0), 1)**2 if u / B < .5 else 1 - 2 * (1 - min(u / B, 1))**2
        w = np.diff([F(i) for i in range(math.ceil(B) + 1)])
        return np.convolve(q, w)[:n]
    # HBV
    x = dict(FC=220., LP=.7, BETA=2.2, PERC=1.4, UZL=25., K0=.35, K1=.12, K2=.03, lag=2.6)
    S, U_, L, q = 110., 0., 0., []
    for p, e in zip(P, E):
        r = 0
        for i in range(math.ceil(p)):
            a = min(1, p - i)
            y = a * min(1, S / 220)**2.2
            S += a - y
            r += y + max(0, S - 220)
            S = min(S, 220)
        S = max(0, S - e * min(1, S / 154))
        U_ += r
        c = min(1.4, U_)
        U_ -= c
        L += c
        o = min(U_, .35 * max(0, U_ - 25) + .12 * U_)
        U_ -= o
        q.append(o + .03 * L)
        L *= .97
    da("hbv", x, tri(q, 2.6))
    # Tanques
    x = dict(a1=.15, h1=15., a2=.25, h2=25., b1=.2, a3=.08, h3=10., b2=.06, a4=.02, b3=.01, a5=.002, lag=2.)
    T, q = np.array([15., 10, 0, 0]), []
    for p, e in zip(P, E):
        T[0] += p
        for i in range(4):
            a = min(T[i], e)
            T[i] -= a
            e -= a
        tot = 0
        lat = [lambda s: .15 * max(0, s - 15) + .25 * max(0, s - 40), lambda s: .08 * max(0, s - 10), lambda s: .02 * s, lambda s: .002 * s]
        for i, b in enumerate((.2, .06, .01, 0)):
            l, f = lat[i](T[i]), b * T[i]
            c = min(1, T[i] / (l + f)) if l + f > 0 else 1
            T[i] -= (l + f) * c
            tot += l * c
            if i < 3:
                T[i + 1] += f * c
        q.append(tot)
    da("tanque", x, tri(q, 2.))
    # TOPMODEL
    tp = [[4 + .8 * i, round(100 * math.exp(-((i - 3.2) / 2.7)**2), 1)] for i in range(14)]
    I, a = np.array(tp).T
    a = a / a.sum()
    lam = (I * a).sum()
    m, lt, SR, td = 30., 4., 60., 1.5
    q0 = 1000 * math.exp(lt - lam)
    D, rz, uz, q = m * math.log(max(1, q0 / .5)), np.full(14, .3 * SR), np.zeros(14), []
    for p, e in zip(P, E):
        s_ = np.maximum(0, D + m * (lam - I))
        rz -= p
        uz += np.maximum(0, -rz)
        rz = np.maximum(0, rz)
        sup = np.maximum(0, uz - s_)
        uz -= sup
        v = np.where(s_ > 0, np.minimum(uz, uz * m / np.where(s_ > 0, s_, 1) / td), 0)
        uz -= v
        rz += np.maximum(0, np.minimum(e * (1 - rz / SR), SR - rz))
        qb = q0 * math.exp(-D / m)
        D += qb - (a * v).sum()
        q.append(qb + (a * sup).sum())
    base["topografia"] = tp
    da("topmodel", dict(m=m, lnT0=lt, SRmax=SR, td=td, lag=2.), tri(q, 2.))
    del base["topografia"]
    # Sacramento con el programa original
    so = os.environ.get("SACRAMENTO", "/tmp/ref/libsac.so")
    if os.path.exists(so):
        f = ctypes.CDLL(so).sac1_
        c = lambda v: ctypes.byref(ctypes.c_double(v))
        for x in (dict(UZTWM=60., UZFWM=35., UZK=.3, PCTIM=.01, ADIMP=.1, RIVA=.01, ZPERC=60., REXP=2., LZTWM=150., LZFSM=40., LZFPM=120., LZSK=.06, LZPK=.008, PFREE=.2), dict(UZTWM=25., UZFWM=12., UZK=.5, PCTIM=.04, ADIMP=.25, RIVA=.05, ZPERC=150., REXP=3., LZTWM=70., LZFSM=20., LZFPM=60., LZSK=.12, LZPK=.02, PFREE=.4)):
            st = [ctypes.c_double(v / 2) for v in (x["UZTWM"], x["UZFWM"], x["LZTWM"], x["LZFSM"], x["LZFPM"], x["UZTWM"] + x["LZTWM"])]
            q = []
            for p, e in zip(P, E):
                o = [ctypes.c_double(0) for _ in range(9)]
                f(c(1), c(p), c(e), *[ctypes.byref(v) for v in o], ctypes.byref(ctypes.c_int(0)), c(10), c(0), c(0), ctypes.byref(ctypes.c_int(0)), c(0),
                  *[c(x[v]) for v in "UZTWM UZFWM UZK PCTIM ADIMP RIVA ZPERC REXP LZTWM LZFSM LZFPM LZSK LZPK PFREE".split()], c(0), c(.3), *[ctypes.byref(v) for v in st])
                q.append(o[0].value)
            da("sacramento", x | {"lag": 1.}, q, nota="Fortran del NWS")
    # Subcuencas: GR4J de hydrogr en cada una, con retardo
    from hydrogr import ModelGr4j
    x = {"X1": 320., "X2": -.6, "X3": 70., "X4": 1.8}
    sub = [[100, 4, .85, 1.1], [60, 30, 1, 1], [90, 260, 1.12, .92]]
    q = np.zeros(n)
    for a_, l, fp, fe in sub:
        u = ModelGr4j(dict(x)).run(df.assign(precipitation=P * fp, evapotranspiration=E * fe))["flow"].values
        q += a_ / 250 * np.interp(t - l / (1.2 * 86.4), t, u)
    caso("mod.semidistribuido", {"modelo": "gr4j", "subcuencas": sub, "series": [[float(a), float(b), float(c)] for a, b, c in zip(P, E, q * k)], "usar": "dados", "parametros": [320, -.6, 70, 1.8, 1.2], "calentamiento": 365}, {"medio": q[365:].mean() * k, "nse": 1, "kge": 1}, nota="hydrogr y numpy")
    guarda("modelacion")

if __name__ == "__main__":
    import sys
    F = [extremos, clima, sequias, procesos, nieve, gestion, acuifero, modelacion]
    for h in F:
        if len(sys.argv) < 2 or h.__name__ in sys.argv[1:]:
            h()
