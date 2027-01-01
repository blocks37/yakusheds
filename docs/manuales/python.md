# Usar YakuSheds desde Python

El módulo `yakusheds` llama al mismo motor que la ventana. Da los mismos números.

## Instalar el módulo

Necesita Python 3.9 o más nuevo, de 64 bits, y YakuSheds instalado.

```
pip install "%LOCALAPPDATA%\Programs\YakuSheds\python"
```

El módulo busca `libyakusheds.dll` en la carpeta del programa. Si la tiene en otro lugar, ponga la ruta en la variable `YAKUSHEDS_DLL`.

## Lo básico

```python
import yakusheds as ys

ys.metodos("infiltración")          # buscar
ys.ayuda("hid.numero_curva")        # qué pide y en qué unidades

r = ys.calcula("hid.numero_curva", lluvia=60, cubierta="una",
               nc=ys.medido(78, "Mapa de suelos 1:25 000"), humedad="media", **{"lambda": 0.2})
r["q"]          # 17.78 mm
r.avisos        # lista de avisos
r.estado        # calculado, con_avisos o no_adoptar
print(r)        # todo
```

Los datos que mandan en el resultado piden origen: `ys.medido`, `ys.calculado`, `ys.tabla` o `ys.supuesto`.

`lambda` es una palabra reservada de Python. Por eso va en un diccionario.

## Con pandas

```python
import pandas as pd
import yakusheds as ys

s = pd.read_csv("lluvia.csv", parse_dates=["fecha"], index_col="fecha")["mm"].asfreq("D")
m = ys.calcula("met.maximos", inicio=int(s.index[0].strftime("%Y%m%d")), serie=s, mes_inicio=9, minimo=90)
anual = m.tabla("anual")[["anio", "valor"]]

f = ys.calcula("est.ajuste", serie=anual, distribucion="gumbel", ajuste="momentos_l",
               periodos=[2, 10, 50, 100], confianza=90, remuestreos=1000, semilla=1)
f.tabla("cuantiles")
```

`NaN` cuenta como hueco. Con la misma semilla, el remuestreo da siempre lo mismo.

## Muchos escenarios

```python
base = ys.ejemplo("hid.crecida")
for nc in range(65, 91, 5):
    print(nc, ys.calcula("hid.crecida", base, nc=ys.supuesto(nc))["Q100"])
```

## Cuencas

```python
c = ys.cuenca("terreno.tif", -76.6245, -11.4578, grados=True, radio=150, exporta=["cuenca.gpkg"])
c["area"], c["pendiente"]
c.json["propuestas"]     # los cauces cercanos; elija otro con propuesta=1
```

## Errores

```python
try:
    ys.calcula("hid.crecida", base, nc=75)
except ys.ErrorYaku as e:
    print(e, e.codigo, e.campo)   # falta el origen del número de curva
```

## Repetir un estudio

El **Paquete del estudio** que guarda la ventana trae `repetir.py`. Descomprímalo y corra `python repetir.py`: vuelve a hacer cada cálculo y dice si sale igual.

## Con un asistente de IA

`yakusheds-cli mcp` es un servicio MCP: deja que un asistente, como Claude, use el motor. Así los números los da YakuSheds y no los inventa el asistente.

En el archivo de configuración de servidores MCP de su asistente ponga:

```json
{"mcpServers": {"yakusheds": {
  "command": "C:\\Users\\SU_USUARIO\\AppData\\Local\\Programs\\YakuSheds\\yakusheds-cli.exe",
  "args": ["mcp"]}}}
```

Después puede pedirle, por ejemplo: «con YakuSheds, calcula el tiempo de concentración de una cuenca de 120 km²».

El asistente puede buscar métodos, leer sus fichas, calcular, variar los datos, delimitar una cuenca y leer un proyecto `.yks`. No puede cambiar ni borrar archivos. Cada resultado le llega con sus avisos y sus fuentes: pídale que se los muestre.

## Sin Python: la línea de órdenes

```
yakusheds-cli lista
yakusheds-cli ficha hid.tc
yakusheds-cli ejemplo hid.tc > datos.json
yakusheds-cli calcula hid.tc datos.json
```

Con `--json` escribe la respuesta completa, para usarla desde R, Excel u otro programa.
