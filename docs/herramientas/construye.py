"""Rehace los manuales: la guía científica y la validación desde el motor, y las páginas HTML desde los .md.

    pip install markdown pillow
    python docs/herramientas/construye.py

Necesita el motor compilado. Si no lo encuentra, ponga su carpeta en la variable YAKUSHEDS_DLL.
"""
import html
import json
import math
import pathlib
import re
import shutil
import sys

import markdown

DOCS = pathlib.Path(__file__).resolve().parents[1]
RAIZ = DOCS.parent
MD, HTML = DOCS / "manuales", DOCS / "manual"
GRUPOS = [("Aprender", [("tutorial-antapucro", "Tutorial: río Lurín"), ("manual-de-usuario", "Manual de la interfaz"), ("instalacion", "Instalación")]),
          ("Fundamento", [("guia-cientifica", "Guía científica"), ("calibracion-lurin", "Calibración con aforos"), ("validacion", "Validación")]),
          ("Para programar", [("python", "Python"), ("manual-de-mantenimiento", "Mantenimiento"), ("compilacion", "Compilación")])]
PAGINAS = [p for _, g in GRUPOS for p in g]
ORIGEN = {"texto": "ecuaciones, una por renglón", "numero": "número", "entero": "entero", "opcion": "opción", "lista": "lista", "tabla": "tabla"}


def motor():
    sys.path.insert(0, str(RAIZ / "python"))
    try:
        import yakusheds
        return yakusheds
    except ImportError as e:
        print("Aviso:", e, "Se conservan la guía y la validación que ya están escritas.")


def guia(ys):
    o = ["# Guía científica de los métodos", "", f"Versión {ys.version()['motor']}. Esta guía se escribe sola desde las fichas del motor: lo que dice es lo que el programa hace.", "",
         "En cada dato, **origen** quiere decir que el programa exige indicar si es medido, calculado, de tabla o supuesto.", ""]
    ms = [ys.ficha(i) for i in ys.metodos()]
    o += ["## Índice", ""]
    for mod in dict.fromkeys(m["modulo"] for m in ms):
        o.append(f"**{mod}.** " + " · ".join(f"[{m['nombre']}](#{m['id'].replace('.', '-').replace('_', '-')})" for m in ms if m["modulo"] == mod) + "\n")
    mod = None
    for m in ms:
        if m["modulo"] != mod:
            mod = m["modulo"]
            o += [f"## {mod}", ""]
        o += [f"<h3 id=\"{m['id'].replace('.', '-').replace('_', '-')}\">{html.escape(m['nombre'])}</h3>", "", m["proposito"], "", f"`{m['id']}`, versión {m['version']}", "", "**Ecuación.** " + html.escape(m["ecuacion"]).replace("*", "\\*").replace("_", "\\_"), "",
              "| Dato | Clave | Unidad | Intervalo | |", "|---|---|---|---|---|"]
        for e in m["entradas"]:
            r = f"{e['min']:g} a {e['max']:g}" if "min" in e and "max" in e else ", ".join(q["nombre"] for q in e["opciones"]) if "opciones" in e else ", ".join(q["nombre"] + (f" ({q['unidad']})" if q["unidad"] else "") for q in e["columnas"]) if "columnas" in e else ORIGEN[e["tipo"]]
            x = ", ".join(filter(None, ["origen" if e.get("exige_origen") else "", "opcional" if e.get("opcional") else ""]))
            o.append(f"| {e['nombre']} | `{e['id']}` | {e['unidad']} | {r} | {x} |")
        o += ["", "**Supone.** " + " ".join(m["supuestos"]), "", "**Límites.** " + " ".join(m["limites"]), "", "**Fuentes.** " + " ".join(s["texto"] + (f" [doi:{s['doi']}](https://doi.org/{s['doi']})" if s["doi"] else "") for s in m["fuentes"]), ""]
    o += ["## Terreno y cuenca", "", "`geo.cuenca`, versión 1.0. No es un formulario: se usa desde el mapa.", "",
          "1. **Paso a UTM.** Si el terreno está en grados se remuestrea con interpolación bilineal a la zona de su centro.", "2. **Relleno.** Relleno por prioridad: los hoyos suben hasta su nivel de rebose.", "3. **Dirección.** D8: el agua va a la vecina de mayor pendiente sobre el terreno relleno. En los llanos sigue el camino del relleno, que siempre llega a una salida.", "4. **Cuenca.** Todas las celdas que drenan a la salida.", "5. **Pendiente.** Método de Horn, celda por celda, sobre el terreno sin rellenar.", "6. **Cauce principal.** El recorrido más largo hasta la salida.", "7. **Red.** Celdas que juntan más área que el umbral, con orden de Strahler.", "8. **Perímetro.** Se dan dos: por los bordes de las celdas y suavizado con una media móvil de siete vértices.", "",
          "**Límites.** D8 no reparte el agua en laderas abiertas. En terreno muy plano la red puede salir en líneas paralelas. Un puente o una presa en el terreno desvía el cauce: revise la red contra una imagen.", "",
          "**Fuentes.** Barnes, R., Lehman, C. y Mulla, D. (2014). Priority-flood. Computers & Geosciences, 62, 117-127. [doi:10.1016/j.cageo.2013.04.024](https://doi.org/10.1016/j.cageo.2013.04.024) O'Callaghan, J. F. y Mark, D. M. (1984). The extraction of drainage networks from digital elevation data. Comput. Vis. Graph. Image Process., 28, 323-344. Horn, B. K. P. (1981). Hill shading and the reflectance map. Proc. IEEE, 69, 14-47. Strahler, A. N. (1957). Quantitative analysis of watershed geomorphology. Trans. Am. Geophys. Union, 38, 913-920.", ""]
    (MD / "guia-cientifica.md").write_text("\n".join(o), encoding="utf-8")
    # La lista con buscador de la portada
    gs = [[mod, [[m["id"].replace(".", "-").replace("_", "-"), html.escape(m["nombre"]), html.escape(m["proposito"])] for m in ms if m["modulo"] == mod]] for mod in dict.fromkeys(m["modulo"] for m in ms)]
    (DOCS / "estilo" / "metodos.js").write_text("// La escribe docs/herramientas/construye.py\nconst METODOS=" + json.dumps(gs, ensure_ascii=False, separators=(",", ":")) + ";\n", encoding="utf-8")
    return ms


def fichas(ms, comparados):
    """Las fichas que abre el explorador de la portada: ecuación, supuestos, límites, fuentes y con cuántos valores se comparó."""
    d = {m["id"].replace(".", "-").replace("_", "-"): dict(e=m["ecuacion"], s=m["supuestos"], l=m["limites"], f=[[q["texto"], q["doi"]] for q in m["fuentes"]], **({"c": [comparados[m["id"]][1], float(f"{comparados[m['id']][2]:.1g}")]} if m["id"] in comparados else {})) for m in ms}
    (DOCS / "estilo" / "fichas.js").write_text("// La escribe docs/herramientas/construye.py\nconst FICHAS=" + json.dumps(d, ensure_ascii=False, separators=(",", ":")) + ";\n", encoding="utf-8")


def dato(r, k):
    """Un valor por su nombre, o una celda: tabla/<id>/<fila>/<columna>."""
    if not k.startswith("tabla/"):
        return r[k]
    _, t, f, c = k.split("/")
    t = next(q for q in r.json["tablas"] if q["id"] == t)
    return t["filas"][int(f)][[q["id"] for q in t["columnas"]].index(c)]


def validacion(ys, ms):
    d, P = {}, []
    for f in sorted((RAIZ / "pruebas" / "casos").glob("*.json")):
        for c in json.loads(f.read_text(encoding="utf-8")):
            r = ys.calcula(c["metodo"], c["datos"])
            if "cotejado" in c:
                P += [(c["nota"], k, v, r[k], c["tol_abs"][k], c["cotejado"]) for k, v in c["espera"].items()]
                continue
            e = d.setdefault(c["metodo"], [0, 0, 0.0, 0.0])
            e[0] += 1
            for k, v in c["espera"].items():
                e[1] += 1
                x = dato(r, k)
                e[2] = max(e[2], abs(x - v) / abs(v) if abs(v) > 1e-9 else abs(x - v))
                e[3] = max(e[3], c["tol_abs"][k] / max(abs(v), 1e-9) if k in c.get("tol_abs", {}) and abs(v) > 1e-3 else c.get("tol", 0))
    nv = sum(e[1] for e in d.values())
    fichas(ms, d)
    n = lambda x: "0" if x == 0 else f"{x:.1g}" if x >= 1 else f"{x:.0e}".replace("e-0", "e-").replace("e-", " × 10^−") + "^"
    pot = lambda s: re.sub(r"\^(−?\d+)\^", r"<sup>\1</sup>", s)
    o = ["# Validación", "", f"Versión {ys.version()['motor']}. Esta página se escribe sola al correr las comparaciones.", "", "## Qué se comparó", "",
         f"- **Segunda implementación.** {len(d)} métodos se compararon con otra implementación: una biblioteca ajena cuando existe (SciPy, lmoments3, hydrogr, climate-indices, SALib, pyet y el Fortran de Sacramento del NWS) y, si no, el método programado otra vez en Python. Son {nv} valores.", f"- **Ejemplos publicados.** {len(P)} valores impresos en libros y manuales. {sum(p[5] for p in P)} se leyeron en la publicación; los demás se anotaron de memoria y falta mirarlos en el libro.", "- **Terreno.** Figuras con solución conocida y dos cuencas de Lima contra una segunda implementación. La interpolación de estaciones se comparó con SciPy y el balance por celda, con cálculos a mano.", "- **Conservación.** El volumen de los hidrogramas y el cierre del balance del suelo.", "",
         "Una segunda implementación descubre errores de programación. Las dos las escribió el mismo asistente de inteligencia artificial, así que una ecuación mal entendida podría repetirse en ambas. Por eso hay que cotejar cada ecuación con su publicación. Y ninguna de estas pruebas dice si el método sirve para su cuenca: eso se ve con aforos.", "", "## Por método", "", "| Método | Casos | Valores | Peor diferencia relativa | Tolerancia |", "|---|---:|---:|---:|---:|"]
    nom = {m["id"]: m["nombre"] for m in ms}
    o += [f"| {nom[i]} | {e[0]} | {e[1]} | {pot(n(e[2]))} | {pot(n(e[3]))} |" for i, e in d.items()]
    sin = [i for i in nom if i not in d and not any(i == c for c in ())]
    o += ["", "Donde la tolerancia es mayor que 10<sup>−6</sup>, la referencia usa integración numérica o un optimizador que no llega más lejos.", "", "## Sin caso numérico propio", ""]
    notas = {"met.idf_pluviografo": "se prueba que recupere θ y η de lluvias hechas con una ecuación conocida, a menos de 5 % y 1 %, y que su tabla siga esa ecuación.", "mod.comparar": "se prueba que gane el modelo con que se hizo la serie y que los años secos sean de verdad los de menos lluvia.", "est.frecuencia": "ajusta lo mismo que el análisis de una distribución, que sí está comparado; se prueba que ordene bien.", "mod.gr4j_calibrar": "se prueba que recupere parámetros conocidos: X1 a menos de 15 % y X4 a menos de 10 %, con KGE mayor que 0.9.", "mod.gr2m_ajustar": "se prueba que recupere X1 y X2 conocidos, a menos de 2 %.", "mod.temez_ajustar": "se prueba que recupere sus cuatro parámetros conocidos, a menos de 5 %.", "hid.hu_snyder": "se compara con el ejemplo publicado, abajo.", "mod.varios_objetivos": "el buscador llega al frente exacto de una función conocida (ZDT1); en el modelo se prueba que ningún extremo sea peor que el equilibrio.", "mod.glue": "se prueba que queden suficientes ajustes buenos y que la banda contenga más de 80 % de los caudales de la comprobación.", "mod.sensibilidad": "Morris y Sobol dan los índices exactos de la función de Ishigami; en el modelo se prueba un caso de respuesta evidente."}
    notas |= {i: "el modelo está comparado en su simulación, y los buscadores hallan máximos conocidos; se prueba que ajuste y que la simulación repita el mismo caudal." for i in sin if i.endswith("_calibrar") and i not in notas}
    o += [f"- **{nom[i]}:** {notas.get(i, 'pendiente.')}" for i in sin]
    o += ["", "## Ejemplos publicados", "", "| Fuente | Resultado | Publicado | YakuSheds | Diferencia admitida | Leído en la fuente |", "|---|---|---:|---:|---:|---|"]
    o += [f"| {a} | `{k}` | {v:g} | {r:.5g} | {t:.2g} | {'sí' if q else 'falta'} |" for a, k, v, r, t, q in P]
    o += ["", "La diferencia admitida es media unidad de la última cifra impresa, o algo más donde la fuente redondea pasos intermedios.", "", "## Terreno", "", "| | Obrajillo | Referencia | Río Blanco | Referencia |", "|---|---:|---:|---:|---:|"]
    ref = dict(area=("Área, km²", 375.466, 202.138), zmed=("Altitud media, m", 4402.63, 4656.15), zmin=("Altitud mínima, m", 2679.18, 3507.98), zmax=("Altitud máxima, m", 5336.66, 5557.05), pendiente=("Pendiente, %", 41.8086, 47.8554), cauce=("Cauce, km", 44.9665, 37.7865), dd=("Drenaje, km/km²", .68827, .62976), orden=("Orden de Strahler", 4, 4))
    a, b = ys.cuenca(RAIZ / "pruebas/datos/obrajillo.tif", 322927, 8733134, radio=93, celda=31), ys.cuenca(RAIZ / "pruebas/datos/rio_blanco.tif", 362886, 8702444, radio=93, celda=31)
    o += [f"| {t} | {a[k]:.6g} | {x:g} | {b[k]:.6g} | {y:g} |" for k, (t, x, y) in ref.items()]
    o += ["", "Las dos implementaciones colocan la malla con media celda de diferencia. Por eso la cumbre y la salida no coinciden exactamente.", "", "## Errores conocidos, convertidos en pruebas", "", "- **Crecidas independientes.** En ríos inventados con meses de caudal alto, el motor cuenta las mismas crecidas que otro algoritmo. Hasta la 0.4.0 el motor y la referencia compartían el mismo error, y por eso la comparación no lo vio.", "- **Autocorrelación con años que faltan.** La varianza de Mann-Kendall coincide con la fórmula programada aparte y, a menos de 3 %, con 40 000 series simuladas.", "- **Lectura de la lluvia.** El recorrido comprueba que sin esa respuesta no salga un caudal.", "", "## Lo que falta comprobar", "", "- **Cotejo con las publicaciones.** Las ecuaciones se programaron sin tener a la vista todas las publicaciones originales. Antes de usar un método en un estudio, compare la ecuación de la guía científica con su fuente.", "- Los cuatro tipos de tormenta SCS se transcribieron de tablas publicadas. Solo se comprobó que sean continuos y sumen 1. Coteje los números con el libro.", "- **Referencias.** Los DOI de los primeros métodos se comprobaron en Crossref. De los que entraron después, no todos: abra cada enlace antes de citarlo.", "- HBV, el modelo de tanques y TOPMODEL solo se compararon con una segunda implementación hecha por el mismo asistente.", "- El PDSI autocalibrado se parece al de climate-indices, pero no coincide cifra a cifra.", "- **Aforos.** La calibración se comprobó en un solo río, el Lurín, con dos estaciones. Está en [Calibración con aforos](calibracion-lurin.html). En otros ríos puede ir mejor o peor.", "- El caudal sin estación de aforo no acertó el día a día en el Lurín. Sin un caudal de apoyo sale casi cuarenta veces menor que el medido.", "- Lutz Scholz se hizo para la sierra. Las curvas de lluvia efectiva se tomaron de una tesis de la PUCP, no del documento de 1980, y se comprobó que empalman con sus rectas.", "- La versión 0.3 se usó en un Windows 11 real. Las 0.4 a 0.6 se probaron en Wine.", "- **Ecuaciones de la 0.5.** Mac Math y Creager salen de fuentes secundarias, porque no se encontró la publicación original. El programa los rotula como referenciales.", "- **Lluvia PISCO en la costa.** En la desembocadura del Lurín hay una celda de PISCOp 3.0 con 213 mm al año, que no es creíble para la costa de Lima. No entra en la cuenca de Antapucro.", "- El mapa base no se ha probado con los servidores de internet: el equipo donde se compiló no llega a ellos.", ""]
    (MD / "validacion.md").write_text("\n".join(o), encoding="utf-8")


PAGINA = """<!DOCTYPE html>
<html lang="es">
<head>
<meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>{titulo} · YakuSheds</title>
<link rel="icon" href="logo.svg"><link rel="stylesheet" href="../estilo/manual.css">
</head>
<body>
<a class="salta" href="#texto">Ir al texto</a>
<div class="barra"><a class="marca" href="../index.html"><img src="logo.svg" alt="" width="30" height="30">YakuSheds</a><div class="der"><a href="../index.html#descargar">Descargar</a><a href="https://github.com/blocks37/yakusheds">Código</a></div></div>
<div class="c">
<nav class="lado" aria-label="Manuales">{nav}</nav>
<main id="texto">
{cuerpo}
<div class="sigue">{antes}{despues}</div>
</main>
</div>
<script>
const enlaces = new Map([...document.querySelectorAll("nav.lado li a")].map(a => [a.hash.slice(1), a]));
const mira = new IntersectionObserver(v => v.forEach(e => { if (e.isIntersecting) { enlaces.forEach(a => a.classList.remove("aqui")); enlaces.get(e.target.id)?.classList.add("aqui"); } }), {rootMargin: "-70px 0px -75% 0px"});
enlaces.forEach((a, k) => { const h = document.getElementById(k); if (h) mira.observe(h); });
</script>
</body>
</html>
"""


def figura(m):
    """Una imagen sola en su párrafo pasa a figura: con pie, su tamaño y un enlace para verla entera."""
    from PIL import Image
    alt, src = m[1], m[2]
    w, h = Image.open((MD / src).resolve()).size
    if src.endswith(".webp"):  # las capturas están al doble; las de ventana completa ocupan todo el ancho
        f = 1 if w >= 1560 else 1.6
        w, h = round(w / f), round(h / f)
    return f'<figure><a href="{src}" title="Ver más grande"><img src="{src}" alt="{alt}" width="{w}" height="{h}" loading="lazy"></a><figcaption>{alt}</figcaption></figure>'


def paginas():
    shutil.rmtree(HTML, ignore_errors=True)
    HTML.mkdir(parents=True)
    shutil.copy(RAIZ / "recursos/marca/simbolo.svg", HTML / "logo.svg")
    for n, (k, t) in enumerate(PAGINAS):
        md = markdown.Markdown(extensions=["tables", "fenced_code", "toc", "sane_lists"])
        c = md.convert((MD / f"{k}.md").read_text(encoding="utf-8"))
        c = re.sub(r'href="([\w-]+)\.md(#[^"]*)?"', lambda m: f'href="{m[1]}.html{m[2] or ""}"', c)
        c = re.sub(r'<p><img alt="([^"]*)" src="([^"]+)" ?/?></p>', figura, c)
        c = c.replace("<table>", '<div class="ancha"><table>').replace("</table>", "</table></div>")
        h1 = md.toc_tokens[0]["children"] if len(md.toc_tokens) == 1 else md.toc_tokens
        toc = "<ul>" + "".join(f'<li><a href="#{q["id"]}">{q["name"]}</a></li>' for q in h1) + "</ul>" if h1 else ""
        nav = "".join(f"<b>{g}</b>" + "".join(f'<a href="{a}.html"{" aria-current=page" if a == k else ""}>{b}</a>' + (toc if a == k else "") for a, b in ps) for g, ps in GRUPOS)
        ant = f'<a href="{PAGINAS[n - 1][0]}.html">Antes: {PAGINAS[n - 1][1]}</a>' if n else "<span></span>"
        sig = f'<a href="{PAGINAS[n + 1][0]}.html">Sigue: {PAGINAS[n + 1][1]}</a>' if n + 1 < len(PAGINAS) else ""
        v = dict(titulo=t, nav=nav, cuerpo=c, antes=ant, despues=sig)
        (HTML / f"{k}.html").write_text(re.sub(r"\{(titulo|nav|cuerpo|antes|despues)\}", lambda m: v[m[1]], PAGINA), encoding="utf-8")
    sitio = "https://blocks37.github.io/yakusheds/"
    (DOCS / "sitemap.xml").write_text('<?xml version="1.0" encoding="UTF-8"?>\n<urlset xmlns="http://www.sitemaps.org/schemas/sitemap/0.9">\n' + "".join(f"  <url><loc>{sitio}{u}</loc></url>\n" for u in [""] + [f"manual/{k}.html" for k, _ in PAGINAS]) + "</urlset>\n", encoding="utf-8")
    faltan = []
    for f in HTML.glob("*.html"):
        for s, ancla in re.findall(r'(?:src|href)="([^"#:]*)(?:#([^"]*))?"', f.read_text(encoding="utf-8")):
            d = HTML / s if s else f
            if s == "../index.html" and not d.exists():
                continue
            if not d.exists() or (ancla and d.suffix == ".html" and f'id="{ancla}"' not in d.read_text(encoding="utf-8")):
                faltan.append((f.name, s, ancla))
    usadas = {s for f in MD.glob("*.md") for s in re.findall(r"imagenes/([\w-]+\.webp)", f.read_text(encoding="utf-8"))}
    portada = (DOCS / "index.html").read_text(encoding="utf-8")
    usadas |= set(re.findall(r"([\w-]+\.webp)", portada))
    for s, ancla in re.findall(r'(?:src|href)="((?!https?:)[^"#?]*)(?:\?[^"#]*)?(?:#([^"]*))?"', portada):
        d = DOCS / s if s else DOCS / "index.html"
        if not d.exists() or (ancla and f'id="{ancla}"' not in d.read_text(encoding="utf-8")):
            faltan.append(("index.html", s, ancla))
    if sobran := {f.name for f in (DOCS / "imagenes").rglob("*.webp")} - usadas:
        print("Imágenes sin usar:", *sorted(sobran))
    if faltan:
        sys.exit(f"Enlaces rotos: {faltan}")
    print(len(PAGINAS), "páginas en", HTML)


if __name__ == "__main__":
    if ys := motor():
        validacion(ys, guia(ys))
    paginas()
