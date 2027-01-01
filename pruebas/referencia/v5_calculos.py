"""Segunda implementación de los métodos de la versión 0.5. No llama al motor.

Usa SciPy, NumPy, pandas, Shapely, statsmodels y lmoments3; donde la fórmula original está en unidades inglesas, la calcula en ellas.
Guarda pruebas/casos/v5_*.json. Una clave «tabla/id/fila/columna» compara una celda de una tabla.

    python pruebas/referencia/v5_calculos.py
"""
import datetime as dt
import json
import math
import pathlib
import warnings

import numpy as np
import pandas as pd
from scipy import optimize, special, stats

warnings.filterwarnings("ignore")
AQUI = pathlib.Path(__file__).resolve().parent.parent / "casos"
CASOS = []
g = np.random.default_rng(505)
U = lambda a, b: float(g.uniform(a, b))
ORIGEN = set("a_molinete b_molinete rugosidad n_lamina c inicial constante".split())
SOLO = {"hid.aforo", "hid.manning", "hid.tc_recorridos", "hid.mac_math", "hid.inicial_constante"}


def limpio(v):
    if isinstance(v, (list, tuple, np.ndarray)):
        return [limpio(x) for x in v]
    if isinstance(v, (float, np.floating)):
        return None if math.isnan(v) else float(v)
    return int(v) if isinstance(v, np.integer) else v


def caso(metodo, datos, espera, tol=1e-6, nota="", tol_abs=None):
    datos = {k: limpio(v) for k, v in datos.items()}
    if metodo in SOLO:
        datos = {k: {"v": v, "origen": "medido"} if k in ORIGEN and isinstance(v, (int, float)) else v for k, v in datos.items()}
    e = {k: float(v) for k, v in espera.items() if v is not None and math.isfinite(v)}
    c = dict(metodo=metodo, datos=datos, espera=e, tol=tol, nota=nota)
    if tol_abs:
        c["tol_abs"] = {k: tol_abs for k in e} if not isinstance(tol_abs, dict) else tol_abs
    CASOS.append(c)


def guarda(n):
    (AQUI / f"v5_{n}.json").write_text(json.dumps(CASOS, ensure_ascii=False, separators=(",", ":")) + "\n", encoding="utf-8")
    print(n, len(CASOS), "casos")
    CASOS.clear()


G0 = 9.80665
MES = lambda f: np.array([(dt.date(f // 10000, f // 100 % 100, f % 100) + dt.timedelta(i)) for i in range(20000)])


def campo():
    for q in range(4):  # aforos
        n = 9 + 3 * q
        x = np.cumsum(g.uniform(.4, 1.6, n))
        h = np.r_[0 if q % 2 else .2, g.uniform(.2, 2, n - 2), 0]
        v2, v6, v8 = g.uniform(.3, 2, n), g.uniform(.3, 1.8, n), g.uniform(.2, 1.2, n)
        modo = g.integers(0, 3, n)
        t, v = [], []
        a, b = (.011, .26) if q == 3 else (0, 1)
        f = lambda z: a + b * z
        for i in range(n):
            if i in (0, n - 1):
                t.append([x[i], h[i], None, None, None]), v.append(0.)
            elif modo[i] == 0:
                t.append([x[i], h[i], None, v6[i], None]), v.append(f(v6[i]))
            elif modo[i] == 1:
                t.append([x[i], h[i], v2[i], None, v8[i]]), v.append((f(v2[i]) + f(v8[i])) / 2)
            else:
                t.append([x[i], h[i], v2[i], v6[i], v8[i]]), v.append((f(v2[i]) + 2 * f(v6[i]) + f(v8[i])) / 4)
        v = np.array(v)
        if q == 1:
            dx = np.diff(x)
            A = ((h[1:] + h[:-1]) / 2 * dx).sum()
            Q = ((h[1:] + h[:-1]) / 2 * dx * (v[1:] + v[:-1]) / 2).sum()
        else:
            b_ = np.gradient(np.arange(n))  # solo por el largo
            w = np.r_[(x[1] - x[0]) / 2, (x[2:] - x[:-2]) / 2, (x[-1] - x[-2]) / 2]
            A, Q = (w * h).sum(), (w * h * v).sum()
        P = h[0] + h[-1] + np.hypot(np.diff(x), np.diff(h)).sum()
        W = x[-1] - x[0]
        d = {"verticales": t, "lectura": "revoluciones" if q == 3 else "velocidad", "calculo": "tramos" if q == 1 else "media"}
        if q == 3:
            d |= {"a_molinete": a, "b_molinete": b}
        caso("hid.aforo", d, {"q": Q, "area": A, "v": Q / A, "radio": A / P, "froude": Q / A / math.sqrt(G0 * A / W)}, 1e-9)
    for q in range(3):
        L, tt, x = U(5, 60), g.uniform(20, 60, 3 + q), np.cumsum(g.uniform(.5, 1.5, 6))
        h, k = np.r_[0, g.uniform(.2, 1.4, 4), 0], U(.6, .9)
        A = np.trapezoid(h, x)
        caso("hid.flotador", {"distancia": L, "tiempos": tt, "seccion": np.c_[x, h], "coeficiente": k}, {"q": k * L / tt.mean() * A, "area": A, "v_superficie": L / tt.mean(), "cv": 100 * tt.std(ddof=1) / tt.mean()}, 1e-9)
    for q in range(3):  # trazador: nube gaussiana, cuya integral se conoce
        Q, M, s, t0, cb = U(.2, 6), U(500, 8000), U(20, 60), 400, U(0, 30)
        t = np.arange(0, 801, 5.)
        c = cb + M / Q * np.exp(-((t - t0) / s) ** 2 / 2) / s / math.sqrt(2 * math.pi)
        caso("hid.trazador", {"inyeccion": "golpe", "fondo": cb, "masa": M, "curva": np.c_[t, c]}, {"q": Q, "t_medio": t0}, 1e-6, "nube de integral conocida")
    caso("hid.trazador", {"inyeccion": "continua", "fondo": 5, "dosis": .08, "concentrada": 150000, "meseta": 27}, {"q": .08e-3 * (150000 - 27) / (27 - 5)}, 1e-12)
    for q in range(4):  # curva de gasto
        a, h0, b, n = U(2, 30), U(-.5, .5), U(1.4, 2.6), 14
        h = h0 + np.sort(g.uniform(.2, 3, n))
        Q = a * (h - h0) ** b * np.exp(0 if q == 0 else .04 * g.normal(size=n))
        def sse(z):
            p = np.polyfit(np.log(h - z), np.log(Q), 1)
            return ((np.polyval(p, np.log(h - z)) - np.log(Q)) ** 2).sum()
        if q == 3:
            z = h0
        else:
            zz = h[0] - np.geomspace(1e-4, 9, 4000)
            k = int(np.argmin([sse(z) for z in zz]))
            z = optimize.minimize_scalar(sse, bounds=(zz[min(k + 2, 3999)], zz[max(k - 2, 0)]), method="bounded", options={"xatol": 1e-13}).x
        p = np.polyfit(np.log(h - z), np.log(Q), 1)
        d = {"aforos": np.c_[h, Q], "cero": "dado" if q == 3 else "buscar", "hasta": h[-1] + .1}
        if q == 3:
            d["h0"] = h0
        caso("hid.curva_gasto", d, {"a": math.exp(p[1]), "b": p[0], "h0": z, "q_hasta": math.exp(p[1]) * (h[-1] + .1 - z) ** p[0]}, 1e-4)
    from shapely.geometry import Polygon, box
    for q in range(6):  # Manning: sección trapecial y del terreno, con Shapely
        S, n, Q = U(.1, 4), U(.02, .07), U(3, 200)
        if q < 3:
            b, z1, z2 = U(1, 15), U(0, 3), U(0, 3)
            T = lambda y: b + y * (z1 + z2)
            A = lambda y: y * (b + T(y)) / 2
            P = lambda y: b + y * math.hypot(1, z1) + y * math.hypot(1, z2)
            tope = 60
            d = {"forma": "trapecio", "base": b, "z_izquierda": z1, "z_derecha": z2}
        else:
            x = np.cumsum(np.r_[0, g.uniform(2, 6, 7)])
            zc = np.array([9, 3, 1.2, .3, 0, .8, 2.5, 9.5]) + 100
            pol = Polygon([(-1e3, 90)] and list(zip(x, zc)))
            def corte(y, x=x, zc=zc):
                f = box(x[0] - 1, 90, x[-1] + 1, zc.min() + y)
                from shapely import LineString
                sup = Polygon(list(zip(x, zc)) + [(x[-1], 200), (x[0], 200)])
                ag = sup.intersection(f)
                li = LineString(list(zip(x, zc))).intersection(box(x[0] - 1, 0, x[-1] + 1, zc.min() + y))
                an = sup.intersection(LineString([(x[0], zc.min() + y), (x[-1], zc.min() + y)])).length
                return ag.area, li.length, an
            A, P, T = (lambda y: corte(y)[0]), (lambda y: corte(y)[1]), (lambda y: corte(y)[2])
            tope = 8.9
            d = {"forma": "terreno", "seccion": np.c_[x, zc]}
        qn = lambda y: A(y) ** (5 / 3) / P(y) ** (2 / 3) * math.sqrt(S / 100) / n
        if qn(tope) < Q:
            Q = .4 * qn(tope)
        y = optimize.brentq(lambda y: qn(y) - Q, 1e-5, tope, xtol=1e-13)
        yc = optimize.brentq(lambda y: Q ** 2 * T(y) - G0 * A(y) ** 3, 1e-4, tope, xtol=1e-13)
        d |= {"pendiente": S, "rugosidad": n, "busca": "nivel", "caudal": Q}
        if q in (2, 5):
            del d["caudal"]
            d |= {"busca": "caudal", "nivel": y}
        caso("hid.manning", d, {"nivel": y, "q": Q, "v": Q / A(y), "froude": Q / A(y) / math.sqrt(G0 * A(y) / T(y)), "critica": yc, "tension": 1000 * G0 * A(y) / P(y) * S / 100}, 1e-7)
    for q in range(3):  # TR-55 en pies y pulgadas, como está publicada
        L1, s1, n1, p2, L2, s2 = U(10, 95), U(1, 40), U(.02, .4), U(10, 80), U(50, 900), U(1, 30)
        c = np.c_[g.uniform(300, 6000, 2), g.uniform(.5, 8, 2), g.uniform(.03, .06, 2), g.uniform(.3, 2, 2)]
        pav = q == 1
        t = .007 * (n1 * L1 / .3048) ** .8 / ((p2 / 25.4) ** .5 * (s1 / 100) ** .4) + L2 / .3048 / (3600 * (20.3282 if pav else 16.1345) * math.sqrt(s2 / 100))
        for l, s, n, r in c:
            t += l / .3048 / 3600 / (1.486 / n * (r / .3048) ** (2 / 3) * math.sqrt(s / 100))
        caso("hid.tc_recorridos", {"l_lamina": L1, "s_lamina": s1, "n_lamina": n1, "p2": p2, "l_concentrado": L2, "s_concentrado": s2, "superficie": "pavimento" if pav else "tierra", "cauces": c}, {"tc": t}, 3e-4, "en pies y pulgadas")
    L, D, A = g.uniform(2, 30, 7), 100, 74.
    caso("hid.pendiente_cuenca", {"metodo": "alvord", "equidistancia": D, "curvas": L, "area": A}, {"pendiente": 100 * D / 1000 * L.sum() / A}, 1e-12)
    caso("hid.pendiente_cuenca", {"metodo": "horton", "equidistancia": 50, "cortes_x": 120, "cortes_y": 95, "largo_x": 40, "largo_y": 37}, {"pendiente": 157 * 215 * .05 / 77, "sx": 100 * 120 * .05 / 40, "sy": 100 * 95 * .05 / 37, "geometrica": 100 * math.sqrt(120 * .05 / 40 * 95 * .05 / 37)}, 1e-12)
    for q in range(4):  # Muskingum: se transita con K y X conocidos y se recuperan
        K, X, d_ = U(3, 12), U(.05, .4), 1.
        t = np.arange(60)
        I = 20 + U(50, 300) * (t / 10) ** 2 * np.exp(2 - t / 5.)
        D = K * (1 - X) + d_ / 2
        c0, c1, c2 = (d_ / 2 - K * X) / D, (d_ / 2 + K * X) / D, (K * (1 - X) - d_ / 2) / D
        O = [I[0]]
        for j in range(1, 60):
            O.append(c0 * I[j] + c1 * I[j - 1] + c2 * O[-1])
        caso("hid.muskingum_calibrar", {"hidrogramas": np.c_[I, O], "dt": d_}, {"K": K, "X": X, "K_almacen": K, "X_almacen": X, "nse": 1}, 1e-4, "recupera K y X conocidos")
    z = np.array([10, 12, 15, 18, 22.])
    a = np.array([0, 5.2, 14, 27, 48.])
    V = np.r_[0, np.cumsum(np.diff(z) / 3 * (a[1:] + a[:-1] + np.sqrt(a[1:] * a[:-1])))] * 1e4 / 1e6
    caso("hid.curva_embalse", {"dato": "area", "niveles": np.c_[z, a], "cresta": 18.7, "largo": 22, "c_vertedero": 2.05, "orificio": "si", "cota_orificio": 11, "area_orificio": .9, "c_orificio": .62, "paso": .5},
         {"volumen": np.interp(18.7, z, V), "total": V[-1], "q": 2.05 * 22 * 3.3 ** 1.5 + .62 * .9 * math.sqrt(2 * G0 * 11), "tabla/curva/10/v": np.interp(15, z, V), "tabla/curva/10/q": .62 * .9 * math.sqrt(2 * G0 * 4)}, 1e-9)
    for q in range(3):  # Mac Math en pies³/s, acres, pulgadas y pies por mil
        A, S, I, C = U(5, 900), U(.1, 8), U(10, 90), U(.2, .8)
        caso("hid.mac_math", {"area": A, "pendiente": S, "intensidad": I, "coeficiente": "dado", "c": C}, {"q": C * I / 25.4 * (A * 2.471053815) ** .8 * (10 * S) ** .2 * .3048 ** 3}, 2e-5, "fórmula original en pies y acres")
    caso("hid.mac_math", {"area": 100, "pendiente": 2, "intensidad": 30, "coeficiente": "tabla", "cobertura": "e", "textura": "b", "relieve": "e"}, {"c": .30 + .12 + .15}, 1e-12)
    for k, (c1, c2, m, n) in enumerate([(1.01, 4.37, 1.02, .04), (.1, 1.28, 1.02, .04), (.27, 1.48, 1.02, .04), (.09, .36, 1.24, .04), (.11, .26, 1.24, .04), (.18, .31, 1.24, .04), (.22, .37, 1.24, .04)]):
        A, T = U(20, 5000), U(5, 500)
        caso("hid.creager", {"area": A, "periodo": T, "region": f"r{k + 1}"}, {"q": (c1 + c2) * math.log10(T) * A ** (m * A ** -n)}, 1e-10)
    for q in range(4):  # hidrograma unitario: NNLS de SciPy
        u = g.gamma(3, 1, 9) * np.exp(-np.arange(9) / 3)
        p = g.uniform(2, 15, 2 + q)
        Q = np.convolve(u, p) * (1 if q == 0 else 1 + .05 * g.normal(size=len(u) + len(p) - 1))
        Q = np.maximum(Q, 0)
        Z = np.zeros((len(Q), len(Q) - len(p) + 1))
        for i in range(Z.shape[0]):
            for j in range(Z.shape[1]):
                if 0 <= i - j < len(p):
                    Z[i, j] = p[i - j]
        x, _ = optimize.nnls(Z, Q)
        caso("hid.hu_medido", {"exceso": p, "directo": Q, "dt": 30, "area": 88}, {"qp": x.max(), "tp": (x.argmax() + 1) / 2, "lamina": x.sum() * 1800 / 88e3} | {f"tabla/hu/{i}/u": x[i] for i in range(len(x)) if x[i] > .01}, 1e-6, "NNLS de SciPy")
    for q in range(3):  # curva S: con duración múltiplo se compara con sumar hidrogramas desplazados
        u, k = g.gamma(4, 1, 10), q + 2
        n = np.convolve(u, np.ones(k)) / k
        caso("hid.curva_s", {"hu": u, "dt": 60, "nueva": k, "area": 3.6 * u.sum()}, {"qp": n.max(), "tp": n.argmax() + 1, "lamina": 1, "tabla/hu/3/n": n[3]}, 1e-9, "suma de hidrogramas desplazados")
    for q in range(3):  # separar
        t = np.arange(0, 97, 3.)
        Q = 5 - .01 * t + U(40, 90) * np.exp(-((np.log(np.maximum(t - 9, 1e-9) / 14)) ** 2) / .5) * (t > 9)
        A, P, met = U(50, 400), 60, ["recta", "constante", "variable"][q]
        kp = Q.argmax()
        i0 = np.where(t == 9)[0][0]
        i1 = min(len(t) - 1, int(np.searchsorted(t, t[kp] + 24 * .827 * A ** .2 - 1e-9)))
        if met == "constante":
            i1 = next((i for i in range(kp, len(t)) if Q[i] <= Q[i0]), len(t) - 1)
            b = np.full(i1 - i0 + 1, Q[i0])
        elif met == "recta":
            b = np.interp(t[i0:i1 + 1], [t[i0], t[i1]], [Q[i0], Q[i1]])
        else:
            bp = Q[i0] + (Q[i0] - Q[0]) / (t[i0] - t[0]) * (t[kp] - t[i0])
            b = np.interp(t[i0:i1 + 1], [t[i0], t[kp], t[i1]], [Q[i0], bp, Q[i1]])
        e = Q[i0:i1 + 1] - np.minimum(b, Q[i0:i1 + 1])
        V = np.trapezoid(e, t[i0:i1 + 1]) * 3600
        L = V / A / 1000
        d = {"crecida": np.c_[t, Q], "area": A, "metodo": met, "inicio_crecida": 9}
        esp = {"volumen": V / 1e6, "lamina": L, "punta": e.max(), "fin": t[i1]}
        if L < P:
            d["lluvia"] = P
            cn = optimize.brentq(lambda c: (P - .2 * (25400 / c - 254)) ** 2 / (P + .8 * (25400 / c - 254)) - L, 25400 / (P / .2 + 254) + 1e-9, 100)
            esp |= {"nc": cn, "coeficiente": L / P}
        caso("hid.separar", d, esp, 1e-8)
    caso("hid.indice_w", {"lluvia": 55, "escorrentia": 21, "inicial": 7, "duracion": 4.5}, {"w": 27 / 4.5, "phi": 34 / 4.5}, 1e-12)
    for q in range(3):  # inicial y constante, minuto a minuto
        p, D, Ia, fc = g.gamma(1.2, 6, 10), 30, U(5, 25), U(1, 8)
        m = 3000
        fino = np.repeat(p / m, m)
        antes = np.cumsum(fino) - fino
        efe = np.where(antes >= Ia, np.maximum(0, fino - fc * .5 / m), 0).reshape(10, m).sum(1)
        caso("hid.inicial_constante", {"lluvia": p, "dt": D, "inicial": Ia, "constante": fc}, {"pe": efe.sum()}, 2e-3, "paso fino")
    for q in range(4):  # Horton con curve_fit
        fc, f0, k = U(5, 20), U(50, 150), U(1, 8)
        t = np.array([3, 6, 10, 15, 20, 30, 45, 60, 90, 120, 180.]) / 60
        ac = q % 2 == 1
        f = (lambda t, fc, f0, k: fc * t + (f0 - fc) / k * (1 - np.exp(-k * t))) if ac else (lambda t, fc, f0, k: fc + (f0 - fc) * np.exp(-k * t))
        y = f(t, fc, f0, k) * (1 + .02 * g.normal(size=len(t)))
        o, _ = optimize.curve_fit(f, t, y, [fc, f0, k], xtol=1e-14, ftol=1e-14, maxfev=20000)
        caso("hid.horton_ajuste", {"dato": "acumulada" if ac else "velocidad", "ensayo": np.c_[t * 60, y]}, dict(zip(("fc", "f0", "k"), o)), 1e-4, "curve_fit de SciPy")
    Q = g.uniform(1, 20, 12)
    k = (900 / 1300) ** .8 * 510 / 620
    caso("hid.traslado", {"caudales": Q, "area_estacion": 1300, "area_punto": 900, "lluvia_estacion": 620, "lluvia_punto": 510, "exponente": .8}, {"factor": k, "media": Q.mean() * k, "lamina": Q.mean() * k * 365.25 * 86400 / 900e3}, 1e-10)
    for q in range(3):  # cuencas vecinas
        n = 6
        xy, A, P = g.uniform(0, 80000, (n, 2)), g.uniform(300, 3000, n), g.uniform(300, 900, n)
        Qm = A * P ** 1.2 * 5e-6 * np.exp(.2 * g.normal(size=n))
        x0, a0, p0, e, po = np.array([40000, 42000.]), 1100., 540., 1. if q else .9, 2. if q < 2 else 1.
        def lleva(x, a, p, I, m):
            di = np.hypot(*(xy[I] - x).T)
            v = Qm[I] * (a / A[I]) ** e * (p / P[I] if m == 2 else 1)
            return v[di.argmin()] if m == 0 else np.average(v, weights=di ** -po)
        T = np.arange(n)
        err = [np.mean([abs(lleva(xy[i], A[i], P[i], T[T != i], m) / Qm[i] - 1) for i in T]) * 100 for m in range(3)]
        b = int(np.argmin(err))
        caso("hid.vecinas", {"estaciones": np.c_[xy, A, P, Qm, 2.5 * Qm, .7 * Qm, np.full(n, np.nan), np.full(n, np.nan), .3 * Qm], "este": x0[0], "norte": x0[1], "area": a0, "lluvia": p0, "exponente": e, "potencia": po},
             {"q": lleva(x0, a0, p0, T, b), "error": err[b], "q95": .3 * lleva(x0, a0, p0, T, b)} | {f"tabla/metodos/{m}/e": err[m] for m in range(3)}, 1e-9)
    guarda("campo")


def lluvias():
    for q in range(3):  # pluviograma: barrido fino contra el motor, que busca en los quiebres
        t = np.r_[0, np.cumsum(g.integers(3, 25, 14))].astype(float)
        p = np.r_[0, g.gamma(1, 3, 14)]
        ac = np.cumsum(p)
        A = lambda x: np.interp(x, t, ac)
        dur = [5, 15, 30, 60]
        s = np.arange(0, t[-1], .25)
        mx = [max(A(s[s + d <= t[-1] + 1e-9] + d) - A(s[s + d <= t[-1] + 1e-9])) for d in dur]
        n = math.ceil(t[-1] / 10)
        caso("met.pluviograma", {"dato": "acumulada", "registro": np.c_[t, ac], "dt": 10, "duraciones": dur}, {"total": ac[-1], "i_max": max(60 * np.diff(ac) / np.diff(t))} | {f"tabla/maximas/{i}/p": mx[i] for i in range(4)} | {f"tabla/hietograma/{i}/p": A(10 * i + 10) - A(10 * i) for i in range(n)}, 1e-9, "barrido cada 15 s")
    for q in range(3):  # altura-área: programación lineal, qué áreas tomar para llegar a X km²
        ne, nt = 5, 6
        a, P = g.uniform(30, 200, ne), g.gamma(1, 8, (nt, ne))
        D, At = [1, 3, 6], a.sum()
        f = [[t + 1, e + 1, P[t, e]] for t in range(nt) for e in range(ne)]
        esp = {}
        for j, d_ in enumerate(D):
            for i in (0, 6, 13, 19):
                X = At * (i + 1) / 20
                v = 0
                for s in range(nt - d_ + 1):
                    l = P[s:s + d_].sum(0)
                    r = optimize.linprog(-l, A_eq=[np.ones(ne)], b_eq=[X], bounds=[(0, z) for z in a])
                    v = max(v, -r.fun / X)
                esp[f"tabla/curvas/{i}/d{d_}"] = v
        caso("met.altura_area", {"areas": a, "lluvias": f, "duraciones": D}, esp, 1e-8, "programación lineal")
    dd, TT = np.array([10, 30, 60, 120, 360.]), np.array([2, 10, 50, 200.])
    I = np.array([[30 * (1 + .9 * math.log10(T)) * (d / 10) ** -.62 for d in dd] for T in TT])
    f = [[dd[j], TT[i], I[i, j]] for i in range(4) for j in range(5)]
    for d_, T in ((45, 25), (10, 50), (200, 120)):
        v = [math.exp(np.interp(math.log(d_), np.log(dd), np.log(I[i]))) for i in range(4)]
        y = stats.gumbel_r.ppf(1 - 1 / TT)
        caso("met.leer_idf", {"idf": f, "duracion": d_, "periodo": T}, {"i": np.interp(stats.gumbel_r.ppf(1 - 1 / T), y, v)}, 1e-9)
    # IDF del MTC
    caso("met.idf", {"origen_lluvia": "mtc", "p24": [[10, 50], [100, 80]], "duraciones": [60, 120, 300, 420, 1440]}, {"tabla/idf/0/T10": .25 * 50, "tabla/idf/1/T100": .31 * 80 / 2, "tabla/idf/2/T10": .5 * 50 / 5, "tabla/idf/3/T10": .6 * 50 / 7, "tabla/idf/4/T100": 80 / 24}, 1e-9, "coeficientes del manual del MTC")
    # Tormentas de Huff y con curva propia
    H = {1: "16 33 43 52 60 66 71 75 79 82 84 86 88 90 92 94 96 97 98", 2: "3 8 12 16 22 29 39 51 62 70 76 81 85 88 91 93 95 97 98", 3: "3 6 9 12 15 19 23 27 32 38 45 57 70 79 85 89 92 95 97", 4: "2 5 8 10 13 16 19 22 25 28 32 35 39 45 51 59 72 84 92"}
    for k, s in H.items():
        y, x = np.r_[0, [int(v) for v in s.split()], 100] / 100, np.linspace(0, 1, 21)
        n = 16
        b = 42 * np.diff(np.interp(np.arange(n + 1) / n, x, y))
        caso("met.tormenta", {"lluvia": 42, "forma": f"huff_{k}", "duracion": 8, "dt": 30}, {"total": 42, "mayor": b.max()} | {f"tabla/hietograma/{i}/p": b[i] for i in range(n)}, 1e-9, "Huff, Circular 173, tabla 3")
    c = [[0, 0], [10, 5], [35, 50], [70, 90], [100, 100]]
    b = 30 * np.diff(np.interp(np.arange(13) / 12 * 100, *zip(*c))) / 100
    caso("met.tormenta", {"lluvia": 30, "forma": "propia", "curva": c, "duracion": 6, "dt": 30}, {f"tabla/hietograma/{i}/p": b[i] for i in range(12)}, 1e-9)
    es = lambda T: .6108 * math.exp(17.27 * T / (T + 237.3))
    for q in range(3):  # evaporación
        T, hr, u, z, rs, ra = U(2, 28), U(30, 90), U(.5, 6), U(0, 4500), U(8, 24), U(28, 42)
        e0, ea = es(T), es(T) * hr / 100
        D, ga = 4098 * e0 / (T + 237.3) ** 2, .000665 * 101.3 * ((293 - .0065 * z) / 293) ** 5.26
        rn = .92 * rs - 4.903e-9 * (T + 273.16) ** 4 * (.34 - .14 * math.sqrt(ea)) * (1.35 * min(1, rs / ((.75 + 2e-5 * z) * ra)) - .35)
        E = max(0, D / (D + ga) * rn / 2.45 + ga / (D + ga) * 6.43 * (.5 + .54 * u) * (e0 - ea) / 2.45)
        caso("met.evaporacion", {"metodo": "penman", "t": T, "hr": hr, "u2": u, "z": z, "rs": rs, "ra": ra, "area": 12, "dias": 30}, {"e": E, "rn": rn, "volumen": E / 1000 * 30 * 12e4}, 1e-9)
        # Meyer en pulgadas de mercurio y millas por hora: E (pulg/día) = C(es − ea)(1 + u/10), C = 0.36 a 25 pies
        u25 = u * 2.23694 * (7.62 / 2) ** (1 / 7)
        caso("met.evaporacion", {"metodo": "meyer", "t": T, "hr": hr, "u2": u, "km": .36, "area": 1, "dias": 1}, {"e": .36 * (e0 - ea) * .2953 * (1 + u25 / 10) * 25.4}, 2.5e-2, "fórmula original en pulgadas de mercurio")
    caso("met.evaporacion", {"metodo": "balance", "lluvia": 42, "entra": 310000, "sale": 260000, "filtra": 9000, "cambio": -5000, "area": 45, "dias": 30}, {"lamina": 42 + 46000 / 450000 * 1000, "volumen": 42 * 450 + 46000}, 1e-9)
    caso("met.evaporacion", {"metodo": "dalton", "t": 21, "hr": 60, "u2": 3, "a": .5, "b": .2, "area": 1, "dias": 1}, {"e": 1.1 * .4 * es(21)}, 1e-9)
    caso("met.evaporacion", {"metodo": "tanque", "tanque": 7.1, "kp": .68, "area": 3, "dias": 31}, {"e": 7.1 * .68, "caudal": 7.1 * .68 / 1000 * 3e4 / 86.4}, 1e-9)
    c = np.array([[25, 27, 13, 1.3], [35, 24, 12, 1.45]])
    a = ((c[:, 1] - c[:, 2]) / 100 * c[:, 3] * c[:, 0] * 10).sum()
    p = .45 + .04 * (5 - 6.2)
    caso("met.agua_util", {"capas": c, "agotamiento": .45, "etc": 6.2, "eficiencia": 60}, {"adt": a, "afa": p * a, "intervalo": p * a / 6.2, "bruta": p * a / .6}, 1e-10)
    for P, t, e in ((720, 9.5, 1150), (1500, 22, 1400), (350, 16, 1300)):
        L = 300 + 25 * t + .05 * t ** 3
        la = 1 / (.8 + .14 * t)
        fi = e / P
        caso("met.etr_anual", {"lluvia": P, "temperatura": t, "etp": e, "area": 300}, {"turc": P if (P / L) ** 2 < .1 else P / math.sqrt(.9 + (P / L) ** 2), "coutagne": 1000 * (P / 1000 - la * (P / 1000) ** 2) if 1 / (8 * la) <= P / 1000 <= 1 / (2 * la) else None, "budyko": P * math.sqrt(fi * math.tanh(1 / fi) * (1 - math.exp(-fi)))}, 1e-10)
    for q in range(3):  # riego
        E, P = g.uniform(80, 160, 12), g.uniform(0, 300, 12)
        K = np.where(g.random((3, 12)) < .3, 0, g.uniform(.3, 1.2, (3, 12)))
        A = g.uniform(10, 300, 3)
        pe = np.where(P <= 250, P * (125 - .2 * P) / 125, 125 + .1 * P) if q == 0 else .6 * P if q == 1 else P
        ef, h = .8 * .9 * .6, [24, 12, 18][q]
        V = sum(A[k] * 1e4 * np.where(K[k] > 0, np.maximum(0, K[k] * E - pe), 0) / 1000 for k in range(3)) / ef
        Q = V / (np.array([31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31]) * h * 3600)
        d = {"clima": np.c_[E, P], "efectiva": ["usda", "porcentaje", "dada"][q], "cultivos": np.c_[A, K], "conduccion": 80, "distribucion": 90, "aplicacion": 60, "horas": h}
        if q == 1:
            d["parte"] = 60
        caso("met.riego", d, {"volumen": V.sum() / 1e6, "q_max": Q.max(), "mes": Q.argmax() + 1}, 1e-9)
    for q in range(4):  # anual, con pandas
        a0, n = 1995, 9
        M = g.gamma(2, 30, (n, 12))
        if q > 1:
            M[3, 5] = np.nan
        s = pd.Series(M.ravel(), pd.period_range(f"{a0}-01", periods=12 * n, freq="M"))
        y = s.index.year + ((s.index.month >= 9) if q % 2 == 0 else 0)
        cuenta = s.groupby(y).count()
        v = s.groupby(y).sum() if q in (0, 3) else (s * s.index.days_in_month).groupby(y).sum() / s.notna().mul(s.index.days_in_month).groupby(y).sum()
        v = v[cuenta >= 12]
        d = {"meses": np.c_[a0 + np.arange(n), M], "resumen": "suma" if q in (0, 3) else "media", "anio": "hidrologico" if q % 2 == 0 else "calendario", "meses_minimos": 12}
        if q % 2 == 0:
            d["mes_inicial"] = 9
        if q in (0, 3):
            d["completa"] = "no"
        caso("met.anual", d, {"media": v.mean(), "n": len(v), "desviacion": v.std(), "mayor": v.max()}, 1e-9, "pandas")
    guarda("lluvias")


def datos():
    import statsmodels.api as sm
    from statsmodels.stats.outliers_influence import variance_inflation_factor
    for q in range(3):
        x = g.gamma(3, 10, 40 + 20 * q)
        k = math.ceil(1 + 3.322 * math.log10(len(x))) if q < 2 else 7
        f, b = np.histogram(x, k)
        d = {"serie": x, "clases": "sturges" if q < 2 else "dado"}
        if q == 2:
            d["numero"] = 7
        caso("est.histograma", d, {"clases": k, "mediana": np.median(x)} | {f"tabla/clases/{i}/f": f[i] for i in range(k)} | {f"tabla/clases/{i}/b": b[i + 1] for i in range(k)}, 1e-9, "numpy.histogram")
        m, s, n = x.mean(), x.std(ddof=1), len(x)
        c = [90, 95, 99][q]
        lo, hi = stats.t.interval(c / 100, n - 1, m, s / math.sqrt(n))
        a, b = stats.chi2.ppf([.5 - c / 200, .5 + c / 200], n - 1)
        caso("est.intervalos", {"serie": x, "confianza": c, "error": 5}, {"media_min": lo, "media_max": hi, "variancia_min": (n - 1) * s * s / b, "variancia_max": (n - 1) * s * s / a, "n_pide": math.ceil((stats.norm.ppf(.5 + c / 200) * s / (.05 * m)) ** 2)}, 1e-8)
    for q in range(4):  # regresión múltiple con statsmodels
        n, p = 30, 1 + q
        X = g.normal(size=(n, p)) * g.uniform(1, 500, p) + g.uniform(-200, 200, p)
        y = 5 + X @ g.uniform(-2, 2, p) + 30 * g.normal(size=n)
        r = sm.OLS(y, sm.add_constant(X)).fit()
        T = np.full((n, 7), np.nan)
        T[:, 0], T[:, 1:1 + p] = y, X
        e = {"b0": r.params[0], "r2": r.rsquared, "r2_ajustado": r.rsquared_adj, "f": r.fvalue, "p": r.f_pvalue, "error": math.sqrt(r.mse_resid)}
        for j in range(p + 1):
            e |= {f"tabla/coeficientes/{j}/s": r.bse[j], f"tabla/coeficientes/{j}/t": r.tvalues[j], f"tabla/coeficientes/{j}/p": r.pvalues[j]}
        for j in range(p):
            e[f"b{j + 1}"] = r.params[j + 1]
            if p > 1:
                e[f"tabla/coeficientes/{j + 1}/vif"] = variance_inflation_factor(sm.add_constant(X), j + 1)
        caso("est.multiple", {"datos": T, "forma": "lineal"}, e, 1e-7, "statsmodels OLS", tol_abs={k: 1e-9 for k in e if k.endswith("/p") or k == "p"})
    gp = np.random.default_rng(71)
    for p in (1, 2, 3):  # forma potencial: statsmodels en logaritmos
        X = gp.lognormal(3, .6, (26, p))
        y = .4 * np.prod(X ** gp.uniform(.2, 1.1, p), 1) * np.exp(.1 * gp.normal(size=26))
        r = sm.OLS(np.log(y), sm.add_constant(np.log(X))).fit()
        T = np.full((26, 7), np.nan)
        T[:, 0], T[:, 1:1 + p] = y, X
        c = np.exp(r.fittedvalues)
        caso("est.multiple", {"datos": T, "forma": "potencial"}, {"b0": math.exp(r.params[0]), "r2": r.rsquared, "error": math.sqrt(r.mse_resid), "r2_y": 1 - ((y - c) ** 2).sum() / ((y - y.mean()) ** 2).sum()} | {f"b{j + 1}": r.params[j + 1] for j in range(p)}, 1e-7, "statsmodels OLS")
    for f in ("reciproca", "hiperbolica", "saturacion"):  # regresión simple: formas nuevas y polinomios
        x = np.sort(g.uniform(1, 20, 15))
        y = {"reciproca": 3 + 8 / x, "hiperbolica": 1 / (.1 + .05 * x), "saturacion": x / (.8 + .07 * x)}[f] * (1 + .01 * g.normal(size=15))
        X, Y = {"reciproca": (1 / x, y), "hiperbolica": (x, 1 / y), "saturacion": (x, x / y)}[f]
        if f == "saturacion":
            b, a = np.polyfit(1 / x, 1 / y, 1)[1], np.polyfit(1 / x, 1 / y, 1)[0]
        else:
            b, a = np.polyfit(X, Y, 1)
        caso("est.regresion", {"datos": np.c_[x, y], "forma": f}, {"a": a, "b": b}, 1e-8)
    for k in (2, 3, 4, 5):
        x = g.uniform(0, 30, 25)
        y = np.polyval(g.normal(size=k + 1) / 20. ** np.arange(k, -1, -1), x) + .05 * g.normal(size=25)
        p = np.polyfit(x, y, k)[::-1]
        caso("est.regresion", {"datos": np.c_[x, y], "forma": "polinomio", "grado": k}, {f"c{i}": p[i] for i in range(k + 1)}, 1e-5, "numpy.polyfit")
    x = g.gumbel(50, 12, 25)
    for f, a in (("weibull", 0), ("gringorten", .44), ("cunnane", .4), ("hazen", .5), ("blom", .375), ("chegodayev", .3)):
        P = stats.mstats.plotting_positions(x, a, a).data
        caso("est.posicion", {"serie": x, "formula": f}, {"t_max": 1 / (1 - P.max()), "mayor": x.max()}, 1e-9, "scipy.stats.mstats.plotting_positions")
    SP = {"normal": (30, 6), "lognormal": (3, .4), "gumbel": (24, 4), "log_gumbel": (3, .2), "gev": (24, 4, -.12), "gamma": (5, 6), "pearson3": (40, 10, 1.1), "log_pearson3": (1.4, .2, .5), "weibull": (30, 2.2), "exponencial": (5, 9), "pareto": (5, 9, .1), "logistica": (25, 4, -.1)}
    for D, p in SP.items():
        ln10 = D == "log_pearson3"
        d = {"normal": lambda: stats.norm(*p), "lognormal": lambda: stats.lognorm(p[1], 0, math.exp(p[0])), "gumbel": lambda: stats.gumbel_r(*p), "gev": lambda: stats.genextreme(p[2], p[0], p[1]), "gamma": lambda: stats.gamma(p[0], 0, p[1]), "pearson3": lambda: stats.pearson3(p[2], p[0], p[1]), "log_pearson3": lambda: stats.pearson3(p[2], p[0], p[1]),
             "weibull": lambda: stats.weibull_min(p[1], 0, p[0]), "exponencial": lambda: stats.expon(*p), "pareto": lambda: stats.genpareto(-p[2], p[0], p[1]), "logistica": lambda: __import__("lmoments3.distr", fromlist=["glo"]).glo(p[2], p[0], p[1]), "log_gumbel": lambda: stats.gumbel_r(*p)}[D]()
        tr = (lambda v: 10 ** v) if ln10 else math.exp if D == "log_gumbel" else float
        it = (lambda v: math.log10(v)) if ln10 else math.log if D == "log_gumbel" else float
        x0 = tr(d.ppf(.93))
        e = {"distribucion": D, "periodos": [2, 10, 100, 1000], "valor": x0} | {f"p{i + 1}": v for i, v in enumerate(p)}
        caso("est.conocidos", e, {"x": tr(d.ppf(.999)), "f": 93, "t": 1 / .07} | {f"tabla/periodos/{i}/x": tr(d.ppf(1 - 1 / T)) for i, T in enumerate((2, 10, 100))}, 1e-6, "SciPy")
    Q = g.gamma(4, 2, (25, 12))
    e = {}
    for p in (50, 75, 95):
        v = [np.quantile(Q[:, k], 1 - p / 100, method="weibull") for k in range(12)]
        e |= {f"p{p}": np.mean(v), f"tabla/persistencia/4/p{p}": v[4]}
    caso("est.persistencia", {"meses": np.c_[1990 + np.arange(25), Q], "persistencias": [50, 75, 95]}, e, 1e-9, "numpy.quantile, weibull")
    # Cópulas: la función C se escribe aparte y la densidad sale derivándola por diferencias; la gaussiana, con la normal bivariada de SciPy
    CO = {"gumbel": (lambda u, v, t: np.exp(-((-np.log(u)) ** t + (-np.log(v)) ** t) ** (1 / t)), (1.01, 15)), "clayton": (lambda u, v, t: (u ** -t + v ** -t - 1) ** (-1 / t), (.01, 20)), "frank": (lambda u, v, t: -np.log(1 + (np.exp(-t * u) - 1) * (np.exp(-t * v) - 1) / (np.exp(-t) - 1)) / t, (.05, 30)), "joe": (lambda u, v, t: 1 - ((1 - u) ** t + (1 - v) ** t - (1 - u) ** t * (1 - v) ** t) ** (1 / t), (1.01, 15))}
    for nom in ("gumbel", "clayton", "frank", "joe", "gaussiana"):
        n = 45
        z = g.multivariate_normal([0, 0], [[1, .7], [.7, 1]], n)
        X, Y = np.round(np.exp(4 + .4 * z[:, 0]), 2), np.round(20 + 6 * z[:, 1], 2)
        u, v = stats.rankdata(X) / (n + 1), stats.rankdata(Y) / (n + 1)
        marg = {}
        for k, w in (("x", X), ("y", Y)):  # AICc con SciPy
            b = []
            for D, fl in ((stats.norm, {}), (stats.lognorm, {"floc": 0}), (stats.gumbel_r, {}), (stats.gamma, {"floc": 0}), (stats.genextreme, {}), (stats.weibull_min, {"floc": 0})):
                pr = D.fit(w, **fl)
                if D is stats.genextreme:
                    o = optimize.minimize(lambda q: -D.logpdf(w, *q).sum() if q[2] > 0 else 1e9, pr, method="Nelder-Mead", options={"xatol": 1e-10, "fatol": 1e-10, "maxiter": 5000})
                    pr = o.x
                m = 3 if D is stats.genextreme else 2
                b.append((-2 * D.logpdf(w, *pr).sum() + 2 * m + 2 * m * (m + 1) / (n - m - 1), D, pr))
            marg[k] = min(b, key=lambda q: q[0])
        if nom == "gaussiana":
            x, y = stats.norm.ppf(u), stats.norm.ppf(v)
            L = lambda t: -(stats.multivariate_normal([0, 0], [[1, t], [t, 1]]).logpdf(np.c_[x, y]) - stats.norm.logpdf(x) - stats.norm.logpdf(y)).sum()
            lim = (-.99, .99)
            C = lambda a, b, t: float(stats.multivariate_normal([0, 0], [[1, t], [t, 1]], abseps=1e-10, releps=1e-10).cdf([stats.norm.ppf(a), stats.norm.ppf(b)])) if True else 0
        else:
            C, lim = CO[nom]
            h = 1e-4
            L = lambda t: -np.log((C(u + h, v + h, t) - C(u + h, v - h, t) - C(u - h, v + h, t) + C(u - h, v - h, t)) / (4 * h * h)).sum()
        t = optimize.minimize_scalar(L, bounds=lim, method="bounded", options={"xatol": 1e-9}).x
        x0, y0 = float(np.quantile(X, .95)), float(np.quantile(Y, .95))
        Fx, Fy = (marg[k][1].cdf(w, *marg[k][2]) for k, w in (("x", x0), ("y", y0)))
        c = float(C(Fx, Fy, t))
        # Kendall por simulación directa de la derivada: K(c) = c + ∫ P(V ≤ v(u)|u)du
        uu = np.linspace(c, 1, 4001)[1:-1]
        if nom == "gaussiana":
            uu = uu[::20]
        ce = []
        for a in uu:
            b = optimize.brentq(lambda s: C(a, s, t) - c, c * .999, 1 - 1e-12) if C(a, 1 - 1e-12, t) > c else 1
            ce.append((C(min(a + 1e-5, 1 - 1e-12), b, t) - C(a - 1e-5, b, t)) / (min(a + 1e-5, 1 - 1e-12) - a + 1e-5))
        K = c + np.trapezoid(np.r_[1, ce, ce[-1]], np.r_[c, uu, 1])
        caso("est.copula", {"pares": np.c_[X, Y], "x0": x0, "y0": y0, "copula": nom, "intervalo": 1}, {"tau": stats.kendalltau(X, Y).statistic, "theta": t, "t_y": 1 / (1 - Fx - Fy + c), "t_o": 1 / (1 - c), "t_x": 1 / (1 - Fx), "t_yy": 1 / (1 - Fy), "t_kendall": 1 / (1 - K)}, 2e-3 if nom != "gaussiana" else 5e-3, "SciPy; densidad por diferencias")
    # Pronóstico: los cinco métodos, escritos otra vez
    def patron(v, hasta, lg):
        w = np.log(v[:hasta]) if lg else v[:hasta]
        return np.array([w[k::12].mean() for k in range(12)]), np.array([w[k::12].std(ddof=1) for k in range(12)])
    def coef(z, t, h, p):
        I = range(p - 1, t - h + 1)
        return np.linalg.lstsq(np.array([z[i - p + 1:i + 1][::-1] for i in I]), np.array([z[i + h] for i in I]), rcond=None)[0]
    def espera(m, z, t, h, p):
        if m == 0:
            return 0.
        if m == 1:
            return z[t]
        if m == 2:
            return float(coef(z, t, h, p) @ z[t - p + 1:t + 1][::-1])
        if m == 3:
            c = [(np.linalg.norm(z[i - p + 1:i + 1] - z[t - p + 1:t + 1]), z[i + h]) for i in range(t - 12, p - 2, -12) if i + h <= t]
            if len(c) < 3:
                return 0.
            c.sort()
            k = max(3, int(math.floor(math.sqrt(len(c)) + .5)))
            w = 1 / np.arange(1, min(k, len(c)) + 1)
            return float(w @ [q[1] for q in c[:k]] / w.sum())
        s = 0
        for q in z[:t + 1]:
            s = .7 * s + .3 * q
        return s
    def crps(y, m, s):
        z = (y - m) / s
        return s * (z * (2 * stats.norm.cdf(z) - 1) + 2 * stats.norm.pdf(z) - 1 / math.sqrt(math.pi))
    for lg, H, p in ((True, 3, 3), (False, 2, 2)):
        n = 12 * 17
        z = [0.]
        for _ in range(n - 1):
            z.append(.65 * z[-1] + .7 * g.normal())
        es = np.tile(6 + 4 * np.cos(2 * np.pi * (np.arange(12) - 1.5) / 12), 17)
        v = np.round(es * np.exp(.4 * np.array(z)), 3) if lg else np.round(es + 2 * np.array(z), 3)
        t0 = n - 12 * 5 - 1
        E = {(m, h): [] for m in range(5) for h in range(1, H + 1)}
        CR = {k: [] for k in E}
        for t in range(60, n - 1):
            mu, sd = patron(v, t + 1, lg)
            w = ((np.log(v) if lg else v) - np.tile(mu, 17)) / np.tile(sd, 17)
            for h in range(1, H + 1):
                if t + h >= n:
                    continue
                for m in range(5):
                    f = espera(m, w, t, h, p)
                    if t > t0:
                        viejos = np.array(E[m, h][:len(E[m, h]) - h + 1])
                        CR[m, h].append(crps(w[t + h], f, math.sqrt((viejos ** 2).mean())))
                    E[m, h].append(w[t + h] - f)
        cm = [np.mean([np.mean(CR[m, h]) for h in range(1, H + 1)]) for m in range(5)]
        b = int(np.argmin(cm))
        mu, sd = patron(v, n, lg)
        w = ((np.log(v) if lg else v) - np.tile(mu, 17)) / np.tile(sd, 17)
        f, s = espera(b, w, n - 1, 1, p), math.sqrt(np.mean(np.square(E[b, 1])))
        inv = (lambda q: math.exp(mu[0] + sd[0] * q)) if lg else (lambda q: mu[0] + sd[0] * q)
        co = coef(w, n - 1, 1, p)
        caso("est.pronostico", {"meses": np.c_[2000 + np.arange(17), v.reshape(17, 12)], "adelanto": H, "escala": "log" if lg else "directa", "metodo": "mejor", "rezagos": p, "anios_prueba": 5},
             {"x1": inv(f), "x1_min": inv(f - 1.2815515655446004 * s), "x1_max": inv(f + 1.2815515655446004 * s), "crps": cm[b]} | {f"tabla/metodos/{m}/crps": cm[m] for m in range(5)} | {f"tabla/coeficientes/{j}/b": co[j] for j in range(p)}, 1e-7)
    # Series sintéticas: parámetros exactos; medias y desviaciones generadas, con la tolerancia del azar
    n = 25
    z, v = 0, []
    for i in range(12 * n):
        z = .6 * z + .8 * g.normal()
        v.append(round(float((6 + 4 * math.cos(2 * math.pi * (i % 12 - 1.5) / 12)) * math.exp(.35 * z)), 3))
    v = np.array(v)
    M = v.reshape(n, 12)
    cv = M.std(0, ddof=1) / M.mean(0)
    e, ab = {}, {}
    for k in range(12):
        a, b = (M[:, k - 1], M[:, k]) if k else (M[:-1, 11], M[1:, 0])
        r = np.corrcoef(a, b)[0, 1]
        ry = math.log(1 + r * cv[k - 1] * cv[k]) / math.sqrt(math.log(1 + cv[k - 1] ** 2) * math.log(1 + cv[k] ** 2))
        e |= {f"tabla/meses/{k}/mu": M[:, k].mean(), f"tabla/meses/{k}/s": M[:, k].std(ddof=1), f"tabla/meses/{k}/r": r, f"tabla/meses/{k}/ry": ry, f"tabla/meses/{k}/ms": M[:, k].mean(), f"tabla/meses/{k}/rs": r}
        ab |= {f"tabla/meses/{k}/ms": .03 * M[:, k].mean(), f"tabla/meses/{k}/rs": .04}
    D, k, mx = .7 * M.mean(0).mean(), 0, 0
    for i, q in enumerate(np.r_[v, v]):
        k = max(0, k + (D - q) * [31, 28.25, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31][i % 12] * .0864)
        mx = max(mx, k)
    caso("est.sinteticas", {"meses": np.c_[1980 + np.arange(n), M], "series": 400, "anios": 50, "demanda": 70, "semilla": 3}, e | {"embalse_medido": mx, "demanda": D}, 1e-8, tol_abs=ab)
    guarda("datos")


def escenarios():
    from lmoments3 import distr
    def k12(o, s):
        r, b = np.corrcoef(o, s)[0, 1], s.mean() / o.mean()
        c = (s.std() / s.mean()) / (o.std() / o.mean())
        return 1 - math.sqrt((r - 1) ** 2 + (b - 1) ** 2 + (c - 1) ** 2), r, b, c
    for q in range(3):
        o = np.where(g.random(800) < .4, g.gamma(.8, 8, 800), 0)
        s = np.where(g.random(800) < .8, o * g.uniform(.4, 1.5, 800), g.gamma(.5, 2, 800) * (g.random(800) < .3))
        o, s = np.round(o, 1), np.round(s, 1)
        k, r, b, c = k12(o, s)
        u = [1, .5, 5][q]
        A, F, P = ((o >= u) & (s >= u)).sum(), ((o < u) & (s >= u)).sum(), ((o >= u) & (s < u)).sum()
        caso("met.satelite", {"pares": np.c_[o, s], "umbral": u}, {"kge": k, "r": r, "beta": b, "gamma": c, "pod": A / (A + P), "far": F / (A + F), "csi": A / (A + F + P), "rmse": math.sqrt(((o - s) ** 2).mean()), "mae": abs(o - s).mean()}, 1e-9)
    # Sesgo
    n = 4 * 365 + 1
    f0 = dt.date(2011, 1, 1)
    mes = np.array([(f0 + dt.timedelta(i)).month - 1 for i in range(n)])
    f1 = dt.date(2041, 1, 1)
    mesf = np.array([(f1 + dt.timedelta(i)).month - 1 for i in range(n)])
    es = .5 + .45 * np.cos(2 * np.pi * (np.arange(n) - 40) / 365.25)
    Ft = lambda s, x: np.array([((s < v).sum() + (s <= v).sum()) / 2 / len(s) if (s == v).any() else np.nan for v in x])
    def prob(s, x):  # interpola entre las posiciones medias de los valores distintos
        w, c = np.unique(s, return_counts=True)
        ce = (np.cumsum(c) - c / 2) / len(s)
        ult, pri = np.cumsum(c) - .5, np.cumsum(c) - c + .5  # última y primera posición de cada valor
        if x in w:
            return ce[np.searchsorted(w, x)]
        if x < w[0]:
            return .5 / len(s)
        if x > w[-1]:
            return 1 - .5 / len(s)
        i = np.searchsorted(w, x)
        return (ult[i - 1] + (x - w[i - 1]) / (w[i] - w[i - 1])) / len(s)
    Q = lambda s, p: np.quantile(s, p, method="hazen")
    for var in ("lluvia", "temperatura"):
        ll = var == "lluvia"
        if ll:
            o = np.round(np.where(g.random(n) < .15 + .5 * es, g.gamma(.9, 3 + 6 * es), 0), 1)
            x = np.round(np.where(g.random(n) < .25 + .6 * es, g.gamma(.8, 2 + 4 * es), 0), 1)
            fu = np.round(np.where(g.random(n) < .2 + .6 * es, g.gamma(.8, 2.5 + 5 * es), 0), 1)
        else:
            o = np.round(10 + 3 * es + 2 * g.normal(size=n), 2)
            x = np.round(8 + 5 * es + 2.6 * g.normal(size=n), 2)
            fu = np.round(10.5 + 5 * es + 2.8 * g.normal(size=n), 2)
        for met in ("escala", "variancia", "cuantiles", "gamma", "qdm"):
            c = np.zeros(n)
            for m in range(12):
                a, b, I = o[mes == m], x[mes == m], np.where(mesf == m)[0]
                w, ff = fu[I], fu[mesf == m]
                if met == "escala":
                    y = w * a.mean() / b.mean() if ll else w + a.mean() - b.mean()
                elif met == "variancia" or (met == "gamma" and not ll):
                    if ll:
                        cvb = lambda e: (b ** e).std(ddof=1) / (b ** e).mean() - a.std(ddof=1) / a.mean()
                        e = optimize.brentq(cvb, .1, 5, xtol=1e-13)
                        y = a.mean() / (b ** e).mean() * w ** e
                    else:
                        y = a.mean() + (w - b.mean()) * a.std(ddof=1) / b.std(ddof=1)
                elif met == "cuantiles":
                    y = np.array([(v * a.max() / b.max() if ll else v + a.max() - b.max()) if v > b.max() else ((0 if ll else v + a.min() - b.min()) if v < b.min() else Q(a, prob(b, v))) for v in w])
                elif met == "gamma":
                    h = a[a >= .1]
                    so = np.sort(b)
                    co = max(0, (so[len(b) - len(h)] + so[len(b) - len(h) - 1]) / 2)
                    hm = b[b > co]
                    go, gm = distr.gam.lmom_fit(h), distr.gam.lmom_fit(hm)
                    y = np.array([0 if v <= co else stats.gamma.ppf(np.clip(stats.gamma.cdf(v, gm["a"], 0, gm["scale"]), 1e-9, 1 - 1e-7), go["a"], 0, go["scale"]) for v in w])
                else:
                    T = np.array([prob(ff, v) for v in w])
                    qm, qo = Q(b, T), Q(a, T)
                    y = np.where(qm > 0, qo * w / np.where(qm > 0, qm, 1), qo) if ll else qo + w - qm
                c[I] = y
            caso("met.sesgo", {"variable": var, "inicio": 20110101, "estacion": o, "modelo": x, "aplicar": fu, "inicio_aplicar": 20410101, "metodo": met, "por_mes": "si"},
                 {"media_con": c.mean(), "media_sin": fu.mean()} | {f"tabla/corregida/{i}/c": c[i] for i in (3, 40, 222, 700, 1300)}, 2e-4 if met == "gamma" else 1e-8, f"{var}, {met}")
    # Cambio climático
    K = 7
    A = np.stack([g.uniform(.5, 120, (K, 12)), g.uniform(.5, 120, (K, 12)), g.uniform(5, 15, (K, 12)), g.uniform(8, 20, (K, 12))], -1)
    dp = np.clip(A[..., 1] / A[..., 0] - 1, -1, 2) * 100
    dT = A[..., 3] - A[..., 2]
    P, T = np.round(g.gamma(1, 5, 500), 1), np.round(g.normal(12, 2, 500), 1)
    me = np.array([(dt.date(2015, 3, 10) + dt.timedelta(i)).month - 1 for i in range(500)])
    fp, ft = 1 + np.median(dp, 0) / 100, np.median(dT, 0)
    an = 100 * (A[..., 1].sum(1) / A[..., 0].sum(1) - 1)
    caso("met.cambio_climatico", {"modelos": [[k + 1, m + 1, *A[k, m]] for k in range(K) for m in range(12)], "tope": 200, "inicio": 20150310, "lluvia": P, "temperatura": T},
         {"lluvia": np.median(an), "lluvia_min": an.min(), "temperatura": np.median(dT.mean(1)), "serie": 100 * ((P * fp[me]).sum() / P.sum() - 1), "tabla/futuro/100/pf": P[100] * fp[me[100]], "tabla/futuro/321/tf": T[321] + ft[me[321]], "tabla/cambio/0/p": np.median(dp[:, 0])}, 1e-9)
    # El Niño: episodios por recorrido de pandas; Spearman de SciPy sobre los residuos
    for q in range(2):
        N = 35
        z = [0.]
        for _ in range(12 * N - 1):
            z.append(.92 * z[-1] + .38 * g.normal())
        x = np.round(z, 2)
        I = pd.Series(x).rolling(3, center=True).mean().values if q == 0 else x
        S = np.round(50 + 15 * np.roll(np.nan_to_num(I), 2) + 20 * g.normal(size=12 * N), 1)
        def epis(c):
            n, r = 0, 0
            for v in np.r_[c, False]:
                r = r + 1 if v else (n := n + (r >= 3), 0)[1]
            return n
        filas = []
        for m in range(12):
            for l in range(5):
                t = np.arange(m, 12 * N, 12)
                t = t[(t - l >= 0)]
                t = t[~np.isnan(I[t - l])]
                u, v = I[t - l], S[t]
                det = lambda y: y - np.polyval(np.polyfit(t, y, 1), t)
                r = stats.spearmanr(det(u), det(v)).statistic
                T = r * math.sqrt((len(t) - 3) / (1 - r * r))
                filas.append((m, l, r, 2 * stats.t.sf(abs(T), len(t) - 3)))
        p = np.array([f[3] for f in filas])
        pc = stats.false_discovery_control(p)
        b = max(filas, key=lambda f: abs(f[2]))
        caso("met.el_nino", {"dato": "anomalia" if q == 0 else "icen", "indice": np.c_[1980 + np.arange(N), x.reshape(N, 12)], "serie": np.c_[1980 + np.arange(N), S.reshape(N, 12)], "rezago": 4, "permutaciones": 99},
             {"calidos": epis(I > .4), "frios": epis(I < -1), "mejor": b[2], "mejor_mes": b[0] + 1, "mejor_rezago": b[1], "significativas": (pc < .05).sum(), "tabla/relacion/7/r": filas[7][2], "tabla/relacion/7/p": p[7], "tabla/relacion/7/q": pc[7]}, 1e-8, "SciPy")
    # Sequía de la lluvia al río
    N = 30
    es = 30 + 28 * np.cos(2 * np.pi * (np.arange(12 * N) % 12 - 1.5) / 12)
    p = np.round(g.gamma(3, es / 3) + 1, 1)
    s, qq = 50, []
    for v in p:
        s = .75 * s + v
        qq.append(round(.02 * s + .2 * g.random(), 3))
    qq = np.array(qq)
    def nor(x, dis, k):
        a = np.r_[np.full(k - 1, np.nan), np.convolve(x, np.ones(k))[k - 1:len(x)]]
        o = np.full(len(x), np.nan)
        for m in range(12):
            J = np.arange(m, len(x), 12)
            J = J[~np.isnan(a[J])]
            w = a[J]
            if dis == "emp":
                F = (stats.rankdata(w) - .44) / (len(w) + .12)
            else:
                c, _, e = stats.gamma.fit(w, floc=0)
                F = stats.gamma.cdf(w, c, 0, e)
            o[J] = np.clip(stats.norm.ppf(F), -3.09, 3.09)
        return o
    Sq = nor(qq, "emp", 1)
    KM = 12
    r = [np.corrcoef(nor(p, "gam", k)[KM - 1:], Sq[KM - 1:])[0, 1] for k in range(1, KM + 1)]
    caso("met.sequia_rio", {"lluvia": np.c_[1985 + np.arange(N), p.reshape(N, 12)], "caudal": np.c_[1985 + np.arange(N), qq.reshape(N, 12)], "escala_maxima": KM, "umbral": 1}, {"meses": int(np.argmax(r)) + 1, "correlacion": max(r), "tabla/escalas/0/r": r[0], "tabla/escalas/7/r": r[7]}, 1e-4, "SciPy")
    guarda("escenarios")


def propios():
    # Ajustar mi ecuación: curve_fit
    for q in range(3):
        n = 30
        x1, x2 = g.uniform(1, 50, n), g.uniform(1, 9, n)
        if q == 0:
            f, ec, p0 = (lambda X, a, b, c: a * X[0] ** b * X[1] ** c), "y = a*x1^b*x2^c", [1, 1, 1]
            y = f((x1, x2), .8, .7, 1.2)
        elif q == 1:
            f, ec, p0 = (lambda X, a, b: a * X[0] / (b + X[0])), "a*x1/(b + x1)", [30, 10]
            y = f((x1, x2), 42, 9)
        else:
            f, ec, p0 = (lambda X, a, k, c: a * np.exp(-k * X[0]) + c * X[1]), "a*exp(-k*x1) + c*x2", [10, .1, 1]
            y = f((x1, x2), 25, .15, 2)
        y = y * (1 + .05 * g.normal(size=n))
        o, cov = optimize.curve_fit(f, (x1, x2), y, p0, xtol=1e-15, ftol=1e-15, gtol=1e-15, maxfev=50000)
        nom = ["abc", "ab", "akc"][q]
        T = np.full((n, 6), np.nan)
        T[:, 0], T[:, 5] = x1, y
        if q != 1:
            T[:, 1] = x2
        ss = ((y - f((x1, x2), *o)) ** 2).sum()
        ec_ = 0
        for i in range(n):
            k = np.arange(n) != i
            oo, _ = optimize.curve_fit(f, (x1[k], x2[k]), y[k], o, xtol=1e-15, ftol=1e-15, maxfev=50000)
            ec_ += (y[i] - f((x1[i], x2[i]), *oo)) ** 2
        v = ((y - y.mean()) ** 2).sum()
        caso("mod.ecuacion", {"ecuacion": ec, "datos": T, "remuestreos": 50}, {f"c_{a}": b for a, b in zip(nom, o)} | {"r2": 1 - ss / v, "r2_cruzada": 1 - ec_ / v} | {f"tabla/coeficientes/{i}/s": math.sqrt(cov[i, i]) for i in range(len(o))}, 1e-4, "curve_fit de SciPy")
    # Incertidumbre: momentos exactos de un producto y de una suma de variables independientes
    mC, vC = (.25 + .35 + .5) / 3, (.25 ** 2 + .35 ** 2 + .5 ** 2 - .25 * .35 - .25 * .5 - .35 * .5) / 18
    mI, vI, mA, vA = 32, 36, 8.4, .3 ** 2
    m = mC * mI * mA / 3.6
    va = ((vC + mC ** 2) * (vI + mI ** 2) * (vA + mA ** 2) - (mC * mI * mA) ** 2) / 3.6 ** 2
    st = lambda v, mu: (v * ((vC + mC ** 2) * (vI + mI ** 2) * (vA + mA ** 2)) / (v + mu ** 2)) / 3.6 ** 2 / va * 100
    caso("mod.formula", {"ecuacion": "Q = C*I*A/3.6", "variables": "C = triangular(0.25, 0.35, 0.5)\nI = lognormal(32, 6)\nA = normal(8.4, 0.3)", "muestras": 20000}, {"media": m, "desviacion": math.sqrt(va), "st_C": st(vC, mC), "st_I": st(vI, mI), "st_A": st(vA, mA)}, 1e-2, "solución exacta", tol_abs={"st_C": 2, "st_I": 2, "st_A": 1})
    caso("mod.formula", {"ecuacion": "2*a - b + c", "variables": "a = normal(5, 1); b = uniforme(0, 6); c = 10 # fijo", "muestras": 20000, "limite": 17}, {"media": 17, "desviacion": math.sqrt(4 + 3), "st_a": 100 * 4 / 7, "st_b": 100 * 3 / 7, "pasa": 50}, 5e-3, "solución exacta", tol_abs={"st_a": 1.5, "st_b": 1.5, "pasa": 1})
    # Mi modelo: el mismo modelo escrito en Python
    n = 900
    P = np.round(np.where(g.random(n) < .4, g.gamma(.8, 9, n), 0), 2)
    E = np.round(3.2 + np.cos(2 * np.pi * np.arange(n) / 365), 2)
    S, R, Q = 75., 8., []
    for p, e in zip(P, E):
        w = p * (S / 150) ** 1.7
        et = e * min(1, S / 90)
        S = S + p - w - et
        if S < 0:
            et, S = et + S, 0.
        d = .04 * S if S > 30 else 0.
        S -= d
        R += d
        qb = .07 * R
        R -= qb
        Q.append(w + qb)
    Q = np.array(Q)
    A = 200.
    obs = np.round(Q * A / 86.4 * (1 + .1 * g.normal(size=n)), 4)
    w = 100
    o = obs[w:] * 86.4 / A
    s = Q[w:]
    nse = 1 - ((o - s) ** 2).sum() / ((o - o.mean()) ** 2).sum()
    r = np.corrcoef(o, s)[0, 1]
    txt = """# ejemplo de la prueba
parametro M = 150 [50, 500]
parametro b = 1.7 [1, 4]
parámetro kr = 0.07 [0.001, 0.5]
estado S = 0.5*M
estado R = 8
W = P*(S/M)^b
ET = E*min(1, S/90)
S = S + P - W - ET
ET = si(S < 0, ET + S, ET)
S = max(0, S)
D = si(S > 30, 0.04*S, 0)
S = S - D
R = R + D
Qb = kr*R
R = R - Qb
Q = W + Qb"""
    caso("mod.propio", {"series": np.c_[P, E, obs], "area": A, "modelo": txt, "hacer": "simular", "nieve": "no", "calentamiento": w},
         {"nse": nse, "kge": 1 - math.sqrt((r - 1) ** 2 + (s.std() / o.std() - 1) ** 2 + (s.mean() / o.mean() - 1) ** 2), "medio": s.mean() * A / 86.4, "tabla/caudal/500/s": Q[500] * A / 86.4, "cierre": 0}, 1e-9, "el mismo modelo en Python", tol_abs={"cierre": 1e-6})
    # Control de lluvia y caudal
    n = 365 * 9 + 3
    f0 = dt.date(2008, 1, 1)
    F = [f0 + dt.timedelta(i) for i in range(n)]
    es = .5 + .5 * np.cos(2 * np.pi * (np.arange(n) - 45) / 365.25)
    P = np.round(np.where(g.random(n) < .1 + .5 * es, g.gamma(1, 2 + 7 * es), 0), 1)
    E = np.round(3 + .5 * np.cos(2 * np.pi * (np.arange(n) - 320) / 365.25), 2)
    S, Q = 60., []
    for i, (p, e) in enumerate(zip(P, E)):
        a = (.2 if F[i].year < 2013 else .08) * (Pant := P[i - 1] if i else 0)
        S += p - a
        S -= min(S, e * S / (S + 70))
        b = .012 * S
        S -= b
        Q.append(max(0, a + b))
    Q = np.round(np.array(Q) * 500 / 86.4, 4)
    d = pd.DataFrame({"p": P, "e": E, "q": Q * 86.4 / 500}, pd.to_datetime(F))
    ah = d.index.year + (d.index.month >= 9)
    G = d.groupby(ah).agg(["sum", "count"])
    G = G[G["p"]["count"] >= 350]
    an = pd.DataFrame({k: G[k]["sum"] * 365.25 / G[k]["count"] for k in "peq"})
    C = an.q.mean() / an.p.mean()
    fi = an.e.mean() / an.p.mean()
    om = optimize.brentq(lambda w: 1 + fi - (1 + fi ** w) ** (1 / w) - (1 - C), 1.0001, 60)
    su = np.maximum(0, np.diff(d.q.values))
    co = [np.corrcoef(P[1:n - l], su[l:])[0, 1] for l in range(11)]
    caso("mod.control", {"series": np.c_[P, E, Q], "area": 500, "inicio": 20080101, "mes_inicial": 9}, {"coeficiente": C, "lluvia": an.p.mean(), "anios": len(an), "aridez": fi, "omega": om, "desfase": int(np.argmax(co)), "correlacion": max(co)}, 1e-8, "pandas")
    guarda("propios")


if __name__ == "__main__":
    campo()
    lluvias()
    datos()
    escenarios()
    propios()
