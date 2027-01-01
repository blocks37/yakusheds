"""YakuSheds desde Python: los mismos métodos y los mismos números que el programa.

    import yakusheds as ys

    r = ys.calcula("hid.numero_curva", lluvia=60, cubierta="una", nc=ys.medido(78), humedad="media", **{"lambda": 0.2})
    r["q"]              # escorrentía en mm
    r.avisos            # lo que hay que revisar antes de usarla
    ys.ayuda("hid.numero_curva")

Autor: Juan Pablo Sebastián Chavarría Castillo
"""
from __future__ import annotations

import ctypes
import json
import math
import os
import pathlib
import sys

__version__ = "0.7.0"
__all__ = ["calcula", "cuenca", "metodos", "ficha", "ejemplo", "ayuda", "version", "medido", "calculado", "tabla", "supuesto", "Resultado", "ErrorYaku"]


class ErrorYaku(ValueError):
    """Error del motor. `codigo` lo identifica y `campo` dice qué dato lo causó."""

    def __init__(self, mensaje, codigo="", campo=""):
        super().__init__(mensaje)
        self.codigo, self.campo = codigo, campo


def _carga():
    nombre = {"win32": "libyakusheds.dll", "darwin": "libyakusheds.dylib"}.get(sys.platform, "libyakusheds.so")
    aqui = pathlib.Path(__file__).resolve().parent
    sitios = [os.environ.get("YAKUSHEDS_DLL", ""), aqui / nombre, *(p / nombre for p in list(aqui.parents)[1:4]), aqui.parents[1] / "compilado" / nombre]
    for var in ("LOCALAPPDATA", "ProgramFiles"):
        if os.environ.get(var):
            base = pathlib.Path(os.environ[var])
            sitios += [base / "YakuSheds" / nombre, base / "Programs" / "YakuSheds" / nombre]
    for s in filter(None, map(str, sitios)):
        p = pathlib.Path(s)
        if p.is_dir():
            p = p / nombre
        if p.exists():
            if sys.platform == "win32":
                os.add_dll_directory(str(p.parent))
            return ctypes.CDLL(str(p)), p.parent
    raise ImportError(f"No se encuentra {nombre}. Instale YakuSheds o ponga su ruta en la variable YAKUSHEDS_DLL.")


_dll, _carpeta = _carga()
_AVANCE = ctypes.CFUNCTYPE(ctypes.c_int, ctypes.c_double, ctypes.c_void_p)
_dll.ys_libera.argtypes = [ctypes.c_void_p]
for _n, _a in dict(ys_version=[], ys_metodos=[], ys_ficha=[ctypes.c_char_p], ys_ejemplo=[ctypes.c_char_p],
                   ys_calcular=[ctypes.c_char_p, ctypes.c_char_p, ctypes.c_ulonglong, _AVANCE, ctypes.c_void_p],
                   ys_incertidumbre=[ctypes.c_char_p, ctypes.c_ulonglong, _AVANCE, ctypes.c_void_p],
                   ys_cuenca=[ctypes.c_char_p, _AVANCE, ctypes.c_void_p]).items():
    getattr(_dll, _n).argtypes, getattr(_dll, _n).restype = _a, ctypes.c_void_p
if (_carpeta / "proj" / "proj.db").exists():
    _dll.ys_carpeta_datos(str(_carpeta / "proj").encode())


def _pide(nombre, *args):
    p = getattr(_dll, nombre)(*args)
    try:
        r = json.loads(ctypes.string_at(p).decode("utf-8"))
    finally:
        _dll.ys_libera(p)
    if not r["ok"]:
        e = r["error"]
        raise ErrorYaku(e["mensaje"], e["codigo"], e["campo"])
    return r["resultado"]


def _limpia(x):
    """NumPy, pandas y NaN a tipos que entiende JSON. NaN es un hueco."""
    if hasattr(x, "tolist") and not isinstance(x, (str, bytes)):
        x = x.tolist()
    elif hasattr(x, "to_numpy"):
        x = x.to_numpy().tolist()
    if isinstance(x, dict):
        return {k: _limpia(v) for k, v in x.items()}
    if isinstance(x, (list, tuple)):
        return [_limpia(v) for v in x]
    return None if isinstance(x, float) and math.isnan(x) else x


def _origen(o):
    def f(valor, nota=""):
        return {"v": _limpia(valor), "origen": o, **({"nota": nota} if nota else {})}

    f.__doc__ = f"Marca un dato como «{o}». La nota explica de dónde sale."
    return f


medido, calculado, tabla, supuesto = map(_origen, ("medido", "calculado", "tabla", "supuesto"))


class Resultado:
    """r["id"] da un valor; r.tabla("id") una tabla; r.avisos, lo que hay que revisar; r.json, todo."""

    def __init__(self, j):
        self.json = j
        self.estado = j["estado"]
        self.valores = {v["id"]: v["v"] for v in j["valores"]}
        self.avisos = [f"{a['nivel']}: {a['texto']}" for a in j["avisos"]]

    def __getitem__(self, k):
        return self.valores[k]

    def tabla(self, k=None):
        """Tabla como DataFrame si hay pandas; si no, como lista de diccionarios. Sin argumento, los nombres."""
        if k is None:
            return {t["id"]: t["nombre"] for t in self.json["tablas"]}
        t = next(t for t in self.json["tablas"] if t["id"] == k)
        c = [x["id"] for x in t["columnas"]]
        try:
            import pandas as pd
        except ImportError:
            return [dict(zip(c, f)) for f in t["filas"]]
        return pd.DataFrame(t["filas"], columns=c, index=t.get("rotulos"))

    def __repr__(self):
        l = [f"{self.json['nombre']} [{self.estado}]"]
        l += [f"  {v['nombre']} = {'sin dato' if v['v'] is None else format(v['v'], '.6g')} {v['unidad']}  ({v['id']})" for v in self.json["valores"]]
        return "\n".join(l + [f"  {a}" for a in self.avisos])


def calcula(metodo, datos=None, *, semilla=0, avance=None, **mas):
    """Calcula. Los datos van en un diccionario, como argumentos, o las dos cosas. `avance(fraccion)` puede devolver False para cancelar."""
    d = _limpia({**(datos or {}), **mas})
    f = _AVANCE((lambda x, _: int(avance(x) is not False)) if avance else 0)
    return Resultado(_pide("ys_calcular", metodo.encode(), json.dumps(d).encode(), semilla, f, None))


def varia(metodo, datos, variables, *, salida="", analisis="monte_carlo", n=None, limite=None, semilla=0, avance=None):
    """Cuánto puede variar un resultado. variables = {"C": ("triangular", .35, .45, .6), "I": ("normal", 42, 8)}; analisis: monte_carlo, morris o sobol."""
    d = dict(metodo=metodo, datos=_limpia(datos), salida=salida, analisis=analisis, variables=[dict(id=k, dist=v[0], **dict(zip("abc", v[1:]))) for k, v in variables.items()])
    d |= {k: v for k, v in dict(n=n, limite=limite).items() if v is not None}
    f = _AVANCE((lambda q, _: int(avance(q) is not False)) if avance else 0)
    return Resultado(_pide("ys_incertidumbre", json.dumps(d).encode(), semilla, f, None))


def cuenca(terreno, x, y, *, grados=False, radio=100, umbral_km2=1, celda=0, propuesta=0, exporta=(), avance=None):
    """Delimita la cuenca que sale por (x, y). Con grados=True, x es la longitud e y la latitud."""
    d = dict(terreno=str(terreno), x=x, y=y, grados=grados, radio=radio, umbral_km2=umbral_km2, celda=celda, propuesta=propuesta, exporta=[str(e) for e in exporta])
    f = _AVANCE((lambda q, _: int(avance(q) is not False)) if avance else 0)
    return Resultado(_pide("ys_cuenca", json.dumps(d).encode(), f, None))


def metodos(texto=""):
    """Diccionario id → nombre. Con texto, solo los que lo contienen."""
    return {m["id"]: m["nombre"] for m in _pide("ys_metodos") if texto.lower() in (m["id"] + m["nombre"] + m["grupo"]).lower()}


def ficha(metodo):
    return _pide("ys_ficha", metodo.encode())


def ejemplo(metodo):
    """Datos de ejemplo, listos para calcula()."""
    return _pide("ys_ejemplo", metodo.encode())


def version():
    return _pide("ys_version")


def ayuda(metodo):
    """Imprime qué pide un método, en qué unidades y cuáles son sus límites."""
    f = ficha(metodo)
    print(f"{f['nombre']}\n{f['proposito']}\n{f['ecuacion']}\n")
    for e in f["entradas"]:
        r = f" [{e['min']:g} a {e['max']:g}]" if "min" in e and "max" in e else ""
        o = " {" + ", ".join(q["id"] for q in e["opciones"]) + "}" if "opciones" in e else ""
        c = " (" + ", ".join(q["id"] for q in e["columnas"]) + ")" if "columnas" in e else ""
        x = " · exige origen" if e.get("exige_origen") else ""
        s = f" · solo si {e['cuando']}" if "cuando" in e else ""
        print(f"  {e['id']}: {e['nombre']}{', ' + e['unidad'] if e['unidad'] else ''}{r}{o}{c}{x}{s}")
    print("\nLímites:", *("  - " + x for x in f["limites"]), sep="\n")
