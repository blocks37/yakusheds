"""Pruebas desde Python: los mismos casos que en C++, por la biblioteca C.

    pytest pruebas/prueba_python.py
"""
import json
import math
import os
import pathlib
import sys

import pytest

RAIZ = pathlib.Path(__file__).resolve().parent.parent
sys.path.insert(0, str(RAIZ / "python"))
import yakusheds as ys  # noqa: E402

CASOS = [(f.stem, i, c) for f in sorted((RAIZ / "pruebas" / "casos").glob("*.json")) for i, c in enumerate(json.loads(f.read_text(encoding="utf-8")))]


@pytest.mark.parametrize("caso", [c for *_, c in CASOS], ids=[f"{a}-{i}-{c['metodo']}" for a, i, c in CASOS])
def test_caso(caso):
    r = ys.calcula(caso["metodo"], caso["datos"])
    def valor(k):
        if not k.startswith("tabla/"):
            return r[k]
        _, t, f, c = k.split("/")
        t = next(t_ for t_ in r.json["tablas"] if t_["id"] == t)
        return t["filas"][int(f)][[q["id"] for q in t["columnas"]].index(c)]
    for k, v in caso["espera"].items():
        if k in caso.get("tol_abs", {}):  # algunos casos dan tolerancia absoluta solo a ciertos resultados
            assert abs(valor(k) - v) <= caso["tol_abs"][k], k
        else:
            assert math.isclose(valor(k), v, rel_tol=caso["tol"], abs_tol=1e-9), k


def _cli():
    import shutil
    d = pathlib.Path(os.environ.get("YAKUSHEDS_DLL", ""))
    d = d.parent if d.is_file() else d
    for n in ("yakusheds-cli", "yakusheds-cli.exe"):
        if (d / n).is_file():
            return str(d / n)
    return shutil.which("yakusheds-cli")


def test_servicio_para_asistentes(tmp_path):
    import subprocess
    cli = _cli()
    if not cli:
        pytest.skip("sin yakusheds-cli")
    pide = lambda i, m, **p: {"jsonrpc": "2.0", "id": i, "method": m, "params": p}
    usa = lambda i, n, **a: pide(i, "tools/call", name=n, arguments=a)
    L = [pide(1, "initialize", protocolVersion="2025-03-26", capabilities={}, clientInfo={"name": "x", "version": "1"}), {"jsonrpc": "2.0", "method": "notifications/initialized"}, pide(2, "tools/list"),
         usa(3, "buscar_metodos", texto="tiempo concentración"), usa(4, "ficha_metodo", metodo="hid.creager"), usa(5, "calcular", metodo="hid.creager", datos={"area": 200, "periodo": 100, "region": "r3"}),
         usa(6, "calcular", metodo="hid.creager", datos={"area": -5, "periodo": 100, "region": "r3"}), usa(7, "no_existe"), pide(8, "otra/cosa"), usa(9, "leer_proyecto", ruta=str(tmp_path / "nada.yks")), pide("a", "ping")]
    t = "\n".join([json.dumps(x) for x in L] + ["esto no es json", ""])
    r = subprocess.run([cli, "mcp"], input=t, capture_output=True, text=True, encoding="utf-8", timeout=60)
    R = [json.loads(x) for x in r.stdout.splitlines()]
    assert r.returncode == 0 and len(R) == len(L)  # la notificación no se contesta; lo que no es JSON, sí
    R = {x["id"]: x for x in R}
    assert R[1]["result"]["protocolVersion"] == "2025-03-26"
    assert {"calcular", "ficha_metodo", "buscar_metodos"} <= {h["name"] for h in R[2]["result"]["tools"]}
    assert any(m["id"] == "hid.tc" for m in R[3]["result"]["structuredContent"]["metodos"])
    v = {q["id"]: q["v"] for q in R[5]["result"]["structuredContent"]["valores"]}
    assert math.isclose(v["q"], ys.calcula("hid.creager", area=200, periodo=100, region="r3")["q"], rel_tol=1e-12)
    assert R[6]["result"]["isError"] and "[area]" in R[6]["result"]["content"][0]["text"]
    assert R[7]["result"]["isError"] and R[9]["result"]["isError"]
    assert R[8]["error"]["code"] == -32601 and R[None]["error"]["code"] == -32700 and R["a"]["result"] == {}


def test_errores_dicen_que_campo_falla():
    d = ys.ejemplo("hid.crecida")
    with pytest.raises(ys.ErrorYaku) as e:
        ys.calcula("hid.crecida", d, nc=75)
    assert (e.value.codigo, e.value.campo) == ("falta_origen", "nc")


def test_numpy_nan_es_hueco():
    np = pytest.importorskip("numpy")
    r = ys.calcula("est.descriptiva", serie=np.array([1, 2, np.nan, 3, 4, 5]))
    assert r["media"] == 3 and r["n"] == 5


def test_cancelar():
    with pytest.raises(ys.ErrorYaku) as e:
        ys.calcula("mod.gr4j_calibrar", ys.ejemplo("mod.gr4j_calibrar"), avance=lambda f: f < .2)
    assert e.value.codigo == "cancelado"


@pytest.mark.skipif(not ys.version()["sig"], reason="motor sin módulo de terreno")
def test_cuenca(tmp_path):
    r = ys.cuenca(RAIZ / "pruebas" / "datos" / "obrajillo.tif", 322927, 8733134, exporta=[tmp_path / "cuenca ñ.gpkg"])
    assert r["area"] == pytest.approx(375.5, rel=.01) and (tmp_path / "cuenca ñ.gpkg").stat().st_size > 1000
    assert ys.cuenca(RAIZ / "pruebas" / "datos" / "obrajillo.tif", r["lon"], r["lat"], grados=True, radio=0)["area"] == pytest.approx(r["area"], rel=1e-6)
