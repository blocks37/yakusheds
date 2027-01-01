"""Escribe en la página web el peso y la huella de lo que se descarga.

    python instalador/publica.py YakuSheds-0.7.0-instalador.exe YakuSheds-datos-rio-Lurin.zip
"""
import hashlib
import pathlib
import re
import sys

exe, datos = (pathlib.Path(a) for a in sys.argv[1:3])
js = pathlib.Path(__file__).resolve().parents[1] / "docs/estilo/portada.js"
peso = lambda f: f"{f.stat().st_size / 1e6:.0f} MB"
linea = f'const DESCARGA = {{ instalador: "{peso(exe)}", datos: "{peso(datos)}", huella: "{hashlib.sha256(exe.read_bytes()).hexdigest()}" }};'
texto, n = re.subn(r"const DESCARGA = \{.*?\};", linea, js.read_text(encoding="utf-8"))
assert n == 1, "No se encontró la línea DESCARGA en portada.js"
js.write_text(texto, encoding="utf-8")
print(linea)
