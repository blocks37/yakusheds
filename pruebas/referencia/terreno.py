"""Segunda implementación del módulo de terreno, en Python con NumPy y Numba.

Relleno por prioridad (Barnes y otros, 2014), D8 (O'Callaghan y Mark, 1984) y pendiente de Horn (1981),
con su propia proyección a UTM 18S. Imprime los valores que usa pruebas/terreno.cpp.

    pip install numpy numba tifffile imagecodecs pyproj
    python pruebas/referencia/terreno.py
"""
import heapq, math, pathlib
import numpy as np, tifffile
from numba import njit
from pyproj import Transformer

DATOS = pathlib.Path(__file__).resolve().parents[2] / 'datos'


def carga(f, cel=31.):
    t = tifffile.TiffFile(DATOS / f'{f}.tif').pages[0]
    z = t.asarray().astype(float)
    tg = {k.name: k.value for k in t.tags.values()}
    sx, sy, _ = tg['ModelPixelScaleTag']
    _, _, _, x0, y0, _ = tg['ModelTiepointTag']
    pix = 1 if 'GTRasterType' in str(tg) else 1
    h, w = z.shape
    lon = x0 + sx * np.arange(w)
    lat = y0 - sy * np.arange(h)
    T = Transformer.from_crs(4326, 32718, always_xy=True)
    I = Transformer.from_crs(32718, 4326, always_xy=True)
    ex, ny = T.transform(np.r_[lon[[0, -1, 0, -1]]], np.r_[lat[[0, 0, -1, -1]]])
    E = np.arange(math.ceil(min(ex) / cel) * cel, max(ex), cel)
    N = np.arange(math.floor(max(ny) / cel) * cel, min(ny), -cel)
    g = np.full((len(N), len(E)), np.nan)
    for i, n in enumerate(N):
        lo, la = I.transform(E, np.full(len(E), n))
        c = (lo - lon[0]) / sx
        r = (lat[0] - la) / sy
        c0 = np.floor(c).astype(int)
        r0 = np.floor(r).astype(int)
        ok = (c0 >= 0) & (r0 >= 0) & (c0 < w - 1) & (r0 < h - 1)
        c0, r0, fc, fr = c0[ok], r0[ok], (c - np.floor(c))[ok], (r - np.floor(r))[ok]
        g[i, ok] = (z[r0, c0] * (1 - fc) + z[r0, c0 + 1] * fc) * (1 - fr) + (z[r0 + 1, c0] * (1 - fc) + z[r0 + 1, c0 + 1] * fc) * fr
    return g, E, N, cel


DX = np.array([1, 1, 0, -1, -1, -1, 0, 1])
DY = np.array([0, 1, 1, 1, 0, -1, -1, -1])


def flood(z):
    h, w = z.shape
    f = z.copy()
    par = np.full(z.shape, -1, np.int8)
    done = np.isnan(z)
    q = []
    k = 0
    order = []
    v = ~np.isnan(z)
    edge = np.zeros_like(v)
    p = np.pad(v, 1)
    for d in range(8):
        edge |= ~p[1 + DY[d]:h + 1 + DY[d], 1 + DX[d]:w + 1 + DX[d]]
    for r, c in zip(*np.where(edge & v)):
        heapq.heappush(q, (f[r, c], k, r, c))
        k += 1
        done[r, c] = True
    while q:
        e, _, r, c = heapq.heappop(q)
        order.append(r * w + c)
        for d in range(8):
            a, b = r + DY[d], c + DX[d]
            if 0 <= a < h and 0 <= b < w and not done[a, b]:
                done[a, b] = True
                f[a, b] = max(z[a, b], e)
                par[a, b] = (d + 4) % 8
                heapq.heappush(q, (f[a, b], k, a, b))
                k += 1
    return f, par, np.array(order)


@njit
def d8(f, par, DX, DY):
    h, w = f.shape
    o = par.copy()
    for r in range(1, h - 1):
        for c in range(1, w - 1):
            if f[r, c] != f[r, c]:
                continue
            m = 0.
            k = -1
            for d in range(8):
                g = f[r + DY[d], c + DX[d]]
                if g == g:
                    s = (f[r, c] - g) / (1. if d % 2 == 0 else 1.4142135623730951)
                    if s > m + 1e-12:
                        m = s
                        k = d
            if k >= 0:
                o[r, c] = k
    return o


@njit
def acum(o, order, DX, DY):
    h, w = o.shape
    a = np.ones(h * w)
    # orden topologico por grado de entrada
    gr = np.zeros(h * w, np.int32)
    for i in range(h * w):
        d = o[i // w, i % w]
        if d >= 0:
            gr[i + DY[d] * w + DX[d]] += 1
    st = [i for i in range(h * w) if gr[i] == 0]
    while st:
        i = st.pop()
        d = o[i // w, i % w]
        if d >= 0:
            j = i + DY[d] * w + DX[d]
            a[j] += a[i]
            gr[j] -= 1
            if gr[j] == 0:
                st.append(j)
    return a


@njit
def sube(o, k0, DX, DY):
    h, w = o.shape
    m = np.zeros(h * w, np.bool_)
    L = np.zeros(h * w)
    st = [k0]
    m[k0] = True
    mx = 0.
    im = k0
    while st:
        i = st.pop()
        r, c = i // w, i % w
        for d in range(8):
            a, b = r + DY[d], c + DX[d]
            if 0 <= a < h and 0 <= b < w and o[a, b] == (d + 4) % 8:
                j = a * w + b
                if not m[j]:
                    m[j] = True
                    L[j] = L[i] + (1. if d % 2 == 0 else 1.4142135623730951)
                    st.append(j)
                    if L[j] > mx:
                        mx = L[j]
                        im = j
    return m, L, mx, im


if __name__ == '__main__':
    for f, x, y in (('obrajillo', 322927, 8733134), ('rio_blanco', 362886, 8702444)):
        g, E, N, cel = carga(f)
        z, par, order = flood(g)
        o = d8(z, par, DX, DY)
        a = acum(o, order, DX, DY).reshape(g.shape)
        c, r = int(round((x - E[0]) / cel)), int(round((N[0] - y) / cel))
        win = a[r - 3:r + 4, c - 3:c + 4]
        dr, dc = np.unravel_index(win.argmax(), win.shape)
        r, c = r + dr - 3, c + dc - 3
        k = r * g.shape[1] + c
        m, L, mx, im = sube(o, k, DX, DY)
        M = m.reshape(g.shape)
        ar = M.sum() * cel * cel / 1e6
        gx, gy = np.full_like(g, np.nan), np.full_like(g, np.nan)
        gx[1:-1, 1:-1] = ((g[:-2, 2:] + 2 * g[1:-1, 2:] + g[2:, 2:]) - (g[:-2, :-2] + 2 * g[1:-1, :-2] + g[2:, :-2])) / 8 / cel
        gy[1:-1, 1:-1] = ((g[2:, :-2] + 2 * g[2:, 1:-1] + g[2:, 2:]) - (g[:-2, :-2] + 2 * g[:-2, 1:-1] + g[:-2, 2:])) / 8 / cel
        Ld = sum(cel * (1 if o.flat[i] % 2 == 0 else math.sqrt(2)) for i in np.flatnonzero((a * cel * cel >= 1e6) & M) if i != k)
        print(
            f"{f}: área {ar:.4f} km², altitud {np.nanmin(g[M]):.2f} / {np.nanmean(g[M]):.2f} / {np.nanmax(g[M]):.2f} m, "
            f"pendiente {100 * np.nanmean(np.hypot(gx, gy)[M]):.4f} %, cauce {mx * cel / 1000:.4f} km, drenaje {Ld / 1000 / ar:.5f} km/km²")
