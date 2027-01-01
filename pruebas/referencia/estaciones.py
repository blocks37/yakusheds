"""Referencia de la interpolación de estaciones: spline de lámina delgada con scipy.interpolate.RBFInterpolator y distancia inversa con numpy.

Los valores que imprime están copiados en pruebas/terreno.cpp.
"""
import numpy as np
from scipy.interpolate import RBFInterpolator

E = np.array([[318000, 8731000, 372], [326500, 8745200, 548], [331900, 8736100, 455], [322300, 8738600, 410], [336200, 8741500, 602], [315400, 8742700, 331]], float)
Q = np.array([[323415, 8735525], [329055, 8742005], [326055, 8731985]], float)
L = np.hypot(*(E[:, None, :2] - E[None, :, :2]).T).max()
s = RBFInterpolator(E[:, :2] / L, E[:, 2], kernel="thin_plate_spline", degree=1)(Q / L)
d = np.hypot(*(Q[:, None] - E[None, :, :2]).transpose(2, 0, 1))
i = (E[:, 2] / d**2).sum(1) / (1 / d**2).sum(1)
for a, b in zip(s, i):
    print(f"{{{a:.9g}, {b:.9g}}},")
