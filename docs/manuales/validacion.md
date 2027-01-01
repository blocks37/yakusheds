# Validación

Versión 0.7.0. Esta página se escribe sola al correr las comparaciones.

## Qué se comparó

- **Segunda implementación.** 141 métodos se compararon con otra implementación: una biblioteca ajena cuando existe (SciPy, lmoments3, hydrogr, climate-indices, SALib, pyet y el Fortran de Sacramento del NWS) y, si no, el método programado otra vez en Python. Son 3464 valores.
- **Ejemplos publicados.** 38 valores impresos en libros y manuales. 12 se leyeron en la publicación; los demás se anotaron de memoria y falta mirarlos en el libro.
- **Terreno.** Figuras con solución conocida y dos cuencas de Lima contra una segunda implementación. La interpolación de estaciones se comparó con SciPy y el balance por celda, con cálculos a mano.
- **Conservación.** El volumen de los hidrogramas y el cierre del balance del suelo.

Una segunda implementación descubre errores de programación. Las dos las escribió el mismo asistente de inteligencia artificial, así que una ecuación mal entendida podría repetirse en ambas. Por eso hay que cotejar cada ecuación con su publicación. Y ninguna de estas pruebas dice si el método sirve para su cuenca: eso se ve con aforos.

## Por método

| Método | Casos | Valores | Peor diferencia relativa | Tolerancia |
|---|---:|---:|---:|---:|
| Estadística descriptiva | 6 | 72 | 1 × 10<sup>−11</sup> | 1 × 10<sup>−6</sup> |
| Tendencia: Mann-Kendall y Sen | 10 | 74 | 7 × 10<sup>−11</sup> | 1 × 10<sup>−6</sup> |
| Cambio brusco: Pettitt, t, Welch y F | 5 | 45 | 2 × 10<sup>−14</sup> | 1 × 10<sup>−6</sup> |
| Riesgo de falla y periodo de retorno | 6 | 6 | 9 × 10<sup>−16</sup> | 1 × 10<sup>−6</sup> |
| Regresión simple | 11 | 36 | 3 × 10<sup>−11</sup> | 1 × 10<sup>−5</sup> |
| Bondad de un modelo: NSE, KGE, PBIAS y otros | 4 | 32 | 3 × 10<sup>−14</sup> | 1 × 10<sup>−6</sup> |
| Análisis de frecuencia: una distribución con banda | 112 | 866 | 9 × 10<sup>−6</sup> | 2 × 10<sup>−4</sup> |
| Forma de la cuenca | 5 | 30 | 6 × 10<sup>−16</sup> | 1 × 10<sup>−6</sup> |
| Curva hipsométrica | 5 | 20 | 7 × 10<sup>−16</sup> | 1 × 10<sup>−6</sup> |
| Pendiente del cauce principal | 5 | 20 | 6 × 10<sup>−16</sup> | 1 × 10<sup>−6</sup> |
| Red de drenaje | 1 | 5 | 0 | 1 × 10<sup>−6</sup> |
| Tiempo de concentración: diez fórmulas | 8 | 80 | 3 × 10<sup>−12</sup> | 1 × 10<sup>−6</sup> |
| Escorrentía por número de curva | 10 | 10 | 0 | 1 × 10<sup>−6</sup> |
| Infiltración de Horton | 3 | 6 | 8 × 10<sup>−10</sup> | 2 × 10<sup>−5</sup> |
| Infiltración de Green y Ampt | 3 | 3 | 3 × 10<sup>−11</sup> | 2 × 10<sup>−5</sup> |
| Infiltración de Philip y de Kostiakov-Lewis | 2 | 4 | 0 | 1 × 10<sup>−6</sup> |
| Índice φ | 1 | 2 | 2 × 10<sup>−16</sup> | 1 × 10<sup>−6</sup> |
| Método racional | 1 | 1 | 1 × 10<sup>−16</sup> | 1 × 10<sup>−6</sup> |
| Caudal instantáneo desde el medio de un día: Fuller | 1 | 1 | 0 | 1 × 10<sup>−6</sup> |
| Racional modificado de Témez | 5 | 20 | 4 × 10<sup>−16</sup> | 1 × 10<sup>−6</sup> |
| Hidrograma unitario del SCS | 3 | 12 | 6 × 10<sup>−16</sup> | 1 × 10<sup>−6</sup> |
| Hidrograma unitario de Clark | 4 | 5 | 1 × 10<sup>−7</sup> | 1 × 10<sup>−4</sup> |
| Hidrograma unitario de Nash | 3 | 9 | 3 × 10<sup>−15</sup> | 1 × 10<sup>−6</sup> |
| Convolución | 1 | 3 | 0 | 1 × 10<sup>−6</sup> |
| Crecida de diseño | 2 | 22 | 4 × 10<sup>−15</sup> | 1 × 10<sup>−6</sup> |
| Tránsito de Muskingum | 3 | 6 | 4 × 10<sup>−16</sup> | 1 × 10<sup>−6</sup> |
| Tránsito en embalse (Puls modificado) | 1 | 2 | 2 × 10<sup>−16</sup> | 1 × 10<sup>−6</sup> |
| Curva cota, área y volumen | 2 | 4 | 0 | 1 × 10<sup>−6</sup> |
| Curva de duración | 1 | 4 | 4 × 10<sup>−16</sup> | 1 × 10<sup>−6</sup> |
| Recesión de Maillet | 1 | 3 | 2 × 10<sup>−16</sup> | 1 × 10<sup>−6</sup> |
| Separación del caudal base (Eckhardt) | 1 | 2 | 1 × 10<sup>−15</sup> | 1 × 10<sup>−6</sup> |
| Pérdida de suelo: RUSLE | 3 | 6 | 1 × 10<sup>−16</sup> | 1 × 10<sup>−6</sup> |
| Sedimento de una crecida: MUSLE | 1 | 1 | 0 | 1 × 10<sup>−6</sup> |
| ETo de Penman-Monteith FAO-56 | 18 | 126 | 1 × 10<sup>−15</sup> | 1 × 10<sup>−6</sup> |
| ETo mensual: cinco métodos sobre los mismos datos | 3 | 15 | 2 × 10<sup>−16</sup> | 1 × 10<sup>−6</sup> |
| Máximos anuales desde una serie diaria | 2 | 6 | 2 × 10<sup>−16</sup> | 1 × 10<sup>−6</sup> |
| Serie mensual desde una diaria | 2 | 4 | 0 | 1 × 10<sup>−6</sup> |
| Relleno de un dato faltante | 2 | 2 | 1 × 10<sup>−16</sup> | 1 × 10<sup>−6</sup> |
| Doble masa | 1 | 3 | 0 | 1 × 10<sup>−6</sup> |
| Lluvia media de la cuenca | 1 | 1 | 0 | 1 × 10<sup>−6</sup> |
| Polígonos de Thiessen | 6 | 12 | 2 × 10<sup>−16</sup> | 1 × 10<sup>−6</sup> |
| Ajuste de una ecuación IDF | 2 | 7 | 5 × 10<sup>−8</sup> | 1 × 10<sup>−4</sup> |
| Tabla IDF | 5 | 9 | 2 × 10<sup>−16</sup> | 1 × 10<sup>−6</sup> |
| Tormenta de diseño (hietograma) | 7 | 92 | 9 × 10<sup>−15</sup> | 1 × 10<sup>−6</sup> |
| Balance de humedad del suelo | 2 | 8 | 0 | 1 × 10<sup>−6</sup> |
| Índice de sequía: SPI, SPEI, RDI, SRI, SDI y SSI | 20 | 52 | 3 × 10<sup>−7</sup> | 2 × 10<sup>−2</sup> |
| GR4J: simular | 3 | 12 | 4 × 10<sup>−14</sup> | 1 × 10<sup>−6</sup> |
| Ley de Darcy | 1 | 2 | 0 | 1 × 10<sup>−6</sup> |
| Pozo en régimen permanente: Thiem y Dupuit | 2 | 2 | 2 × 10<sup>−16</sup> | 1 × 10<sup>−6</sup> |
| Descenso de Theis | 3 | 9 | 3 × 10<sup>−16</sup> | 1 × 10<sup>−6</sup> |
| Ensayo de bombeo: Theis y Cooper-Jacob | 2 | 5 | 2 × 10<sup>−9</sup> | 1 × 10<sup>−5</sup> |
| Ensayo de recuperación | 1 | 2 | 0 | 1 × 10<sup>−6</sup> |
| Recarga por fluctuación del nivel | 1 | 1 | 2 × 10<sup>−16</sup> | 1 × 10<sup>−6</sup> |
| Recarga por balance del suelo o por cloruros | 2 | 5 | 2 × 10<sup>−12</sup> | 1 × 10<sup>−6</sup> |
| Acuífero y río: balance e intercambio | 6 | 9 | 2 × 10<sup>−7</sup> | 2 × 10<sup>−3</sup> |
| ETP diaria de Oudin, solo con temperatura | 4 | 4 | 1 × 10<sup>−10</sup> | 2 × 10<sup>−3</sup> |
| ETo mensual de Blaney y Criddle (FAO-24) | 4 | 52 | 8 × 10<sup>−16</sup> | 1 × 10<sup>−6</sup> |
| ETo horaria: ASCE estandarizada | 4 | 17 | 7 × 10<sup>−3</sup> | 8 × 10<sup>−3</sup> |
| Agua que pide un cultivo: Kc por etapa o Kcb + Ke | 6 | 26 | 3 × 10<sup>−16</sup> | 1 × 10<sup>−6</sup> |
| Rellenar una serie con estaciones vecinas | 5 | 25 | 7 × 10<sup>−14</sup> | 2 × 10<sup>−5</sup> |
| Homogeneidad: SNHT, Buishand y corrección | 4 | 20 | 5 × 10<sup>−2</sup> | 2 × 10<sup>−1</sup> |
| Gradiente con la altitud (lluvia orográfica o temperatura) | 2 | 12 | 7 × 10<sup>−13</sup> | 1 × 10<sup>−6</sup> |
| Series sobre umbral: Pareto generalizada | 8 | 56 | 2 × 10<sup>−6</sup> | 2 × 10<sup>−5</sup> |
| Análisis regional de frecuencia (momentos L) | 12 | 48 | 2 × 10<sup>−1</sup> | 2 |
| Frecuencia cuando los máximos cambian con los años | 6 | 24 | 2 × 10<sup>−8</sup> | 1 × 10<sup>−4</sup> |
| Balance hídrico de la cuenca | 1 | 7 | 3 × 10<sup>−15</sup> | 1 × 10<sup>−6</sup> |
| Caudal ecológico | 1 | 16 | 3 × 10<sup>−15</sup> | 1 × 10<sup>−5</sup> |
| Oferta y demanda de agua, con escenarios | 1 | 5 | 2 × 10<sup>−16</sup> | 1 × 10<sup>−6</sup> |
| Operación de un reservorio: balance, garantía y escenarios | 1 | 8 | 2 × 10<sup>−9</sup> | 1 × 10<sup>−5</sup> |
| Curva de gasto sólido y sedimento del año | 3 | 24 | 1 × 10<sup>−15</sup> | 1 × 10<sup>−6</sup> |
| Arrastre de fondo | 2 | 10 | 9 × 10<sup>−14</sup> | 1 × 10<sup>−6</sup> |
| Colmatación de un reservorio | 2 | 10 | 3 × 10<sup>−16</sup> | 1 × 10<sup>−6</sup> |
| GR5J: simular | 2 | 6 | 1 × 10<sup>−10</sup> | 1 × 10<sup>−6</sup> |
| GR6J: simular | 2 | 6 | 1 × 10<sup>−10</sup> | 1 × 10<sup>−6</sup> |
| HBV: simular | 1 | 3 | 1 × 10<sup>−10</sup> | 1 × 10<sup>−6</sup> |
| Modelo de tanques: simular | 1 | 3 | 9 × 10<sup>−11</sup> | 1 × 10<sup>−6</sup> |
| TOPMODEL: simular | 1 | 3 | 1 × 10<sup>−10</sup> | 1 × 10<sup>−6</sup> |
| Sacramento (SAC-SMA): simular | 2 | 6 | 1 × 10<sup>−10</sup> | 1 × 10<sup>−6</sup> |
| Cuenca partida en subcuencas | 1 | 3 | 1 × 10<sup>−8</sup> | 1 × 10<sup>−6</sup> |
| Nieve por grados-día o CemaNeige | 2 | 7 | 3 × 10<sup>−12</sup> | 1 × 10<sup>−8</sup> |
| Balance de masa de un glaciar | 3 | 15 | 2 × 10<sup>−5</sup> | 2 × 10<sup>−3</sup> |
| Balance de energía de la nieve o el hielo | 1 | 3 | 3 × 10<sup>−15</sup> | 1 × 10<sup>−5</sup> |
| Balance de agua de un bofedal o humedal | 1 | 5 | 5 × 10<sup>−13</sup> | 1 × 10<sup>−7</sup> |
| Siembra de agua: qochas y zanjas de infiltración | 2 | 10 | 1 × 10<sup>−3</sup> | 2 × 10<sup>−2</sup> |
| Infiltración de Holtan | 3 | 6 | 8 × 10<sup>−7</sup> | 2 × 10<sup>−3</sup> |
| Percolación bajo las raíces y recarga | 2 | 12 | 2 × 10<sup>−12</sup> | 1 × 10<sup>−8</sup> |
| Intercepción de la lluvia por las plantas | 6 | 15 | 3 × 10<sup>−16</sup> | 1 × 10<sup>−6</sup> |
| Agua retenida en charcos | 3 | 6 | 2 × 10<sup>−16</sup> | 1 × 10<sup>−6</sup> |
| Hidrograma distribuido: ModClark | 2 | 8 | 1 × 10<sup>−4</sup> | 2 × 10<sup>−3</sup> |
| Tránsito por onda cinemática o difusiva | 3 | 6 | 9 × 10<sup>−5</sup> | 1 × 10<sup>−2</sup> |
| Tránsito de Muskingum-Cunge | 3 | 5 | 3 × 10<sup>−3</sup> | 1 × 10<sup>−2</sup> |
| Índice de Palmer: PDSI y PDSI autocalibrado | 10 | 30 | 2 × 10<sup>−1</sup> | 6 × 10<sup>−1</sup> |
| GR2M: simular | 6 | 12 | 3 × 10<sup>−15</sup> | 1 × 10<sup>−6</sup> |
| Témez mensual: simular | 6 | 12 | 6 × 10<sup>−16</sup> | 1 × 10<sup>−6</sup> |
| Lutz Scholz: caudales mensuales de la sierra | 10 | 120 | 2 × 10<sup>−13</sup> | 1 × 10<sup>−6</sup> |
| Caudal sin estación de aforo | 4 | 20 | 2 × 10<sup>−8</sup> | 1 × 10<sup>−6</sup> |
| Aforo con correntómetro | 4 | 20 | 4 × 10<sup>−16</sup> | 1 × 10<sup>−9</sup> |
| Aforo con flotador | 3 | 12 | 2 × 10<sup>−16</sup> | 1 × 10<sup>−9</sup> |
| Aforo con trazador | 4 | 7 | 3 × 10<sup>−14</sup> | 1 × 10<sup>−6</sup> |
| Curva de gasto | 4 | 16 | 1 × 10<sup>−8</sup> | 1 × 10<sup>−4</sup> |
| Nivel y velocidad en un cauce | 6 | 36 | 3 × 10<sup>−14</sup> | 1 × 10<sup>−7</sup> |
| Tiempo de concentración por recorridos | 3 | 3 | 5 × 10<sup>−5</sup> | 3 × 10<sup>−4</sup> |
| Pendiente de la cuenca desde un plano | 2 | 5 | 2 × 10<sup>−16</sup> | 1 × 10<sup>−12</sup> |
| Muskingum: hallar K y X | 4 | 20 | 4 × 10<sup>−14</sup> | 1 × 10<sup>−4</sup> |
| Curva del embalse y del vertedero | 1 | 5 | 4 × 10<sup>−16</sup> | 1 × 10<sup>−9</sup> |
| Mac Math | 4 | 4 | 2 × 10<sup>−6</sup> | 2 × 10<sup>−5</sup> |
| Creager para el Perú | 7 | 7 | 0 | 1 × 10<sup>−10</sup> |
| Hidrograma unitario desde una crecida | 4 | 48 | 7 × 10<sup>−15</sup> | 1 × 10<sup>−6</sup> |
| Cambiar la duración de un hidrograma unitario | 3 | 12 | 0 | 1 × 10<sup>−9</sup> |
| Separar una crecida | 3 | 18 | 7 × 10<sup>−16</sup> | 1 × 10<sup>−8</sup> |
| Índice W | 1 | 2 | 0 | 1 × 10<sup>−12</sup> |
| Pérdida inicial y constante | 3 | 3 | 3 × 10<sup>−4</sup> | 2 × 10<sup>−3</sup> |
| Horton desde un ensayo | 4 | 12 | 2 × 10<sup>−8</sup> | 1 × 10<sup>−4</sup> |
| Trasladar caudales a otro punto | 1 | 3 | 2 × 10<sup>−16</sup> | 1 × 10<sup>−10</sup> |
| Caudal desde cuencas vecinas | 3 | 18 | 2 × 10<sup>−16</sup> | 1 × 10<sup>−9</sup> |
| Histograma y ojiva | 3 | 48 | 1 × 10<sup>−16</sup> | 1 × 10<sup>−9</sup> |
| Intervalos de la media y la variancia | 3 | 15 | 5 × 10<sup>−16</sup> | 1 × 10<sup>−8</sup> |
| Regresión múltiple | 7 | 103 | 2 × 10<sup>−12</sup> | 1 × 10<sup>−7</sup> |
| Posición de graficación | 6 | 12 | 2 × 10<sup>−15</sup> | 1 × 10<sup>−9</sup> |
| Distribución con parámetros dados | 12 | 72 | 2 × 10<sup>−15</sup> | 1 × 10<sup>−6</sup> |
| Persistencia mensual | 1 | 6 | 4 × 10<sup>−16</sup> | 1 × 10<sup>−9</sup> |
| Dos variables a la vez | 5 | 35 | 3 × 10<sup>−4</sup> | 5 × 10<sup>−3</sup> |
| Pronóstico mensual | 2 | 23 | 4 × 10<sup>−13</sup> | 1 × 10<sup>−7</sup> |
| Series sintéticas y volumen de embalse | 1 | 74 | 2 × 10<sup>−2</sup> | 2 × 10<sup>−1</sup> |
| Satélite o rejilla contra la estación | 3 | 27 | 2 × 10<sup>−14</sup> | 1 × 10<sup>−9</sup> |
| Corregir el sesgo de una serie | 10 | 70 | 9 × 10<sup>−6</sup> | 2 × 10<sup>−4</sup> |
| Cambio climático: método delta | 1 | 7 | 1 × 10<sup>−14</sup> | 1 × 10<sup>−9</sup> |
| El Niño y otros índices | 2 | 18 | 9 × 10<sup>−14</sup> | 1 × 10<sup>−8</sup> |
| Sequía de la lluvia al río | 1 | 4 | 1 × 10<sup>−15</sup> | 1 × 10<sup>−4</sup> |
| Pluviograma: hietograma y máximas por duración | 3 | 80 | 5 × 10<sup>−16</sup> | 1 × 10<sup>−9</sup> |
| Curvas de altura, área y duración | 3 | 36 | 2 × 10<sup>−16</sup> | 1 × 10<sup>−8</sup> |
| Leer una tabla IDF | 3 | 3 | 0 | 1 × 10<sup>−9</sup> |
| Evaporación de un espejo de agua | 9 | 17 | 2 × 10<sup>−2</sup> | 3 × 10<sup>−2</sup> |
| Agua útil del suelo y turno de riego | 1 | 4 | 0 | 1 × 10<sup>−10</sup> |
| Evapotranspiración real anual | 3 | 8 | 2 × 10<sup>−16</sup> | 1 × 10<sup>−10</sup> |
| Demanda de riego de varios cultivos | 3 | 9 | 0 | 1 × 10<sup>−9</sup> |
| De mensual a anual | 4 | 16 | 3 × 10<sup>−16</sup> | 1 × 10<sup>−9</sup> |
| Ajustar mi ecuación | 3 | 22 | 4 × 10<sup>−8</sup> | 1 × 10<sup>−4</sup> |
| Incertidumbre de mi fórmula | 2 | 10 | 2 × 10<sup>−2</sup> | 4 × 10<sup>−1</sup> |
| Escribir mi modelo | 1 | 5 | 1 × 10<sup>−13</sup> | 1 × 10<sup>−9</sup> |
| Control de lluvia y caudal | 1 | 7 | 3 × 10<sup>−14</sup> | 1 × 10<sup>−8</sup> |

Donde la tolerancia es mayor que 10<sup>−6</sup>, la referencia usa integración numérica o un optimizador que no llega más lejos.

## Sin caso numérico propio

- **Análisis de frecuencia: comparar distribuciones:** ajusta lo mismo que el análisis de una distribución, que sí está comparado; se prueba que ordene bien.
- **Curvas IDF desde el pluviógrafo:** se prueba que recupere θ y η de lluvias hechas con una ecuación conocida, a menos de 5 % y 1 %, y que su tabla siga esa ecuación.
- **Hidrograma unitario de Snyder:** se compara con el ejemplo publicado, abajo.
- **GR4J: calibrar y comprobar:** se prueba que recupere parámetros conocidos: X1 a menos de 15 % y X4 a menos de 10 %, con KGE mayor que 0.9.
- **GR5J: calibrar y comprobar:** el modelo está comparado en su simulación, y los buscadores hallan máximos conocidos; se prueba que ajuste y que la simulación repita el mismo caudal.
- **GR6J: calibrar y comprobar:** el modelo está comparado en su simulación, y los buscadores hallan máximos conocidos; se prueba que ajuste y que la simulación repita el mismo caudal.
- **HBV: calibrar y comprobar:** el modelo está comparado en su simulación, y los buscadores hallan máximos conocidos; se prueba que ajuste y que la simulación repita el mismo caudal.
- **Sacramento (SAC-SMA): calibrar y comprobar:** el modelo está comparado en su simulación, y los buscadores hallan máximos conocidos; se prueba que ajuste y que la simulación repita el mismo caudal.
- **TOPMODEL: calibrar y comprobar:** el modelo está comparado en su simulación, y los buscadores hallan máximos conocidos; se prueba que ajuste y que la simulación repita el mismo caudal.
- **Modelo de tanques: calibrar y comprobar:** el modelo está comparado en su simulación, y los buscadores hallan máximos conocidos; se prueba que ajuste y que la simulación repita el mismo caudal.
- **Comparar modelos, también en años secos:** se prueba que gane el modelo con que se hizo la serie y que los años secos sean de verdad los de menos lluvia.
- **Calibrar con dos objetivos: NSGA-II:** el buscador llega al frente exacto de una función conocida (ZDT1); en el modelo se prueba que ningún extremo sea peor que el equilibrio.
- **Incertidumbre del modelo: GLUE:** se prueba que queden suficientes ajustes buenos y que la banda contenga más de 80 % de los caudales de la comprobación.
- **Sensibilidad de los parámetros: Morris y Sobol:** Morris y Sobol dan los índices exactos de la función de Ishigami; en el modelo se prueba un caso de respuesta evidente.
- **GR2M: calibrar y comprobar:** se prueba que recupere X1 y X2 conocidos, a menos de 2 %.
- **Témez mensual: calibrar y comprobar:** se prueba que recupere sus cuatro parámetros conocidos, a menos de 5 %.

## Ejemplos publicados

| Fuente | Resultado | Publicado | YakuSheds | Diferencia admitida | Leído en la fuente |
|---|---|---:|---:|---:|---|
| FAO-56, ejemplo 8: Ra el 3 de septiembre a 20° S = 32.2 MJ/m²/día | `ra` | 32.2 | 32.194 | 0.05 | sí |
| FAO-56, ejemplo 9: horas de luz el 3 de septiembre a 20° S = 11.7 h | `horas` | 11.7 | 11.666 | 0.05 | sí |
| FAO-56, ejemplo 18: Uccle, 6 de julio | `eto` | 3.88 | 3.8803 | 0.01 | sí |
| FAO-56, ejemplo 18: Uccle, 6 de julio | `rn` | 13.28 | 13.283 | 0.01 | sí |
| FAO-56, ejemplo 18: Uccle, 6 de julio | `u2` | 2.078 | 2.0776 | 0.001 | sí |
| FAO-56, ejemplo 18: Uccle, 6 de julio | `ea` | 1.409 | 1.4086 | 0.001 | sí |
| FAO-56, ejemplo 20: Lyon, julio, por Hargreaves = 5.0 mm/día | `hargreaves` | 5 | 5.0331 | 0.05 | sí |
| FAO-56, ejemplo 20: Lyon, julio, por Hargreaves = 5.0 mm/día | `eto` | 4.56 | 4.5604 | 0.02 | sí |
| FAO-56, ejemplo 20: Lyon, julio, por Hargreaves = 5.0 mm/día | `ra` | 40.55 | 40.555 | 0.05 | sí |
| Chow, Maidment y Mays (1988), ejemplo 5.5.1: 5 pulgadas, NC 83.8 | `q` | 82.55 | 82.577 | 0.13 | falta |
| Chow, Maidment y Mays (1988), ejemplo 5.5.1: 5 pulgadas, NC 83.8 | `s` | 49.022 | 49.103 | 0.13 | falta |
| Chow, Maidment y Mays (1988), ejemplo 5.5.1: suelo húmedo | `q` | 104.902 | 104.54 | 0.38 | falta |
| Chow, Maidment y Mays (1988), ejemplo 5.5.1: suelo húmedo | `nc` | 92.3 | 92.247 | 0.06 | falta |
| Chow, Maidment y Mays (1988), ejemplo 7.7.2: Snyder, 2500 km², 6 h (la fuente corta el retardo de 25.59 a 25.5 h) | `retardo` | 25.5 | 25.586 | 0.1 | falta |
| Chow, Maidment y Mays (1988), ejemplo 7.7.2: Snyder, 2500 km², 6 h (la fuente corta el retardo de 25.59 a 25.5 h) | `tr` | 4.64 | 4.652 | 0.02 | falta |
| Chow, Maidment y Mays (1988), ejemplo 7.7.2: Snyder, 2500 km², 6 h (la fuente corta el retardo de 25.59 a 25.5 h) | `tl` | 25.8 | 25.923 | 0.13 | falta |
| Chow, Maidment y Mays (1988), ejemplo 7.7.2: Snyder, 2500 km², 6 h (la fuente corta el retardo de 25.59 a 25.5 h) | `qp` | 14.92 | 14.852 | 0.08 | falta |
| Chow, Maidment y Mays (1988), ejemplo 7.7.2: Snyder, 2500 km², 6 h (la fuente corta el retardo de 25.59 a 25.5 h) | `w75` | 25.6 | 25.74 | 0.15 | falta |
| Chow, Maidment y Mays (1988), ejemplo 7.7.2: Snyder, 2500 km², 6 h (la fuente corta el retardo de 25.59 a 25.5 h) | `w50` | 44.9 | 45.151 | 0.3 | falta |
| Chow, Maidment y Mays (1988), ejemplo 7.7.3: SCS, 3 km², Tc 1.25 h, 10 min | `tp` | 0.833 | 0.83333 | 0.0005 | falta |
| Chow, Maidment y Mays (1988), ejemplo 7.7.3: SCS, 3 km², Tc 1.25 h, 10 min | `qp` | 0.749 | 0.7488 | 0.0005 | falta |
| Chow, Maidment y Mays (1988), ejemplo 8.4.1: coeficientes de Muskingum | `c0` | 0.0631 | 0.063136 | 5e-05 | falta |
| Chow, Maidment y Mays (1988), ejemplo 8.4.1: coeficientes de Muskingum | `c1` | 0.3442 | 0.3442 | 5e-05 | falta |
| Chow, Maidment y Mays (1988), ejemplo 8.4.1: coeficientes de Muskingum | `c2` | 0.5927 | 0.59267 | 5e-05 | falta |
| Chow, Maidment y Mays (1988), ejemplo 8.4.1: coeficientes de Muskingum | `q` | 642 | 641.79 | 1 | falta |
| Chow, Maidment y Mays (1988), ejemplo 12.2.1: Gumbel por momentos, lluvia de 10 minutos en Chicago, 1913-1947 | `par1` | 0.569 | 0.56904 | 0.001 | falta |
| Chow, Maidment y Mays (1988), ejemplo 12.2.1: Gumbel por momentos, lluvia de 10 minutos en Chicago, 1913-1947 | `par2` | 0.138 | 0.13828 | 0.0005 | falta |
| Chow, Maidment y Mays (1988), ejemplo 12.2.1: Gumbel por momentos, lluvia de 10 minutos en Chicago, 1913-1947 | `T5` | 0.78 | 0.77645 | 0.005 | falta |
| Chow, Maidment y Mays (1988), ejemplo 12.2.1: Gumbel por momentos, lluvia de 10 minutos en Chicago, 1913-1947 | `T10` | 0.88 | 0.88021 | 0.005 | falta |
| Chow, Maidment y Mays (1988), ejemplo 12.2.1: Gumbel por momentos, lluvia de 10 minutos en Chicago, 1913-1947 | `T50` | 1.11 | 1.1086 | 0.005 | falta |
| Tabla de W(u) de Theis: u = 1 | `W` | 0.219 | 0.21938 | 0.006 | falta |
| Tabla de W(u) de Theis: u = 0.1 | `W` | 1.82 | 1.8229 | 0.006 | falta |
| Tabla de W(u) de Theis: u = 0.01 | `W` | 4.04 | 4.0379 | 0.006 | falta |
| Tabla de W(u) de Theis: u = 0.001 | `W` | 6.33 | 6.3315 | 0.006 | falta |
| Tabla de W(u) de Theis: u = 0.0001 | `W` | 8.63 | 8.6332 | 0.006 | falta |
| Kruseman y de Ridder (1994), ensayo Oude Korendijk, piezómetro a 30 m: recta de Jacob trazada a mano | `T` | 385 | 396.06 | 20 | sí |
| Kruseman y de Ridder (1994), ensayo Oude Korendijk, piezómetro a 30 m: recta de Jacob trazada a mano | `S` | 0.00017 | 0.00016049 | 2e-05 | sí |
| Kruseman y de Ridder (1994), ensayo Oude Korendijk, piezómetro a 30 m: curva de Theis superpuesta a mano (la fuente da además S = 0.00016; por mínimos cuadrados sale 0.00018 y no se exige que coincida) | `T` | 392 | 380.1 | 25 | sí |

La diferencia admitida es media unidad de la última cifra impresa, o algo más donde la fuente redondea pasos intermedios.

## Terreno

| | Obrajillo | Referencia | Río Blanco | Referencia |
|---|---:|---:|---:|---:|
| Área, km² | 375.27 | 375.466 | 202.137 | 202.138 |
| Altitud media, m | 4403.1 | 4402.63 | 4656.25 | 4656.15 |
| Altitud mínima, m | 2678.71 | 2679.18 | 3508.1 | 3507.98 |
| Altitud máxima, m | 5319.43 | 5336.66 | 5557.22 | 5557.05 |
| Pendiente, % | 41.7955 | 41.8086 | 47.8388 | 47.8554 |
| Cauce, km | 45.177 | 44.9665 | 37.6804 | 37.7865 |
| Drenaje, km/km² | 0.687288 | 0.68827 | 0.628674 | 0.62976 |
| Orden de Strahler | 4 | 4 | 4 | 4 |

Las dos implementaciones colocan la malla con media celda de diferencia. Por eso la cumbre y la salida no coinciden exactamente.

## Errores conocidos, convertidos en pruebas

- **Crecidas independientes.** En ríos inventados con meses de caudal alto, el motor cuenta las mismas crecidas que otro algoritmo. Hasta la 0.4.0 el motor y la referencia compartían el mismo error, y por eso la comparación no lo vio.
- **Autocorrelación con años que faltan.** La varianza de Mann-Kendall coincide con la fórmula programada aparte y, a menos de 3 %, con 40 000 series simuladas.
- **Lectura de la lluvia.** El recorrido comprueba que sin esa respuesta no salga un caudal.

## Lo que falta comprobar

- **Cotejo con las publicaciones.** Las ecuaciones se programaron sin tener a la vista todas las publicaciones originales. Antes de usar un método en un estudio, compare la ecuación de la guía científica con su fuente.
- Los cuatro tipos de tormenta SCS se transcribieron de tablas publicadas. Solo se comprobó que sean continuos y sumen 1. Coteje los números con el libro.
- **Referencias.** Los DOI de los primeros métodos se comprobaron en Crossref. De los que entraron después, no todos: abra cada enlace antes de citarlo.
- HBV, el modelo de tanques y TOPMODEL solo se compararon con una segunda implementación hecha por el mismo asistente.
- El PDSI autocalibrado se parece al de climate-indices, pero no coincide cifra a cifra.
- **Aforos.** La calibración se comprobó en un solo río, el Lurín, con dos estaciones. Está en [Calibración con aforos](calibracion-lurin.html). En otros ríos puede ir mejor o peor.
- El caudal sin estación de aforo no acertó el día a día en el Lurín. Sin un caudal de apoyo sale casi cuarenta veces menor que el medido.
- Lutz Scholz se hizo para la sierra. Las curvas de lluvia efectiva se tomaron de una tesis de la PUCP, no del documento de 1980, y se comprobó que empalman con sus rectas.
- La versión 0.3 se usó en un Windows 11 real. Las 0.4 a 0.6 se probaron en Wine.
- **Ecuaciones de la 0.5.** Mac Math y Creager salen de fuentes secundarias, porque no se encontró la publicación original. El programa los rotula como referenciales.
- **Lluvia PISCO en la costa.** En la desembocadura del Lurín hay una celda de PISCOp 3.0 con 213 mm al año, que no es creíble para la costa de Lima. No entra en la cuenca de Antapucro.
- El mapa base no se ha probado con los servidores de internet: el equipo donde se compiló no llega a ellos.
