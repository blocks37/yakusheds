#!/usr/bin/env bash
# Reúne en una carpeta todo lo que YakuSheds necesita para correr en Windows.
# Uso: instalador/arma.sh <carpeta de compilación> <prefijo de Qt, GDAL y PROJ> <carpeta de salida>
# Sirve en Linux (compilación cruzada con MinGW) y en MSYS2.
set -euo pipefail
B=$1 P=$2 S=$3
R=$(cd "$(dirname "$0")/.." && pwd)
rm -rf "$S"; mkdir -p "$S"/{platforms,iconengines,imageformats,tls,proj,datos,manuales,python,licencias}
cp "$B"/src/ui/YakuSheds.exe "$B"/yakusheds-cli.exe "$B"/libyakusheds.dll "$S"/
# Bibliotecas: se siguen las dependencias hasta que no falte ninguna
OBJ=$(command -v x86_64-w64-mingw32-objdump || command -v objdump)
STRIP=$(command -v x86_64-w64-mingw32-strip || command -v strip)
PLUG=$P/plugins; [ -d "$PLUG" ] || PLUG=$P/share/qt6/plugins
cp "$PLUG"/platforms/qwindows.dll "$S"/platforms/
cp "$PLUG"/iconengines/qsvgicon.dll "$S"/iconengines/
cp "$PLUG"/imageformats/{qsvg,qjpeg}.dll "$S"/imageformats/
cp "$PLUG"/tls/qschannelbackend.dll "$S"/tls/   # mapa base por https
SITIOS=("$P/bin" "$P/lib" /usr/lib/gcc/x86_64-w64-mingw32/*-posix /usr/x86_64-w64-mingw32/lib)
while :; do
  N=0
  for d in $(find "$S" -name '*.dll' -o -name '*.exe' | xargs -d '\n' "$OBJ" -p 2>/dev/null | sed -n 's/^\s*DLL Name: //p' | sort -u); do
    [ -e "$S/$d" ] && continue
    for q in "${SITIOS[@]}"; do if [ -e "$q/$d" ]; then cp "$q/$d" "$S"/; N=1; break; fi; done
  done
  [ $N = 0 ] && break
done
find "$S" \( -name '*.dll' -o -name '*.exe' \) -exec "$STRIP" --strip-unneeded {} +
cp "$P"/share/proj/proj.db "$S"/proj/
cp "$P"/share/gdal/*.{csv,json} "$S"/proj/ 2>/dev/null || true
cp "$R"/datos/lurin.tif "$R"/datos/lurin-series.csv "$R"/datos/lurin-maximos.csv "$R"/datos/LEAME.txt "$S"/datos/
mkdir -p "$S"/datos/limites; cp "$R"/datos/limites/peru.gpkg "$S"/datos/limites/
# Las páginas piden sus imágenes y su estilo al lado, igual que en la web
mkdir -p "$S"/manuales/{manual,imagenes,estilo}
cp "$R"/docs/manual/* "$S"/manuales/manual/; sed -i 's#"../index.html#"https://blocks37.github.io/yakusheds/#g' "$S"/manuales/manual/*.html  # aquí no va la portada
cp "$R"/docs/imagenes/*.webp "$S"/manuales/imagenes/; cp "$R"/docs/estilo/{tipos.css,manual.css,OFL.txt,archivo.woff2,archivo-signos.woff2} "$S"/manuales/estilo/
cp -r "$R"/python/yakusheds "$R"/python/pyproject.toml "$S"/python/; rm -rf "$S"/python/yakusheds/__pycache__
cp "$R"/licencias/* "$S"/licencias/
du -sh "$S"
