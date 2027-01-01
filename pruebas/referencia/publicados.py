"""Ejemplos resueltos en libros y manuales. Aquí no se calcula nada: los resultados son los que imprime la fuente.

`cotejado` dice si el valor se leyó en la publicación al escribir el caso (FAO-56, en fao.org; Kruseman y de Ridder,
en aquaknow.jrc.ec.europa.eu) o si se anotó de memoria y falta mirarlo en el libro.

`tol` es la mitad de la última cifra impresa, salvo donde la fuente redondea pasos intermedios
o traza la recta a mano: ahí se admite la diferencia que eso causa y se dice en la nota.
"""
import json
import pathlib

med = lambda v: {"v": v, "origen": "tabla"}
P = []


def pub(nota, metodo, datos, espera):
    P.append(dict(metodo=metodo, datos=datos, cotejado=not nota.startswith(("Chow", "Tabla")), espera={k: v for k, (v, _) in espera.items()}, tol_abs={k: t for k, (_, t) in espera.items()}, nota=nota))


IN = 25.4
pub("FAO-56, ejemplo 8: Ra el 3 de septiembre a 20° S = 32.2 MJ/m²/día", "met.eto_diaria", dict(lat=-20, J=246, z=0, tmax=25, tmin=15, humedad="media", hr_media=60, viento=2, z_viento=2, radiacion="temperatura", krs=.16), {"ra": (32.2, .05)})
pub("FAO-56, ejemplo 9: horas de luz el 3 de septiembre a 20° S = 11.7 h", "met.eto_diaria", dict(lat=-20, J=246, z=0, tmax=25, tmin=15, humedad="media", hr_media=60, viento=2, z_viento=2, radiacion="temperatura", krs=.16), {"horas": (11.7, .05)})
pub("FAO-56, ejemplo 18: Uccle, 6 de julio", "met.eto_diaria", dict(lat=50.8, J=187, z=100, tmax=21.5, tmin=12.3, humedad="max_min", hr_max=84, hr_min=63, viento=10 / 3.6, z_viento=10, radiacion="horas_sol", horas_sol=9.25), {"eto": (3.88, .01), "rn": (13.28, .01), "u2": (2.078, .001), "ea": (1.409, .001)})
pub("FAO-56, ejemplo 20: Lyon, julio, por Hargreaves = 5.0 mm/día", "met.eto_diaria", dict(lat=45.7167, J=196, z=200, tmax=26.6, tmin=14.8, humedad="tmin", viento=2, z_viento=2, radiacion="temperatura", krs=.16), {"hargreaves": (5.0, .05), "eto": (4.56, .02), "ra": (40.55, .05)})
pub("Chow, Maidment y Mays (1988), ejemplo 5.5.1: 5 pulgadas, NC 83.8", "hid.numero_curva", dict(lluvia=5 * IN, cubierta="una", nc=med(83.8), humedad="media", **{"lambda": .2}), {"q": (3.25 * IN, .005 * IN), "s": (1.93 * IN, .005 * IN)})
pub("Chow, Maidment y Mays (1988), ejemplo 5.5.1: suelo húmedo", "hid.numero_curva", dict(lluvia=5 * IN, cubierta="una", nc=med(83.8), humedad="humeda", **{"lambda": .2}), {"q": (4.13 * IN, .015 * IN), "nc": (92.3, .06)})
pub("Chow, Maidment y Mays (1988), ejemplo 7.7.2: Snyder, 2500 km², 6 h (la fuente corta el retardo de 25.59 a 25.5 h)", "hid.hu_snyder", dict(area=2500, longitud=100, centroide=50, ct=med(2.65), cp=med(.56), dt=360), {"retardo": (25.5, .1), "tr": (4.64, .02), "tl": (25.8, .13), "qp": (14.92, .08), "w75": (25.6, .15), "w50": (44.9, .3)})
pub("Chow, Maidment y Mays (1988), ejemplo 7.7.3: SCS, 3 km², Tc 1.25 h, 10 min", "hid.hu_scs", dict(area=3, tc=med(1.25), dt=10), {"tp": (.833, .0005), "qp": (.749, .0005)})
pub("Chow, Maidment y Mays (1988), ejemplo 8.4.1: coeficientes de Muskingum", "hid.muskingum", dict(entrada=[93, 137, 208, 320, 442, 546, 630, 678, 691, 675, 634, 571, 477, 390, 329, 247, 184, 134, 108, 90], dt=1, K=med(2.3), X=med(.15)), {"c0": (.0631, .00005), "c1": (.3442, .00005), "c2": (.5927, .00005), "q": (642, 1)})
pub("Chow, Maidment y Mays (1988), ejemplo 12.2.1: Gumbel por momentos, lluvia de 10 minutos en Chicago, 1913-1947", "est.ajuste", dict(serie=[[1913 + i, v] for i, v in enumerate([.49, .66, .36, .58, .41, .47, .74, .53, .76, .57, .80, .66, .68, .68, .61, .88, .49, .33, .96, .94, .80, .62, .71, 1.11, .64, .52, .64, .34, .70, .57, .92, .66, .65, .63, .60])], distribucion="gumbel", ajuste="momentos", periodos=[5, 10, 50], confianza=90, remuestreos=0), {"par1": (.569, .001), "par2": (.138, .0005), "T5": (.78, .005), "T10": (.88, .005), "T50": (1.11, .005)})
for u, w in ((1, .219), (.1, 1.82), (.01, 4.04), (.001, 6.33), (.0001, 8.63)):
    pub(f"Tabla de W(u) de Theis: u = {u}", "sub.theis", dict(caudal=10, T=med(100), S=med(1e-3 if u > .001 else 1e-5), r=(4 * 100 * 1 * u / (1e-3 if u > .001 else 1e-5))**.5, tiempo=24), {"W": (w, .006)})
OK = [[.1, .04], [.25, .08], [.5, .13], [.7, .18], [1, .23], [1.4, .28], [1.9, .33], [2.33, .36], [2.8, .39], [3.36, .42], [4, .45], [5.35, .5], [6.8, .54], [8.3, .57], [8.7, .58], [10, .6], [13.1, .64], [18, .68], [27, .742], [33, .753], [41, .779], [48, .793], [59, .819], [80, .855], [95, .873], [139, .915], [181, .935], [245, .966], [300, .99], [360, 1.007], [480, 1.05], [600, 1.053], [728, 1.072], [830, 1.088]]
pub("Kruseman y de Ridder (1994), ensayo Oude Korendijk, piezómetro a 30 m: recta de Jacob trazada a mano", "sub.bombeo", dict(metodo="cooper_jacob", caudal=788 / 86.4, r=30, lecturas=OK, desde=1.4, hasta=30), {"T": (385, 20), "S": (1.7e-4, .2e-4)})
pub("Kruseman y de Ridder (1994), ensayo Oude Korendijk, piezómetro a 30 m: curva de Theis superpuesta a mano (la fuente da además S = 0.00016; por mínimos cuadrados sale 0.00018 y no se exige que coincida)", "sub.bombeo", dict(metodo="theis", caudal=788 / 86.4, r=30, lecturas=OK, hasta=30), {"T": (392, 25)})
pathlib.Path(__file__).resolve().parent.parent.joinpath("casos", "publicados.json").write_text(json.dumps(P, ensure_ascii=False, indent=1), encoding="utf-8")
print(len(P), "ejemplos publicados,", sum(len(p["espera"]) for p in P), "valores")
