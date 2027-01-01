# Calibración y comprobación con caudales medidos

Río Lurín, estaciones Antapucro y Antioquía. Versión 0.7.0. Esta página la escribe `docs/herramientas/lurin.py`: cualquiera puede repetirla.

## En corto

- **HBV reproduce el río en años que no vio.** Calibrado con 2018 a 2022, da un KGE de 0.68 en los otros 2120 días medidos, y el volumen se aparta 7 %. 1 es perfecto; por debajo de −0.41 es peor que usar el caudal medio.
- **El estiaje sale bajo** si se calibra con KGE. Para caudal ecológico o estiaje, elija «Un punto medio».
- **2023 falla en las dos estaciones a la vez.** El modelo da más del doble de lo medido. Antapucro y Antioquía coinciden entre sí, así que la sospecha cae sobre la lluvia de ese verano.
- **Sin aforos no se acierta el día a día.** El caudal generado sin estación da el volumen si se conoce la media, pero no la forma.

## Los datos

| | Antapucro | Antioquía |
|---|---:|---:|
| Código CAMELS-PE | PE_212700 | PE_47A00F5E |
| Área según CAMELS-PE, km² | 950.4 | 806.4 |
| Área que delimita YakuSheds, km² | 951.5 | 805.4 |
| Altitud media según CAMELS-PE, m | 3499 | 3722 |
| Altitud media en YakuSheds, m | 3498 | 3723 |
| Días con caudal medido | 3418 | 542 |
| Caudal medio de esos días, m³/s | 4.96 | 3.74 |

CAMELS-PE da el caudal en mm por día. Se pasó a m³/s con su área: Q = mm × A / 86.4. Se comprobó con dos boletines del SENAMHI de Antapucro: 1.8 m³/s el 15 de junio de 2021 (aquí 1.83) y 0.9 m³/s a las 8 de la mañana del 13 de julio de 2021 (aquí 1.01 de media del día).

La lluvia de CAMELS-PE se comparó con la media de las celdas de PISCOp 3.0 dentro de la cuenca: 353 y 352 mm al año, con una correlación de 0.99.

## Qué modelo sirve

Calibrados con setiembre de 2018 a agosto de 2022. «Comprobación» es todo lo demás: 2014 a 2017 y 2022 a 2025.

| Modelo | KGE, calibración | KGE, comprobación | NSE, comprobación | Sesgo, % | KGE 2014 a 2017 | KGE 2022 a 2025 |
|---|---:|---:|---:|---:|---:|---:|
| GR4J | 0.71 | 0.25 | −0.75 | 13 | 0.36 | −0.11 |
| GR5J | 0.70 | 0.42 | −0.34 | 2 | 0.47 | 0.09 |
| GR6J | 0.65 | 0.44 | −0.30 | 4 | 0.51 | 0.13 |
| HBV | 0.85 | 0.68 | 0.34 | −7 | 0.58 | 0.48 |
| Sacramento | 0.70 | 0.69 | 0.35 | −2 | 0.70 | 0.48 |
| Tanques | 0.28 | 0.39 | −0.24 | −31 | 0.46 | 0.05 |
| Simulado de CAMELS-PE | 0.72 | 0.81 | 0.66 | −7 | 0.65 | 0.61 |

El simulado de CAMELS-PE es el de PISCO-ARNOVIC, el modelo del SENAMHI. Sirve de vara, pero no se sabe si sus parámetros se buscaron con estos mismos años.

## ¿Depende del periodo elegido?

Sí. HBV, calibrado con cada tramo y medido en los tres (KGE):

| Calibrado con | 2014 a 2017 | 2018 a 2022 | 2022 a 2025 |
|---|---:|---:|---:|
| 2014 a 2017 | 0.72 | 0.46 | 0.04 |
| 2018 a 2022 | 0.58 | 0.85 | 0.48 |
| 2022 a 2025 | 0.40 | 0.56 | 0.82 |

El periodo de 2018 a 2022 es el que mejor pasa a los otros. Los de 2014 a 2017 piden cuidado: en el año hidrológico 2014-2015 el río llevó 82 % de la lluvia, algo difícil de creer en una cuenca donde la evapotranspiración es casi cuatro veces la lluvia.

## Crecidas y estiaje

Caudal que se iguala o supera ese tiempo, en m³/s, en los días medidos:

| | 5 % | 25 % | 50 % | 75 % | 95 % | KGE, comprobación |
|---|---:|---:|---:|---:|---:|---:|
| **Medido** | 19.36 | 7.03 | 1.27 | 0.33 | 0.07 | |
| HBV con KGE | 20.93 | 6.44 | 0.81 | 0.09 | 0.01 | 0.68 |
| HBV con KGE de raíces (un punto medio) | 19.22 | 6.39 | 1.29 | 0.20 | 0.07 | 0.70 |
| HBV con NSE de logaritmos (estiaje) | 10.43 | 4.03 | 1.00 | 0.31 | 0.10 | 0.48 |

Con seis semillas distintas, el KGE de comprobación de HBV va de 0.65 a 0.70.

## ¿Pasan los parámetros a Antioquía?

No, con estos datos. Con los parámetros de Antapucro y la lluvia de Antioquía, HBV da un KGE de −1.79 en 542 días y 2.7 veces el caudal medido. El simulado de CAMELS-PE da 0.86.

Pero el fallo no es solo del traspaso. En los mismos meses, HBV también se pasa en Antapucro, donde se calibró:

| Mes | Medido en Antapucro | HBV | Medido en Antioquía | HBV |
|---|---:|---:|---:|---:|
| 2023-01 | 5.2 | 12.4 | 6.3 | 13.2 |
| 2023-02 | 9.7 | 26.2 | 7.7 | 27.3 |
| 2023-03 | 18.1 | 45.3 | 14.0 | 44.3 |
| 2023-04 | 8.2 | 18.4 | 7.4 | 17.6 |
| 2024-01 | 13.2 | 16.5 | 4.2 | 18.1 |
| 2024-02 | 11.5 | 15.3 | 4.2 | 16.1 |
| 2024-03 | 12.8 | 13.2 | 3.7 | 13.6 |
| 2024-04 | 8.9 | 10.0 | 1.3 | 9.9 |

En 2023 las dos estaciones se parecen y el modelo da más del doble: apunta a la lluvia. De enero a abril de 2024 es distinto: Antioquía mide cerca de un tercio de Antapucro, aunque es el 85 % de la misma cuenca. Ahí conviene revisar la curva de gasto de Antioquía con el SENAMHI antes de usarla.

## Modelos mensuales

Con 108 meses medidos; el 60 % calibra y el resto comprueba.

| Modelo | KGE, calibración | KGE, comprobación | NSE, comprobación | Sesgo, % |
|---|---:|---:|---:|---:|
| GR2M | 0.70 | 0.56 | 0.31 | 2 |
| Témez | 0.70 | 0.72 | 0.64 | 0 |

## El caudal generado sin estación, contra lo medido

La prueba a ciegas: se esconde el caudal y se genera con lo que se dice conocer.

| Se conoce | Caudal medio generado, m³/s | KGE del día a día |
|---|---:|---:|
| Nada | 0.13 | −0.45 |
| La media del año | 4.96 | −0.46 |
| La media de cada mes | 4.18 | −0.03 |

Lo medido da 4.91 m³/s al año. En esta cuenca seca, el caudal generado no reemplaza a una estación.

## Crecidas de diseño

Con los máximos medidos en diez años, llevados de la media del día al pico con Fuller, el programa halla un **número de curva de 83.9**: con él la tormenta da los 95.5 m³/s medidos para 10 años. CAMELS-PE da para estas cuencas entre 81 y 86. Las dos fuentes son independientes y coinciden.

| Periodo de retorno, años | Tormenta con NC = 83.9, m³/s | Frecuencia de lo medido, m³/s |
|---:|---:|---:|
| 10 | 95 | 96 |
| 50 | 206 | 170 |
| 100 | 270 | 212 |

Diez años de registro sostienen periodos de hasta unos 10 años. Lo de 50 y 100 es extrapolación en las dos columnas. En 2017 la estación dejó de medir el mismo mes de la crecida: ese máximo pudo ser mayor.

## Lo que esto no dice

- El área alta tiene riego y siete presas según CAMELS-PE. El caudal medido no es el natural.
- Los parámetros de HBV quedan cerca de sus bordes: el suelo guarda muy poca agua. Suele pasar cuando la lluvia está subestimada en la parte alta. El modelo acierta el caudal; no lo use para hablar de la humedad del suelo.
- **La lluvia parece poca para el caudal medido.** Con la lluvia de CAMELS-PE, las fórmulas de balance (Turc, Pike) dejan entre 0.4 y 0.8 m³/s de media, y el SENAMHI midió 4.9. Puede faltar lluvia en la altura, entrar agua regulada en lagunas, o estar alta la curva de gasto. Los modelos calibrados lo compensan con sus parámetros; un balance sin calibrar, no.
- Se probó multiplicar la lluvia por 1.5 a 4, por si está subestimada en la altura. En HBV y Sacramento la comprobación empeoró, y en los GR no mejoró de forma clara. No se usa.

## Fuentes

Llauca, H., Montesinos-Cáceres, C., Gutiérrez-Reynaga, M. y Lavado-Casimiro, W. (2026). CAMELS-PE, versión 2.0. Zenodo. [doi:10.5281/zenodo.23890227](https://doi.org/10.5281/zenodo.23890227). CC BY 4.0.

Gutiérrez, L., Huerta, A., Vásquez, S. y Lavado-Casimiro, W. (2026). PISCOp v3.0. Hydrology, 13(11), 306.

SENAMHI. Boletines de monitoreo hidrológico del 15 de junio y del 13 de julio de 2021.
