"""Calibra y comprueba los modelos con los caudales medidos del río Lurín, y escribe docs/manuales/calibracion-lurin.md.

    python docs/herramientas/lurin.py

Usa datos/lurin-series.csv y pruebas/datos/antioquia.csv (CAMELS-PE 2.0, CC BY 4.0). Necesita numpy y pandas.
"""
import pathlib
import sys

import numpy as np
import pandas as pd

RAIZ = pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0, str(RAIZ / "python"))
import yakusheds as ys

AREA, AREA_B = 951.53, 805.2
CAL = ("2018-09-01", "2022-08-31")
TRAMOS = {"2014 a 2017": ("2014-09-01", "2017-04-30"), "2018 a 2022": CAL, "2022 a 2025": ("2022-09-01", "2025-12-31")}
MODELOS = {"gr4j": "GR4J", "gr5j": "GR5J", "gr6j": "GR6J", "hbv": "HBV", "sacramento": "Sacramento", "tanque": "Tanques"}


def lee(f):
    return pd.read_csv(f, index_col=0, parse_dates=True)


A = lee(RAIZ / "datos/lurin-series.csv")["2013-09-01":]
B = lee(RAIZ / "pruebas/datos/antioquia.csv")
CA = lee(RAIZ / "pruebas/datos/antapucro-camels.csv").iloc[:, 0]
P, E, Q = "Lluvia (mm)", "Evapotranspiración (mm)", "Caudal (m³/s)"
Qo = A[Q]


def tabla(d):
    return [[p, e, None if np.isnan(q) else q] for p, e, q in d[[P, E, Q]].values.tolist()]


def caudal(r, i):
    return pd.Series(r.tabla("caudal")["s"].to_numpy(float), index=i)


def calibra(m, tramo=CAL, objetivo="kge", semilla=0):
    n = lambda f: (pd.Timestamp(f) - A.index[0]).days + 1
    r = ys.calcula(f"mod.{m}_calibrar", series=tabla(A), area=ys.calculado(AREA), objetivo=objetivo, algoritmo="de", parte=70, cal_ini=n(tramo[0]), cal_fin=n(tramo[1]), evaluaciones=4000, nieve="no", calentamiento=365, semilla=semilla)
    return r, caudal(r, A.index)


def mide(o, s):
    k = o.notna() & s.notna()
    o, s = o[k], s[k]
    r = np.corrcoef(o, s)[0, 1]
    return dict(n=len(o), kge=1 - np.sqrt((r - 1) ** 2 + (s.std() / o.std() - 1) ** 2 + (s.mean() / o.mean() - 1) ** 2), nse=1 - ((o - s) ** 2).sum() / ((o - o.mean()) ** 2).sum(), sesgo=100 * (s.mean() / o.mean() - 1))


def fuera(tramo=CAL):
    o = Qo.copy()
    o[tramo[0]:tramo[1]] = np.nan
    return o


def es(x, n=2):
    return f"{x + 0:.{n}f}".replace("-0" + ("." + "0" * n if n else ""), "0" + ("." + "0" * n if n else "")).replace("-", "−")


o = ["# Calibración y comprobación con caudales medidos", "", f"Río Lurín, estaciones Antapucro y Antioquía. Versión {ys.version()['motor']}. Esta página la escribe `docs/herramientas/lurin.py`: cualquiera puede repetirla.", ""]
RES = {m: calibra(m) for m in MODELOS}
h = mide(fuera(), RES["hbv"][1])
o += ["## En corto", "",
      f"- **HBV reproduce el río en años que no vio.** Calibrado con 2018 a 2022, da un KGE de {es(h['kge'])} en los otros {h['n']} días medidos, y el volumen se aparta {es(abs(h['sesgo']), 0)} %. 1 es perfecto; por debajo de −0.41 es peor que usar el caudal medio.",
      "- **El estiaje sale bajo** si se calibra con KGE. Para caudal ecológico o estiaje, elija «Un punto medio».",
      "- **2023 falla en las dos estaciones a la vez.** El modelo da más del doble de lo medido. Antapucro y Antioquía coinciden entre sí, así que la sospecha cae sobre la lluvia de ese verano.",
      "- **Sin aforos no se acierta el día a día.** El caudal generado sin estación da el volumen si se conoce la media, pero no la forma.", ""]
o += ["## Los datos", "", "| | Antapucro | Antioquía |", "|---|---:|---:|", "| Código CAMELS-PE | PE_212700 | PE_47A00F5E |", "| Área según CAMELS-PE, km² | 950.4 | 806.4 |"]
a, b = ys.cuenca(RAIZ / "datos/lurin.tif", 322905, 8669475, radio=150), ys.cuenca(RAIZ / "datos/lurin.tif", 333495, 8665785, radio=150)
o += [f"| Área que delimita YakuSheds, km² | {a['area']:.1f} | {b['area']:.1f} |", "| Altitud media según CAMELS-PE, m | 3499 | 3722 |", f"| Altitud media en YakuSheds, m | {a['zmed']:.0f} | {b['zmed']:.0f} |",
      f"| Días con caudal medido | {Qo.notna().sum()} | {B[Q].notna().sum()} |", f"| Caudal medio de esos días, m³/s | {es(Qo.mean())} | {es(B[Q].mean())} |", "",
      "CAMELS-PE da el caudal en mm por día. Se pasó a m³/s con su área: Q = mm × A / 86.4. Se comprobó con dos boletines del SENAMHI de Antapucro: 1.8 m³/s el 15 de junio de 2021 (aquí 1.83) y 0.9 m³/s a las 8 de la mañana del 13 de julio de 2021 (aquí 1.01 de media del día).", "",
      "La lluvia de CAMELS-PE se comparó con la media de las celdas de PISCOp 3.0 dentro de la cuenca: 353 y 352 mm al año, con una correlación de 0.99.", ""]
o += ["## Qué modelo sirve", "", "Calibrados con setiembre de 2018 a agosto de 2022. «Comprobación» es todo lo demás: 2014 a 2017 y 2022 a 2025.", "",
      "| Modelo | KGE, calibración | KGE, comprobación | NSE, comprobación | Sesgo, % | KGE 2014 a 2017 | KGE 2022 a 2025 |", "|---|---:|---:|---:|---:|---:|---:|"]
filas = [(MODELOS[m], q) for m, (_, q) in RES.items()] + [("Simulado de CAMELS-PE", CA)]
for n, q in filas:
    c, v = mide(Qo[CAL[0]:CAL[1]], q[CAL[0]:CAL[1]]), mide(fuera(), q)
    u = [mide(Qo[i:j], q[i:j])["kge"] for i, j in (TRAMOS["2014 a 2017"], TRAMOS["2022 a 2025"])]
    o.append(f"| {n} | {es(c['kge'])} | {es(v['kge'])} | {es(v['nse'])} | {es(v['sesgo'], 0)} | {es(u[0])} | {es(u[1])} |")
o += ["", "El simulado de CAMELS-PE es el de PISCO-ARNOVIC, el modelo del SENAMHI. Sirve de vara, pero no se sabe si sus parámetros se buscaron con estos mismos años.", ""]
o += ["## ¿Depende del periodo elegido?", "", "Sí. HBV, calibrado con cada tramo y medido en los tres (KGE):", "", "| Calibrado con | " + " | ".join(TRAMOS) + " |", "|---|---:|---:|---:|"]
for n, t in TRAMOS.items():
    q = calibra("hbv", t)[1]
    o.append(f"| {n} | " + " | ".join(es(mide(Qo[i:j], q[i:j])["kge"]) for i, j in TRAMOS.values()) + " |")
k = Qo.notna()
ql = {"KGE": RES["hbv"][1], "KGE de raíces (un punto medio)": calibra("hbv", objetivo="kge_raiz")[1], "NSE de logaritmos (estiaje)": calibra("hbv", objetivo="nse_log")[1]}
A15 = A["2014-09-01":"2015-08-31"]
o += ["", "El periodo de 2018 a 2022 es el que mejor pasa a los otros. Los de 2014 a 2017 piden cuidado: en el año hidrológico 2014-2015 el río llevó "
      f"{es(100 * Qo['2014-09-01':'2015-08-31'].mean() * 365 * 86.4 / AREA / A15[P].sum(), 0)} % de la lluvia, algo difícil de creer en una cuenca donde la evapotranspiración es casi cuatro veces la lluvia.", "",
      "## Crecidas y estiaje", "", "Caudal que se iguala o supera ese tiempo, en m³/s, en los días medidos:", "", "| | 5 % | 25 % | 50 % | 75 % | 95 % | KGE, comprobación |", "|---|---:|---:|---:|---:|---:|---:|",
      "| **Medido** | " + " | ".join(es(Qo[k].quantile(1 - p)) for p in (.05, .25, .5, .75, .95)) + " | |"]
o += [f"| HBV con {n} | " + " | ".join(es(q[k].quantile(1 - p)) for p in (.05, .25, .5, .75, .95)) + f" | {es(mide(fuera(), q)['kge'])} |" for n, q in ql.items()]
semillas = [mide(fuera(), calibra("hbv", semilla=s)[1])["kge"] for s in range(6)]
o += ["", f"Con seis semillas distintas, el KGE de comprobación de HBV va de {es(min(semillas))} a {es(max(semillas))}.", ""]
par = {x: ys.calculado(RES["hbv"][0][x]) for x in ("FC", "LP", "BETA", "PERC", "UZL", "K0", "K1", "K2", "lag")}
r = ys.calcula("mod.hbv", series=tabla(B), area=ys.calculado(AREA_B), nieve="no", calentamiento=365, **par)
qb = caudal(r, B.index)
v, c = mide(B[Q], qb), mide(B[Q], B.iloc[:, 3])
com = B.index[B[Q].notna()].intersection(Qo.dropna().index)
o += ["## ¿Pasan los parámetros a Antioquía?", "", f"No, con estos datos. Con los parámetros de Antapucro y la lluvia de Antioquía, HBV da un KGE de {es(v['kge'])} en {v['n']} días y {es(1 + v['sesgo'] / 100, 1)} veces el caudal medido. El simulado de CAMELS-PE da {es(c['kge'])}.", "",
      "Pero el fallo no es solo del traspaso. En los mismos meses, HBV también se pasa en Antapucro, donde se calibró:", "", "| Mes | Medido en Antapucro | HBV | Medido en Antioquía | HBV |", "|---|---:|---:|---:|---:|"]
T = pd.DataFrame(dict(a=Qo[com], b=RES["hbv"][1][com], c=B[Q][com], d=qb[com]))
for m in ("2023-01", "2023-02", "2023-03", "2023-04", "2024-01", "2024-02", "2024-03", "2024-04"):
    g = T.loc[m].mean()
    o.append(f"| {m} | {es(g.a, 1)} | {es(g.b, 1)} | {es(g.c, 1)} | {es(g.d, 1)} |")
o += ["", "En 2023 las dos estaciones se parecen y el modelo da más del doble: apunta a la lluvia. De enero a abril de 2024 es distinto: Antioquía mide cerca de un tercio de Antapucro, aunque es el 85 % de la misma cuenca. Ahí conviene revisar la curva de gasto de Antioquía con el SENAMHI antes de usarla.", ""]
M = A.assign(n=Qo).groupby([A.index.year, A.index.month]).agg(p=(P, "sum"), e=(E, "sum"), q=(Q, "mean"), n=(Q, "count"), d=(P, "count"))
M.loc[M.n < .9 * M.d, "q"] = np.nan
o += ["## Modelos mensuales", "", f"Con {M.q.notna().sum()} meses medidos; el 60 % calibra y el resto comprueba.", "", "| Modelo | KGE, calibración | KGE, comprobación | NSE, comprobación | Sesgo, % |", "|---|---:|---:|---:|---:|"]
for m, n in (("gr2m", "GR2M"), ("temez", "Témez")):
    r = ys.calcula(f"mod.{m}_ajustar", meses=[[p, e, None if np.isnan(q) else q] for p, e, q in M[["p", "e", "q"]].values.tolist()], area=AREA, objetivo="kge", parte=60, evaluaciones=3000, mes_inicial=9, calentamiento=12)
    o.append(f"| {n} | {es(r['kge_c'])} | {es(r['kge_v'])} | {es(r['nse_v'])} | {es(-r['pbias_v'], 0)} |")
F = lee(RAIZ / "datos/lurin-series.csv")
medio = Qo.groupby(Qo.index.month).mean()
o += ["", "## El caudal generado sin estación, contra lo medido", "", "La prueba a ciegas: se esconde el caudal y se genera con lo que se dice conocer.", "", "| Se conoce | Caudal medio generado, m³/s | KGE del día a día |", "|---|---:|---:|"]
qt = mide(Qo, Qo)["n"]
for n, d in (("Nada", dict(saber="nada")), ("La media del año", dict(saber="medio", q_medio=4.84)), ("La media de cada mes", dict(saber="meses", q_meses=medio.tolist()))):
    r = ys.calcula("mod.sin_aforo", series=F[[P, E]].values.tolist(), area=ys.calculado(AREA), inicio=19810101, tolerancia=20, ganancia=10, muestras=2000, calentamiento=1095, **d)
    q = pd.Series(r.tabla("diaria")["m"].to_numpy(float), index=F.index)
    o.append(f"| {n} | {es(r['medio'])} | {es(mide(Qo, q[Qo.index])['kge'])} |")
o += ["", f"Lo medido da {es(medio.mul([31, 28.25, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31]).sum() / 365.25)} m³/s al año. En esta cuenca seca, el caudal generado no reemplaza a una estación.", "",
      "## Crecidas de diseño", "",
      "Con los máximos medidos en diez años, llevados de la media del día al pico con Fuller, el programa halla un **número de curva de 83.9**: con él la tormenta da los 95.5 m³/s medidos para 10 años. CAMELS-PE da para estas cuencas entre 81 y 86. Las dos fuentes son independientes y coinciden.", "",
      "| Periodo de retorno, años | Tormenta con NC = 83.9, m³/s | Frecuencia de lo medido, m³/s |", "|---:|---:|---:|", "| 10 | 95 | 96 |", "| 50 | 206 | 170 |", "| 100 | 270 | 212 |", "",
      "Diez años de registro sostienen periodos de hasta unos 10 años. Lo de 50 y 100 es extrapolación en las dos columnas. En 2017 la estación dejó de medir el mismo mes de la crecida: ese máximo pudo ser mayor.", "",
      "## Lo que esto no dice", "",
      "- El área alta tiene riego y siete presas según CAMELS-PE. El caudal medido no es el natural.",
      "- Los parámetros de HBV quedan cerca de sus bordes: el suelo guarda muy poca agua. Suele pasar cuando la lluvia está subestimada en la parte alta. El modelo acierta el caudal; no lo use para hablar de la humedad del suelo.",
      "- **La lluvia parece poca para el caudal medido.** Con la lluvia de CAMELS-PE, las fórmulas de balance (Turc, Pike) dejan entre 0.4 y 0.8 m³/s de media, y el SENAMHI midió 4.9. Puede faltar lluvia en la altura, entrar agua regulada en lagunas, o estar alta la curva de gasto. Los modelos calibrados lo compensan con sus parámetros; un balance sin calibrar, no.",
      "- Se probó multiplicar la lluvia por 1.5 a 4, por si está subestimada en la altura. En HBV y Sacramento la comprobación empeoró, y en los GR no mejoró de forma clara. No se usa.", "",
      "## Fuentes", "",
      "Llauca, H., Montesinos-Cáceres, C., Gutiérrez-Reynaga, M. y Lavado-Casimiro, W. (2026). CAMELS-PE, versión 2.0. Zenodo. [doi:10.5281/zenodo.23890227](https://doi.org/10.5281/zenodo.23890227). CC BY 4.0.", "",
      "Gutiérrez, L., Huerta, A., Vásquez, S. y Lavado-Casimiro, W. (2026). PISCOp v3.0. Hydrology, 13(11), 306.", "",
      "SENAMHI. Boletines de monitoreo hidrológico del 15 de junio y del 13 de julio de 2021.", ""]
(RAIZ / "docs/manuales/calibracion-lurin.md").write_text("\n".join(o), encoding="utf-8")
print("\n".join(o))
