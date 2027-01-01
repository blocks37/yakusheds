"""Escribe en docs/estilo/datos.js los números de las gráficas de la portada.

    python docs/herramientas/portada.py Resultados.xlsx

El Excel es el que exporta YakuSheds (Informe, Exportar todo a Excel) con el proyecto del río Lurín ya calculado.
"""
import datetime
import json
import pathlib
import sys

import openpyxl

libro = openpyxl.load_workbook(sys.argv[1], read_only=True)


def hoja(empieza, desde=4):
    h = next(libro[n] for n in libro.sheetnames if n.startswith(empieza))
    return [f for f in h.iter_rows(min_row=desde, values_only=True) if f and f[0] is not None]


# Hidrogramas de diseño: una lista por periodo de retorno, una hora por valor
filas = hoja("Crecidas hidrogramas de todos")
periodos = [int(c.split()[0]) for c in hoja("Crecidas hidrogramas de todos", 3)[0][1:]]
hidro = {t: [round(f[i + 1], 1) for f in filas if f[0] <= 72] for i, t in enumerate(periodos)}

# Caudal medido y simulado con HBV: media de cada semana con al menos cuatro días medidos
semanas = {}
for f in hoja("Caudales caudal diario"):
    dia = datetime.datetime.strptime(str(int(f[0])), "%Y%m%d").date()
    lunes = dia - datetime.timedelta(days=dia.weekday())
    semanas.setdefault(lunes, []).append((f[2], f[5]))
inicio = min(k for k, v in semanas.items() if sum(a is not None for a, _ in v) >= 4)
fin = max(k for k, v in semanas.items() if sum(a is not None for a, _ in v) >= 4)
obs, sim, k = [], [], inicio
while k <= fin:
    v = semanas.get(k, [])
    a = [x for x, _ in v if x is not None]
    b = [y for _, y in v if y is not None]
    obs.append(round(sum(a) / len(a), 2) if len(a) >= 4 else None)
    sim.append(round(sum(b) / len(b), 2) if b else None)
    k += datetime.timedelta(days=7)

modelos = [[f[0], round(f[2], 2), round(f[5], 2)] for f in hoja("Caudales comparación")]
salida = {"hidro": hidro, "caudal": {"inicio": inicio.isoformat(), "obs": obs, "sim": sim}, "modelos": modelos}
destino = pathlib.Path(__file__).resolve().parents[1] / "estilo/datos.js"
destino.write_text("// La escribe docs/herramientas/portada.py con lo que exporta el programa\nconst DATOS=" + json.dumps(salida, ensure_ascii=False, separators=(",", ":")) + ";\n", encoding="utf-8")
print(destino.stat().st_size // 1024, "KB", len(obs), "semanas,", inicio, fin, modelos, max(x for x in obs if x), max(x for x in sim if x))
