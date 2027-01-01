#!/usr/bin/env bash
# Construye YakuSheds para Windows desde Ubuntu 24.04 (también dentro de Windows, con WSL).
# La primera vez compila Qt, SQLite, PROJ, HDF5, NetCDF y GDAL: unas dos horas con 2 núcleos. Después, solo YakuSheds.
#
#   sudo apt install build-essential cmake ninja-build git curl tcl sqlite3 nsis wine g++-mingw-w64-x86-64-posix mingw-w64-tools nlohmann-json3-dev doctest-dev libboost-math-dev python3-markdown
#   instalador/cruzada/construye.sh
set -euo pipefail
export YS_CRUZADA=${YS_CRUZADA:-$HOME/yakusheds-cruzada}
R=$(cd "$(dirname "$0")/../.." && pwd); T=$R/instalador/cruzada/mingw.cmake; P=$YS_CRUZADA/pre
VERSION=$(sed -n 's/^project(YakuSheds VERSION \([0-9.]*\).*/\1/p' "$R/CMakeLists.txt")
mkdir -p "$YS_CRUZADA"/{src,b} "$P"/{bin,lib,include,lib/cmake,share/cmake}; cd "$YS_CRUZADA"
baja() { [ -d "src/$1" ] && return; mkdir -p "src/$1.tmp"; curl -fL "https://codeload.github.com/$2/tar.gz/refs/tags/$3" | tar xz --strip-components=1 -C "src/$1.tmp"; mv "src/$1.tmp" "src/$1"; }
baja qtbase qt/qtbase v6.8.3; baja qtsvg qt/qtsvg v6.8.3; baja gdal OSGeo/gdal v3.10.3; baja proj OSGeo/PROJ 9.5.1; baja sqlite sqlite/sqlite version-3.45.1
baja expat libexpat/libexpat R_2_6_4; baja zlib madler/zlib v1.3.1; baja hdf5 HDFGroup/hdf5 hdf5_1.14.5; baja netcdf Unidata/netcdf-c v4.9.2

if [ ! -f qth/bin/qmake ]; then   # herramientas de Qt para Linux: moc, rcc
  cmake -S src/qtbase -B b/qth -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$PWD/qth" -DQT_BUILD_TESTS=OFF -DQT_BUILD_EXAMPLES=OFF -DFEATURE_gui=OFF -DFEATURE_widgets=OFF -DFEATURE_sql=OFF -DFEATURE_network=OFF -DFEATURE_dbus=OFF -DFEATURE_testlib=OFF -DFEATURE_icu=OFF -DFEATURE_glib=OFF -DFEATURE_xml=ON
  ninja -C b/qth; ninja -C b/qth install > /dev/null
fi
if [ ! -f "$P/bin/Qt6Widgets.dll" ]; then
  cmake -S src/qtbase -B b/qtw -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE="$T" -DCMAKE_INSTALL_PREFIX="$P" -DQT_HOST_PATH="$PWD/qth" -DQT_BUILD_TESTS=OFF -DQT_BUILD_EXAMPLES=OFF -DFEATURE_sql=OFF -DFEATURE_network=ON -DFEATURE_schannel=ON -DFEATURE_dbus=OFF -DFEATURE_testlib=OFF -DINPUT_opengl=no -DFEATURE_vulkan=OFF -DFEATURE_icu=OFF -DFEATURE_openssl=OFF -DFEATURE_system_zlib=OFF -DFEATURE_system_png=OFF -DFEATURE_system_jpeg=OFF -DFEATURE_system_freetype=OFF -DFEATURE_system_harfbuzz=OFF -DFEATURE_system_pcre2=OFF
  ninja -C b/qtw; ninja -C b/qtw install > /dev/null
fi
QT="-DCMAKE_TOOLCHAIN_FILE=$P/lib/cmake/Qt6/qt.toolchain.cmake -DQT_HOST_PATH=$PWD/qth"
if [ ! -f "$P/bin/Qt6Svg.dll" ]; then cmake -S src/qtsvg -B b/svg -G Ninja -DCMAKE_BUILD_TYPE=Release $QT -DCMAKE_INSTALL_PREFIX="$P" -DQT_BUILD_TESTS=OFF -DQT_BUILD_EXAMPLES=OFF; ninja -C b/svg; ninja -C b/svg install > /dev/null; fi
if [ ! -f "$P/bin/libsqlite3-0.dll" ]; then
  mkdir -p b/sqlite; (cd b/sqlite; ../../src/sqlite/configure --disable-tcl > /dev/null; make sqlite3.c > /dev/null
  x86_64-w64-mingw32-gcc -O2 -s -shared -DSQLITE_API='__declspec(dllexport)' -DSQLITE_ENABLE_RTREE -DSQLITE_ENABLE_COLUMN_METADATA -DSQLITE_THREADSAFE=1 sqlite3.c -o "$P/bin/libsqlite3-0.dll" -Wl,--out-implib,"$P/lib/libsqlite3.dll.a"; cp sqlite3.h "$P/include/")
fi
SQ="-DSQLite3_INCLUDE_DIR=$P/include -DSQLite3_LIBRARY=$P/lib/libsqlite3.dll.a"; C="-G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE=$T -DCMAKE_INSTALL_PREFIX=$P -DBUILD_SHARED_LIBS=ON -DBUILD_APPS=OFF -DBUILD_TESTING=OFF"
if [ ! -f "$P/bin/libproj_9.dll" ]; then cmake -S src/proj -B b/proj $C $SQ -DENABLE_TIFF=OFF -DENABLE_CURL=OFF -DBUILD_PROJSYNC=OFF -DEXE_SQLITE3="$(command -v sqlite3)"; ninja -C b/proj; ninja -C b/proj install > /dev/null; fi
# Para leer KML y KMZ (expat) y NetCDF (zlib, HDF5 y netCDF-C). HDF5 prueba el compilador con wine.
[ -f "$P/lib/libexpat.dll.a" ] || { cmake -S src/expat/expat -B b/expat $C -DEXPAT_BUILD_TOOLS=OFF -DEXPAT_BUILD_EXAMPLES=OFF -DEXPAT_BUILD_TESTS=OFF -DEXPAT_BUILD_DOCS=OFF; ninja -C b/expat install > /dev/null; }
[ -f "$P/lib/libzlib.dll.a" ] || { cmake -S src/zlib -B b/zlib $C -DZLIB_BUILD_EXAMPLES=OFF; ninja -C b/zlib install > /dev/null; }
Z="-DZLIB_INCLUDE_DIR=$P/include -DZLIB_LIBRARY=$P/lib/libzlib.dll.a"
if ! ls "$P"/bin/*netcdf*.dll > /dev/null 2>&1; then
  cmake -S src/hdf5 -B b/hdf5 $C -DBUILD_STATIC_LIBS=OFF -DHDF5_BUILD_EXAMPLES=OFF -DHDF5_BUILD_TOOLS=OFF -DHDF5_BUILD_CPP_LIB=OFF -DHDF5_BUILD_FORTRAN=OFF -DHDF5_ENABLE_Z_LIB_SUPPORT=ON $Z -DHDF5_ENABLE_SZIP_SUPPORT=OFF -DCMAKE_CROSSCOMPILING_EMULATOR="$(command -v wine)"
  ninja -C b/hdf5 install > /dev/null
  cmake -S src/netcdf -B b/netcdf $C -DENABLE_DAP=OFF -DENABLE_BYTERANGE=OFF -DENABLE_NCZARR=OFF -DENABLE_TESTS=OFF -DENABLE_EXAMPLES=OFF -DBUILD_UTILITIES=OFF -DENABLE_PLUGINS=OFF -DENABLE_LIBXML2=OFF -DENABLE_FILTER_TESTING=OFF -DENABLE_HDF5=ON -DHDF5_DIR="$P/cmake" $Z -DZLIB_LIBRARY_RELEASE="$P/lib/libzlib.dll.a" -DNC_FIND_SHARED_LIBS=ON
  ninja -C b/netcdf install > /dev/null
fi
if [ ! -f "$P/bin/libgdal-36.dll" ]; then
  cmake -S src/gdal -B b/gdal $C $SQ -DBUILD_PYTHON_BINDINGS=OFF -DBUILD_JAVA_BINDINGS=OFF -DBUILD_CSHARP_BINDINGS=OFF -DGDAL_USE_EXTERNAL_LIBS=OFF -DGDAL_USE_INTERNAL_LIBS=ON -DGDAL_BUILD_OPTIONAL_DRIVERS=OFF -DOGR_BUILD_OPTIONAL_DRIVERS=OFF -DGDAL_ENABLE_DRIVER_AAIGRID=ON -DGDAL_ENABLE_DRIVER_HFA=ON -DGDAL_ENABLE_DRIVER_SRTMHGT=ON -DGDAL_ENABLE_DRIVER_NETCDF=ON -DOGR_ENABLE_DRIVER_GPKG=ON -DOGR_ENABLE_DRIVER_SQLITE=ON -DOGR_ENABLE_DRIVER_KML=ON -DGDAL_USE_SQLITE3=ON -DGDAL_USE_EXPAT=ON -DEXPAT_INCLUDE_DIR="$P/include" -DEXPAT_LIBRARY="$P/lib/libexpat.dll.a" -DGDAL_USE_NETCDF=ON -DNETCDF_INCLUDE_DIR="$P/include" -DNETCDF_LIBRARY="$P/lib/libnetcdf.dll.a" -DPROJ_DIR="$P/lib/cmake/proj" -DPROJ_INCLUDE_DIR="$P/include" -DPROJ_LIBRARY_RELEASE="$P/lib/libproj.dll.a" -DACCEPT_MISSING_SQLITE3_MUTEX_ALLOC=ON -DACCEPT_MISSING_SQLITE3_RTREE=ON
  ninja -C b/gdal; ninja -C b/gdal install > /dev/null
fi
# Bibliotecas de solo cabeceras: se copian las de Ubuntu
ln -sfn /usr/include/boost "$P/include/boost"; cp -r /usr/include/nlohmann /usr/include/doctest "$P/include/"; cp -r /usr/share/cmake/nlohmann_json "$P/share/cmake/"; cp -r /usr/lib/cmake/doctest "$P/lib/cmake/"; sed -i "s#set(_IMPORT_PREFIX \"/usr\")#set(_IMPORT_PREFIX \"$P\")#" "$P/lib/cmake/doctest/doctestTargets.cmake"

[ -f "$R/docs/manual/manual-de-usuario.html" ] || python3 "$R/docs/herramientas/construye.py"
cmake -S "$R" -B b/yakusheds -G Ninja -DCMAKE_BUILD_TYPE=Release $QT -Dnlohmann_json_DIR="$P/share/cmake/nlohmann_json" -Ddoctest_DIR="$P/lib/cmake/doctest" -DBOOST_MATH_INCLUDE="$P/include" -DGDAL_DIR="$P/lib/cmake/gdal"
ninja -C b/yakusheds
"$R/instalador/arma.sh" "$PWD/b/yakusheds" "$P" "$PWD/YakuSheds"
makensis -V2 -DVERSION="$VERSION" -DORIGEN="$PWD/YakuSheds" -DSALIDA="$PWD/YakuSheds-$VERSION-instalador.exe" "$R/instalador/yakusheds.nsi"
ls -la "$PWD/YakuSheds-$VERSION-instalador.exe"
