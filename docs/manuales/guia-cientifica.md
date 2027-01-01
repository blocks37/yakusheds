# Guía científica de los métodos

Versión 0.7.0. Esta guía se escribe sola desde las fichas del motor: lo que dice es lo que el programa hace.

En cada dato, **origen** quiere decir que el programa exige indicar si es medido, calculado, de tabla o supuesto.

## Índice

**Estadística.** [Estadística descriptiva](#est-descriptiva) · [Tendencia: Mann-Kendall y Sen](#est-tendencia) · [Cambio brusco: Pettitt, t, Welch y F](#est-cambio) · [Análisis de frecuencia: comparar distribuciones](#est-frecuencia) · [Análisis de frecuencia: una distribución con banda](#est-ajuste) · [Bondad de un modelo: NSE, KGE, PBIAS y otros](#est-desempeno) · [Riesgo de falla y periodo de retorno](#est-riesgo) · [Regresión simple](#est-regresion) · [Series sobre umbral: Pareto generalizada](#est-pot) · [Análisis regional de frecuencia (momentos L)](#est-regional) · [Frecuencia cuando los máximos cambian con los años](#est-no-estacionario) · [Histograma y ojiva](#est-histograma) · [Intervalos de la media y la variancia](#est-intervalos) · [Regresión múltiple](#est-multiple) · [Posición de graficación](#est-posicion) · [Distribución con parámetros dados](#est-conocidos) · [Dos variables a la vez](#est-copula) · [Pronóstico mensual](#est-pronostico) · [Series sintéticas y volumen de embalse](#est-sinteticas)

**Hidrología.** [Persistencia mensual](#est-persistencia) · [Forma de la cuenca](#hid-forma) · [Curva hipsométrica](#hid-hipsometria) · [Pendiente del cauce principal](#hid-cauce) · [Red de drenaje](#hid-red) · [Tiempo de concentración: diez fórmulas](#hid-tc) · [Escorrentía por número de curva](#hid-numero-curva) · [Infiltración de Horton](#hid-horton) · [Infiltración de Green y Ampt](#hid-green-ampt) · [Infiltración de Philip y de Kostiakov-Lewis](#hid-infiltracion-simple) · [Índice φ](#hid-indice-phi) · [Método racional](#hid-racional) · [Caudal instantáneo desde el medio de un día: Fuller](#hid-fuller) · [Racional modificado de Témez](#hid-temez) · [Hidrograma unitario del SCS](#hid-hu-scs) · [Hidrograma unitario de Snyder](#hid-hu-snyder) · [Hidrograma unitario de Clark](#hid-hu-clark) · [Hidrograma unitario de Nash](#hid-hu-nash) · [Convolución](#hid-convolucion) · [Crecida de diseño](#hid-crecida) · [Tránsito de Muskingum](#hid-muskingum) · [Tránsito en embalse (Puls modificado)](#hid-embalse) · [Curva cota, área y volumen](#hid-cota-volumen) · [Curva de duración](#hid-duracion) · [Recesión de Maillet](#hid-recesion) · [Separación del caudal base (Eckhardt)](#hid-caudal-base) · [Pérdida de suelo: RUSLE](#hid-rusle) · [Sedimento de una crecida: MUSLE](#hid-musle) · [Aforo con correntómetro](#hid-aforo) · [Aforo con flotador](#hid-flotador) · [Aforo con trazador](#hid-trazador) · [Curva de gasto](#hid-curva-gasto) · [Nivel y velocidad en un cauce](#hid-manning) · [Tiempo de concentración por recorridos](#hid-tc-recorridos) · [Pendiente de la cuenca desde un plano](#hid-pendiente-cuenca) · [Muskingum: hallar K y X](#hid-muskingum-calibrar) · [Curva del embalse y del vertedero](#hid-curva-embalse) · [Mac Math](#hid-mac-math) · [Creager para el Perú](#hid-creager) · [Hidrograma unitario desde una crecida](#hid-hu-medido) · [Cambiar la duración de un hidrograma unitario](#hid-curva-s) · [Separar una crecida](#hid-separar) · [Índice W](#hid-indice-w) · [Pérdida inicial y constante](#hid-inicial-constante) · [Horton desde un ensayo](#hid-horton-ajuste) · [Trasladar caudales a otro punto](#hid-traslado) · [Infiltración de Holtan](#hid-holtan) · [Percolación bajo las raíces y recarga](#hid-percolacion) · [Intercepción de la lluvia por las plantas](#hid-intercepcion) · [Agua retenida en charcos](#hid-depresiones) · [Hidrograma distribuido: ModClark](#hid-modclark) · [Tránsito de Muskingum-Cunge](#hid-muskingum-cunge) · [Tránsito por onda cinemática o difusiva](#hid-onda) · [Nieve por grados-día o CemaNeige](#hid-nieve) · [Balance de masa de un glaciar](#hid-glaciar) · [Balance de energía de la nieve o el hielo](#hid-nieve-energia) · [Balance de agua de un bofedal o humedal](#hid-bofedal) · [Siembra de agua: qochas y zanjas de infiltración](#hid-qocha) · [Balance hídrico de la cuenca](#hid-balance-cuenca) · [Caudal ecológico](#hid-caudal-ecologico) · [Oferta y demanda de agua, con escenarios](#hid-oferta-demanda) · [Operación de un reservorio: balance, garantía y escenarios](#hid-reservorio) · [Curva de gasto sólido y sedimento del año](#hid-gasto-solido) · [Arrastre de fondo](#hid-arrastre) · [Colmatación de un reservorio](#hid-colmatacion) · [Caudal desde cuencas vecinas](#hid-vecinas)

**Meteorología.** [Máximos anuales desde una serie diaria](#met-maximos) · [Serie mensual desde una diaria](#met-mensual) · [ETo de Penman-Monteith FAO-56](#met-eto-diaria) · [ETo mensual: cinco métodos sobre los mismos datos](#met-eto-mensual) · [Relleno de un dato faltante](#met-faltantes) · [Doble masa](#met-doble-masa) · [Lluvia media de la cuenca](#met-lluvia-media) · [Polígonos de Thiessen](#met-thiessen) · [Ajuste de una ecuación IDF](#met-idf-ajuste) · [Tabla IDF](#met-idf) · [Tormenta de diseño (hietograma)](#met-tormenta) · [Balance de humedad del suelo](#met-balance-suelo) · [Índice de sequía: SPI, SPEI, RDI, SRI, SDI y SSI](#met-sequia) · [Pluviograma: hietograma y máximas por duración](#met-pluviograma) · [Curvas de altura, área y duración](#met-altura-area) · [Leer una tabla IDF](#met-leer-idf) · [Curvas IDF desde el pluviógrafo](#met-idf-pluviografo) · [Evaporación de un espejo de agua](#met-evaporacion) · [Agua útil del suelo y turno de riego](#met-agua-util) · [Evapotranspiración real anual](#met-etr-anual) · [Demanda de riego de varios cultivos](#met-riego) · [De mensual a anual](#met-anual) · [ETP diaria de Oudin, solo con temperatura](#met-oudin) · [ETo mensual de Blaney y Criddle (FAO-24)](#met-blaney-criddle) · [ETo horaria: ASCE estandarizada](#met-eto-horaria) · [Agua que pide un cultivo: Kc por etapa o Kcb + Ke](#met-cultivo) · [Rellenar una serie con estaciones vecinas](#met-relleno) · [Homogeneidad: SNHT, Buishand y corrección](#met-homogeneidad) · [Gradiente con la altitud (lluvia orográfica o temperatura)](#met-gradiente) · [Índice de Palmer: PDSI y PDSI autocalibrado](#met-pdsi) · [Satélite o rejilla contra la estación](#met-satelite) · [Corregir el sesgo de una serie](#met-sesgo) · [Cambio climático: método delta](#met-cambio-climatico) · [El Niño y otros índices](#met-el-nino) · [Sequía de la lluvia al río](#met-sequia-rio)

**Agua subterránea.** [Ley de Darcy](#sub-darcy) · [Pozo en régimen permanente: Thiem y Dupuit](#sub-thiem) · [Descenso de Theis](#sub-theis) · [Ensayo de bombeo: Theis y Cooper-Jacob](#sub-bombeo) · [Ensayo de recuperación](#sub-recuperacion) · [Recarga por fluctuación del nivel](#sub-recarga) · [Recarga por balance del suelo o por cloruros](#sub-recarga-balance) · [Acuífero y río: balance e intercambio](#sub-rio)

**Modelación.** [GR4J: simular](#mod-gr4j) · [GR4J: calibrar y comprobar](#mod-gr4j-calibrar) · [GR5J: simular](#mod-gr5j) · [GR5J: calibrar y comprobar](#mod-gr5j-calibrar) · [GR6J: simular](#mod-gr6j) · [GR6J: calibrar y comprobar](#mod-gr6j-calibrar) · [HBV: simular](#mod-hbv) · [HBV: calibrar y comprobar](#mod-hbv-calibrar) · [Sacramento (SAC-SMA): simular](#mod-sacramento) · [Sacramento (SAC-SMA): calibrar y comprobar](#mod-sacramento-calibrar) · [TOPMODEL: simular](#mod-topmodel) · [TOPMODEL: calibrar y comprobar](#mod-topmodel-calibrar) · [Modelo de tanques: simular](#mod-tanque) · [Modelo de tanques: calibrar y comprobar](#mod-tanque-calibrar) · [Comparar modelos, también en años secos](#mod-comparar) · [Escribir mi modelo](#mod-propio) · [Calibrar con dos objetivos: NSGA-II](#mod-varios-objetivos) · [Incertidumbre del modelo: GLUE](#mod-glue) · [Sensibilidad de los parámetros: Morris y Sobol](#mod-sensibilidad) · [Cuenca partida en subcuencas](#mod-semidistribuido) · [GR2M: simular](#mod-gr2m) · [GR2M: calibrar y comprobar](#mod-gr2m-ajustar) · [Témez mensual: simular](#mod-temez) · [Témez mensual: calibrar y comprobar](#mod-temez-ajustar) · [Lutz Scholz: caudales mensuales de la sierra](#mod-lutz-scholz) · [Caudal sin estación de aforo](#mod-sin-aforo) · [Ajustar mi ecuación](#mod-ecuacion) · [Incertidumbre de mi fórmula](#mod-formula) · [Control de lluvia y caudal](#mod-control)

## Estadística

<h3 id="est-descriptiva">Estadística descriptiva</h3>

Resume una serie: centro, dispersión, forma y momentos L.

`est.descriptiva`, versión 1.0

**Ecuación.** s² = Σ(x − x̄)² / (n − 1);  λ₂ = 2b₁ − b₀

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Serie | `serie` |  | lista |  |

**Supone.** Los datos pertenecen a una misma población.

**Límites.** La curtosis y τ₄ son inestables con menos de 30 datos.

**Fuentes.** Hosking, J. R. M. (1990). L-moments: analysis and estimation of distributions using linear combinations of order statistics. J. R. Stat. Soc. B, 52, 105-124. [doi:10.1111/j.2517-6161.1990.tb01775.x](https://doi.org/10.1111/j.2517-6161.1990.tb01775.x) Chow, V. T., Maidment, D. R. y Mays, L. W. (1988). Applied Hydrology. McGraw-Hill.

<h3 id="est-tendencia">Tendencia: Mann-Kendall y Sen</h3>

Prueba si una serie anual sube o baja y mide cuánto cambia por año.

`est.tendencia`, versión 1.0

**Ecuación.** Z = (S ∓ 1)/√V;  pendiente de Sen = mediana[(xⱼ − xᵢ)/(tⱼ − tᵢ)]

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Serie anual | `serie` |  | Año, Valor |  |
| Nivel de significancia | `significancia` | % | 0.1 a 30 |  |

**Supone.** Cada año se parece al anterior como en un proceso AR(1), o no se parece.

**Límites.** Sin corregir la autocorrelación, la prueba ve tendencia más veces de las debidas. Se dan las dos probabilidades. La aproximación normal pide 10 años o más.

**Fuentes.** Mann, H. B. (1945). Nonparametric tests against trend. Econometrica, 13, 245-259. Hamed, K. H. (2009). Exact distribution of the Mann-Kendall trend test statistic for persistent data. J. Hydrol., 365, 86-94. [doi:10.1016/j.jhydrol.2008.11.024](https://doi.org/10.1016/j.jhydrol.2008.11.024) Sen, P. K. (1968). Estimates of the regression coefficient based on Kendall's tau. J. Am. Stat. Assoc., 63, 1379-1389.

<h3 id="est-cambio">Cambio brusco: Pettitt, t, Welch y F</h3>

Busca el año en que cambia la media y compara los dos tramos.

`est.cambio`, versión 1.0

**Ecuación.** K = máx|Σᵢ≤ₜ Σⱼ&gt;ₜ sgn(xᵢ − xⱼ)|;  p ≈ 2·exp[−6K²/(n³ + n²)]

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Serie anual | `serie` |  | Año, Valor |  |
| Año de corte | `corte` |  | Lo busca Pettitt, Lo indico yo |  |
| Primer año del segundo tramo | `anio` |  | 1500 a 2300 |  |

**Supone.** Los años son independientes entre sí.

**Límites.** Cada tramo necesita al menos 3 años. La probabilidad de Pettitt es aproximada; vale para p menor que 0.5.

**Fuentes.** Pettitt, A. N. (1979). A non-parametric approach to the change-point problem. Applied Statistics, 28, 126-135. [doi:10.2307/2346729](https://doi.org/10.2307/2346729) Chow, V. T., Maidment, D. R. y Mays, L. W. (1988). Applied Hydrology. McGraw-Hill.

<h3 id="est-frecuencia">Análisis de frecuencia: comparar distribuciones</h3>

Ajusta doce distribuciones a los máximos anuales y las ordena con un solo criterio.

`est.frecuencia`, versión 1.0

**Ecuación.** A² = −n − (1/n) Σ(2i − 1)[ln Fᵢ + ln(1 − Fₙ₊₁₋ᵢ)];  AIC = 2k − 2 ln L

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Máximos anuales | `serie` |  | Año, Valor |  |
| Método de ajuste | `ajuste` |  | Momentos L, Momentos, Máxima verosimilitud |  |
| Criterio para ordenar | `criterio` |  | Anderson-Darling, Kolmogórov-Smirnov, AIC, BIC |  |
| Periodos de retorno | `periodos` | años | 1.01 a 100000 |  |

**Supone.** Los máximos son independientes y de la misma población. No hay tendencia ni cambio brusco: pruébelo antes.

**Límites.** El primer lugar no prueba que la distribución sea la verdadera. Más allá del doble de la longitud de la serie el valor es una extrapolación. Pearson III, Log-Pearson III, Pareto y la logística generalizada no se ajustan por verosimilitud.

**Fuentes.** Hosking, J. R. M. (1990). L-moments: analysis and estimation of distributions using linear combinations of order statistics. J. R. Stat. Soc. B, 52, 105-124. [doi:10.1111/j.2517-6161.1990.tb01775.x](https://doi.org/10.1111/j.2517-6161.1990.tb01775.x) Coles, S. (2001). An Introduction to Statistical Modeling of Extreme Values. Springer. [doi:10.1007/978-1-4471-3675-0](https://doi.org/10.1007/978-1-4471-3675-0) Chow, V. T., Maidment, D. R. y Mays, L. W. (1988). Applied Hydrology. McGraw-Hill.

<h3 id="est-ajuste">Análisis de frecuencia: una distribución con banda</h3>

Ajusta la distribución elegida, da el valor por periodo de retorno con su banda y prueba si la serie se le parece.

`est.ajuste`, versión 1.0

**Ecuación.** x(T) = F⁻¹(1 − 1/T)

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Máximos anuales | `serie` |  | Año, Valor |  |
| Distribución | `distribucion` |  | Normal, Log-normal, Gumbel, Log-Gumbel, General de valores extremos (GEV), Gamma, Pearson III, Log-Pearson III, Weibull, Exponencial, Pareto generalizada, Logística generalizada |  |
| Método de ajuste | `ajuste` |  | Momentos L, Momentos, Máxima verosimilitud |  |
| Periodos de retorno | `periodos` | años | 1.01 a 100000 |  |
| Confianza de la banda | `confianza` | % | 50 a 99.9 |  |
| Remuestreos | `remuestreos` |  | 0 a 100000 |  |

**Supone.** Los máximos son independientes y de la misma población.

**Límites.** La banda solo recoge el error de muestreo, no el de elegir mal la distribución. Pearson III, Log-Pearson III, Pareto y la logística generalizada no se ajustan por verosimilitud.

**Fuentes.** Hosking, J. R. M. (1990). L-moments: analysis and estimation of distributions using linear combinations of order statistics. J. R. Stat. Soc. B, 52, 105-124. [doi:10.1111/j.2517-6161.1990.tb01775.x](https://doi.org/10.1111/j.2517-6161.1990.tb01775.x) Coles, S. (2001). An Introduction to Statistical Modeling of Extreme Values. Springer. [doi:10.1007/978-1-4471-3675-0](https://doi.org/10.1007/978-1-4471-3675-0) Efron, B. y Tibshirani, R. J. (1993). An Introduction to the Bootstrap. Chapman & Hall.

<h3 id="est-desempeno">Bondad de un modelo: NSE, KGE, PBIAS y otros</h3>

Compara una serie simulada con la observada.

`est.desempeno`, versión 1.0

**Ecuación.** NSE = 1 − Σ(O − S)²/Σ(O − Ō)²;  PBIAS = 100·Σ(O − S)/ΣO

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Observado y simulado | `series` |  | Observado, Simulado |  |

**Supone.** Las dos series están alineadas en el tiempo.

**Límites.** NSE y RMSE pesan sobre todo los caudales altos. PBIAS positivo significa que el modelo da menos agua (signo de Moriasi y otros, 2007).

**Fuentes.** Nash, J. E. y Sutcliffe, J. V. (1970). River flow forecasting through conceptual models, part I. J. Hydrol., 10, 282-290. [doi:10.1016/0022-1694(70)90255-6](https://doi.org/10.1016/0022-1694(70)90255-6) Moriasi, D. N. y otros (2007). Model evaluation guidelines for systematic quantification of accuracy in watershed simulations. Trans. ASABE, 50, 885-900. [doi:10.13031/2013.23153](https://doi.org/10.13031/2013.23153) Gupta, H. V. y otros (2009). Decomposition of the mean squared error and NSE performance criteria. J. Hydrol., 377, 80-91. [doi:10.1016/j.jhydrol.2009.08.003](https://doi.org/10.1016/j.jhydrol.2009.08.003) Kling, H., Fuchs, M. y Paulin, M. (2012). Runoff conditions in the upper Danube basin under an ensemble of climate change scenarios. J. Hydrol., 424-425, 264-277. [doi:10.1016/j.jhydrol.2012.01.011](https://doi.org/10.1016/j.jhydrol.2012.01.011)

<h3 id="est-riesgo">Riesgo de falla y periodo de retorno</h3>

Relaciona el periodo de retorno, la vida útil y el riesgo de que el valor se supere al menos una vez.

`est.riesgo`, versión 1.0

**Ecuación.** R = 1 − (1 − 1/T)ⁿ

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Qué se busca | `buscar` |  | El riesgo, El periodo de retorno |  |
| Vida útil | `vida` | años | 1 a 10000 |  |
| Periodo de retorno | `T` | años | 1.001 a 1e+06 |  |
| Riesgo admitido | `riesgo` | % | 0.001 a 99.999 |  |

**Supone.** Cada año es independiente y con la misma probabilidad.

**Límites.** No sirve si el clima o la cuenca cambian durante la vida útil.

**Fuentes.** Chow, V. T., Maidment, D. R. y Mays, L. W. (1988). Applied Hydrology. McGraw-Hill.

<h3 id="est-regresion">Regresión simple</h3>

Ajusta una recta, seis curvas o un polinomio por mínimos cuadrados.

`est.regresion`, versión 1.0

**Ecuación.** y = a + b·x;  a·xᵇ;  a·eᵇˣ;  a + b·ln x;  a + b/x;  1/(a + b·x);  x/(a + b·x);  Σ cₖxᵏ

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Datos | `datos` |  | x, y |  |
| Forma | `forma` |  | Recta, Potencial, Exponencial, Logarítmica, Recíproca, Hiperbólica, Saturación, Polinomio |  |
| Grado del polinomio | `grado` |  | 2 a 5 |  |

**Supone.** El error está en y, no en x.

**Límites.** No extrapole fuera del intervalo de los datos.

**Fuentes.** Chow, V. T., Maidment, D. R. y Mays, L. W. (1988). Applied Hydrology. McGraw-Hill.

<h3 id="est-pot">Series sobre umbral: Pareto generalizada</h3>

Usa todos los eventos grandes de una serie diaria, no solo el mayor de cada año. Sirve con series cortas.

`est.pot`, versión 1.0

**Ecuación.** x(T) = u + (α/k)[1 − (λT)^(−k)]

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Primer día | `inicio` | AAAAMMDD | 1.50001e+07 a 2.30012e+07 |  |
| Serie diaria | `serie` |  | 0 a 1e+07 |  |
| Umbral | `umbral` |  | 0 a 1e+07 | opcional |
| Días bajo el umbral entre dos crecidas | `separacion` | días | 1 a 90 |  |
| Entre dos picos baja a menos de | `caida` | % del pico menor | 1 a 100 |  |
| Método de ajuste | `ajuste` |  | Momentos L, Máxima verosimilitud |  |
| Periodos de retorno | `periodos` | años | 1.01 a 100000 |  |
| Remuestreos | `remuestreos` |  | 0 a 100000 |  |

**Supone.** Los picos son independientes y llegan como un proceso de Poisson. Los excesos siguen una Pareto generalizada.

**Límites.** El umbral manda: mire la tabla de otros umbrales y elija donde la forma k deja de moverse.

**Fuentes.** Coles, S. (2001). An Introduction to Statistical Modeling of Extreme Values. Springer. [doi:10.1007/978-1-4471-3675-0](https://doi.org/10.1007/978-1-4471-3675-0) Lang, M., Ouarda, T. B. M. J. y Bobée, B. (1999). Towards operational guidelines for over-threshold modeling. J. Hydrol., 225, 103-117. [doi:10.1016/S0022-1694(99)00167-5](https://doi.org/10.1016/S0022-1694(99)00167-5) Hosking, J. R. M. y Wallis, J. R. (1997). Regional Frequency Analysis: An Approach Based on L-Moments. Cambridge University Press. [doi:10.1017/CBO9780511529443](https://doi.org/10.1017/CBO9780511529443)

<h3 id="est-regional">Análisis regional de frecuencia (momentos L)</h3>

Junta varias estaciones parecidas para estimar valores de periodo largo con más datos que los de una sola.

`est.regional`, versión 1.0

**Ecuación.** x\_i(T) = media\_i·q(T);  H = (V − μ\_V)/σ\_V;  Z = (τ₄ − t₄ + β₄)/σ₄

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Máximos anuales de cada estación | `datos` |  | Estación (número), Valor |  |
| Distribución | `distribucion` |  | La que mejor pase la prueba Z, Logística generalizada, GEV, Pareto generalizada |  |
| Periodos de retorno | `periodos` | años | 1.01 a 100000 |  |
| Simulaciones | `simulaciones` |  | 100 a 10000 |  |

**Supone.** Las estaciones difieren solo en su media. Los datos de estaciones distintas son independientes.

**Límites.** No agrupe estaciones de vertientes o climas distintos solo por estar cerca. Si las estaciones están muy relacionadas, H sale más baja de lo que debe.

**Fuentes.** Hosking, J. R. M. y Wallis, J. R. (1997). Regional Frequency Analysis: An Approach Based on L-Moments. Cambridge University Press. [doi:10.1017/CBO9780511529443](https://doi.org/10.1017/CBO9780511529443)

<h3 id="est-no-estacionario">Frecuencia cuando los máximos cambian con los años</h3>

Compara un modelo que no cambia con otros en que la posición o la escala cambian año a año, y da el valor de diseño para un año.

`est.no_estacionario`, versión 1.0

**Ecuación.** μ(t) = μ₀ + μ₁·t;  AICc = 2k − 2 ln L + 2k(k + 1)/(n − k − 1)

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Máximos anuales | `serie` |  | Año, Valor |  |
| Distribución | `distribucion` |  | Gumbel, GEV |  |
| Modelo | `modelo` |  | El de menor AICc, No cambia, Cambia la posición, Cambian posición y escala |  |
| Año de diseño | `anio` |  | 1800 a 2200 |  |
| Periodos de retorno | `periodos` | años | 1.01 a 100000 |  |

**Supone.** El cambio es lineal en el tiempo. Los máximos de cada año son independientes.

**Límites.** Con series cortas es fácil ver una tendencia donde no la hay. El «periodo de retorno» de un año deja de valer para los otros años.

**Fuentes.** Coles, S. (2001). An Introduction to Statistical Modeling of Extreme Values. Springer. [doi:10.1007/978-1-4471-3675-0](https://doi.org/10.1007/978-1-4471-3675-0) Milly, P. C. D. y otros (2008). Stationarity is dead: whither water management? Science, 319, 573-574. [doi:10.1126/science.1151915](https://doi.org/10.1126/science.1151915)

<h3 id="est-histograma">Histograma y ojiva</h3>

Agrupa una serie en clases y cuenta cuántos datos caen en cada una.

`est.histograma`, versión 1.0

**Ecuación.** k = 1 + 3.322·log₁₀ n

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Serie | `serie` |  | lista |  |
| Número de clases | `clases` |  | Regla de Sturges, Lo escribo |  |
| Clases | `numero` |  | 2 a 100 |  |

**Supone.** Los datos son independientes.

**Límites.** La forma cambia con el número de clases.

**Fuentes.** Chow, V. T., Maidment, D. R. y Mays, L. W. (1988). Applied Hydrology. McGraw-Hill. Villón, M. (2002). Hidrología. Instituto Tecnológico de Costa Rica.

<h3 id="est-intervalos">Intervalos de la media y la variancia</h3>

Entre qué valores están la media y la variancia verdaderas.

`est.intervalos`, versión 1.0

**Ecuación.** x̄ ± t·s/√n;  (n − 1)s²/χ²

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Serie | `serie` |  | lista |  |
| Confianza | `confianza` | % | 50 a 99.99 |  |
| Error que acepta en la media | `error` | % | 0.1 a 100 |  |

**Supone.** Los datos son independientes. Para la variancia, la serie es normal.

**Límites.** Los caudales diarios no son independientes: no los use aquí.

**Fuentes.** Chow, V. T., Maidment, D. R. y Mays, L. W. (1988). Applied Hydrology. McGraw-Hill. Villón, M. (2002). Hidrología. Instituto Tecnológico de Costa Rica.

<h3 id="est-multiple">Regresión múltiple</h3>

Explica una variable con hasta seis variables más.

`est.multiple`, versión 1.0

**Ecuación.** y = b₀ + b₁x₁ + … + b₆x₆; y = a₀·x₁^b₁·…·x₆^b₆

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Forma | `forma` |  | Suma: y = b₀ + b₁x₁ + …, Producto: y = a₀·x₁^b₁·… |  |
| Datos | `datos` |  | y, x1, x2, x3, x4, x5, x6 |  |

**Supone.** Los residuos son independientes y de variancia pareja.

**Límites.** Con variables x muy parecidas entre sí, los coeficientes no son fiables.

**Fuentes.** Chow, V. T., Maidment, D. R. y Mays, L. W. (1988). Applied Hydrology. McGraw-Hill. Helsel, D. R. et al. (2020). Statistical Methods in Water Resources. USGS Techniques and Methods 4-A3. [doi:10.3133/tm4A3](https://doi.org/10.3133/tm4A3)

<h3 id="est-posicion">Posición de graficación</h3>

Periodo de retorno de cada dato por su orden en la serie.

`est.posicion`, versión 1.0

**Ecuación.** P = (m − a)/(n + 1 − 2a)

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Máximos anuales | `serie` |  | lista |  |
| Fórmula | `formula` |  | Weibull, Gringorten, Cunnane, Hazen, Blom, Chegodayev, California |  |

**Supone.** Los máximos son independientes.

**Límites.** Solo llega hasta el periodo que permiten los datos.

**Fuentes.** Chow, V. T., Maidment, D. R. y Mays, L. W. (1988). Applied Hydrology. McGraw-Hill. Cunnane, C. (1978). Unbiased plotting positions. A review. J. Hydrol., 37, 205-222. [doi:10.1016/0022-1694(78)90017-3](https://doi.org/10.1016/0022-1694(78)90017-3)

<h3 id="est-conocidos">Distribución con parámetros dados</h3>

Valor de cada periodo cuando los parámetros ya se conocen, por ejemplo de un estudio regional.

`est.conocidos`, versión 1.0

**Ecuación.** x = F⁻¹(1 − 1/T)

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Distribución | `distribucion` |  | Normal, Log-normal, Gumbel, Log-Gumbel, General de valores extremos (GEV), Gamma, Pearson III, Log-Pearson III, Weibull, Exponencial, Pareto generalizada, Logística generalizada |  |
| Primer parámetro | `p1` |  | -1e+09 a 1e+09 |  |
| Segundo parámetro | `p2` |  | -1e+09 a 1e+09 |  |
| Tercer parámetro | `p3` |  | -50 a 50 |  |
| Periodos de retorno | `periodos` | años | 1.0001 a 1e+06 |  |
| Valor cuyo periodo se busca | `valor` |  | -1e+09 a 1e+09 |  |

**Supone.** Los parámetros valen para su lugar.

**Límites.** No dice nada de la incertidumbre de los parámetros.

**Fuentes.** Chow, V. T., Maidment, D. R. y Mays, L. W. (1988). Applied Hydrology. McGraw-Hill. Hosking, J. R. M. y Wallis, J. R. (1997). Regional Frequency Analysis. Cambridge University Press. [doi:10.1017/CBO9780511529443](https://doi.org/10.1017/CBO9780511529443)

## Hidrología

<h3 id="est-persistencia">Persistencia mensual</h3>

Caudal que cada mes se iguala o supera el 50, 75 o 95 % de los años. Es la disponibilidad que pide la ANA.

`est.persistencia`, versión 1.0

**Ecuación.** P = m/(n + 1)

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Caudal medio mensual | `meses` |  | Año, Ene, Feb, Mar, Abr, May, Jun, Jul, Ago, Set, Oct, Nov, Dic |  |
| Persistencias | `persistencias` | % | 1 a 99.9 |  |

**Supone.** Los años son independientes.

**Límites.** Si hay tomas aguas arriba, describe lo que queda, no el río natural.

**Fuentes.** ANA (2014). Reglamento de procedimientos administrativos para el otorgamiento de derechos de uso de agua. R. J. 007-2015-ANA. Chow, V. T., Maidment, D. R. y Mays, L. W. (1988). Applied Hydrology. McGraw-Hill.

## Estadística

<h3 id="est-copula">Dos variables a la vez</h3>

Cada cuánto se juntan dos extremos, como una punta y un volumen altos, o una sequía larga y severa.

`est.copula`, versión 1.0

**Ecuación.** T = μ/(1 − Fx − Fy + C(Fx, Fy))

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Pares de cada año | `pares` |  | x, y |  |
| Valor de x que se estudia | `x0` |  | -1e+09 a 1e+09 | opcional |
| Valor de y que se estudia | `y0` |  | -1e+09 a 1e+09 | opcional |
| Cópula | `copula` |  | La de menor AIC, Gumbel, Clayton, Frank, Joe, Gaussiana |  |
| Años entre pares | `intervalo` | años | 0.01 a 100 |  |

**Supone.** Los pares de distintos años son independientes.

**Límites.** Con menos de 30 pares, el parámetro de la cópula es muy incierto.

**Fuentes.** Salvadori, G. y De Michele, C. (2004). Frequency analysis via copulas: theoretical aspects and applications to hydrological events. Water Resour. Res., 40, W12511. [doi:10.1029/2004WR003133](https://doi.org/10.1029/2004WR003133) Genest, C. y Favre, A.-C. (2007). Everything you always wanted to know about copula modeling. J. Hydrol. Eng., 12, 347-368. [doi:10.1061/(ASCE)1084-0699(2007)12:4(347)](https://doi.org/10.1061/(ASCE)1084-0699(2007)12:4(347))

<h3 id="est-pronostico">Pronóstico mensual</h3>

Qué se espera los próximos meses y cuánto se puede creer, con cinco métodos puestos a prueba.

`est.pronostico`, versión 1.0

**Ecuación.** z = (x − x̄ₘ)/sₘ;  z(t+h) = Σ bⱼ·z(t−j)

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Serie mensual | `meses` |  | Año, Ene, Feb, Mar, Abr, May, Jun, Jul, Ago, Set, Oct, Nov, Dic |  |
| Meses por pronosticar | `adelanto` |  | 1 a 12 |  |
| Trabajar con | `escala` |  | Logaritmos, para caudales, Los valores, para temperatura |  |
| Método | `metodo` |  | El que mejor sale en la prueba, Promedio del mes, Persistencia, Regresión con rezagos, Años parecidos, Suavizado |  |
| Meses anteriores que se miran | `rezagos` |  | 1 a 12 |  |
| Años de prueba | `anios_prueba` |  | 2 a 40 |  |

**Supone.** La relación entre meses no cambia con los años.

**Límites.** Más allá de dos o tres meses casi siempre gana el promedio del mes.

**Fuentes.** Hersbach, H. (2000). Decomposition of the continuous ranked probability score for ensemble prediction systems. Weather Forecast., 15, 559-570. [doi:10.1175/1520-0434(2000)015<0559:DOTCRP>2.0.CO;2](https://doi.org/10.1175/1520-0434(2000)015<0559:DOTCRP>2.0.CO;2) Hyndman, R. J. y Athanasopoulos, G. (2021). Forecasting: Principles and Practice, 3.ª ed. OTexts.

<h3 id="est-sinteticas">Series sintéticas y volumen de embalse</h3>

Genera muchas historias posibles del río y dice cuánto embalse hace falta con cada una.

`est.sinteticas`, versión 1.0

**Ecuación.** z(t) = ρ·z(t−1) + √(1 − ρ²)·ε;  Q = e^(μ + σz)

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Caudal medio mensual | `meses` |  | Año, Ene, Feb, Mar, Abr, May, Jun, Jul, Ago, Set, Oct, Nov, Dic |  |
| Series | `series` |  | 10 a 5000 |  |
| Años de cada una | `anios` |  | 5 a 200 |  |
| Demanda constante, parte del caudal medio | `demanda` | % | 1 a 100 |  |
| Semilla | `semilla` |  | 1 a 2e+09 |  |

**Supone.** Los caudales de cada mes son log-normales. Cada mes depende solo del anterior.

**Límites.** Subestima las sequías de varios años.

**Fuentes.** Thomas, H. A. y Fiering, M. B. (1962). Mathematical synthesis of streamflow sequences. En Design of Water Resource Systems. Harvard University Press. Matalas, N. C. (1967). Mathematical assessment of synthetic hydrology. Water Resour. Res., 3, 937-945. [doi:10.1029/WR003i004p00937](https://doi.org/10.1029/WR003i004p00937)

## Meteorología

<h3 id="met-maximos">Máximos anuales desde una serie diaria</h3>

Toma el mayor valor de cada año hidrológico y descarta los años incompletos.

`met.maximos`, versión 1.0

**Ecuación.** xₐ = máx(x) en cada año hidrológico

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Fecha del primer dato | `inicio` | AAAAMMDD | 1.50001e+07 a 2.30012e+07 |  |
| Serie diaria | `serie` |  | lista |  |
| Mes en que empieza el año hidrológico | `mes_inicio` |  | 1 a 12 |  |
| Días con dato que pide cada año | `minimo` | % | 1 a 100 |  |
| Esos días se cuentan en | `epoca` |  | Todo el año, Los meses altos: los que pasan de la media |  |

**Supone.** Un valor por día, sin saltos en el calendario.

**Límites.** La lectura a hora fija da máximos menores que los de 24 horas seguidas. El año se nombra por el año en que empieza.

**Fuentes.** Chow, V. T., Maidment, D. R. y Mays, L. W. (1988). Applied Hydrology. McGraw-Hill. Hershfield, D. M. (1961). Rainfall frequency atlas of the United States. U. S. Weather Bureau Technical Paper 40.

<h3 id="met-mensual">Serie mensual desde una diaria</h3>

Suma o promedia los días de cada mes y da el régimen medio.

`met.mensual`, versión 1.0

**Ecuación.** Pₘ = Σ Pₔ;  Qₘ = Σ Qₔ/n

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Fecha del primer dato | `inicio` | AAAAMMDD | 1.50001e+07 a 2.30012e+07 |  |
| Serie diaria | `serie` |  | lista |  |
| Operación | `operacion` |  | Suma (lluvia), Media (caudal, temperatura) |  |
| Días con dato que pide cada mes | `minimo` | % | 1 a 100 |  |

**Supone.** Un valor por día, sin saltos en el calendario.

**Límites.** Los meses que no llegan al mínimo quedan vacíos.

**Fuentes.** Chow, V. T., Maidment, D. R. y Mays, L. W. (1988). Applied Hydrology. McGraw-Hill. OMM (2017). Directrices de la OMM sobre el cálculo de las normales climáticas. OMM-N.º 1203.

<h3 id="met-eto-diaria">ETo de Penman-Monteith FAO-56</h3>

Evapotranspiración del cultivo de referencia para un día.

`met.eto_diaria`, versión 1.0

**Ecuación.** ETo = [0.408Δ(Rn − G) + γ·900/(T + 273)·u₂(es − ea)] / [Δ + γ(1 + 0.34u₂)]

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Latitud (sur negativa) | `lat` | ° | -66 a 66 |  |
| Día del año | `J` |  | 1 a 366 |  |
| Altitud | `z` | m | -430 a 6500 |  |
| Temperatura máxima | `tmax` | °C | -40 a 55 |  |
| Temperatura mínima | `tmin` | °C | -50 a 45 |  |
| Humedad | `humedad` |  | Humedad relativa máxima y mínima, Humedad relativa media, Punto de rocío, Sin dato: rocío igual a la mínima |  |
| Humedad relativa máxima | `hr_max` | % | 1 a 100 |  |
| Humedad relativa mínima | `hr_min` | % | 1 a 100 |  |
| Humedad relativa media | `hr_media` | % | 1 a 100 |  |
| Punto de rocío | `t_rocio` | °C | -50 a 40 |  |
| Velocidad del viento | `viento` | m/s | 0 a 40 |  |
| Altura del anemómetro | `z_viento` | m | 0.5 a 100 |  |
| Radiación solar | `radiacion` |  | Horas de sol, Radiación medida, Desde la temperatura |  |
| Horas de sol | `horas_sol` | h | 0 a 24 |  |
| Radiación solar | `rs` | MJ/m²/día | 0 a 45 |  |
| Coeficiente kRs (0.16 interior, 0.19 costa) | `krs` |  | 0.1 a 0.25 |  |

**Supone.** Pasto de 0.12 m, bien regado y extenso. Flujo de calor del suelo cero en paso diario.

**Límites.** Con humedad o radiación estimadas el error crece; se avisa. En altura (más de 3000 m) compruebe la radiación con un dato medido.

**Fuentes.** Allen, R. G., Pereira, L. S., Raes, D. y Smith, M. (1998). Crop evapotranspiration. FAO Irrigation and Drainage Paper 56. Roma.

<h3 id="met-eto-mensual">ETo mensual: cinco métodos sobre los mismos datos</h3>

Compara Penman-Monteith, Hargreaves-Samani, Priestley-Taylor, Turc y Thornthwaite mes a mes.

`met.eto_mensual`, versión 1.0

**Ecuación.** Hargreaves: 0.0023(T + 17.8)√(Tmáx − Tmín)·0.408Ra;  Priestley-Taylor: 1.26·Δ/(Δ + γ)·Rn/λ;  Turc: 0.013·T/(T + 15)·(23.88Rs + 50);  Thornthwaite: 16(10T/I)ᵃ

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Latitud (sur negativa) | `lat` | ° | -66 a 66 |  |
| Altitud | `z` | m | -430 a 6500 |  |
| Clima medio de enero a diciembre | `clima` |  | T. máxima (°C), T. mínima (°C), Humedad relativa (%), Viento a 2 m (m/s), Horas de sol (h) |  |

**Supone.** Los valores son medias del mes.

**Límites.** Los métodos de temperatura fallan donde el viento o la humedad mandan. Thornthwaite se aparta en zonas áridas y de altura.

**Fuentes.** Allen, R. G., Pereira, L. S., Raes, D. y Smith, M. (1998). Crop evapotranspiration. FAO Irrigation and Drainage Paper 56. Roma. Hargreaves, G. H. y Samani, Z. A. (1985). Reference crop evapotranspiration from temperature. Appl. Eng. Agric., 1, 96-99. [doi:10.13031/2013.26773](https://doi.org/10.13031/2013.26773) Priestley, C. H. B. y Taylor, R. J. (1972). On the assessment of surface heat flux and evaporation using large-scale parameters. Mon. Weather Rev., 100, 81-92. Turc, L. (1961). Évaluation des besoins en eau d'irrigation, évapotranspiration potentielle. Ann. Agron., 12, 13-49. Thornthwaite, C. W. (1948). An approach toward a rational classification of climate. Geogr. Rev., 38, 55-94.

<h3 id="met-faltantes">Relleno de un dato faltante</h3>

Estima la lluvia que falta en una estación con las vecinas.

`met.faltantes`, versión 1.0

**Ecuación.** Razón normal: Px = (1/n)Σ(Nx/Nᵢ)Pᵢ;  distancia inversa: Px = Σ(Pᵢ/dᵢᵏ)/Σ(1/dᵢᵏ)

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Método | `metodo` |  | Razón normal, Distancia inversa |  |
| Lluvia normal de la estación | `normal` | mm | 0.1 a 15000 |  |
| Exponente k | `exponente` |  | 0.5 a 6 |  |
| Vecinas | `vecinas` |  | Lluvia (mm), Lluvia normal (mm) o distancia (km) |  |

**Supone.** Las vecinas tienen el mismo régimen de lluvia.

**Límites.** No invente más de 10 a 15 % de la serie. La distancia inversa ignora la altitud.

**Fuentes.** Chow, V. T., Maidment, D. R. y Mays, L. W. (1988). Applied Hydrology. McGraw-Hill. Paulhus, J. L. H. y Kohler, M. A. (1952). Interpolation of missing precipitation records. Mon. Weather Rev., 80, 129-133.

<h3 id="met-doble-masa">Doble masa</h3>

Compara la lluvia acumulada de una estación con la de un grupo patrón para descubrir un cambio de registro.

`met.doble_masa`, versión 1.0

**Ecuación.** Factor = m₂/m₁

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Lluvia anual | `anual` |  | Año, Estación (mm), Media del grupo patrón (mm) |  |
| Último año antes del quiebre | `quiebre` |  | 1500 a 2300 |  |

**Supone.** El grupo patrón es homogéneo.

**Límites.** Corrija solo si la historia de la estación lo explica.

**Fuentes.** Chow, V. T., Maidment, D. R. y Mays, L. W. (1988). Applied Hydrology. McGraw-Hill. Searcy, J. K. y Hardison, C. H. (1960). Double-mass curves. U. S. Geological Survey Water-Supply Paper 1541-B.

<h3 id="met-lluvia-media">Lluvia media de la cuenca</h3>

Media aritmética, por áreas de influencia o por isoyetas.

`met.lluvia_media`, versión 1.0

**Ecuación.** P̄ = Σ PᵢAᵢ / ΣAᵢ

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Método | `metodo` |  | Aritmética, Áreas de influencia (Thiessen), Isoyetas |  |
| Lluvias | `lluvias` | mm | 0 a 20000 |  |
| Lluvia y área | `areas` |  | Lluvia (mm), Área (km²) |  |
| Franjas entre isoyetas | `isoyetas` |  | Isoyeta menor (mm), Isoyeta mayor (mm), Área (km²) |  |

**Supone.** Cada estación representa su área.

**Límites.** Thiessen no considera la altitud: en la sierra compárelo con isoyetas.

**Fuentes.** Chow, V. T., Maidment, D. R. y Mays, L. W. (1988). Applied Hydrology. McGraw-Hill.

<h3 id="met-thiessen">Polígonos de Thiessen</h3>

Reparte la cuenca entre las estaciones más cercanas y calcula la lluvia media.

`met.thiessen`, versión 1.0

**Ecuación.** P̄ = Σ PᵢAᵢ / ΣAᵢ, con Aᵢ = zona más cercana a la estación i

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Contorno de la cuenca (UTM) | `contorno` |  | Este (m), Norte (m) |  |
| Estaciones | `estaciones` |  | Este (m), Norte (m), Lluvia (mm) |  |

**Supone.** Coordenadas planas en metros.

**Límites.** No considera la altitud.

**Fuentes.** Thiessen, A. H. (1911). Precipitation averages for large areas. Mon. Weather Rev., 39, 1082-1084. Chow, V. T., Maidment, D. R. y Mays, L. W. (1988). Applied Hydrology. McGraw-Hill.

<h3 id="met-idf-ajuste">Ajuste de una ecuación IDF</h3>

Ajusta la ecuación de intensidad, duración y frecuencia a datos de pluviógrafo.

`met.idf_ajuste`, versión 1.0

**Ecuación.** i = K·Tᵐ/(d + b)ⁿ

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Datos | `datos` |  | Periodo (años), Duración (min), Intensidad (mm/h) |  |
| Ecuación | `ecuacion` |  | Con b ajustado, Con b = 0 |  |

**Supone.** El mismo exponente m vale para todas las duraciones.

**Límites.** No use la ecuación fuera de las duraciones y periodos del ajuste.

**Fuentes.** Chow, V. T., Maidment, D. R. y Mays, L. W. (1988). Applied Hydrology. McGraw-Hill.

<h3 id="met-idf">Tabla IDF</h3>

Da la intensidad por duración y periodo desde una ecuación, desde la lluvia de 24 h o desde los parámetros IILA-SENAMHI-UNI.

`met.idf`, versión 1.0

**Ecuación.** i = K·Tᵐ/(d + b)ⁿ;  P(d) = P₂₄(d/1440)^0.25;  i = a(1 + K·log T)(t + b)ⁿ⁻¹

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| De dónde sale | `origen_lluvia` |  | Lluvia de 24 h (Dyck y Peschke), Lluvia de 24 h (coeficientes del MTC), Ecuación IDF, IILA-SENAMHI-UNI |  |
| Lluvia máxima de 24 h | `p24` |  | Periodo (años), Lluvia (mm) |  |
| K | `K` |  | 1e-06 a 1e+07 | origen |
| m | `m` |  | 0 a 2 |  |
| b | `b` | min | 0 a 200 |  |
| n | `n` |  | 0.01 a 2 |  |
| a | `a_iila` |  | 0.01 a 200 | origen |
| K | `k_iila` |  | 0.001 a 3 | origen |
| n | `n_iila` |  | 0.01 a 1 | origen |
| b (0.5 costa, 0.4 sierra, 0.3 selva) | `b_iila` | h | 0 a 1 |  |
| Periodos de retorno | `periodos` | años | 1.01 a 10000 |  |
| Duraciones | `duraciones` | min | 1 a 4320 |  |

**Supone.** La lluvia de 24 h es la máxima en 24 horas seguidas, no la de un día de lectura.

**Límites.** Dyck y Peschke usa un exponente fijo. Los parámetros IILA son de 1983.

**Fuentes.** Chow, V. T., Maidment, D. R. y Mays, L. W. (1988). Applied Hydrology. McGraw-Hill. IILA-SENAMHI-UNI (1983). Estudio de la hidrología del Perú. Lima. Dyck, S. y Peschke, G. (1978). Grundlagen der Hydrologie. VEB Verlag für Bauwesen, Berlín.

<h3 id="met-tormenta">Tormenta de diseño (hietograma)</h3>

Reparte la lluvia de diseño en el tiempo: bloques alternos, curvas SCS, curvas de Huff o una curva propia.

`met.tormenta`, versión 1.0

**Ecuación.** Bloques: ΔP = P(t) − P(t − Δt), con P(t) = P(t/D)ⁿ

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Lluvia total | `lluvia` | mm | 0.1 a 2000 |  |
| Reparto | `forma` |  | Bloques alternos, SCS tipo I, SCS tipo IA, SCS tipo II, SCS tipo III, Huff, primer cuarto, Huff, segundo cuarto, Huff, tercer cuarto, Huff, último cuarto, Mi curva |  |
| Curva propia | `curva` |  | Parte del tiempo (%), Parte de la lluvia (%) |  |
| Exponente n de la curva lámina-duración | `exponente` |  | 0.05 a 0.95 |  |
| Duración | `duracion` | h | 0.25 a 72 |  |
| Intervalo | `dt` | min | 1 a 360 |  |

**Supone.** La lluvia cae igual en toda la cuenca.

**Límites.** Los tipos SCS se dedujeron para Estados Unidos y solo valen con 24 h. Los de Huff son de Illinois.

**Fuentes.** Chow, V. T., Maidment, D. R. y Mays, L. W. (1988). Applied Hydrology. McGraw-Hill. NRCS (1986). Urban hydrology for small watersheds. Technical Release 55. USDA. Huff, F. A. (1990). Time Distributions of Heavy Rainstorms in Illinois. Illinois State Water Survey, Circular 173.

<h3 id="met-balance-suelo">Balance de humedad del suelo</h3>

Balance mensual de Thornthwaite y Mather: evapotranspiración real, exceso y déficit.

`met.balance_suelo`, versión 1.0

**Ecuación.** Con P &lt; ETP: Sₜ = Sₜ₋₁·exp[(P − ETP)/R]

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Lluvia y ETP por mes | `meses` |  | Lluvia (mm), ETP (mm) |  |
| Capacidad del suelo | `capacidad` | mm | 5 a 600 | origen |
| Reserva inicial | `inicial` | mm | 0 a 600 |  |
| Cómo se seca el suelo | `agotamiento` |  | Exponencial (Thornthwaite y Mather), Lineal |  |

**Supone.** El suelo es una sola capa.

**Límites.** Paso mensual: no ve las lluvias intensas de un día.

**Fuentes.** Thornthwaite, C. W. y Mather, J. R. (1957). Instructions and tables for computing potential evapotranspiration and the water balance. Publ. Climatol., 10, 185-311.

<h3 id="met-sequia">Índice de sequía: SPI, SPEI, RDI, SRI, SDI y SSI</h3>

Convierte una serie mensual en un índice comparable entre meses y lugares, y separa las sequías: de lluvia (SPI, SPEI, RDI), de caudal (SRI, SDI) o de humedad del suelo (SSI).

`met.sequia`, versión 1.0

**Ecuación.** índice = Φ⁻¹[q + (1 − q)·F(x)], con F ajustada a cada mes del año

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Serie mensual: lluvia, caudal o humedad | `serie` | mm | lista |  |
| ETP de los mismos meses | `etp` | mm | lista | opcional |
| Mes del primer dato | `mes_inicial` |  | 1 a 12 |  |
| Índice | `indice` |  | SPI (lluvia), SPEI (lluvia menos ETP), RDI (lluvia entre ETP), SRI (escorrentía o caudal), SDI (volumen del río), SSI (humedad del suelo) |  |
| Distribución | `distribucion` |  | La de costumbre de cada índice, Gamma, Log-normal, Log-logística, GEV, Empírica (Gringorten) |  |
| Escala | `escala` | meses | 1 a 48 |  |
| Umbral de sequía (se usa con signo menos) | `umbral` |  | 0.1 a 3 |  |

**Supone.** Meses seguidos, sin saltos en el calendario.

**Límites.** Se recomiendan 30 años. Una sequía empieza cuando el índice baja de cero y cuenta si llega al umbral. Con la distribución empírica el índice no pasa del valor que permite el número de años.

**Fuentes.** McKee, T. B., Doesken, N. J. y Kleist, J. (1993). The relationship of drought frequency and duration to time scales. 8th Conf. on Applied Climatology, 179-184. Vicente-Serrano, S. M., Beguería, S. y López-Moreno, J. I. (2010). A multiscalar drought index sensitive to global warming: the SPEI. J. Climate, 23, 1696-1718. [doi:10.1175/2009JCLI2909.1](https://doi.org/10.1175/2009JCLI2909.1) Tsakiris, G. y Vangelis, H. (2005). Establishing a drought index incorporating evapotranspiration. European Water, 9/10, 3-11. Shukla, S. y Wood, A. W. (2008). Use of a standardized runoff index for characterizing hydrologic drought. Geophys. Res. Lett., 35, L02405. [doi:10.1029/2007GL032487](https://doi.org/10.1029/2007GL032487) Nalbantis, I. y Tsakiris, G. (2009). Assessment of hydrological drought revisited. Water Resour. Manage., 23, 881-897. [doi:10.1007/s11269-008-9305-1](https://doi.org/10.1007/s11269-008-9305-1) Hao, Z. y AghaKouchak, A. (2013). Multivariate Standardized Drought Index: a parametric multi-index model. Adv. Water Resour., 57, 12-18. [doi:10.1016/j.advwatres.2013.03.009](https://doi.org/10.1016/j.advwatres.2013.03.009)

<h3 id="met-pluviograma">Pluviograma: hietograma y máximas por duración</h3>

Lee una tormenta del pluviógrafo y da sus intensidades, el hietograma y la lluvia máxima de cada duración.

`met.pluviograma`, versión 1.0

**Ecuación.** i = ΔP/Δt;  P(d) = máx[A(t + d) − A(t)]

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| El registro trae | `dato` |  | Lluvia acumulada, Lluvia de cada tramo |  |
| Registro | `registro` |  | Minuto (min), Lluvia (mm) |  |
| Intervalo del hietograma | `dt` | min | 0.5 a 1440 |  |
| Duraciones | `duraciones` | min | 0.5 a 100000 |  |

**Supone.** Dentro de cada tramo la lluvia cae pareja.

**Límites.** Los tramos largos esconden los picos cortos.

**Fuentes.** Chow, V. T., Maidment, D. R. y Mays, L. W. (1988). Applied Hydrology. McGraw-Hill. Villón, M. (2002). Hidrología. Instituto Tecnológico de Costa Rica.

<h3 id="met-altura-area">Curvas de altura, área y duración</h3>

Lluvia media máxima de una tormenta según el área que se mire y la duración.

`met.altura_area`, versión 1.0

**Ecuación.** P(A, D) = máx Σ Pᵢ·aᵢ/A

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Área que representa cada estación | `areas` | km² | 0 a 1e+07 |  |
| Lluvia de la tormenta | `lluvias` |  | Hora (h), Estación, Lluvia (mm) |  |
| Duraciones | `duraciones` | h | 0.01 a 1000 |  |

**Supone.** Cada estación representa la lluvia de su polígono.

**Límites.** Con pocas estaciones no se ve el centro de la tormenta.

**Fuentes.** Chow, V. T., Maidment, D. R. y Mays, L. W. (1988). Applied Hydrology. McGraw-Hill. WMO (2009). Manual on Estimation of Probable Maximum Precipitation. WMO-No. 1045.

<h3 id="met-leer-idf">Leer una tabla IDF</h3>

Intensidad para una duración y un periodo que no están en la tabla.

`met.leer_idf`, versión 1.0

**Ecuación.** ln i en recta con ln d;  i en recta con −ln(−ln(1 − 1/T))

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Tabla IDF | `idf` |  | Duración (min), Periodo (años), Intensidad (mm/h) |  |
| Duración | `duracion` | min | 0.5 a 100000 |  |
| Periodo de retorno | `periodo` | años | 1.01 a 100000 |  |

**Supone.** La tabla cambia suavemente entre sus valores.

**Límites.** No extrapola: la duración y el periodo deben quedar dentro de la tabla.

**Fuentes.** Chow, V. T., Maidment, D. R. y Mays, L. W. (1988). Applied Hydrology. McGraw-Hill.

<h3 id="met-idf-pluviografo">Curvas IDF desde el pluviógrafo</h3>

Ajusta una sola curva IDF a las lluvias máximas de cada año y duración.

`met.idf_pluviografo`, versión 1.0

**Ecuación.** i = x(T)/(d + θ)^η

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| La tabla trae | `dato` |  | Lluvia máxima en mm, Intensidad máxima en mm/h |  |
| Máximas de cada año | `maximas` |  | Año, Duración (min), Máxima |  |
| Periodos de retorno | `periodos` | años | 1.01 a 10000 |  |

**Supone.** La lluvia máxima de todas las duraciones sigue la misma distribución, salvo una escala.

**Límites.** Con menos de 15 o 20 años, los periodos largos son muy inciertos.

**Fuentes.** Koutsoyiannis, D., Kozonis, D. y Manetas, A. (1998). A mathematical framework for studying rainfall intensity-duration-frequency relationships. J. Hydrol., 206, 118-135. [doi:10.1016/S0022-1694(98)00097-3](https://doi.org/10.1016/S0022-1694(98)00097-3)

<h3 id="met-evaporacion">Evaporación de un espejo de agua</h3>

Agua que pierde una laguna o un embalse, con Penman, Meyer, Dalton, un tanque o el balance del agua.

`met.evaporacion`, versión 1.0

**Ecuación.** E = Kp·Ep;  E = P + (Ve − Vs − Vf − ΔV)/A;  E = (a + b·u₂)(es − ea);  E = Km(es − ea)(1 + u₉/16);  Penman

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Método | `metodo` |  | Penman, Meyer, Dalton, con mis coeficientes, Tanque, Balance del agua |  |
| Evaporación del tanque | `tanque` | mm/día | 0 a 40 |  |
| Coeficiente del tanque | `kp` |  | 0.3 a 1.1 |  |
| Temperatura media | `t` | °C | -15 a 45 |  |
| Humedad relativa | `hr` | % | 1 a 100 |  |
| Viento a 2 m | `u2` | m/s | 0 a 40 |  |
| Coeficiente a | `a` | mm/día/kPa | 0 a 50 |  |
| Coeficiente b | `b` | mm/día/kPa por m/s | 0 a 50 |  |
| Lluvia en el periodo | `lluvia` | mm | 0 a 20000 |  |
| Agua que entra | `entra` | m³ | 0 a 1e+12 |  |
| Agua que sale | `sale` | m³ | 0 a 1e+12 |  |
| Agua que se filtra | `filtra` | m³ | 0 a 1e+12 |  |
| Cambio del volumen guardado | `cambio` | m³ | -1e+12 a 1e+12 |  |
| Km de Meyer | `km` |  | 0.1 a 1 |  |
| Radiación solar | `rs` | MJ/m²/día | 0.1 a 45 |  |
| Radiación extraterrestre | `ra` | MJ/m²/día | 1 a 45 |  |
| Altitud | `z` | m | -400 a 6500 |  |
| Área del espejo | `area` | ha | 0.0001 a 1e+07 |  |
| Días | `dias` |  | 0.01 a 366 |  |

**Supone.** El agua está a la temperatura del aire.

**Límites.** No cuenta el calor que guarda el agua.

**Fuentes.** Penman, H. L. (1948). Natural evaporation from open water, bare soil and grass. Proc. R. Soc. A, 193, 120-145. [doi:10.1098/rspa.1948.0037](https://doi.org/10.1098/rspa.1948.0037) Shuttleworth, W. J. (1993). Evaporation. En Maidment, D. R. (ed.), Handbook of Hydrology. McGraw-Hill. Villón, M. (2002). Hidrología. Instituto Tecnológico de Costa Rica.

<h3 id="met-agua-util">Agua útil del suelo y turno de riego</h3>

Cuánta agua guarda el suelo para el cultivo y cada cuántos días hay que regar.

`met.agua_util`, versión 1.0

**Ecuación.** ADT = Σ(CC − PMP)·Da·z;  N = p·ADT/ETc

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Capas hasta la raíz | `capas` |  | Espesor (cm), Capacidad de campo (% en peso), Punto de marchitez (% en peso), Densidad aparente (g/cm³) |  |
| Parte agotable p₀ | `agotamiento` |  | 0.1 a 0.8 |  |
| ETc del cultivo | `etc` | mm/día | 0.1 a 20 |  |
| Eficiencia de aplicación | `eficiencia` | % | 5 a 100 |  |

**Supone.** La raíz explora todas las capas por igual.

**Límites.** Si el análisis da la humedad en volumen, ponga densidad 1.

**Fuentes.** Allen, R. G., Pereira, L. S., Raes, D. y Smith, M. (1998). Crop evapotranspiration. FAO Irrigation and Drainage Paper 56.

<h3 id="met-etr-anual">Evapotranspiración real anual</h3>

ETR y escorrentía de un año medio desde la lluvia y la temperatura: Turc, Coutagne y Budyko.

`met.etr_anual`, versión 1.0

**Ecuación.** ETR = P/√(0.9 + P²/L²);  ETR = P − λP²

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Lluvia media anual | `lluvia` | mm | 0.1 a 20000 |  |
| Temperatura media anual | `temperatura` | °C | -5 a 35 |  |
| ETP anual | `etp` | mm | 1 a 5000 | opcional |
| Área de la cuenca | `area` | km² | 0.001 a 1e+07 | opcional |

**Supone.** En un año medio el agua guardada no cambia.

**Límites.** Son promedios de muchas cuencas: el error suele ser del 10 al 20 %.

**Fuentes.** Turc, L. (1954). Le bilan d'eau des sols. Annales Agronomiques, 5, 491-595. Budyko, M. I. (1974). Climate and Life. Academic Press. Villón, M. (2002). Hidrología. Instituto Tecnológico de Costa Rica.

<h3 id="met-riego">Demanda de riego de varios cultivos</h3>

Caudal y volumen que hay que tomar cada mes para regar varios cultivos.

`met.riego`, versión 1.0

**Ecuación.** V = 10·Σ[(Kc·ETo − Pe)·A]/(Ec·Ed·Ea)

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Clima de enero a diciembre | `clima` |  | ETo (mm/mes), Lluvia (mm/mes) |  |
| Lluvia efectiva | `efectiva` |  | USDA, Una parte fija, La tabla ya trae la efectiva |  |
| Parte que aprovecha el cultivo | `parte` | % | 0 a 100 |  |
| Cultivos: área y Kc de cada mes | `cultivos` |  | Área (ha), Ene, Feb, Mar, Abr, May, Jun, Jul, Ago, Set, Oct, Nov, Dic |  |
| Eficiencia de conducción | `conduccion` | % | 5 a 100 |  |
| Eficiencia de distribución | `distribucion` | % | 5 a 100 |  |
| Eficiencia de aplicación | `aplicacion` | % | 5 a 100 |  |
| Horas de riego al día | `horas` | h | 1 a 24 |  |

**Supone.** Todo el cultivo está en la misma etapa.

**Límites.** No cuenta el lavado de sales ni el riego de remojo.

**Fuentes.** Allen, R. G., Pereira, L. S., Raes, D. y Smith, M. (1998). Crop evapotranspiration. FAO Irrigation and Drainage Paper 56. Doorenbos, J. y Pruitt, W. O. (1977). Las necesidades de agua de los cultivos. Estudio FAO Riego y Drenaje 24.

<h3 id="met-anual">De mensual a anual</h3>

Suma o promedia una serie mensual por año calendario o hidrológico.

`met.anual`, versión 1.0

**Ecuación.** Xₐ = Σ xₘ  o  Σ xₘ·díasₘ/Σ díasₘ

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Serie mensual | `meses` |  | Año, Ene, Feb, Mar, Abr, May, Jun, Jul, Ago, Set, Oct, Nov, Dic |  |
| Cada año es | `resumen` |  | La suma, para lluvia, La media, para caudal o temperatura |  |
| Año | `anio` |  | Hidrológico, Calendario |  |
| Mes en que empieza el año hidrológico | `mes_inicial` |  | 1 a 12 |  |
| Meses con dato que se exigen | `meses_minimos` |  | 1 a 12 |  |
| A los años con huecos | `completa` |  | Dejarlos como están, Subir la suma en proporción |  |

**Supone.** El año hidrológico lleva el número del año en que termina.

**Límites.** Completar en proporción falla si el mes que falta es de lluvias.

**Fuentes.** WMO (2010). Manual on Stream Gauging. WMO-No. 1044. Geneva.

<h3 id="met-oudin">ETP diaria de Oudin, solo con temperatura</h3>

Evapotranspiración potencial de cada día desde la temperatura media y la latitud. Es la que piden los modelos GR.

`met.oudin`, versión 1.0

**Ecuación.** ETP = Ra/λ·(T + 5)/100 si T &gt; −5 °C;  λ = 2.45 MJ/kg

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Primer día | `inicio` | AAAAMMDD | 1.50001e+07 a 2.30012e+07 |  |
| Temperatura media diaria | `tmed` | °C | -60 a 50 |  |
| Latitud (sur negativa) | `lat` | ° | -66 a 66 |  |

**Supone.** La temperatura resume lo que pasa con la radiación, el viento y la humedad.

**Límites.** Se ajustó para que los modelos lluvia-caudal den buen caudal, no para programar riego. En la puna, donde la radiación es alta y el aire frío, puede quedarse corta.

**Fuentes.** Oudin, L., Hervieu, F., Michel, C., Perrin, C., Andréassian, V., Anctil, F. y Loumagne, C. (2005). Which potential evapotranspiration input for a lumped rainfall-runoff model? Part 2. J. Hydrol., 303, 290-306. [doi:10.1016/j.jhydrol.2004.08.026](https://doi.org/10.1016/j.jhydrol.2004.08.026)

<h3 id="met-blaney-criddle">ETo mensual de Blaney y Criddle (FAO-24)</h3>

ETo de cada mes con temperatura, humedad mínima, horas de sol y viento de día.

`met.blaney_criddle`, versión 1.0

**Ecuación.** ETo = a + b·p(0.46T + 8.13);  a = 0.0043HRmín − n/N − 1.41

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Latitud (sur negativa) | `lat` | ° | -66 a 66 |  |
| Clima medio de enero a diciembre | `clima` |  | T. media (°C), HR mínima (%), Horas de sol (h), Viento de día (m/s) |  |

**Supone.** Los valores son medias del mes.

**Límites.** No la use para periodos de menos de un mes. En altura da de menos, porque el aire frío no refleja la radiación: compárela con Penman-Monteith.

**Fuentes.** Doorenbos, J. y Pruitt, W. O. (1977). Guidelines for predicting crop water requirements. FAO Irrigation and Drainage Paper 24. Roma. Frevert, D. K., Hill, R. W. y Braaten, B. C. (1983). Estimation of FAO evapotranspiration coefficients. J. Irrig. Drain. Eng., 109, 265-270. [doi:10.1061/(ASCE)0733-9437(1983)109:2(265)](https://doi.org/10.1061/(ASCE)0733-9437(1983)109:2(265))

<h3 id="met-eto-horaria">ETo horaria: ASCE estandarizada</h3>

Evapotranspiración de referencia hora por hora, para pasto bajo o alfalfa.

`met.eto_horaria`, versión 1.0

**Ecuación.** ETo = [0.408Δ(Rn − G) + γ·Cn/(T + 273)·u₂(es − ea)] / [Δ + γ(1 + Cd·u₂)]

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Latitud (sur negativa) | `lat` | ° | -66 a 66 |  |
| Longitud (oeste negativa) | `lon` | ° | -180 a 180 |  |
| Hora oficial respecto de Greenwich | `huso` | h | -12 a 14 |  |
| Altitud | `z` | m | -430 a 6500 |  |
| Día del año | `J` |  | 1 a 366 |  |
| Altura del anemómetro | `z_viento` | m | 0.5 a 100 |  |
| Referencia | `referencia` |  | Pasto de 0.12 m (ASCE), Alfalfa de 0.50 m (ASCE), Pasto, FAO-56 horario |  |
| Rs/Rso de la noche, si no hay tarde medida | `nubes` |  | 0.3 a 1 |  |
| Datos de cada hora | `horas` |  | Mitad de la hora (h), Temperatura (°C), Humedad (%), Viento (m/s), Radiación solar (MJ/m²/h) |  |

**Supone.** La hora es la mitad del intervalo: de 14:00 a 15:00 se escribe 14.5.

**Límites.** Pide radiación medida cada hora.

**Fuentes.** ASCE-EWRI (2005). The ASCE Standardized Reference Evapotranspiration Equation. American Society of Civil Engineers. [doi:10.1061/9780784408056](https://doi.org/10.1061/9780784408056) Allen, R. G., Pereira, L. S., Raes, D. y Smith, M. (1998). Crop evapotranspiration. FAO Irrigation and Drainage Paper 56. Roma.

<h3 id="met-cultivo">Agua que pide un cultivo: Kc por etapa o Kcb + Ke</h3>

ETc diaria de un cultivo con el Kc de cada etapa. Con el balance del suelo, también la falta de agua (Ks) y la evaporación del suelo (Ke).

`met.cultivo`, versión 1.0

**Ecuación.** ETc = (Ks·Kcb + Ke)·ETo;  Ks = (TAW − Dr)/[(1 − p)TAW]

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Coeficiente | `metodo` |  | Kc único, Kcb y Ke, separados |  |
| Kc o Kcb inicial | `k_ini` |  | 0.1 a 1.5 |  |
| Kc o Kcb medio | `k_med` |  | 0.1 a 1.5 |  |
| Kc o Kcb final | `k_fin` |  | 0.1 a 1.5 |  |
| Etapa inicial | `l_ini` | días | 1 a 200 |  |
| Desarrollo | `l_des` | días | 1 a 200 |  |
| Media | `l_med` | días | 1 a 250 |  |
| Final | `l_fin` | días | 1 a 200 |  |
| Balance del suelo | `agua` |  | No: agua sin límite, Sí: con lluvia y riego |  |
| Agua disponible en las raíces, TAW | `taw` | mm | 5 a 600 | opcional |
| Parte fácil de tomar, p | `p` |  | 0.1 a 0.8 | opcional |
| Agotamiento al empezar | `dr0` | mm | 0 a 600 | opcional |
| Agua evaporable de la capa de arriba, TEW | `tew` | mm | 1 a 60 |  |
| Parte fácil, REW | `rew` | mm | 0 a 20 |  |
| Parte del suelo que moja el riego | `fw` |  | 0.05 a 1 |  |
| Altura máxima del cultivo | `altura` | m | 0.05 a 10 |  |
| Datos de cada día | `dias` |  | ETo (mm), Lluvia (mm), Riego (mm) |  |

**Supone.** La lluvia y el riego entran al empezar el día. Sin escorrentía ni ascenso capilar.

**Límites.** Los Kc de tablas son para clima subhúmedo: corríjalos si el lugar es muy seco o con viento.

**Fuentes.** Allen, R. G., Pereira, L. S., Raes, D. y Smith, M. (1998). Crop evapotranspiration. FAO Irrigation and Drainage Paper 56. Roma.

<h3 id="met-relleno">Rellenar una serie con estaciones vecinas</h3>

Completa los huecos de una serie con hasta cinco vecinas y dice cuánto se equivoca donde sí hay dato.

`met.relleno`, versión 1.0

**Ecuación.** x = a + b·v;  o  x = Σ rᵢ²(x̄/v̄ᵢ)vᵢ / Σ rᵢ²

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Estación y vecinas | `series` |  | Estación, Vecina 1, Vecina 2, Vecina 3, Vecina 4, Vecina 5 |  |
| Método | `metodo` |  | Regresión con la mejor vecina, Razón de medias, pesada por la correlación, Distancia inversa |  |
| Distancia de cada vecina | `distancias` | km | 0.01 a 2000 |  |
| Qué es | `tipo` |  | Lluvia o caudal (no baja de cero), Temperatura |  |
| Correlación mínima para usar una vecina | `r_minimo` |  | 0 a 1 |  |

**Supone.** Las vecinas tienen el mismo régimen que la estación.

**Límites.** Los valores rellenados varían menos que los reales: no los use para máximos. En lluvia diaria la relación es débil; es mejor rellenar meses.

**Fuentes.** Paulhus, J. L. H. y Kohler, M. A. (1952). Interpolation of missing precipitation records. Mon. Weather Rev., 80, 129-133. Teegavarapu, R. S. V. y Chandramouli, V. (2005). Improved weighting methods, deterministic and stochastic data-driven models for estimation of missing precipitation records. J. Hydrol., 312, 191-206. [doi:10.1016/j.jhydrol.2005.02.015](https://doi.org/10.1016/j.jhydrol.2005.02.015)

<h3 id="met-homogeneidad">Homogeneidad: SNHT, Buishand y corrección</h3>

Busca un salto artificial en una estación comparándola con una de referencia, y corrige la parte vieja.

`met.homogeneidad`, versión 1.0

**Ecuación.** T(k) = k·z̄₁² + (n − k)·z̄₂²;  R = (máx S − mín S)/s

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Totales o medias anuales | `serie` |  | Año, Estación, Referencia (opcional) |  |
| Cómo se corrige | `ajuste` |  | Multiplicando (lluvia, caudal), Sumando (temperatura) |  |
| Corregir | `corregir` |  | Solo si el salto es claro, Siempre, Nunca |  |
| Veces que se barajan los años | `simulaciones` |  | 200 a 100000 |  |

**Supone.** La estación de referencia es homogénea. Hay un solo salto.

**Límites.** Una corrección sin una causa conocida puede borrar un cambio real.

**Fuentes.** Alexandersson, H. (1986). A homogeneity test applied to precipitation data. J. Climatol., 6, 661-675. [doi:10.1002/joc.3370060607](https://doi.org/10.1002/joc.3370060607) Buishand, T. A. (1982). Some methods for testing the homogeneity of rainfall records. J. Hydrol., 58, 11-27. [doi:10.1016/0022-1694(82)90066-X](https://doi.org/10.1016/0022-1694(82)90066-X)

<h3 id="met-gradiente">Gradiente con la altitud (lluvia orográfica o temperatura)</h3>

Relación de la lluvia o la temperatura con la altura, y su media en la cuenca por franjas de altitud.

`met.gradiente`, versión 1.0

**Ecuación.** x(z) = a + b·z;  media = Σ Aᵢ·x(zᵢ)/ΣAᵢ

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Estaciones | `estaciones` |  | Altitud (m), Valor |  |
| Forma | `forma` |  | Recta, Exponencial (no baja de cero) |  |
| Franjas de altitud de la cuenca | `franjas` |  | Desde (m), Hasta (m), Área (km²) | opcional |

**Supone.** Las estaciones miran a la misma vertiente.

**Límites.** En los Andes la lluvia puede bajar otra vez en lo más alto: no extrapole por encima de la última estación.

**Fuentes.** Daly, C., Neilson, R. P. y Phillips, D. L. (1994). A statistical-topographic model for mapping climatological precipitation over mountainous terrain. J. Appl. Meteorol., 33, 140-158.

<h3 id="met-pdsi">Índice de Palmer: PDSI y PDSI autocalibrado</h3>

Sequía según el balance de agua del suelo: compara la lluvia de cada mes con la que haría falta en ese lugar.

`met.pdsi`, versión 1.0

**Ecuación.** Xᵢ = b/(m + b)·Xᵢ₋₁ + Zᵢ/(m + b);  Z = K(P − P̂)

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Serie mensual sin huecos | `serie` |  | Lluvia (mm), ETP (mm) |  |
| Mes del primer dato | `mes_inicial` |  | 1 a 12 |  |
| Agua disponible del suelo | `agua` | mm | 26 a 500 |  |
| Factores | `metodo` |  | Calibrados en el lugar (scPDSI), Los de Palmer (PDSI) |  |

**Supone.** Suelo de dos capas; la de arriba guarda 25.4 mm. Toda la lluvia es líquida.

**Límites.** No sirve donde la nieve o el hielo mandan en el río. Los últimos meses pueden cambiar cuando se añadan datos, porque la racha sigue abierta. La calibración usa rectas y percentiles comunes: sigue de cerca al programa de Wells, pero no da los mismos números.

**Fuentes.** Palmer, W. C. (1965). Meteorological drought. Research Paper 45. U.S. Weather Bureau, Washington. Alley, W. M. (1984). The Palmer Drought Severity Index: limitations and assumptions. J. Climate Appl. Meteor., 23, 1100-1109. Wells, N., Goddard, S. y Hayes, M. J. (2004). A self-calibrating Palmer Drought Severity Index. J. Climate, 17, 2335-2351.

<h3 id="met-satelite">Satélite o rejilla contra la estación</h3>

Mide qué tan bien repite la lluvia de una estación un producto como PISCO, CHIRPS, IMERG o ERA5-Land.

`met.satelite`, versión 1.0

**Ecuación.** KGE = 1 − √[(r − 1)² + (β − 1)² + (γ − 1)²]

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Lluvia del mismo día | `pares` |  | Estación (mm), Producto (mm) |  |
| Un día es de lluvia desde | `umbral` | mm | 0.01 a 100 |  |

**Supone.** Los dos datos son del mismo día y cubren las mismas 24 horas.

**Límites.** Una estación es un punto y la celda del producto puede cubrir más de 100 km².

**Fuentes.** Kling, H., Fuchs, M. y Paulin, M. (2012). Runoff conditions in the upper Danube basin under an ensemble of climate change scenarios. J. Hydrol., 424-425, 264-277. [doi:10.1016/j.jhydrol.2012.01.011](https://doi.org/10.1016/j.jhydrol.2012.01.011) Ebert, E. E., Janowiak, J. E. y Kidd, C. (2007). Comparison of near-real-time precipitation estimates from satellite observations and numerical models. BAMS, 88, 47-64. [doi:10.1175/BAMS-88-1-47](https://doi.org/10.1175/BAMS-88-1-47)

<h3 id="met-sesgo">Corregir el sesgo de una serie</h3>

Acerca a la estación la lluvia o la temperatura de un satélite o de un modelo climático. Compara cinco métodos con días que no se usaron para aprender.

`met.sesgo`, versión 1.0

**Ecuación.** x′ = Fo⁻¹(Fm(x))

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Variable | `variable` |  | Lluvia, Temperatura |  |
| Primer día, AAAAMMDD | `inicio` |  | 1.50001e+07 a 2.30012e+07 |  |
| Estación | `estacion` |  | lista |  |
| Modelo o satélite, los mismos días | `modelo` |  | lista |  |
| Serie que se quiere corregir, si es otra | `aplicar` |  | lista | opcional |
| Primer día de esa serie | `inicio_aplicar` |  | 1.50001e+07 a 2.30012e+07 | opcional |
| Método | `metodo` |  | El que mejor sale en la prueba, Escala lineal, Media y variancia, Cuantiles empíricos, Cuantiles de gamma, QDM, guarda el cambio |  |
| Aprender cada mes por separado | `por_mes` |  | Sí, No |  |

**Supone.** El error del modelo es el mismo en los dos periodos.

**Límites.** No arregla el orden de los días: un modelo climático no sabe qué día llovió.

**Fuentes.** Teutschbein, C. y Seibert, J. (2012). Bias correction of regional climate model simulations for hydrological climate-change impact studies. J. Hydrol., 456-457, 12-29. [doi:10.1016/j.jhydrol.2012.05.052](https://doi.org/10.1016/j.jhydrol.2012.05.052) Cannon, A. J., Sobie, S. R. y Murdock, T. Q. (2015). Bias correction of GCM precipitation by quantile mapping. J. Climate, 28, 6938-6959. [doi:10.1175/JCLI-D-14-00754.1](https://doi.org/10.1175/JCLI-D-14-00754.1) Leander, R. y Buishand, T. A. (2007). Resampling of regional climate model output for the simulation of extreme river flows. J. Hydrol., 332, 487-496. [doi:10.1016/j.jhydrol.2006.08.006](https://doi.org/10.1016/j.jhydrol.2006.08.006)

<h3 id="met-cambio-climatico">Cambio climático: método delta</h3>

Cuánto cambian la lluvia y la temperatura de cada mes según varios modelos, y la serie medida con ese cambio puesto.

`met.cambio_climatico`, versión 1.0

**Ecuación.** P′ = P·(1 + ΔP);  T′ = T + ΔT

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Medias de cada modelo climático | `modelos` |  | Modelo, Mes, Lluvia de base (mm/mes), Lluvia futura (mm/mes), Temperatura de base (°C), Temperatura futura (°C) |  |
| Mayor aumento de lluvia que se acepta en un mes | `tope` | % | 10 a 1000 |  |
| Primer día de sus series, AAAAMMDD | `inicio` |  | 1.50001e+07 a 2.30012e+07 | opcional |
| Su lluvia diaria | `lluvia` | mm | 0 a 2000 | opcional |
| Su temperatura diaria | `temperatura` | °C | -60 a 60 | opcional |

**Supone.** Los días de lluvia del futuro caen en las mismas fechas que los medidos.

**Límites.** No cambia cuántos días llueve ni cuánto duran las sequías. El resultado depende del escenario de emisiones y del periodo.

**Fuentes.** Anandhi, A. et al. (2011). Examination of change factor methodologies for climate change impact assessment. Water Resour. Res., 47, W03501. [doi:10.1029/2010WR009104](https://doi.org/10.1029/2010WR009104)

<h3 id="met-el-nino">El Niño y otros índices</h3>

Busca los episodios en un índice del mar, mide si su lluvia o su río responden y marca las máximas que cayeron en El Niño.

`met.el_nino`, versión 1.0

**Ecuación.** ICEN = media de 3 meses de la anomalía en Niño 1+2

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| El índice es | `dato` |  | Anomalía mensual: se promedia en 3 meses, ICEN u otro índice ya promediado |  |
| Índice | `indice` |  | Año, Ene, Feb, Mar, Abr, May, Jun, Jul, Ago, Set, Oct, Nov, Dic |  |
| Serie mensual que podría responder | `serie` |  | Año, Ene, Feb, Mar, Abr, May, Jun, Jul, Ago, Set, Oct, Nov, Dic | opcional |
| Meses de aviso que se prueban | `rezago` |  | 0 a 12 |  |
| Permutaciones | `permutaciones` |  | 99 a 10000 |  |
| Máximas anuales con su fecha | `maximos` |  | Fecha, AAAAMMDD, Valor | opcional |

**Supone.** Umbrales del ENFEN (2012) para el ICEN.

**Límites.** Con otro índice, las categorías no son las oficiales. Una correlación no prueba la causa.

**Fuentes.** ENFEN (2012). Definición operacional de los eventos El Niño y La Niña y sus magnitudes en la costa del Perú. Nota técnica. Takahashi, K., Mosquera, K. y Reupo, J. (2014). El Índice Costero El Niño (ICEN): historia y actualización. Boletín técnico IGP, 1(2). Benjamini, Y. y Hochberg, Y. (1995). Controlling the false discovery rate. J. R. Stat. Soc. B, 57, 289-300. [doi:10.1111/j.2517-6161.1995.tb02031.x](https://doi.org/10.1111/j.2517-6161.1995.tb02031.x)

<h3 id="met-sequia-rio">Sequía de la lluvia al río</h3>

Cuántos meses de lluvia escasa hacen bajar el río, y con cuánto aviso.

`met.sequia_rio`, versión 1.0

**Ecuación.** máx r[SPIₖ(t), SSI(t)], k = 1 a 24

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Lluvia mensual | `lluvia` |  | Año, Ene, Feb, Mar, Abr, May, Jun, Jul, Ago, Set, Oct, Nov, Dic |  |
| Caudal mensual | `caudal` |  | Año, Ene, Feb, Mar, Abr, May, Jun, Jul, Ago, Set, Oct, Nov, Dic |  |
| ETP mensual, para usar SPEI | `etp` |  | Año, Ene, Feb, Mar, Abr, May, Jun, Jul, Ago, Set, Oct, Nov, Dic | opcional |
| Mayor acumulación que se prueba | `escala_maxima` | meses | 2 a 48 |  |
| Hay sequía por debajo de menos | `umbral` |  | 0.1 a 3 |  |

**Supone.** El río no está regulado.

**Límites.** Correlación no es causa: las tomas y los embalses cambian la respuesta.

**Fuentes.** Barker, L. J., Hannaford, J., Chiverton, A. y Svensson, C. (2016). From meteorological to hydrological drought using standardised indicators. Hydrol. Earth Syst. Sci., 20, 2483-2505. [doi:10.5194/hess-20-2483-2016](https://doi.org/10.5194/hess-20-2483-2016) McKee, T. B., Doesken, N. J. y Kleist, J. (1993). The relationship of drought frequency and duration to time scales. 8th Conf. Applied Climatology, AMS.

## Hidrología

<h3 id="hid-forma">Forma de la cuenca</h3>

Compacidad, circularidad, factor de forma, elongación y rectángulo equivalente.

`hid.forma`, versión 1.0

**Ecuación.** Kc = 0.2821·P/√A;  Kf = A/L²;  Re = 2√(A/π)/L

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Área de la cuenca | `area` | km² | 0.001 a 200000 |  |
| Perímetro | `perimetro` | km | 0.01 a 20000 |  |
| Largo de la cuenca | `largo` | km | 0.01 a 5000 |  |

**Supone.** El perímetro se midió sobre un contorno suavizado.

**Límites.** El perímetro crece al afinar la celda del terreno.

**Fuentes.** Gravelius, H. (1914). Flusskunde. Göschen, Berlín. Horton, R. E. (1932). Drainage-basin characteristics. Trans. Am. Geophys. Union, 13, 350-361. Chow, V. T., Maidment, D. R. y Mays, L. W. (1988). Applied Hydrology. McGraw-Hill.

<h3 id="hid-hipsometria">Curva hipsométrica</h3>

Altitud media, mediana e integral hipsométrica desde franjas de altitud.

`hid.hipsometria`, versión 1.0

**Ecuación.** z̄ = Σ z̄ᵢ·Aᵢ/ΣAᵢ;  HI = (z̄ − zmín)/(zmáx − zmín)

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Franjas de altitud | `franjas` |  | Desde (m), Hasta (m), Área (km²) |  |

**Supone.** El área se reparte igual dentro de cada franja.

**Límites.** Use al menos 6 franjas.

**Fuentes.** Strahler, A. N. (1952). Hypsometric (area-altitude) analysis of erosional topography. Geol. Soc. Am. Bull., 63, 1117-1142.

<h3 id="hid-cauce">Pendiente del cauce principal</h3>

Cuatro formas de medir la pendiente a partir del perfil.

`hid.cauce`, versión 1.0

**Ecuación.** Taylor y Schwarz: S = [L/Σ(lᵢ/√Sᵢ)]²

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Perfil desde la salida | `perfil` |  | Distancia (m), Cota (m) |  |

**Supone.** El perfil va desde la salida hacia arriba.

**Límites.** Un tramo plano impide usar Taylor y Schwarz.

**Fuentes.** Taylor, A. B. y Schwarz, H. E. (1952). Unit-hydrograph lag and peak flow related to basin characteristics. Trans. Am. Geophys. Union, 33, 235-246.

<h3 id="hid-red">Red de drenaje</h3>

Densidad, frecuencia, torrencialidad y bifurcación.

`hid.red`, versión 1.0

**Ecuación.** Dd = ΣL/A;  F = ΣN/A;  Rb = Nᵤ/Nᵤ₊₁

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Área de la cuenca | `area` | km² | 0.001 a 200000 |  |
| Cauces por orden de Strahler, desde el orden 1 | `ordenes` |  | Cauces, Longitud (km) |  |

**Supone.** Orden de Strahler.

**Límites.** Depende de la escala del plano o del umbral de la red.

**Fuentes.** Horton, R. E. (1945). Erosional development of streams and their drainage basins. Geol. Soc. Am. Bull., 56, 275-370. Strahler, A. N. (1957). Quantitative analysis of watershed geomorphology. Trans. Am. Geophys. Union, 38, 913-920.

<h3 id="hid-tc">Tiempo de concentración: diez fórmulas</h3>

Compara las fórmulas sobre los mismos datos y marca las que valen para la cuenca.

`hid.tc`, versión 1.0

**Ecuación.** Kirpich: 0.0078·L^0.77·S^−0.385 (pies, min);  Témez: 0.3(L/S^0.25)^0.76;  Giandotti: (4√A + 1.5L)/(0.8√Hm)

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Área de la cuenca | `area` | km² | 0.001 a 200000 |  |
| Longitud del cauce principal | `longitud` | km | 0.01 a 7000 |  |
| Desnivel del cauce | `desnivel` | m | 0.1 a 7000 |  |
| Altitud media menos altitud de la salida | `altura_media` | m | 1 a 6500 | opcional |
| Pendiente media de la cuenca | `pendiente_cuenca` | % | 0.1 a 200 | opcional |
| Número de curva | `nc` |  | 30 a 100 | origen, opcional |
| Coeficiente de escorrentía | `c_faa` |  | 0.01 a 1 | opcional |

**Supone.** El cauce se midió hasta la divisoria.

**Límites.** Los intervalos son los de las cuencas con que se dedujo cada fórmula y son orientativos. La mediana no es una medida: solo resume las fórmulas. Referencial: Bransby-Williams, Pasini, Ventura y Pilgrim y McDermott se programaron sin tener a la vista su publicación original. Cotéjelas antes de adoptarlas.

**Fuentes.** Chow, V. T., Maidment, D. R. y Mays, L. W. (1988). Applied Hydrology. McGraw-Hill. Kirpich, Z. P. (1940). Time of concentration of small agricultural watersheds. Civil Engineering, 10, 362. Témez, J. R. (1978). Cálculo hidrometeorológico de caudales máximos en pequeñas cuencas naturales. MOPU, Madrid. Giandotti, M. (1934). Previsione delle piene e delle magre dei corsi d'acqua. Istituto Poligrafico dello Stato, Roma. Pilgrim, D. H. y McDermott, G. E. (1982). Design floods for small rural catchments in eastern New South Wales. Civil Eng. Trans., Inst. Eng. Aust., CE24, 226-234. Ravazzani, G., Boscarello, L., Cislaghi, A. y Mancini, M. (2019). Review of time-of-concentration equations and a new proposal in Italy. J. Hydrol. Eng., 24(10). [doi:10.1061/(ASCE)HE.1943-5584.0001818](https://doi.org/10.1061/(ASCE)HE.1943-5584.0001818) NRCS. National Engineering Handbook, Part 630 Hydrology. USDA.

<h3 id="hid-numero-curva">Escorrentía por número de curva</h3>

Lámina que escurre de una lluvia, con una o varias zonas de suelo.

`hid.numero_curva`, versión 1.0

**Ecuación.** Q = (P − λS)²/(P − λS + S);  S = 25400/NC − 254

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Lluvia | `lluvia` | mm | 0 a 2000 |  |
| Suelo y cubierta | `cubierta` |  | Un número de curva, Varias zonas |  |
| Número de curva (humedad media) | `nc` |  | 30 a 100 | origen |
| Zonas | `zonas` |  | Área (km²), Número de curva | origen |
| Humedad anterior | `humedad` |  | Media (II), Seca (I), Húmeda (III) |  |
| Pérdida inicial λ | `lambda` |  | 0 a 0.5 |  |

**Supone.** La lluvia cae igual en toda la zona.

**Límites.** Es un método de evento: no lleva cuenta de la humedad entre tormentas. Las tablas de número de curva valen para λ = 0.20.

**Fuentes.** NRCS. National Engineering Handbook, Part 630 Hydrology. USDA. Chow, V. T., Maidment, D. R. y Mays, L. W. (1988). Applied Hydrology. McGraw-Hill.

<h3 id="hid-horton">Infiltración de Horton</h3>

Infiltración con lluvia variable. La capacidad baja según el agua que ya entró.

`hid.horton`, versión 1.0

**Ecuación.** f = fc + (f₀ − fc)·e^(−k·t)

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Lluvia por intervalo | `lluvias` | mm | 0 a 1000 |  |
| Intervalo | `dt` | min | 1 a 1440 |  |
| Capacidad inicial f₀ | `f0` | mm/h | 0.1 a 1000 | origen |
| Capacidad final fc | `fc` | mm/h | 0 a 500 | origen |
| Constante k | `k` | 1/h | 0.01 a 60 | origen |

**Supone.** La capacidad no se recupera entre lluvias.

**Límites.** Pide medidas de infiltración en el lugar.

**Fuentes.** Horton, R. E. (1933). The role of infiltration in the hydrologic cycle. Trans. Am. Geophys. Union, 14, 446-460. Chow, V. T., Maidment, D. R. y Mays, L. W. (1988). Applied Hydrology. McGraw-Hill.

<h3 id="hid-green-ampt">Infiltración de Green y Ampt</h3>

Infiltración con lluvia variable según las propiedades del suelo.

`hid.green_ampt`, versión 1.0

**Ecuación.** f = K(1 + ψΔθ/F)

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Lluvia por intervalo | `lluvias` | mm | 0 a 1000 |  |
| Intervalo | `dt` | min | 1 a 1440 |  |
| Conductividad hidráulica efectiva | `K` | mm/h | 0.01 a 1000 | origen |
| Succión en el frente | `psi` | mm | 1 a 2000 | origen |
| Humedad por llenar Δθ | `dtheta` |  | 0.001 a 0.6 | origen |

**Supone.** El suelo es uniforme y el agua baja como un pistón.

**Límites.** No ve suelos en capas ni la nieve.

**Fuentes.** Green, W. H. y Ampt, G. A. (1911). Studies on soil physics. J. Agric. Sci., 4, 1-24. Mein, R. G. y Larson, C. L. (1973). Modeling infiltration during a steady rain. Water Resour. Res., 9, 384-394. Chow, V. T., Maidment, D. R. y Mays, L. W. (1988). Applied Hydrology. McGraw-Hill.

<h3 id="hid-infiltracion-simple">Infiltración de Philip y de Kostiakov-Lewis</h3>

Infiltración acumulada y capacidad con el suelo encharcado.

`hid.infiltracion_simple`, versión 1.0

**Ecuación.** Philip: F = S√t + A·t;  Kostiakov-Lewis: F = k·tᵃ + f₀·t

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Ecuación | `ecuacion` |  | Philip, Kostiakov-Lewis |  |
| Tiempo | `tiempo` | h | 0.001 a 1000 |  |
| Sorptividad S | `sorptividad` | mm/h^0.5 | 0 a 1000 | origen |
| Constante A | `A` | mm/h | 0 a 500 | origen |
| Constante k | `k_kost` | mm/hᵃ | 0.001 a 2000 | origen |
| Exponente a | `a_kost` |  | 0.01 a 1 | origen |
| Infiltración básica f₀ | `f0_kost` | mm/h | 0 a 500 |  |

**Supone.** Suelo encharcado desde el inicio.

**Límites.** No sirve si la lluvia es menor que la capacidad.

**Fuentes.** Philip, J. R. (1957). The theory of infiltration: 4. Soil Science, 84, 257-264. Kostiakov, A. N. (1932). On the dynamics of the coefficient of water percolation in soils. Trans. 6th Comm. Int. Soc. Soil Sci., Part A, 17-21. Chow, V. T., Maidment, D. R. y Mays, L. W. (1988). Applied Hydrology. McGraw-Hill.

<h3 id="hid-indice-phi">Índice φ</h3>

Pérdida constante que iguala la lluvia que escurre con la escorrentía medida.

`hid.indice_phi`, versión 1.0

**Ecuación.** Σ máx(Pᵢ − φΔt, 0) = Q

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Lluvia por intervalo | `lluvias` | mm | 0 a 1000 |  |
| Intervalo | `dt` | min | 1 a 1440 |  |
| Escorrentía medida | `escorrentia` | mm | 0.001 a 2000 |  |

**Supone.** La pérdida es constante en toda la tormenta.

**Límites.** Describe una tormenta ya medida: no sirve para predecir otra.

**Fuentes.** Chow, V. T., Maidment, D. R. y Mays, L. W. (1988). Applied Hydrology. McGraw-Hill.

<h3 id="hid-racional">Método racional</h3>

Caudal máximo de una cuenca pequeña.

`hid.racional`, versión 1.0

**Ecuación.** Q = C·I·A/3.6

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Zonas | `zonas` |  | Área (km²), Coeficiente C | origen |
| Intensidad para el tiempo de concentración | `intensidad` | mm/h | 0.1 a 500 |  |

**Supone.** La lluvia dura al menos el tiempo de concentración.

**Límites.** Hasta 1 km²; con más de 5 km² el resultado se marca como no adoptar. No da hidrograma ni volumen.

**Fuentes.** Chow, V. T., Maidment, D. R. y Mays, L. W. (1988). Applied Hydrology. McGraw-Hill.

<h3 id="hid-fuller">Caudal instantáneo desde el medio de un día: Fuller</h3>

Pasa del caudal máximo medio de un día al instantáneo cuando solo hay aforos diarios.

`hid.fuller`, versión 1.0

**Ecuación.** Q = Qd·(1 + 2.66/A^0.3)

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Caudal máximo medio de un día | `caudal_dia` | m³/s | 0 a 100000 |  |
| Área de la cuenca | `area` | km² | 0.001 a 200000 |  |

**Supone.** La cuenca se parece a las de Estados Unidos con que se dedujo.

**Límites.** Es una fórmula de 1914 sin calibrar en el Perú: compárela con registros horarios si los hay.

**Fuentes.** Fuller, W. E. (1914). Flood flows. Trans. ASCE, 77, 564-617. Chow, V. T., Maidment, D. R. y Mays, L. W. (1988). Applied Hydrology. McGraw-Hill.

<h3 id="hid-temez">Racional modificado de Témez</h3>

Caudal máximo en cuencas de hasta 3000 km² desde la lluvia de un día.

`hid.temez`, versión 1.0

**Ecuación.** Q = C·I·A·K/3.6;  K = 1 + t^1.25/(t^1.25 + 14)

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Área de la cuenca | `area` | km² | 0.01 a 3000 |  |
| Longitud del cauce principal | `longitud` | km | 0.05 a 500 |  |
| Pendiente del cauce | `pendiente` | % | 0.01 a 100 |  |
| Lluvia máxima de un día | `lluvia` | mm | 0.1 a 2000 |  |
| Número de curva (humedad media) | `nc` |  | 30 a 100 | origen |
| Torrencialidad I₁/Id | `torrencialidad` |  | 5 a 15 | origen |

**Supone.** Tiempo de concentración entre 0.25 y 24 h.

**Límites.** La torrencialidad y la corrección del umbral se calibraron en España. Aquí no se aplica el corrector regional del umbral.

**Fuentes.** Témez, J. R. (1991). Extended and improved rational method. Version of the Highways Administration of Spain. Proc. XXIV IAHR Congress, Madrid, A, 33-40.

<h3 id="hid-hu-scs">Hidrograma unitario del SCS</h3>

Hidrograma unitario adimensional del SCS.

`hid.hu_scs`, versión 1.0

**Ecuación.** Tp = D/2 + 0.6Tc;  qp = 0.208A/Tp

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Área de la cuenca | `area` | km² | 0.001 a 200000 |  |
| Tiempo de concentración | `tc` | h | 0.05 a 500 | origen |
| Intervalo | `dt` | min | 1 a 1440 |  |

**Supone.** La forma adimensional vale para la cuenca.

**Límites.** El factor de punta 484 es alto para cuencas planas y bajo para muy empinadas.

**Fuentes.** NRCS. National Engineering Handbook, Part 630 Hydrology. USDA. Chow, V. T., Maidment, D. R. y Mays, L. W. (1988). Applied Hydrology. McGraw-Hill.

<h3 id="hid-hu-snyder">Hidrograma unitario de Snyder</h3>

Hidrograma unitario sintético con coeficientes regionales.

`hid.hu_snyder`, versión 1.0

**Ecuación.** tp = 0.75·Ct(L·Lc)^0.3;  qp = 2.75·Cp·A/tp (por cm)

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Área de la cuenca | `area` | km² | 0.001 a 200000 |  |
| Longitud del cauce principal | `longitud` | km | 0.05 a 7000 |  |
| Distancia de la salida al punto frente al centroide | `centroide` | km | 0.01 a 5000 |  |
| Coeficiente Ct | `ct` |  | 0.1 a 10 | origen |
| Coeficiente Cp | `cp` |  | 0.05 a 1 | origen |
| Intervalo | `dt` | min | 1 a 1440 |  |

**Supone.** Forma de siete puntos con anchos al 50 y 75 %.

**Límites.** Ct y Cp cambian de una región a otra. El tramo final de la bajada se ajusta para que el volumen sea 1 mm.

**Fuentes.** Snyder, F. F. (1938). Synthetic unit-graphs. Trans. Am. Geophys. Union, 19, 447-454. Chow, V. T., Maidment, D. R. y Mays, L. W. (1988). Applied Hydrology. McGraw-Hill.

<h3 id="hid-hu-clark">Hidrograma unitario de Clark</h3>

Combina la curva tiempo-área con un embalse lineal.

`hid.hu_clark`, versión 1.0

**Ecuación.** R·dO/dt = I − O

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Área de la cuenca | `area` | km² | 0.001 a 200000 |  |
| Tiempo de concentración | `tc` | h | 0.05 a 500 | origen |
| Coeficiente de almacenamiento R | `R` | h | 0.05 a 500 | origen |
| Intervalo | `dt` | min | 1 a 1440 |  |
| Curva tiempo-área propia (opcional) | `curva` |  | Tiempo (cualquier unidad), Área acumulada (cualquier unidad) | opcional |

**Supone.** Sin curva propia, la de una cuenca elíptica.

**Límites.** Tc y R salen de crecidas medidas.

**Fuentes.** Clark, C. O. (1945). Storage and the unit hydrograph. Trans. ASCE, 110, 1419-1446. Chow, V. T., Maidment, D. R. y Mays, L. W. (1988). Applied Hydrology. McGraw-Hill.

<h3 id="hid-hu-nash">Hidrograma unitario de Nash</h3>

Cascada de n embalses lineales iguales.

`hid.hu_nash`, versión 1.0

**Ecuación.** u(t) = (t/k)ⁿ⁻¹·e^(−t/k)/(k·Γ(n))

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Área de la cuenca | `area` | km² | 0.001 a 200000 |  |
| Embalses n | `n` |  | 1 a 50 | origen |
| Constante k | `k` | h | 0.01 a 200 | origen |
| Intervalo | `dt` | min | 1 a 1440 |  |

**Supone.** Los embalses son iguales y lineales.

**Límites.** n y k salen de crecidas medidas.

**Fuentes.** Nash, J. E. (1957). The form of the instantaneous unit hydrograph. IASH Publ. 45, 114-121. Chow, V. T., Maidment, D. R. y Mays, L. W. (1988). Applied Hydrology. McGraw-Hill.

<h3 id="hid-convolucion">Convolución</h3>

Hidrograma de una tormenta a partir de la lluvia que escurre y de un hidrograma unitario.

`hid.convolucion`, versión 1.0

**Ecuación.** Qₙ = Σ Pₘ·Uₙ₋ₘ₊₁

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Lluvia que escurre por intervalo | `exceso` | mm | 0 a 1000 |  |
| Hidrograma unitario | `hu` | m³/s/mm | 0 a 1e+06 |  |
| Intervalo | `dt` | min | 1 a 1440 |  |
| Caudal base | `base` | m³/s | 0 a 100000 |  |

**Supone.** La cuenca responde de forma lineal.

**Límites.** El intervalo debe ser la duración del hidrograma unitario.

**Fuentes.** Chow, V. T., Maidment, D. R. y Mays, L. W. (1988). Applied Hydrology. McGraw-Hill.

<h3 id="hid-crecida">Crecida de diseño</h3>

Encadena tormenta, pérdidas, hidrograma unitario y convolución para varios periodos de retorno.

`hid.crecida`, versión 1.0

**Ecuación.** P(t) → Q = (P − λS)²/(P − λS + S) → hidrograma unitario SCS → convolución

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Área de la cuenca | `area` | km² | 0.001 a 200000 |  |
| Lluvia de diseño | `lluvias` |  | Periodo (años), Lluvia (mm) |  |
| Reparto de la tormenta | `forma` |  | Bloques alternos, SCS tipo I, SCS tipo IA, SCS tipo II, SCS tipo III, Huff, primer cuarto, Huff, segundo cuarto, Huff, tercer cuarto, Huff, último cuarto |  |
| Exponente n de la curva lámina-duración | `exponente` |  | 0.05 a 0.95 |  |
| Duración de la tormenta | `duracion` | h | 0.5 a 72 |  |
| Intervalo | `dt` | min | 1 a 1440 |  |
| Número de curva (humedad media) | `nc` |  | 30 a 100 | origen |
| Pérdida inicial λ | `lambda` |  | 0 a 0.5 |  |
| Tiempo de concentración | `tc` | h | 0.05 a 500 | origen |
| Reducción de la lluvia por área | `reduccion` |  | Ninguna, Témez: 1 − log A/15 |  |
| Caudal base | `base` | m³/s | 0 a 100000 |  |

**Supone.** El periodo de la crecida es el de la lluvia. La cuenca es un solo elemento.

**Límites.** Compare siempre con caudales medidos o con otro método. El número de curva manda en el resultado: se da también con cinco puntos menos y más.

**Fuentes.** NRCS. National Engineering Handbook, Part 630 Hydrology. USDA. Chow, V. T., Maidment, D. R. y Mays, L. W. (1988). Applied Hydrology. McGraw-Hill.

<h3 id="hid-muskingum">Tránsito de Muskingum</h3>

Traslada una onda de crecida por un tramo de río.

`hid.muskingum`, versión 1.0

**Ecuación.** O₂ = C₀I₂ + C₁I₁ + C₂O₁

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Hidrograma de entrada | `entrada` | m³/s | 0 a 1e+06 |  |
| Intervalo | `dt` | h | 0.01 a 240 |  |
| Tiempo de viaje K | `K` | h | 0.01 a 1000 | origen |
| Factor de peso X | `X` |  | 0 a 0.5 | origen |

**Supone.** La relación entre almacenamiento y caudal es lineal.

**Límites.** No ve remansos ni desbordes. Pide 2KX ≤ Δt ≤ 2K(1 − X).

**Fuentes.** McCarthy, G. T. (1938). The unit hydrograph and flood routing. U. S. Army Corps of Engineers. Chow, V. T., Maidment, D. R. y Mays, L. W. (1988). Applied Hydrology. McGraw-Hill.

<h3 id="hid-embalse">Tránsito en embalse (Puls modificado)</h3>

Traslada una crecida por un embalse de superficie horizontal.

`hid.embalse`, versión 1.0

**Ecuación.** 2S₂/Δt + O₂ = I₁ + I₂ + 2S₁/Δt − O₁

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Nivel, volumen y salida | `curva` |  | Nivel (m), Volumen (m³), Salida (m³/s) |  |
| Hidrograma de entrada | `entrada` | m³/s | 0 a 1e+06 |  |
| Intervalo | `dt` | h | 0.01 a 48 |  |
| Nivel inicial | `nivel_inicial` | m | -500 a 9000 |  |

**Supone.** La superficie del agua es horizontal.

**Límites.** No vale para embalses largos y estrechos.

**Fuentes.** Puls, L. G. (1928). Construction of flood routing curves. House Document 185, U. S. 70th Congress. Chow, V. T., Maidment, D. R. y Mays, L. W. (1988). Applied Hydrology. McGraw-Hill.

<h3 id="hid-cota-volumen">Curva cota, área y volumen</h3>

Volumen de un vaso a partir del área por cota.

`hid.cota_volumen`, versión 1.0

**Ecuación.** ΔV = h(A₁ + A₂)/2, o h(A₁ + A₂ + √(A₁A₂))/3

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Área por cota | `areas` |  | Cota (m s. n. m.), Área (ha) |  |
| Fórmula | `formula` |  | Tronco de cono, Áreas medias |  |
| Cota pedida | `cota` | m s. n. m. | -430 a 9000 |  |

**Supone.** Las curvas de nivel son buenas bajo el agua.

**Límites.** Un terreno de 30 m no ve el fondo de un vaso pequeño: use topografía.

**Fuentes.** Chow, V. T., Maidment, D. R. y Mays, L. W. (1988). Applied Hydrology. McGraw-Hill.

<h3 id="hid-duracion">Curva de duración</h3>

Caudal que se iguala o supera un porcentaje del tiempo.

`hid.duracion`, versión 1.0

**Ecuación.** p = m/(n + 1)

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Caudales | `caudales` | m³/s | 0 a 1e+06 |  |
| Persistencias | `persistencias` | % | 0.1 a 99.9 |  |

**Supone.** La serie representa el régimen.

**Límites.** Los caudales diarios y mensuales dan curvas distintas.

**Fuentes.** Vogel, R. M. y Fennessey, N. M. (1994). Flow-duration curves I. J. Water Resour. Plan. Manage., 120, 485-504.

<h3 id="hid-recesion">Recesión de Maillet</h3>

Coeficiente de agotamiento y volumen que queda por salir.

`hid.recesion`, versión 1.0

**Ecuación.** Q = Q₀·e^(−αt)

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Caudales sin lluvia | `recesion` |  | Día, Caudal (m³/s) |  |

**Supone.** El acuífero se vacía como un embalse lineal.

**Límites.** Use solo días sin lluvia ni deshielo.

**Fuentes.** Maillet, E. (1905). Essais d'hydraulique souterraine et fluviale. Hermann, París.

<h3 id="hid-caudal-base">Separación del caudal base (Eckhardt)</h3>

Separa el caudal base de una serie diaria con un filtro.

`hid.caudal_base`, versión 1.0

**Ecuación.** bₜ = [(1 − BFIₘ)a·bₜ₋₁ + (1 − a)BFIₘ·Qₜ]/(1 − a·BFIₘ)

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Caudales diarios | `caudales` | m³/s | 0 a 1e+06 |  |
| Constante de recesión a | `a` |  | 0.5 a 0.99999 | origen |
| BFI máximo | `bfi` |  | 0.01 a 0.99 | origen |

**Supone.** El acuífero responde como un embalse lineal.

**Límites.** BFI máximo: 0.80 en ríos permanentes de medio poroso, 0.50 en ríos que se secan, 0.25 en roca dura. Compruébelo con trazadores.

**Fuentes.** Eckhardt, K. (2005). How to construct recursive digital filters for baseflow separation. Hydrol. Process., 19, 507-515. [doi:10.1002/hyp.5675](https://doi.org/10.1002/hyp.5675)

<h3 id="hid-rusle">Pérdida de suelo: RUSLE</h3>

Pérdida media anual de suelo en una ladera.

`hid.rusle`, versión 1.0

**Ecuación.** A = R·K·LS·C·P;  L = (λ/22.13)ᵐ

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Erosividad R | `R` | MJ·mm/(ha·h·año) | 0 a 30000 | origen |
| Erodabilidad K | `K` | t·ha·h/(ha·MJ·mm) | 0 a 0.1 | origen |
| Longitud de la ladera | `longitud` | m | 1 a 1000 |  |
| Pendiente de la ladera | `pendiente` | % | 0 a 200 |  |
| Factor C | `C` |  | 0 a 1 | origen |
| Factor P | `P` |  | 0 a 1 |  |

**Supone.** Erosión laminar y en surcos.

**Límites.** No incluye cárcavas, deslizamientos ni depósito. Ladera de más de 50 % o de más de 300 m: extrapola.

**Fuentes.** Renard, K. G. y otros (1997). Predicting soil erosion by water (RUSLE). USDA Agriculture Handbook 703. McCool, D. K. y otros (1987). Revised slope steepness factor for the USLE. Trans. ASAE, 30, 1387-1396.

<h3 id="hid-musle">Sedimento de una crecida: MUSLE</h3>

Sedimento que sale de la cuenca en una crecida.

`hid.musle`, versión 1.0

**Ecuación.** Y = 11.8(V·qp)^0.56·K·LS·C·P

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Volumen de escorrentía | `volumen` | m³ | 0 a 1e+10 |  |
| Caudal máximo | `caudal` | m³/s | 0 a 100000 |  |
| Erodabilidad K | `K` | t·ha·h/(ha·MJ·mm) | 0 a 0.1 | origen |
| Factor topográfico LS | `LS` |  | 0 a 100 |  |
| Factor C | `C` |  | 0 a 1 | origen |
| Factor P | `P` |  | 0 a 1 |  |

**Supone.** La crecida es de una sola tormenta.

**Límites.** Se dedujo en cuencas pequeñas de Texas y Nebraska: calíbrela con sedimento medido.

**Fuentes.** Williams, J. R. (1975). Sediment-yield prediction with universal equation using runoff energy factor. USDA-ARS-S-40, 244-252.

<h3 id="hid-aforo">Aforo con correntómetro</h3>

Caudal desde las velocidades medidas en varias verticales de la sección.

`hid.aforo`, versión 1.0

**Ecuación.** Q = Σ vᵢ·hᵢ·bᵢ

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Verticales, de orilla a orilla | `verticales` |  | Distancia (m), Profundidad (m), A 0.2 h, A 0.6 h, A 0.8 h |  |
| Las columnas traen | `lectura` |  | Velocidad en m/s, Vueltas por segundo del molinete |  |
| a del molinete | `a_molinete` | m/s | -1 a 1 | origen |
| b del molinete | `b_molinete` | m | 0.001 a 5 | origen |
| Cálculo | `calculo` |  | Sección media, Tramos entre verticales |  |

**Supone.** El caudal no cambia mientras dura el aforo. La corriente es perpendicular a la sección.

**Límites.** Con menos de 20 verticales el error crece. No vale con remansos ni con corriente oblicua.

**Fuentes.** WMO (2010). Manual on Stream Gauging. WMO-No. 1044. Geneva. ISO 748:2021. Hydrometry. Measurement of liquid flow in open channels.

<h3 id="hid-flotador">Aforo con flotador</h3>

Caudal desde el tiempo que tarda un flotador en recorrer un tramo.

`hid.flotador`, versión 1.0

**Ecuación.** Q = k·(L/t)·A

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Longitud del tramo | `distancia` | m | 0.5 a 1000 |  |
| Tiempo de cada pasada | `tiempos` | s | 0.1 a 100000 |  |
| Sección | `seccion` |  | Distancia (m), Profundidad (m) |  |
| Coeficiente de la superficie a la media | `coeficiente` |  | 0.5 a 1 |  |

**Supone.** El flotador va a la velocidad de la superficie.

**Límites.** Es una medida rápida: el error puede pasar del 20 %.

**Fuentes.** WMO (2010). Manual on Stream Gauging. WMO-No. 1044. Geneva. Villón, M. (2002). Hidrología. Instituto Tecnológico de Costa Rica.

<h3 id="hid-trazador">Aforo con trazador</h3>

Caudal desde la dilución de sal u otro trazador. Sirve en torrentes donde no entra el correntómetro.

`hid.trazador`, versión 1.0

**Ecuación.** Q = M/∫(C − C₀)dt;  Q = q·(C₁ − C₂)/(C₂ − C₀)

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Cómo se echa | `inyeccion` |  | De una vez, Con dosis constante |  |
| Concentración del río antes | `fondo` | mg/L | 0 a 1e+06 |  |
| Masa echada | `masa` | g | 0.001 a 1e+09 |  |
| Concentración medida aguas abajo | `curva` |  | Tiempo (s), Concentración (mg/L) |  |
| Dosis de solución | `dosis` | L/s | 1e-06 a 1000 |  |
| Concentración de la solución | `concentrada` | mg/L | 0.001 a 1e+07 |  |
| Concentración estable aguas abajo | `meseta` | mg/L | 0.001 a 1e+06 |  |

**Supone.** El trazador se mezcla del todo antes de la sección de medida. No se pierde ni reacciona en el camino.

**Límites.** La distancia de mezcla suele ser de 25 anchos o más.

**Fuentes.** WMO (2010). Manual on Stream Gauging. WMO-No. 1044. Geneva. ISO 9555-1:1994. Tracer dilution methods for the measurement of steady flow.

<h3 id="hid-curva-gasto">Curva de gasto</h3>

Ajusta el caudal al nivel del río con los aforos.

`hid.curva_gasto`, versión 1.0

**Ecuación.** Q = a·(h − h₀)ᵇ

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Aforos | `aforos` |  | Nivel (m), Caudal (m³/s) |  |
| Nivel de caudal cero h₀ | `cero` |  | Buscarlo, Lo medí |  |
| h₀ | `h0` | m | -10000 a 10000 |  |
| Calcular hasta el nivel | `hasta` | m | -10000 a 10000 | opcional |

**Supone.** El lecho no cambió entre los aforos. El nivel depende solo del caudal: no hay remanso.

**Límites.** No extrapole más allá del 10 o 20 % del mayor aforo sin comprobar.

**Fuentes.** WMO (2010). Manual on Stream Gauging. WMO-No. 1044. Geneva. ISO 18320:2020. Hydrometry. Determination of the stage–discharge relationship.

<h3 id="hid-manning">Nivel y velocidad en un cauce</h3>

Nivel, velocidad, Froude y profundidad crítica por Manning en una sección trapecial o del terreno.

`hid.manning`, versión 1.0

**Ecuación.** Q = A·R^(2/3)·S^(1/2)/n;  Q²T/(gA³) = 1

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Qué se busca | `busca` |  | El nivel para un caudal, El caudal para un nivel |  |
| Caudal | `caudal` | m³/s | 1e-05 a 1e+06 |  |
| Profundidad sobre el fondo | `nivel` | m | 0.0001 a 200 |  |
| Sección | `forma` |  | Trapecio, rectángulo o triángulo, Medida en el terreno |  |
| Ancho del fondo | `base` | m | 0 a 10000 |  |
| Talud izquierdo, horizontal por 1 vertical | `z_izquierda` |  | 0 a 100 |  |
| Talud derecho, horizontal por 1 vertical | `z_derecha` |  | 0 a 100 |  |
| Sección | `seccion` |  | Distancia (m), Cota (m) |  |
| Pendiente | `pendiente` | % | 1e-05 a 60 |  |
| n de Manning | `rugosidad` |  | 0.005 a 0.3 | origen |

**Supone.** Flujo uniforme: el fondo y el agua llevan la misma pendiente. Una sola rugosidad en toda la sección.

**Límites.** No vale con remanso, curvas cerradas o puentes.

**Fuentes.** Chow, V. T. (1959). Open-Channel Hydraulics. McGraw-Hill. MTC (2011). Manual de Hidrología, Hidráulica y Drenaje. Ministerio de Transportes y Comunicaciones, Lima.

<h3 id="hid-tc-recorridos">Tiempo de concentración por recorridos</h3>

Suma el tiempo del agua en lámina, concentrada y en el cauce.

`hid.tc_recorridos`, versión 1.0

**Ecuación.** Tc = T lámina + T concentrado + Σ L/V

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Flujo en lámina: longitud | `l_lamina` | m | 0 a 300 |  |
| Flujo en lámina: pendiente | `s_lamina` | % | 0.01 a 200 |  |
| Flujo en lámina: rugosidad n | `n_lamina` |  | 0.005 a 0.8 | origen |
| Lluvia de 24 h y 2 años | `p2` | mm | 0.1 a 500 |  |
| Flujo concentrado: longitud | `l_concentrado` | m | 0 a 100000 |  |
| Flujo concentrado: pendiente | `s_concentrado` | % | 0.01 a 200 |  |
| Flujo concentrado: superficie | `superficie` |  | Sin pavimentar, Pavimentada |  |
| Tramos de cauce | `cauces` |  | Longitud (m), Pendiente (%), n de Manning, Radio hidráulico (m) |  |

**Supone.** Las velocidades son las del cauce lleno.

**Límites.** La fórmula de lámina no vale en tramos de más de unos 100 m.

**Fuentes.** NRCS (1986). Urban Hydrology for Small Watersheds. Technical Release 55. USDA.

<h3 id="hid-pendiente-cuenca">Pendiente de la cuenca desde un plano</h3>

Pendiente media con curvas de nivel, cuando no hay un modelo de elevación.

`hid.pendiente_cuenca`, versión 1.0

**Ecuación.** S = D·ΣL/A;  S = 1.57·N·D/L

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Método | `metodo` |  | Alvord, longitud de las curvas, Horton, cortes con una cuadrícula |  |
| Desnivel entre curvas | `equidistancia` | m | 0.1 a 2000 |  |
| Longitud de cada curva dentro de la cuenca | `curvas` | km | 0 a 100000 |  |
| Área de la cuenca | `area` | km² | 0.001 a 1e+06 |  |
| Cortes con las líneas en x | `cortes_x` |  | 0 a 1e+06 |  |
| Cortes con las líneas en y | `cortes_y` |  | 0 a 1e+06 |  |
| Longitud de las líneas en x | `largo_x` | km | 0.001 a 1e+06 |  |
| Longitud de las líneas en y | `largo_y` | km | 0.001 a 1e+06 |  |

**Supone.** Las curvas de nivel describen bien el relieve.

**Límites.** Con un modelo de elevación, use la pendiente que da Cuenca.

**Fuentes.** Villón, M. (2002). Hidrología. Instituto Tecnológico de Costa Rica. Horton, R. E. (1932). Drainage-basin characteristics. Trans. AGU, 13, 350-361. [doi:10.1029/TR013i001p00350](https://doi.org/10.1029/TR013i001p00350)

<h3 id="hid-muskingum-calibrar">Muskingum: hallar K y X</h3>

Halla K y X de un tramo con un hidrograma medido a la entrada y otro a la salida.

`hid.muskingum_calibrar`, versión 1.0

**Ecuación.** S = K·[X·I + (1 − X)·O]

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Hidrogramas medidos | `hidrogramas` |  | Entrada (m³/s), Salida (m³/s) |  |
| Intervalo | `dt` | h | 0.01 a 240 |  |

**Supone.** No entra ni sale agua a lo largo del tramo.

**Límites.** K y X valen para crecidas parecidas a la medida.

**Fuentes.** Chow, V. T., Maidment, D. R. y Mays, L. W. (1988). Applied Hydrology. McGraw-Hill. McCarthy, G. T. (1938). The unit hydrograph and flood routing. US Army Corps of Engineers.

<h3 id="hid-curva-embalse">Curva del embalse y del vertedero</h3>

Arma la tabla de cota, volumen y descarga que pide el tránsito en un embalse.

`hid.curva_embalse`, versión 1.0

**Ecuación.** Q = C·L·H^1.5 + Cd·A·√(2gH)

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| La tabla trae | `dato` |  | Área del espejo por cota, Volumen por cota |  |
| Cotas | `niveles` |  | Cota (m), Área o volumen (ha o hm³) |  |
| Cota de la cresta del vertedero | `cresta` | m | -500 a 9000 |  |
| Largo del vertedero | `largo` | m | 0.01 a 5000 |  |
| Coeficiente C del vertedero | `c_vertedero` |  | 1 a 2.4 |  |
| Hay una descarga de fondo abierta | `orificio` |  | No, Sí |  |
| Cota del eje | `cota_orificio` | m | -500 a 9000 |  |
| Área | `area_orificio` | m² | 0.0001 a 10000 |  |
| Coeficiente Cd | `c_orificio` |  | 0.3 a 1 |  |
| Paso de la tabla | `paso` | m | 0.01 a 100 |  |

**Supone.** El vertedero descarga libre, sin ahogarse.

**Límites.** Los coeficientes salen del diseño o de un ensayo.

**Fuentes.** Chow, V. T., Maidment, D. R. y Mays, L. W. (1988). Applied Hydrology. McGraw-Hill. USBR (1987). Design of Small Dams, 3.ª ed.

<h3 id="hid-mac-math">Mac Math</h3>

Caudal máximo de cuencas agrícolas pequeñas.

`hid.mac_math`, versión 1.0

**Ecuación.** Q = 0.00915·C·I·A^0.8·S^0.2

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Área | `area` | ha | 0.01 a 100000 |  |
| Pendiente del cauce | `pendiente` | % | 0.001 a 100 |  |
| Intensidad para el tiempo de concentración | `intensidad` | mm/h | 0.01 a 1000 |  |
| Coeficiente C | `coeficiente` |  | Por cobertura, suelo y relieve, Lo escribo |  |
| C | `c` |  | 0.01 a 1 | origen |
| Cobertura vegetal | `cobertura` |  | 100 %, 80 a 100 %, 50 a 80 %, 20 a 50 %, 0 a 20 % |  |
| Suelo | `textura` |  | Arenoso, Ligero, Medio, Fino, Rocoso |  |
| Pendiente del terreno | `relieve` |  | 0 a 0.2 %, 0.2 a 0.5 %, 0.5 a 2 %, 2 a 5 %, 5 a 10 % |  |

**Supone.** La lluvia dura al menos el tiempo de concentración.

**Límites.** Algunos textos dan la constante 0.0091 con la pendiente en por mil; la fórmula original, en pies y acres, lleva a la pendiente en m/m, que es la que se usa aquí. La diferencia es de 4 veces.

**Fuentes.** McMath, R. E. (1887). Determination of the size of sewers. Trans. ASCE, 16, 179-190. Villón, M. (2002). Hidrología. Instituto Tecnológico de Costa Rica.

<h3 id="hid-creager">Creager para el Perú</h3>

Envolvente de caudales máximos por región del Perú.

`hid.creager`, versión 1.0

**Ecuación.** Q = (C₁ + C₂)·log₁₀T·A^(m·A^−n)

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Área de la cuenca | `area` | km² | 0.01 a 100000 |  |
| Periodo de retorno | `periodo` | años | 1.01 a 10000 |  |
| Región del estudio | `region` |  | Región 1, Región 2, Región 3, Región 4, Región 5, Región 6, Región 7 |  |

**Supone.** La cuenca se comporta como la envolvente de su región.

**Límites.** Da un valor alto: sirve para comparar, no para diseñar solo con él.

**Fuentes.** Trau, W. y Gutiérrez, R. (1979). Análisis regional de las avenidas en los ríos del Perú; coeficientes en ANA (2010), Estudio de máximas avenidas en las cuencas de la costa norte, cuadro 13.

<h3 id="hid-hu-medido">Hidrograma unitario desde una crecida</h3>

Halla el hidrograma unitario con la lluvia efectiva y la escorrentía directa de una crecida medida.

`hid.hu_medido`, versión 1.0

**Ecuación.** Qₙ = Σ Pₘ·Uₙ₋ₘ₊₁

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Lluvia efectiva de cada intervalo | `exceso` | mm | 0 a 1000 |  |
| Escorrentía directa al final de cada intervalo | `directo` | m³/s | 0 a 1e+06 |  |
| Intervalo | `dt` | min | 1 a 1440 |  |
| Área de la cuenca | `area` | km² | 0.01 a 100000 |  |

**Supone.** La cuenca responde en proporción a la lluvia. La lluvia cae pareja en la cuenca.

**Límites.** Con crecidas de varias puntas el resultado puede oscilar.

**Fuentes.** Chow, V. T., Maidment, D. R. y Mays, L. W. (1988). Applied Hydrology. McGraw-Hill. Lawson, C. L. y Hanson, R. J. (1974). Solving Least Squares Problems. Prentice-Hall.

<h3 id="hid-curva-s">Cambiar la duración de un hidrograma unitario</h3>

Pasa un hidrograma unitario de una duración a otra con la curva S.

`hid.curva_s`, versión 1.0

**Ecuación.** U′(t) = D/D′·[S(t) − S(t − D′)]

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Hidrograma unitario de 1 mm | `hu` | m³/s/mm | 0 a 1e+06 |  |
| Duración del hidrograma, que es también su intervalo | `dt` | min | 1 a 1440 |  |
| Duración nueva | `nueva` | h | 0.01 a 240 |  |
| Área de la cuenca | `area` | km² | 0.01 a 100000 |  |

**Supone.** La cuenca responde en proporción a la lluvia.

**Límites.** Al acortar la duración, los errores de las ordenadas se agrandan.

**Fuentes.** Chow, V. T., Maidment, D. R. y Mays, L. W. (1988). Applied Hydrology. McGraw-Hill.

<h3 id="hid-separar">Separar una crecida</h3>

Separa la escorrentía directa del caudal base y da su volumen y su lámina.

`hid.separar`, versión 1.0

**Ecuación.** L = ∫(Q − Qb)dt/A;  N = 0.827·A^0.2

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Crecida | `crecida` |  | Tiempo (h), Caudal (m³/s) |  |
| Área de la cuenca | `area` | km² | 0.01 a 1e+06 |  |
| Línea del caudal base | `metodo` |  | Recta inclinada, Recta horizontal, Con pendiente hasta la punta |  |
| Lluvia que causó la crecida | `lluvia` | mm | 0.01 a 5000 | opcional |
| Empieza a subir | `inicio_crecida` | h | -1e+06 a 1e+06 | opcional |
| Termina | `fin_crecida` | h | -1e+06 a 1e+06 | opcional |

**Supone.** La línea del caudal base es una convención, no una medida.

**Límites.** N es una regla empírica de cuencas de Estados Unidos.

**Fuentes.** Chow, V. T., Maidment, D. R. y Mays, L. W. (1988). Applied Hydrology. McGraw-Hill. Linsley, R. K., Kohler, M. A. y Paulhus, J. L. H. (1982). Hydrology for Engineers. McGraw-Hill.

<h3 id="hid-indice-w">Índice W</h3>

Infiltración media de una tormenta, sin contar la pérdida inicial.

`hid.indice_w`, versión 1.0

**Ecuación.** W = (P − Q − Ia)/t

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Lluvia | `lluvia` | mm | 0.01 a 5000 |  |
| Lámina de escorrentía directa | `escorrentia` | mm | 0 a 5000 |  |
| Pérdida inicial | `inicial` | mm | 0 a 1000 |  |
| Duración de la lluvia que pasa la infiltración | `duracion` | h | 0.01 a 1000 |  |

**Supone.** La infiltración es pareja mientras llueve.

**Límites.** Solo describe esa tormenta.

**Fuentes.** Chow, V. T., Maidment, D. R. y Mays, L. W. (1988). Applied Hydrology. McGraw-Hill. Horton, R. E. (1933). The role of infiltration in the hydrologic cycle. Trans. AGU, 14, 446-460. [doi:10.1029/TR014i001p00446](https://doi.org/10.1029/TR014i001p00446)

<h3 id="hid-inicial-constante">Pérdida inicial y constante</h3>

Lluvia efectiva cuando la cuenca retiene una lámina inicial y después pierde a ritmo fijo.

`hid.inicial_constante`, versión 1.0

**Ecuación.** Pe = P − Ia − fc·Δt

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Lluvia de cada intervalo | `lluvia` | mm | 0 a 1000 |  |
| Intervalo | `dt` | min | 1 a 1440 |  |
| Pérdida inicial Ia | `inicial` | mm | 0 a 1000 | origen |
| Pérdida constante fc | `constante` | mm/h | 0 a 500 | origen |

**Supone.** La pérdida no recupera su valor entre aguaceros.

**Límites.** Pensado para una sola tormenta.

**Fuentes.** USACE (2000). HEC-HMS Technical Reference Manual.

<h3 id="hid-horton-ajuste">Horton desde un ensayo</h3>

Halla fc, f₀ y k con un ensayo de anillos.

`hid.horton_ajuste`, versión 1.0

**Ecuación.** f = fc + (f₀ − fc)·e^(−k·t)

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| El ensayo trae | `dato` |  | Infiltración en mm/h, Lámina acumulada en mm |  |
| Ensayo | `ensayo` |  | Tiempo (min), Dato |  |

**Supone.** Hay agua en la superficie durante todo el ensayo.

**Límites.** Un ensayo describe un punto, no la cuenca.

**Fuentes.** Horton, R. E. (1940). An approach toward a physical interpretation of infiltration capacity. SSSA Proc., 5, 399-417. [doi:10.2136/sssaj1941.036159950005000C0075x](https://doi.org/10.2136/sssaj1941.036159950005000C0075x)

<h3 id="hid-traslado">Trasladar caudales a otro punto</h3>

Lleva los caudales de una estación a otro punto por área y lluvia.

`hid.traslado`, versión 1.0

**Ecuación.** Q₂ = Q₁·(A₂/A₁)ⁿ·(P₂/P₁)

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Caudales en la estación | `caudales` | m³/s | 0 a 1e+06 |  |
| Área en la estación | `area_estacion` | km² | 0.01 a 1e+07 |  |
| Área en el punto | `area_punto` | km² | 0.01 a 1e+07 |  |
| Lluvia media anual en la estación | `lluvia_estacion` | mm | 0.1 a 20000 |  |
| Lluvia media anual en el punto | `lluvia_punto` | mm | 0.1 a 20000 |  |
| Exponente n | `exponente` |  | 0.3 a 1.2 |  |

**Supone.** Las dos cuencas se parecen en relieve, suelo y cobertura.

**Límites.** No cuenta tomas de riego, embalses ni trasvases entre los dos puntos.

**Fuentes.** WMO (2010). Manual on Stream Gauging. WMO-No. 1044. Geneva. Villón, M. (2002). Hidrología. Instituto Tecnológico de Costa Rica.

<h3 id="hid-holtan">Infiltración de Holtan</h3>

Infiltración según el espacio libre que queda en el suelo.

`hid.holtan`, versión 1.0

**Ecuación.** f = GI·a·Sa^1.4 + fc

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Lluvia de cada intervalo | `lluvias` | mm | 0 a 500 |  |
| Intervalo | `dt` | min | 1 a 1440 |  |
| Índice de crecimiento de la planta, GI | `gi` |  | 0 a 1 |  |
| Factor de vegetación, a | `a` | pulg/h/pulg^1.4 | 0.05 a 1 | origen |
| Espacio libre al empezar | `sa` | mm | 0 a 500 |  |
| Espacio libre con el suelo en capacidad de campo o más seco | `sa_max` | mm | 1 a 500 |  |
| Capacidad final | `fc` | mm/h | 0 a 200 | origen |

**Supone.** El agua del fondo drena a la velocidad final.

**Límites.** El factor a se midió en Estados Unidos.

**Fuentes.** Holtan, H. N. (1961). A concept for infiltration estimates in watershed engineering. USDA-ARS 41-51. Holtan, H. N., Stiltner, G. J., Henson, W. H. y Lopez, N. C. (1975). USDAHL-74 revised model of watershed hydrology. USDA Tech. Bull. 1518.

<h3 id="hid-percolacion">Percolación bajo las raíces y recarga</h3>

Agua que baja por las capas del suelo día a día y llega con retraso al acuífero.

`hid.percolacion`, versión 1.0

**Ecuación.** wₚ = (W − CC)·(1 − e^(−Δt·Ks/(SAT − CC)))

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Capas del suelo, de arriba abajo | `capas` |  | Capacidad de campo (mm), Saturación (mm), Conductividad (mm/h), Agua al empezar (mm) |  |
| Cada día | `dias` |  | Agua que infiltra (mm), ETP (mm) |  |
| Retraso hasta el acuífero | `retraso` | días | 0 a 500 |  |

**Supone.** El agua se mide desde el punto de marchitez. Una capa solo suelta agua si pasa de su capacidad de campo.

**Límites.** No ve el agua que baja por grietas.

**Fuentes.** Neitsch, S. L., Arnold, J. G., Kiniry, J. R. y Williams, J. R. (2011). Soil and Water Assessment Tool: theoretical documentation, version 2009. TR-406, Texas Water Resources Institute.

<h3 id="hid-intercepcion">Intercepción de la lluvia por las plantas</h3>

Lluvia que se queda en hojas y troncos y se evapora sin llegar al suelo.

`hid.intercepcion`, versión 1.0

**Ecuación.** I = c·P′ + c·(Ē/R̄)(P − P′);  P′ = −(R̄S/Ē)·ln(1 − Ē/R̄)

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Lluvia de cada tormenta | `lluvias` | mm | 0 a 500 |  |
| Método | `metodo` |  | Gash (bosque y arbustos), Horton y Merriam (pasto y cultivos) |  |
| Agua que cabe en la copa | `s` | mm | 0.05 a 10 | origen |
| Parte cubierta por plantas | `cobertura` |  | 0.01 a 1 |  |
| Intensidad media de la lluvia | `intensidad` | mm/h | 0.1 a 100 |  |
| Evaporación media durante la lluvia | `evaporacion` | mm/h | 0.001 a 5 |  |
| Agua que cabe en los troncos | `s_tronco` | mm | 0 a 5 |  |
| Parte de la lluvia que va a los troncos | `p_tronco` |  | 0 a 0.5 |  |
| Evaporación durante la lluvia entre lluvia, K | `k` |  | 0 a 0.5 |  |

**Supone.** Las hojas se secan entre una tormenta y la siguiente.

**Límites.** No vale para nieve ni niebla. La capacidad de la copa cambia con la estación.

**Fuentes.** Gash, J. H. C., Lloyd, C. R. y Lachaud, G. (1995). Estimating sparse forest rainfall interception with an analytical model. J. Hydrol., 170, 79-86. [doi:10.1016/0022-1694(95)02697-N](https://doi.org/10.1016/0022-1694(95)02697-N) Merriam, R. A. (1960). A note on the interception loss equation. J. Geophys. Res., 65, 3850-3851.

<h3 id="hid-depresiones">Agua retenida en charcos</h3>

Parte del exceso de lluvia que llena las depresiones antes de escurrir.

`hid.depresiones`, versión 1.0

**Ecuación.** V = Sd·(1 − e^(−Pe/Sd))

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Lluvia menos infiltración de cada intervalo | `exceso` | mm | 0 a 500 |  |
| Intervalo | `dt` | min | 1 a 1440 |  |
| Agua que cabe en los charcos | `sd` | mm | 0.1 a 300 |  |

**Supone.** Los charcos tienen tamaños variados y se llenan a la vez.

**Límites.** No cuenta la infiltración desde los charcos después de la lluvia.

**Fuentes.** Linsley, R. K., Kohler, M. A. y Paulhus, J. L. H. (1949). Applied Hydrology. McGraw-Hill, Nueva York. Chow, V. T., Maidment, D. R. y Mays, L. W. (1988). Applied Hydrology. McGraw-Hill, Nueva York.

<h3 id="hid-modclark">Hidrograma distribuido: ModClark</h3>

Hidrograma de una tormenta con la distancia al punto de salida, el número de curva y la lluvia de cada zona de la cuenca.

`hid.modclark`, versión 1.0

**Ecuación.** tᵢ = Tc·Lᵢ/Lmáx;  R·dO/dt = I − O

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Zonas o celdas | `zonas` |  | Área (km²), Distancia por el agua hasta la salida (km), Número de curva, Factor de lluvia (vacío = 1) |  |
| Lluvia de cada intervalo | `lluvias` | mm | 0 a 500 |  |
| Intervalo | `dt` | min | 1 a 1440 |  |
| Tiempo de concentración | `tc` | h | 0.05 a 500 | origen |
| Coeficiente de almacenamiento R | `R` | h | 0.05 a 500 | origen |
| Pérdida inicial λ | `lambda` |  | 0.01 a 0.4 |  |
| Caudal base | `base` | m³/s | 0 a 100000 |  |

**Supone.** El agua viaja a la misma velocidad en toda la cuenca. Un solo embalse lineal para todas las zonas.

**Límites.** El Tc y R salen de crecidas medidas.

**Fuentes.** Kull, D. W. y Feldman, A. D. (1998). Evolution of Clark's unit graph method to spatially distributed runoff. J. Hydrol. Eng., 3, 9-19. [doi:10.1061/(ASCE)1084-0699(1998)3:1(9)](https://doi.org/10.1061/(ASCE)1084-0699(1998)3:1(9)) Clark, C. O. (1945). Storage and the unit hydrograph. Trans. ASCE, 110, 1419-1446.

<h3 id="hid-muskingum-cunge">Tránsito de Muskingum-Cunge</h3>

Traslada una crecida por un tramo de río con la sección, la pendiente y la rugosidad, sin calibrar K ni X.

`hid.muskingum_cunge`, versión 1.0

**Ecuación.** K = Δx/c;  X = ½(1 − Q/(B·S·c·Δx))

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Hidrograma de entrada | `entrada` | m³/s | 0 a 1e+06 |  |
| Intervalo | `dt` | h | 0.01 a 240 |  |
| Largo del tramo | `largo` | km | 0.01 a 1000 |  |
| Ancho del fondo | `ancho` | m | 0.1 a 5000 |  |
| Talud de las orillas, horizontal por 1 vertical | `talud` |  | 0 a 50 |  |
| Rugosidad de Manning | `n` |  | 0.008 a 0.3 | origen |
| Pendiente del fondo | `pendiente` | m/m | 1e-06 a 0.3 |  |
| Parámetros | `parametros` |  | Constantes, con un caudal de referencia, Variables, en cada paso |  |
| Aporte lateral | `lateral` | m³/s/km | 0 a 1000 |  |

**Supone.** Sección igual en todo el tramo. Sin remansos.

**Límites.** Con pendientes de menos de 0.0002 o crecidas muy bruscas use un modelo de onda completa. El tramo y el intervalo se parten solos para que el cálculo sea estable.

**Fuentes.** Cunge, J. A. (1969). On the subject of a flood propagation computation method (Muskingum method). J. Hydraul. Res., 7, 205-230. [doi:10.1080/00221686909500264](https://doi.org/10.1080/00221686909500264) Ponce, V. M. y Yevjevich, V. (1978). Muskingum-Cunge method with variable parameters. J. Hydraul. Div. ASCE, 104, 1663-1667.

<h3 id="hid-onda">Tránsito por onda cinemática o difusiva</h3>

Traslada una crecida resolviendo la ecuación de la onda en el río.

`hid.onda`, versión 1.0

**Ecuación.** ∂Q/∂t + c·∂Q/∂x = D·∂²Q/∂x²

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Hidrograma de entrada | `entrada` | m³/s | 0 a 1e+06 |  |
| Intervalo | `dt` | h | 0.01 a 240 |  |
| Largo del tramo | `largo` | km | 0.01 a 1000 |  |
| Onda | `modelo` |  | Difusiva (se aplana al bajar), Cinemática (solo se traslada) |  |
| Velocidad de la onda | `coeficientes` |  | Con la sección y Manning, Valores fijos |  |
| Ancho del fondo | `ancho` | m | 0.1 a 5000 |  |
| Talud de las orillas, horizontal por 1 vertical | `talud` |  | 0 a 50 |  |
| Rugosidad de Manning | `n` |  | 0.008 a 0.3 | origen |
| Pendiente del fondo | `pendiente` | m/m | 1e-06 a 0.3 |  |
| Velocidad de la onda | `celeridad` | m/s | 0.01 a 20 |  |
| Difusión | `difusividad` | m²/s | 0 a 1e+06 | opcional |
| Tramos de cálculo | `tramos` |  | 10 a 2000 |  |

**Supone.** Sección igual en todo el tramo. Sin efecto de la marea ni de un embalse aguas abajo.

**Límites.** La onda cinemática vale con número cinemático de más de 20.

**Fuentes.** Lighthill, M. J. y Whitham, G. B. (1955). On kinematic waves I. Flood movement in long rivers. Proc. R. Soc. Lond. A, 229, 281-316. [doi:10.1098/rspa.1955.0088](https://doi.org/10.1098/rspa.1955.0088) Hayami, S. (1951). On the propagation of flood waves. Bull. Disaster Prev. Res. Inst., Kyoto Univ., 1, 1-16. Chow, V. T., Maidment, D. R. y Mays, L. W. (1988). Applied Hydrology. McGraw-Hill, Nueva York.

<h3 id="hid-nieve">Nieve por grados-día o CemaNeige</h3>

Separa la lluvia de la nieve por franjas de altitud, guarda la nieve y la derrite con el calor. El agua que da sirve de entrada a un modelo.

`hid.nieve`, versión 1.0

**Ecuación.** M = F·(T − T₀)⁺

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Cada día | `dias` |  | Precipitación (mm), Temperatura media (°C) |  |
| Altitud de la estación | `z` | m | 0 a 7000 |  |
| Franjas de altitud | `franjas` |  | Altitud media (m), Área (km²) |  |
| Método | `metodo` |  | Grados-día, CemaNeige |  |
| Nieva por debajo de | `t_nieve` | °C | -3 a 5 |  |
| Se derrite por encima de | `t_fusion` | °C | -3 a 5 |  |
| Factor grados-día | `factor` | mm/°C/día | 0.5 a 20 | origen |
| Parte que se vuelve a helar | `recongela` |  | 0 a 0.5 |  |
| Inercia del calor de la nieve, CTG | `ctg` |  | 0 a 1 |  |
| Factor de fusión, Kf | `kf` | mm/°C/día | 0.5 a 20 | origen |
| Cambio de temperatura con la altura | `grad_t` | °C/km | -10 a 2 |  |
| Cambio de precipitación con la altura | `grad_p` | %/100 m | -10 a 30 |  |

**Supone.** La temperatura baja en línea recta con la altura.

**Límites.** El factor cambia con la estación y con la nieve vieja. No cuenta la sublimación, que en los Andes secos es grande.

**Fuentes.** Hock, R. (2003). Temperature index melt modelling in mountain areas. J. Hydrol., 282, 104-115. [doi:10.1016/S0022-1694(03)00257-9](https://doi.org/10.1016/S0022-1694(03)00257-9) Valéry, A., Andréassian, V. y Perrin, C. (2014). 'As simple as possible but not simpler': what is useful in a temperature-based snow-accounting routine? Part 2. J. Hydrol., 517, 1176-1187. [doi:10.1016/j.jhydrol.2014.04.058](https://doi.org/10.1016/j.jhydrol.2014.04.058)

<h3 id="hid-glaciar">Balance de masa de un glaciar</h3>

Lo que gana y pierde un glaciar en cada franja de altitud, el agua que da y cómo cambiaría su área.

`hid.glaciar`, versión 1.0

**Ecuación.** b = C − A;  A = F·ΣT⁺ + Fr(1 − α)G

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Meses o días | `pasos` |  | Días, Precipitación (mm), Temperatura media (°C), Radiación solar (opcional) (W/m²) |  |
| Altitud de la estación | `z` | m | 0 a 7000 |  |
| Franjas de altitud | `franjas` |  | Altitud media (m), Área (km²) |  |
| Fusión | `metodo` |  | Con la temperatura, Con la temperatura y el sol |  |
| Factor de la nieve | `f_nieve` | mm/°C/día | 0 a 20 | origen |
| Factor del hielo | `f_hielo` | mm/°C/día | 0 a 30 | origen |
| Factor de radiación | `f_radiacion` | mm/día por W/m² | 0 a 0.3 | origen |
| Albedo de la nieve | `a_nieve` |  | 0.3 a 0.95 |  |
| Albedo del hielo | `a_hielo` |  | 0.1 a 0.7 |  |
| Nieva por debajo de | `t_nieve` | °C | -3 a 5 |  |
| Variación diaria de la temperatura | `sigma` | °C | 0 a 8 |  |
| Cambio de temperatura con la altura | `grad_t` | °C/km | -10 a 2 |  |
| Cambio de precipitación con la altura | `grad_p` | %/100 m | -10 a 30 |  |
| Coeficiente volumen-área | `c_volumen` |  | 0.01 a 0.1 |  |
| Años hacia adelante | `anios` |  | 1 a 200 |  |

**Supone.** El hielo se derrite cuando ya no queda nieve del paso. El futuro supone que el clima no cambia.

**Límites.** No ve la nieve que trae el viento ni los aludes. En los Andes tropicales la fusión depende más del sol y del albedo: use la opción con radiación si tiene el dato.

**Fuentes.** Hock, R. (2003). Temperature index melt modelling in mountain areas. J. Hydrol., 282, 104-115. [doi:10.1016/S0022-1694(03)00257-9](https://doi.org/10.1016/S0022-1694(03)00257-9) Pellicciotti, F., Brock, B., Strasser, U., Burlando, P., Funk, M. y Corripio, J. (2005). An enhanced temperature-index glacier melt model including the shortwave radiation balance. J. Glaciol., 51, 573-587. [doi:10.3189/172756505781829124](https://doi.org/10.3189/172756505781829124) Calov, R. y Greve, R. (2005). A semi-analytical solution for the positive degree-day model with stochastic temperature variations. J. Glaciol., 51, 173-175. [doi:10.3189/172756505781829601](https://doi.org/10.3189/172756505781829601) Bahr, D. B., Meier, M. F. y Peckham, S. D. (1997). The physical basis of glacier volume-area scaling. J. Geophys. Res., 102, 20355-20362. [doi:10.1029/97JB01696](https://doi.org/10.1029/97JB01696)

<h3 id="hid-nieve-energia">Balance de energía de la nieve o el hielo</h3>

Fusión y sublimación en un punto con la radiación, el viento, la humedad y la temperatura.

`hid.nieve_energia`, versión 1.0

**Ecuación.** Qₘ = (1 − α)S + ε(L↓ − σTₛ⁴) + H + LE + Qₚ + G

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Datos de cada paso | `pasos` |  | Temperatura (°C), Humedad (%), Viento (m/s), Radiación solar (W/m²), Radiación del cielo (opcional) (W/m²), Precipitación (mm) |  |
| Duración del paso | `paso` | h | 0.1 a 24 |  |
| Altitud | `z` | m | 0 a 7000 |  |
| Agua en la nieve al empezar | `swe` | mm | 0 a 100000 |  |
| Albedo | `albedo` |  | 0.1 a 0.95 | origen |
| El albedo baja con los días | `albedo_cambia` |  | No, Sí |  |
| Días en que envejece | `envejece` |  | 0.5 a 50 |  |
| Rugosidad de la superficie | `rugosidad` | mm | 0.01 a 100 | origen |
| Altura de los sensores | `z_medida` | m | 0.5 a 20 |  |
| Parte del cielo con nubes | `nubes` |  | 0 a 1 |  |
| Calor desde el suelo | `flujo_suelo` | W/m² | -20 a 20 |  |
| Agua de la capa que se enfría de noche | `capa` | mm | 0 a 500 |  |

**Supone.** La superficie está a 0 °C o en equilibrio con el aire. Los mismos coeficientes para el calor y la humedad.

**Límites.** Es para un punto con estación, no para toda la cuenca.

**Fuentes.** Oke, T. R. (1987). Boundary Layer Climates, 2.ª ed. Routledge, Londres. Hock, R. (2005). Glacier melt: a review of processes and their modelling. Prog. Phys. Geogr., 29, 362-391. [doi:10.1191/0309133305pp453ra](https://doi.org/10.1191/0309133305pp453ra) Brutsaert, W. (1975). On a derivable formula for long-wave radiation from clear skies. Water Resour. Res., 11, 742-744. [doi:10.1029/WR011i005p00742](https://doi.org/10.1029/WR011i005p00742)

<h3 id="hid-bofedal">Balance de agua de un bofedal o humedal</h3>

Cuánta agua guarda un bofedal y cuánto empareja el caudal que sale.

`hid.bofedal`, versión 1.0

**Ecuación.** dS/dt = entradas − ET − S/k

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Meses o días | `pasos` |  | Días, Lluvia (mm), ETP (mm) |  |
| Área del bofedal | `area` | ha | 0.01 a 100000 |  |
| Área que le aporta | `aporte` | ha | 0 a 1e+06 |  |
| Coeficiente de escorrentía de esa área | `c_aporte` |  | 0 a 1 |  |
| Manantiales que entran | `manantial` | L/s | 0 a 100000 |  |
| Profundidad de la turba | `profundidad` | m | 0.05 a 20 |  |
| Porosidad que drena | `porosidad` |  | 0.01 a 0.9 | origen |
| Constante de vaciado k | `k` | días | 1 a 2000 | origen |
| Kc de la vegetación | `kc` |  | 0.3 a 1.5 |  |
| Llenado al empezar | `inicial` | % | 0 a 100 |  |

**Supone.** El bofedal es un solo embalse que se vacía en proporción a lo que guarda.

**Límites.** Experimental: no hay método aceptado.

**Fuentes.** Maillet, E. (1905). Essais d'hydraulique souterraine et fluviale. Hermann, París. Acreman, M. y Holden, J. (2013). How wetlands affect floods. Wetlands, 33, 773-786. [doi:10.1007/s13157-013-0473-2](https://doi.org/10.1007/s13157-013-0473-2)

<h3 id="hid-qocha">Siembra de agua: qochas y zanjas de infiltración</h3>

Agua que una qocha o una zanja recoge, guarda e infiltra en el año.

`hid.qocha`, versión 1.0

**Ecuación.** ΔV = escorrentía + lluvia − infiltración − evaporación − rebose

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Cada día | `dias` |  | Lluvia (mm), Evaporación (mm) |  |
| Obra | `obra` |  | Qocha o vaso natural, Zanjas de infiltración |  |
| Área que le aporta, con la obra | `aporte` | ha | 0.001 a 100000 |  |
| Número de curva de esa área | `nc` |  | 30 a 100 | origen |
| Velocidad de infiltración | `infiltracion` | mm/día | 0 a 5000 | origen |
| Espejo de agua lleno | `espejo` | ha | 0.001 a 10000 |  |
| Hondura máxima | `hondura` | m | 0.1 a 50 |  |
| Forma del vaso | `forma` |  | 0 a 3 |  |
| Largo total de zanjas | `largo` | m | 1 a 1e+06 |  |
| Ancho del fondo | `ancho` | m | 0.1 a 5 |  |
| Hondura de la zanja | `alto` | m | 0.1 a 3 |  |
| Talud, horizontal por 1 vertical | `talud` |  | 0 a 3 |  |
| Agua que se saca | `uso` | m³/día | 0 a 1e+06 |  |

**Supone.** La infiltración es la misma todo el año.

**Límites.** La velocidad de infiltración baja con los años por el sedimento.

**Fuentes.** USDA-SCS (1985). National Engineering Handbook, sección 4: Hydrology. Washington. Ochoa-Tocachi, B. F., Bardales, J. D., Antiporta, J. y otros (2019). Potential contributions of pre-Inca infiltration infrastructure to Andean water security. Nature Sustainability, 2, 584-593. [doi:10.1038/s41893-019-0307-1](https://doi.org/10.1038/s41893-019-0307-1)

<h3 id="hid-balance-cuenca">Balance hídrico de la cuenca</h3>

Compara lo que llueve con lo que se evapora y lo que sale por el río, mes a mes, y dice cuánto no cierra.

`hid.balance_cuenca`, versión 1.0

**Ecuación.** P = ET + Q + T + ΔS

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Área de la cuenca | `area` | km² | 0.01 a 1e+07 |  |
| Meses | `meses` |  | Días, Precipitación (mm), Evapotranspiración real (mm), Caudal medio (m³/s), Trasvases y usos que salen (m³/s), ETP (opcional) (mm) |  |
| Cambio medido de almacenamiento | `almacenamiento` | mm | -5000 a 5000 | opcional |
| Parámetro w de Fu | `w` |  | 1.05 a 10 |  |

**Supone.** Todo el periodo tiene datos.

**Límites.** La evapotranspiración real casi nunca se mide: suele salir de un modelo. En pocos años el almacenamiento no se puede despreciar.

**Fuentes.** Budyko, M. I. (1974). Climate and Life. Academic Press, Nueva York. Zhang, L., Hickel, K., Dawes, W. R., Chiew, F. H. S., Western, A. W. y Briggs, P. R. (2004). A rational function approach for estimating mean annual evapotranspiration. Water Resour. Res., 40, W02502. [doi:10.1029/2003WR002710](https://doi.org/10.1029/2003WR002710)

<h3 id="hid-caudal-ecologico">Caudal ecológico</h3>

Caudal que debe quedar en el río cada mes, con varios métodos hidrológicos a la vez.

`hid.caudal_ecologico`, versión 1.0

**Ecuación.** Qₑ = p·Q̄ₘ;  Q95;  Tennant;  7Q10

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Fecha del primer dato | `inicio` | AAAAMMDD | 1.50001e+07 a 2.30012e+07 |  |
| Caudal diario | `caudales` | m³/s | 0 a 1e+06 |  |
| Parte del caudal medio en meses húmedos | `parte_avenida` | % | 0 a 100 |  |
| Parte del caudal medio en meses secos | `parte_estiaje` | % | 0 a 100 |  |
| Meses húmedos | `humedos` |  | 1 a 12 | opcional |

**Supone.** El caudal es natural: sin represas ni tomas aguas arriba.

**Límites.** Son métodos hidrológicos: no miran peces, profundidad ni calidad del agua. La norma vigente la define la ANA.

**Fuentes.** Tennant, D. L. (1976). Instream flow regimens for fish, wildlife, recreation and related environmental resources. Fisheries, 1, 6-10. Autoridad Nacional del Agua (2019). Resolución Jefatural 267-2019-ANA. Lima. Smakhtin, V. U. (2001). Low flow hydrology: a review. J. Hydrol., 240, 147-186. [doi:10.1016/S0022-1694(00)00340-1](https://doi.org/10.1016/S0022-1694(00)00340-1)

<h3 id="hid-oferta-demanda">Oferta y demanda de agua, con escenarios</h3>

Reparte el agua de cada mes entre el caudal ecológico y las demandas, y prueba qué pasa si cambian.

`hid.oferta_demanda`, versión 1.0

**Ecuación.** falta = máx(0, demanda − (oferta − Qₑ))

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| De enero a diciembre | `meses` |  | Oferta (por ejemplo Q75) (m³/s), Ecológico (m³/s), Poblacional (m³/s), Agraria (m³/s), Industrial (m³/s), Otra (m³/s) |  |
| Escenarios | `escenarios` |  | Cambio de la oferta (%), Cambio de la demanda poblacional e industrial (%), Cambio del área de riego (%), Ahorro por riego más eficiente (%) | opcional |

**Supone.** El agua que sobra en un mes no se guarda.

**Límites.** Las demandas se atienden en el orden de la tabla.

**Fuentes.** Loucks, D. P. y van Beek, E. (2017). Water Resource Systems Planning and Management. Springer. [doi:10.1007/978-3-319-44234-1](https://doi.org/10.1007/978-3-319-44234-1)

<h3 id="hid-reservorio">Operación de un reservorio: balance, garantía y escenarios</h3>

Simula el reservorio mes a mes con evaporación, infiltración y reglas; da la garantía, la capacidad que haría falta y compara escenarios.

`hid.reservorio`, versión 1.0

**Ecuación.** V₂ = V₁ + E − Qₑ − Ev − I − Q − rebose

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Curva del vaso | `curva` |  | Cota (m), Área (km²), Volumen (hm³) |  |
| Serie mensual | `meses` |  | Días, Entrada (m³/s), Demanda (m³/s), Ecológico (m³/s), Evaporación (mm) |  |
| Capacidad total | `capacidad` | hm³ | 0.0001 a 1e+06 |  |
| Volumen muerto | `muerto` | hm³ | 0 a 1e+06 |  |
| Llenado al empezar | `inicial` | % | 0 a 100 |  |
| Infiltración al mes, del volumen | `infiltracion` | % | 0 a 50 |  |
| Regla | `regla` |  | Entregar todo lo que se pueda, Racionar cuando baja el nivel |  |
| Racionar por debajo de | `nivel_regla` | % del volumen útil | 1 a 100 |  |
| Entrega con el reservorio vacío | `entrega_minima` | % | 0 a 100 |  |
| Garantía que se busca | `garantia` | % de los meses | 50 a 100 |  |
| Escenarios | `escenarios` |  | Cambio de la entrada (%), Cambio de la demanda (%), Cambio de la capacidad (%) | opcional |

**Supone.** Las reglas se aplican igual en todos los años.

**Límites.** La garantía vale para la serie dada, no para el futuro.

**Fuentes.** Vogel, R. M. y Stedinger, J. R. (1987). Generalized storage-reliability-yield relationships. J. Hydrol., 89, 303-327. Hashimoto, T., Stedinger, J. R. y Loucks, D. P. (1982). Reliability, resiliency and vulnerability criteria for water resource system performance evaluation. Water Resour. Res., 18, 14-20. [doi:10.1029/WR018i001p00014](https://doi.org/10.1029/WR018i001p00014) McMahon, T. A. y Adeloye, A. J. (2005). Water Resources Yield. Water Resources Publications, Littleton.

<h3 id="hid-gasto-solido">Curva de gasto sólido y sedimento del año</h3>

Relación entre el caudal y el sedimento en suspensión, con la corrección que casi siempre se olvida, y las toneladas de un año.

`hid.gasto_solido`, versión 1.0

**Ecuación.** Qₛ = F·a·Qᵇ

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Aforos | `aforos` |  | Caudal (m³/s), Sedimento |  |
| El sedimento está en | `dato` |  | mg/L, t/día |  |
| Corrección al volver de logaritmos | `correccion` |  | Duan (no supone una distribución), Ferguson (errores normales), Ninguna |  |
| Caudal diario (opcional) | `caudales` | m³/s | 0 a 1e+06 | opcional |
| Área de la cuenca (opcional) | `area` | km² | 0.01 a 1e+07 | opcional |

**Supone.** La relación no cambia con los años.

**Límites.** Solo cuenta el sedimento en suspensión. Las crecidas suelen traer más sedimento al subir que al bajar.

**Fuentes.** Ferguson, R. I. (1986). River loads underestimated by rating curves. Water Resour. Res., 22, 74-76. [doi:10.1029/WR022i001p00074](https://doi.org/10.1029/WR022i001p00074) Duan, N. (1983). Smearing estimate: a nonparametric retransformation method. J. Am. Stat. Assoc., 78, 605-610. [doi:10.1080/01621459.1983.10478017](https://doi.org/10.1080/01621459.1983.10478017)

<h3 id="hid-arrastre">Arrastre de fondo</h3>

Arena y grava que el río mueve por el fondo con cada caudal, con tres fórmulas.

`hid.arrastre`, versión 1.0

**Ecuación.** Φ = 8(μθ − 0.047)^1.5

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Caudales | `caudales` | m³/s | 0 a 1e+06 |  |
| Ancho del cauce | `ancho` | m | 0.1 a 5000 |  |
| Pendiente | `pendiente` | m/m | 1e-06 a 0.3 |  |
| Rugosidad de Manning | `n` |  | 0.008 a 0.3 | origen |
| D50 del fondo | `d50` | mm | 0.05 a 1000 | origen |
| D90 del fondo | `d90` | mm | 0.05 a 2000 | origen |
| Densidad del sedimento | `densidad` | kg/m³ | 1500 a 5000 |  |

**Supone.** Cauce rectangular y ancho. El río tiene todo el sedimento que puede mover.

**Límites.** Con acorazamiento el arrastre real es menor.

**Fuentes.** Meyer-Peter, E. y Müller, R. (1948). Formulas for bed-load transport. Proc. 2nd Meeting IAHR, Estocolmo, 39-64. Wong, M. y Parker, G. (2006). Reanalysis and correction of bed-load relation of Meyer-Peter and Müller using their own database. J. Hydraul. Eng., 132, 1159-1168. [doi:10.1061/(ASCE)0733-9429(2006)132:11(1159)](https://doi.org/10.1061/(ASCE)0733-9429(2006)132:11(1159)) van Rijn, L. C. (1984). Sediment transport, part I: bed load transport. J. Hydraul. Eng., 110, 1431-1456. [doi:10.1061/(ASCE)0733-9429(1984)110:10(1431)](https://doi.org/10.1061/(ASCE)0733-9429(1984)110:10(1431))

<h3 id="hid-colmatacion">Colmatación de un reservorio</h3>

Cómo pierde capacidad un reservorio con los años por el sedimento que atrapa.

`hid.colmatacion`, versión 1.0

**Ecuación.** V(T) = V₀ − ΣG·TE/W(T)

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Capacidad inicial | `capacidad` | hm³ | 0.0001 a 1e+06 |  |
| Agua que entra al año | `entrada` | hm³/año | 0.001 a 1e+07 |  |
| Sedimento en suspensión que entra | `sedimento` | t/año | 0 a 1e+10 | origen |
| Arrastre de fondo, además | `fondo` | % del suspendido | 0 a 300 |  |
| Cambio anual del sedimento | `crece` | % | -20 a 20 |  |
| Arcilla | `arcilla` | % | 0 a 100 |  |
| Limo | `limo` | % | 0 a 100 |  |
| Cómo se opera | `operacion` |  | Casi siempre lleno, Baja a medias, Casi siempre vacío, Sedimento de lecho de río |  |
| Curva de Brune | `curva` |  | Media, Sedimento grueso, Sedimento fino |  |
| Años | `anios` |  | 1 a 500 |  |
| Pérdida límite | `limite` | % | 1 a 99 |  |

**Supone.** El sedimento entra parejo cada año.

**Límites.** No dice dónde se deposita. No vale para reservorios con purga de fondo.

**Fuentes.** Brune, G. M. (1953). Trap efficiency of reservoirs. Trans. AGU, 34, 407-418. [doi:10.1029/TR034i003p00407](https://doi.org/10.1029/TR034i003p00407) Gill, M. A. (1979). Sedimentation and useful life of reservoirs. J. Hydrol., 44, 89-95. Strand, R. I. y Pemberton, E. L. (1982). Reservoir sedimentation. U. S. Bureau of Reclamation, Denver. Miller, C. R. (1953). Determination of the unit weight of sediment for use in sediment volume computations. U. S. Bureau of Reclamation, Denver.

## Agua subterránea

<h3 id="sub-darcy">Ley de Darcy</h3>

Caudal y velocidad del agua a través de una sección de acuífero.

`sub.darcy`, versión 1.0

**Ecuación.** Q = K·i·A

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Conductividad hidráulica | `K` | m/día | 1e-09 a 100000 | origen |
| Gradiente hidráulico | `i` |  | 0 a 5 |  |
| Sección | `area` | m² | 0.001 a 1e+09 |  |
| Porosidad eficaz | `porosidad` |  | 0.001 a 0.7 |  |

**Supone.** Flujo laminar en medio poroso saturado.

**Límites.** No vale en karst ni en fracturas grandes.

**Fuentes.** Chow, V. T., Maidment, D. R. y Mays, L. W. (1988). Applied Hydrology. McGraw-Hill. Darcy, H. (1856). Les fontaines publiques de la ville de Dijon. Dalmont, París.

<h3 id="sub-thiem">Pozo en régimen permanente: Thiem y Dupuit</h3>

Conductividad y transmisividad desde el descenso estable en dos pozos de observación.

`sub.thiem`, versión 1.0

**Ecuación.** Confinado: T = Q·ln(r₂/r₁)/[2π(s₁ − s₂)];  libre: K = Q·ln(r₂/r₁)/[π(h₂² − h₁²)]

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Acuífero | `acuifero` |  | Confinado, Libre |  |
| Caudal de bombeo | `caudal` | L/s | 0.001 a 10000 |  |
| Espesor saturado | `espesor` | m | 0.1 a 2000 |  |
| Distancia al pozo cercano | `r1` | m | 0.01 a 100000 |  |
| Descenso en el cercano | `s1` | m | 0 a 1000 |  |
| Distancia al pozo lejano | `r2` | m | 0.01 a 100000 |  |
| Descenso en el lejano | `s2` | m | 0 a 1000 |  |

**Supone.** Acuífero homogéneo, horizontal y sin recarga. El descenso ya no cambia.

**Límites.** El régimen permanente tarda días en alcanzarse.

**Fuentes.** Thiem, G. (1906). Hydrologische Methoden. Gebhardt, Leipzig. Kruseman, G. P. y de Ridder, N. A. (1994). Analysis and Evaluation of Pumping Test Data. ILRI Publ. 47, 2.ª ed. Chow, V. T., Maidment, D. R. y Mays, L. W. (1988). Applied Hydrology. McGraw-Hill.

<h3 id="sub-theis">Descenso de Theis</h3>

Descenso que causa un pozo a una distancia y un tiempo dados.

`sub.theis`, versión 1.0

**Ecuación.** s = Q/(4πT)·W(u);  u = r²S/(4Tt)

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Caudal de bombeo | `caudal` | L/s | 0.001 a 10000 |  |
| Transmisividad | `T` | m²/día | 0.001 a 1e+06 | origen |
| Coeficiente de almacenamiento | `S` |  | 1e-08 a 0.5 | origen |
| Distancia al pozo | `r` | m | 0.01 a 100000 |  |
| Tiempo de bombeo | `tiempo` | h | 0.0001 a 1e+06 |  |

**Supone.** Acuífero confinado, homogéneo y sin límites. Caudal constante.

**Límites.** En acuífero libre solo vale si el descenso es pequeño frente al espesor.

**Fuentes.** Theis, C. V. (1935). The relation between the lowering of the piezometric surface and the rate and duration of discharge of a well using ground-water storage. Trans. Am. Geophys. Union, 16, 519-524. [doi:10.1029/TR016i002p00519](https://doi.org/10.1029/TR016i002p00519) Kruseman, G. P. y de Ridder, N. A. (1994). Analysis and Evaluation of Pumping Test Data. ILRI Publ. 47, 2.ª ed.

<h3 id="sub-bombeo">Ensayo de bombeo: Theis y Cooper-Jacob</h3>

Transmisividad y almacenamiento desde las lecturas de un pozo de observación.

`sub.bombeo`, versión 1.0

**Ecuación.** Cooper-Jacob: T = 2.303Q/(4πΔs);  S = 2.246·T·t₀/r²

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Método | `metodo` |  | Theis, por mínimos cuadrados, Cooper y Jacob, por la recta |  |
| Caudal de bombeo | `caudal` | L/s | 0.001 a 10000 |  |
| Distancia al pozo de observación | `r` | m | 0.01 a 100000 |  |
| Lecturas | `lecturas` |  | Tiempo (min), Descenso (m) |  |
| Usar lecturas desde | `desde` | min | 0 a 1e+06 |  |
| Usar lecturas hasta | `hasta` | min | 0.01 a 1e+07 | opcional |

**Supone.** Acuífero confinado, homogéneo y sin límites. Caudal constante.

**Límites.** Cooper y Jacob pide u menor que 0.05. En el propio pozo de bombeo el almacenamiento no es fiable.

**Fuentes.** Theis, C. V. (1935). The relation between the lowering of the piezometric surface and the rate and duration of discharge of a well using ground-water storage. Trans. Am. Geophys. Union, 16, 519-524. [doi:10.1029/TR016i002p00519](https://doi.org/10.1029/TR016i002p00519) Cooper, H. H. y Jacob, C. E. (1946). A generalized graphical method for evaluating formation constants and summarizing well-field history. Trans. Am. Geophys. Union, 27, 526-534. [doi:10.1029/TR027i004p00526](https://doi.org/10.1029/TR027i004p00526) Kruseman, G. P. y de Ridder, N. A. (1994). Analysis and Evaluation of Pumping Test Data. ILRI Publ. 47, 2.ª ed.

<h3 id="sub-recuperacion">Ensayo de recuperación</h3>

Transmisividad desde la subida del nivel al parar la bomba.

`sub.recuperacion`, versión 1.0

**Ecuación.** s′ = 2.303Q/(4πT)·log(t/t′)

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Caudal de bombeo | `caudal` | L/s | 0.001 a 10000 |  |
| Tiempo que se bombeó | `bombeo` | min | 0.1 a 1e+07 |  |
| Tiempo desde la parada y descenso residual | `lecturas` |  | Tiempo (min), Descenso (m) |  |

**Supone.** Mismos supuestos que Theis.

**Límites.** No da el coeficiente de almacenamiento.

**Fuentes.** Theis, C. V. (1935). The relation between the lowering of the piezometric surface and the rate and duration of discharge of a well using ground-water storage. Trans. Am. Geophys. Union, 16, 519-524. [doi:10.1029/TR016i002p00519](https://doi.org/10.1029/TR016i002p00519) Kruseman, G. P. y de Ridder, N. A. (1994). Analysis and Evaluation of Pumping Test Data. ILRI Publ. 47, 2.ª ed.

<h3 id="sub-recarga">Recarga por fluctuación del nivel</h3>

Recarga de un acuífero libre desde las subidas del nivel en un piezómetro.

`sub.recarga`, versión 1.0

**Ecuación.** R = Sy·ΣΔh

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Subidas del nivel | `subidas` | m | 0 a 200 |  |
| Rendimiento específico Sy | `sy` |  | 0.001 a 0.4 | origen |

**Supone.** La subida se debe solo a la recarga.

**Límites.** No vale con bombeo cercano ni en acuífero confinado. Sy manda en el resultado y casi nunca se mide.

**Fuentes.** Healy, R. W. y Cook, P. G. (2002). Using groundwater levels to estimate recharge. Hydrogeol. J., 10, 91-109. [doi:10.1007/s10040-001-0178-0](https://doi.org/10.1007/s10040-001-0178-0)

<h3 id="sub-recarga-balance">Recarga por balance del suelo o por cloruros</h3>

Agua que pasa de las raíces al acuífero, con lluvia diaria o con el cloruro del agua.

`sub.recarga_balance`, versión 1.0

**Ecuación.** R = P + I − Q − ET − ΔW;  R = P·Clₚ/Cl\_s

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Método | `metodo` |  | Balance diario del suelo, Balance de cloruros |  |
| Cada día | `dias` |  | Lluvia (mm), ETo (mm), Riego (mm) |  |
| Número de curva | `nc` |  | 30 a 100 | origen |
| Agua que guardan las raíces | `capacidad` | mm | 5 a 1000 |  |
| Parte fácil de tomar | `p` |  | 0.1 a 0.9 |  |
| Kc de la cubierta | `kc` |  | 0.1 a 1.5 |  |
| Llenado al empezar | `inicial` | % | 0 a 100 |  |
| Lluvia anual | `lluvia` | mm/año | 1 a 12000 |  |
| Cloruro de la lluvia | `cl_lluvia` | mg/L | 0.01 a 100 | origen |
| Cloruro del agua subterránea | `cl_agua` | mg/L | 0.01 a 10000 | origen |
| Escorrentía directa | `escorrentia` | mm/año | 0 a 12000 |  |
| Cloruro de la escorrentía | `cl_rio` | mg/L | 0 a 10000 |  |

**Supone.** Lo que pasa de las raíces llega al acuífero.

**Límites.** El balance del suelo da un valor posible, no medido: compárelo con la fluctuación del nivel.

**Fuentes.** Scanlon, B. R., Healy, R. W. y Cook, P. G. (2002). Choosing appropriate techniques for quantifying groundwater recharge. Hydrogeol. J., 10, 18-39. [doi:10.1007/s10040-001-0176-2](https://doi.org/10.1007/s10040-001-0176-2) Eriksson, E. y Khunakasem, V. (1969). Chloride concentration in groundwater, recharge rate and rate of deposition of chloride in the Israel Coastal Plain. J. Hydrol., 7, 178-197.

<h3 id="sub-rio">Acuífero y río: balance e intercambio</h3>

Nivel de un acuífero unido a un río con recarga y bombeo, o cuánta agua le quita un pozo al río.

`sub.rio`, versión 1.0

**Ecuación.** Q = K·L·W/M·(h\_río − h);  q/Q = erfc(√(x²S/4Tt))

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Qué calcular | `calculo` |  | Balance del acuífero mes a mes, Agua que un pozo le quita al río |  |
| Coeficiente de almacenamiento | `almacenamiento` |  | 1e-06 a 0.5 | origen |
| Meses | `meses` |  | Días, Recarga (mm), Bombeo (L/s), Entrada lateral (L/s), Nivel del río (m) |  |
| Área del acuífero | `area` | km² | 0.001 a 1e+06 |  |
| Nivel del acuífero al empezar | `nivel` | m | -500 a 7000 |  |
| Nivel del río si falta en la tabla | `nivel_rio` | m | -500 a 7000 |  |
| Fondo del lecho del río | `fondo_lecho` | m | -500 a 7000 |  |
| Conductividad del lecho | `k_lecho` | m/día | 0 a 10000 | origen |
| Largo del río sobre el acuífero | `largo_rio` | km | 0.001 a 10000 |  |
| Ancho del río | `ancho_rio` | m | 0.1 a 10000 |  |
| Espesor del lecho | `espesor_lecho` | m | 0.01 a 100 |  |
| Transmisividad | `transmisividad` | m²/día | 0.01 a 1e+06 | origen |
| Distancia del pozo al río | `distancia` | m | 0.1 a 1e+06 |  |
| Caudal del pozo | `bombeo` | L/s | 0.001 a 100000 |  |
| Días de bombeo | `tiempo` | días | 0.01 a 1e+06 |  |
| Conductancia del lecho por metro de río λ | `lecho_conductancia` | m/día | 1e-06 a 1e+06 | opcional |

**Supone.** El acuífero tiene un solo nivel en el balance. Para el pozo: acuífero extenso, parejo y río recto.

**Límites.** No reemplaza a un modelo por celdas cuando hay varios pozos o capas.

**Fuentes.** Glover, R. E. y Balmer, G. G. (1954). River depletion resulting from pumping a well near a river. Trans. AGU, 35, 468-470. [doi:10.1029/TR035i003p00468](https://doi.org/10.1029/TR035i003p00468) Hunt, B. (1999). Unsteady stream depletion from ground water pumping. Ground Water, 37, 98-102. [doi:10.1111/j.1745-6584.1999.tb00962.x](https://doi.org/10.1111/j.1745-6584.1999.tb00962.x)

## Modelación

<h3 id="mod-gr4j">GR4J: simular</h3>

Caudal diario desde la lluvia y la ETP, con cuatro parámetros.

`mod.gr4j`, versión 1.0

**Ecuación.** Qr = R{1 − [1 + (R/X₃)⁴]^(−1/4)};  F = X₂(R/X₃)^3.5

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Series diarias | `series` |  | Lluvia (mm), ETP (mm), Observado (m³/s) |  |
| Área de la cuenca | `area` | km² | 0.01 a 200000 |  |
| X1, almacén de producción | `X1` | mm | 1 a 9000 | origen |
| X2, intercambio de agua | `X2` | mm/día | -30 a 30 | origen |
| X3, almacén de tránsito | `X3` | mm | 0.5 a 3000 | origen |
| X4, tiempo del hidrograma unitario | `X4` | días | 0.5 a 30 | origen |
| Nieve | `nieve` |  | No contar la nieve, CemaNeige, Grados-día |  |
| Temperatura media de cada día | `temperatura` | °C | lista |  |
| Altitud de esa temperatura | `z` | m | -100 a 7000 |  |
| Franjas de altitud | `franjas` |  | Altitud media (m), Área (km²) |  |
| Cambio de temperatura con la altura | `grad_t` | °C/km | -10 a 2 |  |
| Cambio de precipitación con la altura | `grad_p` | %/100 m | -10 a 30 |  |
| Factor grados-día | `factor` | mm/°C/día | 0.1 a 20 | origen |
| Nieva por debajo de | `t_nieve` | °C | -3 a 5 |  |
| Inercia del calor de la nieve, CTG | `ctg` |  | 0 a 1 |  |
| Factor de fusión, Kf | `kf` | mm/°C/día | 0.1 a 20 | origen |
| Días de calentamiento | `calentamiento` | días | 0 a 3650 |  |

**Supone.** La cuenca es un solo elemento.

**Límites.** Paso diario. Pide lluvia y ETP sin huecos. Sin la opción de nieve no lo use en cuencas con deshielo.

**Fuentes.** Perrin, C., Michel, C. y Andréassian, V. (2003). Improvement of a parsimonious model for streamflow simulation. J. Hydrol., 279, 275-289. [doi:10.1016/S0022-1694(03)00225-7](https://doi.org/10.1016/S0022-1694(03)00225-7) Valéry, A., Andréassian, V. y Perrin, C. (2014). 'As simple as possible but not simpler': what is useful in a temperature-based snow-accounting routine? Part 2. J. Hydrol., 517, 1176-1187. [doi:10.1016/j.jhydrol.2014.04.058](https://doi.org/10.1016/j.jhydrol.2014.04.058)

<h3 id="mod-gr4j-calibrar">GR4J: calibrar y comprobar</h3>

Busca los 4 parámetros con una parte de la serie y los comprueba con la otra.

`mod.gr4j_calibrar`, versión 1.0

**Ecuación.** máx KGE = 1 − √[(r − 1)² + (α − 1)² + (β − 1)²]

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Series diarias | `series` |  | Lluvia (mm), ETP (mm), Observado (m³/s) |  |
| Área de la cuenca | `area` | km² | 0.01 a 200000 |  |
| Que se parezca en | `objetivo` |  | Todo el caudal (KGE), Las crecidas (NSE), El estiaje (NSE de logaritmos), Un punto medio (KGE de raíces) |  |
| Búsqueda | `algoritmo` |  | Evolución diferencial, SCE-UA, Algoritmo genético, Enjambre de partículas |  |
| Parte de la serie para calibrar | `parte` | % | 20 a 100 |  |
| Calibrar desde el día | `cal_ini` |  | 0 a 200000 |  |
| Calibrar hasta el día | `cal_fin` |  | 0 a 200000 |  |
| Simulaciones de la búsqueda | `evaluaciones` |  | 200 a 200000 |  |
| Nieve | `nieve` |  | No contar la nieve, CemaNeige, Grados-día |  |
| Temperatura media de cada día | `temperatura` | °C | lista |  |
| Altitud de esa temperatura | `z` | m | -100 a 7000 |  |
| Franjas de altitud | `franjas` |  | Altitud media (m), Área (km²) |  |
| Cambio de temperatura con la altura | `grad_t` | °C/km | -10 a 2 |  |
| Cambio de precipitación con la altura | `grad_p` | %/100 m | -10 a 30 |  |
| Días de calentamiento | `calentamiento` | días | 0 a 3650 |  |

**Supone.** La cuenca es un solo elemento.

**Límites.** Paso diario. Pide lluvia y ETP sin huecos. Sin la opción de nieve no lo use en cuencas con deshielo.

**Fuentes.** Perrin, C., Michel, C. y Andréassian, V. (2003). Improvement of a parsimonious model for streamflow simulation. J. Hydrol., 279, 275-289. [doi:10.1016/S0022-1694(03)00225-7](https://doi.org/10.1016/S0022-1694(03)00225-7) Valéry, A., Andréassian, V. y Perrin, C. (2014). 'As simple as possible but not simpler': what is useful in a temperature-based snow-accounting routine? Part 2. J. Hydrol., 517, 1176-1187. [doi:10.1016/j.jhydrol.2014.04.058](https://doi.org/10.1016/j.jhydrol.2014.04.058) Gupta, H. V., Kling, H., Yilmaz, K. K. y Martinez, G. F. (2009). Decomposition of the mean squared error and NSE performance criteria. J. Hydrol., 377, 80-91. [doi:10.1016/j.jhydrol.2009.08.003](https://doi.org/10.1016/j.jhydrol.2009.08.003) Klemeš, V. (1986). Operational testing of hydrological simulation models. Hydrol. Sci. J., 31, 13-24. [doi:10.1080/02626668609491024](https://doi.org/10.1080/02626668609491024) Storn, R. y Price, K. (1997). Differential evolution: a simple and efficient heuristic for global optimization over continuous spaces. J. Glob. Optim., 11, 341-359. [doi:10.1023/A:1008202821328](https://doi.org/10.1023/A:1008202821328) Duan, Q., Sorooshian, S. y Gupta, V. (1992). Effective and efficient global optimization for conceptual rainfall-runoff models. Water Resour. Res., 28, 1015-1031. [doi:10.1029/91WR02985](https://doi.org/10.1029/91WR02985) Deb, K. y Agrawal, R. B. (1995). Simulated binary crossover for continuous search space. Complex Systems, 9, 115-148. Clerc, M. y Kennedy, J. (2002). The particle swarm: explosion, stability, and convergence in a multidimensional complex space. IEEE Trans. Evol. Comput., 6, 58-73. [doi:10.1109/4235.985692](https://doi.org/10.1109/4235.985692)

<h3 id="mod-gr5j">GR5J: simular</h3>

GR4J con un umbral en el intercambio de agua: mejora el estiaje.

`mod.gr5j`, versión 1.0

**Ecuación.** F = X₂(R/X₃ − X₅)

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Series diarias | `series` |  | Lluvia (mm), ETP (mm), Observado (m³/s) |  |
| Área de la cuenca | `area` | km² | 0.01 a 200000 |  |
| X1, almacén de producción | `X1` | mm | 1 a 9000 | origen |
| X2, intercambio de agua | `X2` | mm/día | -30 a 30 | origen |
| X3, almacén de tránsito | `X3` | mm | 0.5 a 3000 | origen |
| X4, tiempo del hidrograma unitario | `X4` | días | 0.5 a 30 | origen |
| X5, umbral del intercambio | `X5` |  | -22 a 6 | origen |
| Nieve | `nieve` |  | No contar la nieve, CemaNeige, Grados-día |  |
| Temperatura media de cada día | `temperatura` | °C | lista |  |
| Altitud de esa temperatura | `z` | m | -100 a 7000 |  |
| Franjas de altitud | `franjas` |  | Altitud media (m), Área (km²) |  |
| Cambio de temperatura con la altura | `grad_t` | °C/km | -10 a 2 |  |
| Cambio de precipitación con la altura | `grad_p` | %/100 m | -10 a 30 |  |
| Factor grados-día | `factor` | mm/°C/día | 0.1 a 20 | origen |
| Nieva por debajo de | `t_nieve` | °C | -3 a 5 |  |
| Inercia del calor de la nieve, CTG | `ctg` |  | 0 a 1 |  |
| Factor de fusión, Kf | `kf` | mm/°C/día | 0.1 a 20 | origen |
| Días de calentamiento | `calentamiento` | días | 0 a 3650 |  |

**Supone.** La cuenca es un solo elemento.

**Límites.** Paso diario. Pide lluvia y ETP sin huecos. Sin la opción de nieve no lo use en cuencas con deshielo.

**Fuentes.** Le Moine, N. (2008). Le bassin versant de surface vu par le souterrain. Tesis, Université Pierre et Marie Curie, París. Perrin, C., Michel, C. y Andréassian, V. (2003). Improvement of a parsimonious model for streamflow simulation. J. Hydrol., 279, 275-289. [doi:10.1016/S0022-1694(03)00225-7](https://doi.org/10.1016/S0022-1694(03)00225-7) Valéry, A., Andréassian, V. y Perrin, C. (2014). 'As simple as possible but not simpler': what is useful in a temperature-based snow-accounting routine? Part 2. J. Hydrol., 517, 1176-1187. [doi:10.1016/j.jhydrol.2014.04.058](https://doi.org/10.1016/j.jhydrol.2014.04.058)

<h3 id="mod-gr5j-calibrar">GR5J: calibrar y comprobar</h3>

Busca los 5 parámetros con una parte de la serie y los comprueba con la otra.

`mod.gr5j_calibrar`, versión 1.0

**Ecuación.** máx KGE = 1 − √[(r − 1)² + (α − 1)² + (β − 1)²]

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Series diarias | `series` |  | Lluvia (mm), ETP (mm), Observado (m³/s) |  |
| Área de la cuenca | `area` | km² | 0.01 a 200000 |  |
| Que se parezca en | `objetivo` |  | Todo el caudal (KGE), Las crecidas (NSE), El estiaje (NSE de logaritmos), Un punto medio (KGE de raíces) |  |
| Búsqueda | `algoritmo` |  | Evolución diferencial, SCE-UA, Algoritmo genético, Enjambre de partículas |  |
| Parte de la serie para calibrar | `parte` | % | 20 a 100 |  |
| Calibrar desde el día | `cal_ini` |  | 0 a 200000 |  |
| Calibrar hasta el día | `cal_fin` |  | 0 a 200000 |  |
| Simulaciones de la búsqueda | `evaluaciones` |  | 200 a 200000 |  |
| Nieve | `nieve` |  | No contar la nieve, CemaNeige, Grados-día |  |
| Temperatura media de cada día | `temperatura` | °C | lista |  |
| Altitud de esa temperatura | `z` | m | -100 a 7000 |  |
| Franjas de altitud | `franjas` |  | Altitud media (m), Área (km²) |  |
| Cambio de temperatura con la altura | `grad_t` | °C/km | -10 a 2 |  |
| Cambio de precipitación con la altura | `grad_p` | %/100 m | -10 a 30 |  |
| Días de calentamiento | `calentamiento` | días | 0 a 3650 |  |

**Supone.** La cuenca es un solo elemento.

**Límites.** Paso diario. Pide lluvia y ETP sin huecos. Sin la opción de nieve no lo use en cuencas con deshielo.

**Fuentes.** Le Moine, N. (2008). Le bassin versant de surface vu par le souterrain. Tesis, Université Pierre et Marie Curie, París. Perrin, C., Michel, C. y Andréassian, V. (2003). Improvement of a parsimonious model for streamflow simulation. J. Hydrol., 279, 275-289. [doi:10.1016/S0022-1694(03)00225-7](https://doi.org/10.1016/S0022-1694(03)00225-7) Valéry, A., Andréassian, V. y Perrin, C. (2014). 'As simple as possible but not simpler': what is useful in a temperature-based snow-accounting routine? Part 2. J. Hydrol., 517, 1176-1187. [doi:10.1016/j.jhydrol.2014.04.058](https://doi.org/10.1016/j.jhydrol.2014.04.058) Gupta, H. V., Kling, H., Yilmaz, K. K. y Martinez, G. F. (2009). Decomposition of the mean squared error and NSE performance criteria. J. Hydrol., 377, 80-91. [doi:10.1016/j.jhydrol.2009.08.003](https://doi.org/10.1016/j.jhydrol.2009.08.003) Klemeš, V. (1986). Operational testing of hydrological simulation models. Hydrol. Sci. J., 31, 13-24. [doi:10.1080/02626668609491024](https://doi.org/10.1080/02626668609491024) Storn, R. y Price, K. (1997). Differential evolution: a simple and efficient heuristic for global optimization over continuous spaces. J. Glob. Optim., 11, 341-359. [doi:10.1023/A:1008202821328](https://doi.org/10.1023/A:1008202821328) Duan, Q., Sorooshian, S. y Gupta, V. (1992). Effective and efficient global optimization for conceptual rainfall-runoff models. Water Resour. Res., 28, 1015-1031. [doi:10.1029/91WR02985](https://doi.org/10.1029/91WR02985) Deb, K. y Agrawal, R. B. (1995). Simulated binary crossover for continuous search space. Complex Systems, 9, 115-148. Clerc, M. y Kennedy, J. (2002). The particle swarm: explosion, stability, and convergence in a multidimensional complex space. IEEE Trans. Evol. Comput., 6, 58-73. [doi:10.1109/4235.985692](https://doi.org/10.1109/4235.985692)

<h3 id="mod-gr6j">GR6J: simular</h3>

GR5J con un almacén más para el agua que sale despacio: el mejor de la familia en caudales bajos.

`mod.gr6j`, versión 1.0

**Ecuación.** Qₑ = X₆·ln(1 + e^(W/X₆))

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Series diarias | `series` |  | Lluvia (mm), ETP (mm), Observado (m³/s) |  |
| Área de la cuenca | `area` | km² | 0.01 a 200000 |  |
| X1, almacén de producción | `X1` | mm | 1 a 9000 | origen |
| X2, intercambio de agua | `X2` | mm/día | -30 a 30 | origen |
| X3, almacén de tránsito | `X3` | mm | 0.5 a 3000 | origen |
| X4, tiempo del hidrograma unitario | `X4` | días | 0.5 a 30 | origen |
| X5, umbral del intercambio | `X5` |  | -22 a 6 | origen |
| X6, almacén exponencial | `X6` | mm | 0.05 a 180 | origen |
| Nieve | `nieve` |  | No contar la nieve, CemaNeige, Grados-día |  |
| Temperatura media de cada día | `temperatura` | °C | lista |  |
| Altitud de esa temperatura | `z` | m | -100 a 7000 |  |
| Franjas de altitud | `franjas` |  | Altitud media (m), Área (km²) |  |
| Cambio de temperatura con la altura | `grad_t` | °C/km | -10 a 2 |  |
| Cambio de precipitación con la altura | `grad_p` | %/100 m | -10 a 30 |  |
| Factor grados-día | `factor` | mm/°C/día | 0.1 a 20 | origen |
| Nieva por debajo de | `t_nieve` | °C | -3 a 5 |  |
| Inercia del calor de la nieve, CTG | `ctg` |  | 0 a 1 |  |
| Factor de fusión, Kf | `kf` | mm/°C/día | 0.1 a 20 | origen |
| Días de calentamiento | `calentamiento` | días | 0 a 3650 |  |

**Supone.** La cuenca es un solo elemento.

**Límites.** Paso diario. Pide lluvia y ETP sin huecos. Sin la opción de nieve no lo use en cuencas con deshielo.

**Fuentes.** Pushpalatha, R., Perrin, C., Le Moine, N., Mathevet, T. y Andréassian, V. (2011). A downward structural sensitivity analysis of hydrological models to improve low-flow simulation. J. Hydrol., 411, 66-76. [doi:10.1016/j.jhydrol.2011.09.034](https://doi.org/10.1016/j.jhydrol.2011.09.034) Valéry, A., Andréassian, V. y Perrin, C. (2014). 'As simple as possible but not simpler': what is useful in a temperature-based snow-accounting routine? Part 2. J. Hydrol., 517, 1176-1187. [doi:10.1016/j.jhydrol.2014.04.058](https://doi.org/10.1016/j.jhydrol.2014.04.058)

<h3 id="mod-gr6j-calibrar">GR6J: calibrar y comprobar</h3>

Busca los 6 parámetros con una parte de la serie y los comprueba con la otra.

`mod.gr6j_calibrar`, versión 1.0

**Ecuación.** máx KGE = 1 − √[(r − 1)² + (α − 1)² + (β − 1)²]

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Series diarias | `series` |  | Lluvia (mm), ETP (mm), Observado (m³/s) |  |
| Área de la cuenca | `area` | km² | 0.01 a 200000 |  |
| Que se parezca en | `objetivo` |  | Todo el caudal (KGE), Las crecidas (NSE), El estiaje (NSE de logaritmos), Un punto medio (KGE de raíces) |  |
| Búsqueda | `algoritmo` |  | Evolución diferencial, SCE-UA, Algoritmo genético, Enjambre de partículas |  |
| Parte de la serie para calibrar | `parte` | % | 20 a 100 |  |
| Calibrar desde el día | `cal_ini` |  | 0 a 200000 |  |
| Calibrar hasta el día | `cal_fin` |  | 0 a 200000 |  |
| Simulaciones de la búsqueda | `evaluaciones` |  | 200 a 200000 |  |
| Nieve | `nieve` |  | No contar la nieve, CemaNeige, Grados-día |  |
| Temperatura media de cada día | `temperatura` | °C | lista |  |
| Altitud de esa temperatura | `z` | m | -100 a 7000 |  |
| Franjas de altitud | `franjas` |  | Altitud media (m), Área (km²) |  |
| Cambio de temperatura con la altura | `grad_t` | °C/km | -10 a 2 |  |
| Cambio de precipitación con la altura | `grad_p` | %/100 m | -10 a 30 |  |
| Días de calentamiento | `calentamiento` | días | 0 a 3650 |  |

**Supone.** La cuenca es un solo elemento.

**Límites.** Paso diario. Pide lluvia y ETP sin huecos. Sin la opción de nieve no lo use en cuencas con deshielo.

**Fuentes.** Pushpalatha, R., Perrin, C., Le Moine, N., Mathevet, T. y Andréassian, V. (2011). A downward structural sensitivity analysis of hydrological models to improve low-flow simulation. J. Hydrol., 411, 66-76. [doi:10.1016/j.jhydrol.2011.09.034](https://doi.org/10.1016/j.jhydrol.2011.09.034) Valéry, A., Andréassian, V. y Perrin, C. (2014). 'As simple as possible but not simpler': what is useful in a temperature-based snow-accounting routine? Part 2. J. Hydrol., 517, 1176-1187. [doi:10.1016/j.jhydrol.2014.04.058](https://doi.org/10.1016/j.jhydrol.2014.04.058) Gupta, H. V., Kling, H., Yilmaz, K. K. y Martinez, G. F. (2009). Decomposition of the mean squared error and NSE performance criteria. J. Hydrol., 377, 80-91. [doi:10.1016/j.jhydrol.2009.08.003](https://doi.org/10.1016/j.jhydrol.2009.08.003) Klemeš, V. (1986). Operational testing of hydrological simulation models. Hydrol. Sci. J., 31, 13-24. [doi:10.1080/02626668609491024](https://doi.org/10.1080/02626668609491024) Storn, R. y Price, K. (1997). Differential evolution: a simple and efficient heuristic for global optimization over continuous spaces. J. Glob. Optim., 11, 341-359. [doi:10.1023/A:1008202821328](https://doi.org/10.1023/A:1008202821328) Duan, Q., Sorooshian, S. y Gupta, V. (1992). Effective and efficient global optimization for conceptual rainfall-runoff models. Water Resour. Res., 28, 1015-1031. [doi:10.1029/91WR02985](https://doi.org/10.1029/91WR02985) Deb, K. y Agrawal, R. B. (1995). Simulated binary crossover for continuous search space. Complex Systems, 9, 115-148. Clerc, M. y Kennedy, J. (2002). The particle swarm: explosion, stability, and convergence in a multidimensional complex space. IEEE Trans. Evol. Comput., 6, 58-73. [doi:10.1109/4235.985692](https://doi.org/10.1109/4235.985692)

<h3 id="mod-hbv">HBV: simular</h3>

Suelo y dos almacenes; muy usado en cuencas de montaña con nieve.

`mod.hbv`, versión 1.0

**Ecuación.** R/P = (S/FC)^β;  Q = K₀(U − UZL)⁺ + K₁U + K₂L

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Series diarias | `series` |  | Lluvia (mm), ETP (mm), Observado (m³/s) |  |
| Área de la cuenca | `area` | km² | 0.01 a 200000 |  |
| FC, agua que guarda el suelo | `FC` | mm | 3 a 2400 | origen |
| LP, humedad desde la que evapora todo | `LP` |  | 0.2 a 1 | origen |
| β, forma de la recarga | `BETA` |  | 1 a 18 | origen |
| PERC, percolación máxima | `PERC` | mm/día | 0 a 24 | origen |
| UZL, nivel de la salida rápida | `UZL` | mm | 0 a 360 | origen |
| K₀, salida rápida | `K0` | 1/día | 0.05 a 1 | origen |
| K₁, salida media | `K1` | 1/día | 0.01 a 1 | origen |
| K₂, salida lenta | `K2` | 1/día | 5e-05 a 1 | origen |
| Base del retardo | `lag` | días | 1 a 21 | origen |
| Nieve | `nieve` |  | No contar la nieve, CemaNeige, Grados-día |  |
| Temperatura media de cada día | `temperatura` | °C | lista |  |
| Altitud de esa temperatura | `z` | m | -100 a 7000 |  |
| Franjas de altitud | `franjas` |  | Altitud media (m), Área (km²) |  |
| Cambio de temperatura con la altura | `grad_t` | °C/km | -10 a 2 |  |
| Cambio de precipitación con la altura | `grad_p` | %/100 m | -10 a 30 |  |
| Factor grados-día | `factor` | mm/°C/día | 0.1 a 20 | origen |
| Nieva por debajo de | `t_nieve` | °C | -3 a 5 |  |
| Inercia del calor de la nieve, CTG | `ctg` |  | 0 a 1 |  |
| Factor de fusión, Kf | `kf` | mm/°C/día | 0.1 a 20 | origen |
| Días de calentamiento | `calentamiento` | días | 0 a 3650 |  |

**Supone.** La cuenca es un solo elemento.

**Límites.** Paso diario. Pide lluvia y ETP sin huecos. Sin la opción de nieve no lo use en cuencas con deshielo.

**Fuentes.** Bergström, S. (1976). Development and application of a conceptual runoff model for Scandinavian catchments. SMHI RHO 7, Norrköping. Seibert, J. y Vis, M. J. P. (2012). Teaching hydrological modeling with a user-friendly catchment-runoff-model software package. Hydrol. Earth Syst. Sci., 16, 3315-3325. [doi:10.5194/hess-16-3315-2012](https://doi.org/10.5194/hess-16-3315-2012) Valéry, A., Andréassian, V. y Perrin, C. (2014). 'As simple as possible but not simpler': what is useful in a temperature-based snow-accounting routine? Part 2. J. Hydrol., 517, 1176-1187. [doi:10.1016/j.jhydrol.2014.04.058](https://doi.org/10.1016/j.jhydrol.2014.04.058)

<h3 id="mod-hbv-calibrar">HBV: calibrar y comprobar</h3>

Busca los 9 parámetros con una parte de la serie y los comprueba con la otra.

`mod.hbv_calibrar`, versión 1.0

**Ecuación.** máx KGE = 1 − √[(r − 1)² + (α − 1)² + (β − 1)²]

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Series diarias | `series` |  | Lluvia (mm), ETP (mm), Observado (m³/s) |  |
| Área de la cuenca | `area` | km² | 0.01 a 200000 |  |
| Que se parezca en | `objetivo` |  | Todo el caudal (KGE), Las crecidas (NSE), El estiaje (NSE de logaritmos), Un punto medio (KGE de raíces) |  |
| Búsqueda | `algoritmo` |  | Evolución diferencial, SCE-UA, Algoritmo genético, Enjambre de partículas |  |
| Parte de la serie para calibrar | `parte` | % | 20 a 100 |  |
| Calibrar desde el día | `cal_ini` |  | 0 a 200000 |  |
| Calibrar hasta el día | `cal_fin` |  | 0 a 200000 |  |
| Simulaciones de la búsqueda | `evaluaciones` |  | 200 a 200000 |  |
| Nieve | `nieve` |  | No contar la nieve, CemaNeige, Grados-día |  |
| Temperatura media de cada día | `temperatura` | °C | lista |  |
| Altitud de esa temperatura | `z` | m | -100 a 7000 |  |
| Franjas de altitud | `franjas` |  | Altitud media (m), Área (km²) |  |
| Cambio de temperatura con la altura | `grad_t` | °C/km | -10 a 2 |  |
| Cambio de precipitación con la altura | `grad_p` | %/100 m | -10 a 30 |  |
| Días de calentamiento | `calentamiento` | días | 0 a 3650 |  |

**Supone.** La cuenca es un solo elemento.

**Límites.** Paso diario. Pide lluvia y ETP sin huecos. Sin la opción de nieve no lo use en cuencas con deshielo.

**Fuentes.** Bergström, S. (1976). Development and application of a conceptual runoff model for Scandinavian catchments. SMHI RHO 7, Norrköping. Seibert, J. y Vis, M. J. P. (2012). Teaching hydrological modeling with a user-friendly catchment-runoff-model software package. Hydrol. Earth Syst. Sci., 16, 3315-3325. [doi:10.5194/hess-16-3315-2012](https://doi.org/10.5194/hess-16-3315-2012) Valéry, A., Andréassian, V. y Perrin, C. (2014). 'As simple as possible but not simpler': what is useful in a temperature-based snow-accounting routine? Part 2. J. Hydrol., 517, 1176-1187. [doi:10.1016/j.jhydrol.2014.04.058](https://doi.org/10.1016/j.jhydrol.2014.04.058) Gupta, H. V., Kling, H., Yilmaz, K. K. y Martinez, G. F. (2009). Decomposition of the mean squared error and NSE performance criteria. J. Hydrol., 377, 80-91. [doi:10.1016/j.jhydrol.2009.08.003](https://doi.org/10.1016/j.jhydrol.2009.08.003) Klemeš, V. (1986). Operational testing of hydrological simulation models. Hydrol. Sci. J., 31, 13-24. [doi:10.1080/02626668609491024](https://doi.org/10.1080/02626668609491024) Storn, R. y Price, K. (1997). Differential evolution: a simple and efficient heuristic for global optimization over continuous spaces. J. Glob. Optim., 11, 341-359. [doi:10.1023/A:1008202821328](https://doi.org/10.1023/A:1008202821328) Duan, Q., Sorooshian, S. y Gupta, V. (1992). Effective and efficient global optimization for conceptual rainfall-runoff models. Water Resour. Res., 28, 1015-1031. [doi:10.1029/91WR02985](https://doi.org/10.1029/91WR02985) Deb, K. y Agrawal, R. B. (1995). Simulated binary crossover for continuous search space. Complex Systems, 9, 115-148. Clerc, M. y Kennedy, J. (2002). The particle swarm: explosion, stability, and convergence in a multidimensional complex space. IEEE Trans. Evol. Comput., 6, 58-73. [doi:10.1109/4235.985692](https://doi.org/10.1109/4235.985692)

<h3 id="mod-sacramento">Sacramento (SAC-SMA): simular</h3>

Modelo de humedad del suelo del servicio de ríos de los Estados Unidos: dos zonas con agua retenida y libre.

`mod.sacramento`, versión 1.0

**Ecuación.** perc = P\_base·(U\_f/U\_fm)·(1 + Z·d^r)

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Series diarias | `series` |  | Lluvia (mm), ETP (mm), Observado (m³/s) |  |
| Área de la cuenca | `area` | km² | 0.01 a 200000 |  |
| UZTWM, agua retenida arriba | `UZTWM` | mm | 0.5 a 600 | origen |
| UZFWM, agua libre arriba | `UZFWM` | mm | 0.5 a 450 | origen |
| UZK, salida de arriba | `UZK` | 1/día | 0.1 a 1 | origen |
| PCTIM, área impermeable | `PCTIM` |  | 0 a 1 | origen |
| ADIMP, área que se satura | `ADIMP` |  | 0 a 1 | origen |
| RIVA, área de ribera | `RIVA` |  | 0 a 1 | origen |
| ZPERC, percolación en seco | `ZPERC` |  | 0.1 a 1050 | origen |
| REXP, exponente de percolación | `REXP` |  | 1 a 15 | origen |
| LZTWM, agua retenida abajo | `LZTWM` | mm | 1 a 1500 | origen |
| LZFSM, agua libre rápida abajo | `LZFSM` | mm | 0.5 a 1200 | origen |
| LZFPM, agua libre lenta abajo | `LZFPM` | mm | 1 a 3000 | origen |
| LZSK, salida rápida de abajo | `LZSK` | 1/día | 0.001 a 1 | origen |
| LZPK, salida lenta de abajo | `LZPK` | 1/día | 0.0001 a 1 | origen |
| PFREE, percolación directa | `PFREE` |  | 0 a 1 | origen |
| Base del retardo | `lag` | días | 1 a 21 | origen |
| Nieve | `nieve` |  | No contar la nieve, CemaNeige, Grados-día |  |
| Temperatura media de cada día | `temperatura` | °C | lista |  |
| Altitud de esa temperatura | `z` | m | -100 a 7000 |  |
| Franjas de altitud | `franjas` |  | Altitud media (m), Área (km²) |  |
| Cambio de temperatura con la altura | `grad_t` | °C/km | -10 a 2 |  |
| Cambio de precipitación con la altura | `grad_p` | %/100 m | -10 a 30 |  |
| Factor grados-día | `factor` | mm/°C/día | 0.1 a 20 | origen |
| Nieva por debajo de | `t_nieve` | °C | -3 a 5 |  |
| Inercia del calor de la nieve, CTG | `ctg` |  | 0 a 1 |  |
| Factor de fusión, Kf | `kf` | mm/°C/día | 0.1 a 20 | origen |
| Días de calentamiento | `calentamiento` | días | 0 a 3650 |  |

**Supone.** La cuenca es un solo elemento.

**Límites.** Paso diario. Con 15 parámetros es fácil que varios juegos den lo mismo: mire la sensibilidad. Pide lluvia y ETP sin huecos. SIDE vale 0 y RSERV 0.3.

**Fuentes.** Burnash, R. J. C., Ferral, R. L. y McGuire, R. A. (1973). A generalized streamflow simulation system. Joint Federal-State River Forecast Center, Sacramento. Valéry, A., Andréassian, V. y Perrin, C. (2014). 'As simple as possible but not simpler': what is useful in a temperature-based snow-accounting routine? Part 2. J. Hydrol., 517, 1176-1187. [doi:10.1016/j.jhydrol.2014.04.058](https://doi.org/10.1016/j.jhydrol.2014.04.058)

<h3 id="mod-sacramento-calibrar">Sacramento (SAC-SMA): calibrar y comprobar</h3>

Busca los 15 parámetros con una parte de la serie y los comprueba con la otra.

`mod.sacramento_calibrar`, versión 1.0

**Ecuación.** máx KGE = 1 − √[(r − 1)² + (α − 1)² + (β − 1)²]

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Series diarias | `series` |  | Lluvia (mm), ETP (mm), Observado (m³/s) |  |
| Área de la cuenca | `area` | km² | 0.01 a 200000 |  |
| Que se parezca en | `objetivo` |  | Todo el caudal (KGE), Las crecidas (NSE), El estiaje (NSE de logaritmos), Un punto medio (KGE de raíces) |  |
| Búsqueda | `algoritmo` |  | Evolución diferencial, SCE-UA, Algoritmo genético, Enjambre de partículas |  |
| Parte de la serie para calibrar | `parte` | % | 20 a 100 |  |
| Calibrar desde el día | `cal_ini` |  | 0 a 200000 |  |
| Calibrar hasta el día | `cal_fin` |  | 0 a 200000 |  |
| Simulaciones de la búsqueda | `evaluaciones` |  | 200 a 200000 |  |
| Nieve | `nieve` |  | No contar la nieve, CemaNeige, Grados-día |  |
| Temperatura media de cada día | `temperatura` | °C | lista |  |
| Altitud de esa temperatura | `z` | m | -100 a 7000 |  |
| Franjas de altitud | `franjas` |  | Altitud media (m), Área (km²) |  |
| Cambio de temperatura con la altura | `grad_t` | °C/km | -10 a 2 |  |
| Cambio de precipitación con la altura | `grad_p` | %/100 m | -10 a 30 |  |
| Días de calentamiento | `calentamiento` | días | 0 a 3650 |  |

**Supone.** La cuenca es un solo elemento.

**Límites.** Paso diario. Con 15 parámetros es fácil que varios juegos den lo mismo: mire la sensibilidad. Pide lluvia y ETP sin huecos. SIDE vale 0 y RSERV 0.3.

**Fuentes.** Burnash, R. J. C., Ferral, R. L. y McGuire, R. A. (1973). A generalized streamflow simulation system. Joint Federal-State River Forecast Center, Sacramento. Valéry, A., Andréassian, V. y Perrin, C. (2014). 'As simple as possible but not simpler': what is useful in a temperature-based snow-accounting routine? Part 2. J. Hydrol., 517, 1176-1187. [doi:10.1016/j.jhydrol.2014.04.058](https://doi.org/10.1016/j.jhydrol.2014.04.058) Gupta, H. V., Kling, H., Yilmaz, K. K. y Martinez, G. F. (2009). Decomposition of the mean squared error and NSE performance criteria. J. Hydrol., 377, 80-91. [doi:10.1016/j.jhydrol.2009.08.003](https://doi.org/10.1016/j.jhydrol.2009.08.003) Klemeš, V. (1986). Operational testing of hydrological simulation models. Hydrol. Sci. J., 31, 13-24. [doi:10.1080/02626668609491024](https://doi.org/10.1080/02626668609491024) Storn, R. y Price, K. (1997). Differential evolution: a simple and efficient heuristic for global optimization over continuous spaces. J. Glob. Optim., 11, 341-359. [doi:10.1023/A:1008202821328](https://doi.org/10.1023/A:1008202821328) Duan, Q., Sorooshian, S. y Gupta, V. (1992). Effective and efficient global optimization for conceptual rainfall-runoff models. Water Resour. Res., 28, 1015-1031. [doi:10.1029/91WR02985](https://doi.org/10.1029/91WR02985) Deb, K. y Agrawal, R. B. (1995). Simulated binary crossover for continuous search space. Complex Systems, 9, 115-148. Clerc, M. y Kennedy, J. (2002). The particle swarm: explosion, stability, and convergence in a multidimensional complex space. IEEE Trans. Evol. Comput., 6, 58-73. [doi:10.1109/4235.985692](https://doi.org/10.1109/4235.985692)

<h3 id="mod-topmodel">TOPMODEL: simular</h3>

Separa las zonas que se saturan según el relieve, con el índice topográfico de la cuenca.

`mod.topmodel`, versión 1.0

**Ecuación.** Dᵢ = D̄ + m(λ − ln(a/tan β));  Q\_b = Q₀·e^(−D̄/m)

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Series diarias | `series` |  | Lluvia (mm), ETP (mm), Observado (m³/s) |  |
| Área de la cuenca | `area` | km² | 0.01 a 200000 |  |
| m, caída de la transmisividad | `m` | mm | 0.3 a 900 | origen |
| ln T₀, transmisividad | `lnT0` | ln(m²/día) | -22 a 27 | origen |
| SRmax, agua de las raíces | `SRmax` | mm | 0.5 a 1200 | origen |
| td, tiempo de drenaje | `td` | días | 0.01 a 120 | origen |
| Base del retardo | `lag` | días | 1 a 21 | origen |
| Índice topográfico de la cuenca | `topografia` |  | ln(a/tan β), Parte del área (%) |  |
| Nieve | `nieve` |  | No contar la nieve, CemaNeige, Grados-día |  |
| Temperatura media de cada día | `temperatura` | °C | lista |  |
| Altitud de esa temperatura | `z` | m | -100 a 7000 |  |
| Franjas de altitud | `franjas` |  | Altitud media (m), Área (km²) |  |
| Cambio de temperatura con la altura | `grad_t` | °C/km | -10 a 2 |  |
| Cambio de precipitación con la altura | `grad_p` | %/100 m | -10 a 30 |  |
| Factor grados-día | `factor` | mm/°C/día | 0.1 a 20 | origen |
| Nieva por debajo de | `t_nieve` | °C | -3 a 5 |  |
| Inercia del calor de la nieve, CTG | `ctg` |  | 0 a 1 |  |
| Factor de fusión, Kf | `kf` | mm/°C/día | 0.1 a 20 | origen |
| Días de calentamiento | `calentamiento` | días | 0 a 3650 |  |

**Supone.** La napa sigue la forma del terreno. Las zonas con el mismo índice responden igual.

**Límites.** Paso diario. Vale para laderas húmedas con suelo poco profundo; en zonas áridas no. El índice depende del tamaño de celda del terreno.

**Fuentes.** Beven, K. J. y Kirkby, M. J. (1979). A physically based, variable contributing area model of basin hydrology. Hydrol. Sci. Bull., 24, 43-69. [doi:10.1080/02626667909491834](https://doi.org/10.1080/02626667909491834) Beven, K. (2012). Rainfall-Runoff Modelling: The Primer, 2.ª ed. Wiley-Blackwell. [doi:10.1002/9781119951001](https://doi.org/10.1002/9781119951001) Valéry, A., Andréassian, V. y Perrin, C. (2014). 'As simple as possible but not simpler': what is useful in a temperature-based snow-accounting routine? Part 2. J. Hydrol., 517, 1176-1187. [doi:10.1016/j.jhydrol.2014.04.058](https://doi.org/10.1016/j.jhydrol.2014.04.058)

<h3 id="mod-topmodel-calibrar">TOPMODEL: calibrar y comprobar</h3>

Busca los 5 parámetros con una parte de la serie y los comprueba con la otra.

`mod.topmodel_calibrar`, versión 1.0

**Ecuación.** máx KGE = 1 − √[(r − 1)² + (α − 1)² + (β − 1)²]

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Series diarias | `series` |  | Lluvia (mm), ETP (mm), Observado (m³/s) |  |
| Área de la cuenca | `area` | km² | 0.01 a 200000 |  |
| Que se parezca en | `objetivo` |  | Todo el caudal (KGE), Las crecidas (NSE), El estiaje (NSE de logaritmos), Un punto medio (KGE de raíces) |  |
| Búsqueda | `algoritmo` |  | Evolución diferencial, SCE-UA, Algoritmo genético, Enjambre de partículas |  |
| Parte de la serie para calibrar | `parte` | % | 20 a 100 |  |
| Calibrar desde el día | `cal_ini` |  | 0 a 200000 |  |
| Calibrar hasta el día | `cal_fin` |  | 0 a 200000 |  |
| Simulaciones de la búsqueda | `evaluaciones` |  | 200 a 200000 |  |
| Índice topográfico de la cuenca | `topografia` |  | ln(a/tan β), Parte del área (%) |  |
| Nieve | `nieve` |  | No contar la nieve, CemaNeige, Grados-día |  |
| Temperatura media de cada día | `temperatura` | °C | lista |  |
| Altitud de esa temperatura | `z` | m | -100 a 7000 |  |
| Franjas de altitud | `franjas` |  | Altitud media (m), Área (km²) |  |
| Cambio de temperatura con la altura | `grad_t` | °C/km | -10 a 2 |  |
| Cambio de precipitación con la altura | `grad_p` | %/100 m | -10 a 30 |  |
| Días de calentamiento | `calentamiento` | días | 0 a 3650 |  |

**Supone.** La napa sigue la forma del terreno. Las zonas con el mismo índice responden igual.

**Límites.** Paso diario. Vale para laderas húmedas con suelo poco profundo; en zonas áridas no. El índice depende del tamaño de celda del terreno.

**Fuentes.** Beven, K. J. y Kirkby, M. J. (1979). A physically based, variable contributing area model of basin hydrology. Hydrol. Sci. Bull., 24, 43-69. [doi:10.1080/02626667909491834](https://doi.org/10.1080/02626667909491834) Beven, K. (2012). Rainfall-Runoff Modelling: The Primer, 2.ª ed. Wiley-Blackwell. [doi:10.1002/9781119951001](https://doi.org/10.1002/9781119951001) Valéry, A., Andréassian, V. y Perrin, C. (2014). 'As simple as possible but not simpler': what is useful in a temperature-based snow-accounting routine? Part 2. J. Hydrol., 517, 1176-1187. [doi:10.1016/j.jhydrol.2014.04.058](https://doi.org/10.1016/j.jhydrol.2014.04.058) Gupta, H. V., Kling, H., Yilmaz, K. K. y Martinez, G. F. (2009). Decomposition of the mean squared error and NSE performance criteria. J. Hydrol., 377, 80-91. [doi:10.1016/j.jhydrol.2009.08.003](https://doi.org/10.1016/j.jhydrol.2009.08.003) Klemeš, V. (1986). Operational testing of hydrological simulation models. Hydrol. Sci. J., 31, 13-24. [doi:10.1080/02626668609491024](https://doi.org/10.1080/02626668609491024) Storn, R. y Price, K. (1997). Differential evolution: a simple and efficient heuristic for global optimization over continuous spaces. J. Glob. Optim., 11, 341-359. [doi:10.1023/A:1008202821328](https://doi.org/10.1023/A:1008202821328) Duan, Q., Sorooshian, S. y Gupta, V. (1992). Effective and efficient global optimization for conceptual rainfall-runoff models. Water Resour. Res., 28, 1015-1031. [doi:10.1029/91WR02985](https://doi.org/10.1029/91WR02985) Deb, K. y Agrawal, R. B. (1995). Simulated binary crossover for continuous search space. Complex Systems, 9, 115-148. Clerc, M. y Kennedy, J. (2002). The particle swarm: explosion, stability, and convergence in a multidimensional complex space. IEEE Trans. Evol. Comput., 6, 58-73. [doi:10.1109/4235.985692](https://doi.org/10.1109/4235.985692)

<h3 id="mod-tanque">Modelo de tanques: simular</h3>

Cuatro tanques, uno sobre otro, con salidas al costado y al fondo.

`mod.tanque`, versión 1.0

**Ecuación.** q = a·(S − h)⁺;  i = b·S

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Series diarias | `series` |  | Lluvia (mm), ETP (mm), Observado (m³/s) |  |
| Área de la cuenca | `area` | km² | 0.01 a 200000 |  |
| a₁, salida baja del tanque 1 | `a1` | 1/día | 0.02 a 1 | origen |
| h₁, altura de esa salida | `h1` | mm | 0 a 180 | origen |
| a₂, salida alta del tanque 1 | `a2` | 1/día | 0.02 a 1 | origen |
| h₂, altura sobre la anterior | `h2` | mm | 0 a 300 | origen |
| b₁, fondo del tanque 1 | `b1` | 1/día | 0.01 a 1 | origen |
| a₃, salida del tanque 2 | `a3` | 1/día | 0.0005 a 1 | origen |
| h₃, altura de esa salida | `h3` | mm | 0 a 180 | origen |
| b₂, fondo del tanque 2 | `b2` | 1/día | 0.0005 a 1 | origen |
| a₄, salida del tanque 3 | `a4` | 1/día | 0.0001 a 1 | origen |
| b₃, fondo del tanque 3 | `b3` | 1/día | 5e-05 a 1 | origen |
| a₅, salida del tanque 4 | `a5` | 1/día | 1e-05 a 1 | origen |
| Base del retardo | `lag` | días | 1 a 21 | origen |
| Nieve | `nieve` |  | No contar la nieve, CemaNeige, Grados-día |  |
| Temperatura media de cada día | `temperatura` | °C | lista |  |
| Altitud de esa temperatura | `z` | m | -100 a 7000 |  |
| Franjas de altitud | `franjas` |  | Altitud media (m), Área (km²) |  |
| Cambio de temperatura con la altura | `grad_t` | °C/km | -10 a 2 |  |
| Cambio de precipitación con la altura | `grad_p` | %/100 m | -10 a 30 |  |
| Factor grados-día | `factor` | mm/°C/día | 0.1 a 20 | origen |
| Nieva por debajo de | `t_nieve` | °C | -3 a 5 |  |
| Inercia del calor de la nieve, CTG | `ctg` |  | 0 a 1 |  |
| Factor de fusión, Kf | `kf` | mm/°C/día | 0.1 a 20 | origen |
| Días de calentamiento | `calentamiento` | días | 0 a 3650 |  |

**Supone.** La cuenca es un solo elemento.

**Límites.** Paso diario. Pide lluvia y ETP sin huecos. Sin la opción de nieve no lo use en cuencas con deshielo.

**Fuentes.** Sugawara, M. (1995). Tank model. En V. P. Singh (ed.), Computer Models of Watershed Hydrology, 165-214. Water Resources Publications, Littleton. Valéry, A., Andréassian, V. y Perrin, C. (2014). 'As simple as possible but not simpler': what is useful in a temperature-based snow-accounting routine? Part 2. J. Hydrol., 517, 1176-1187. [doi:10.1016/j.jhydrol.2014.04.058](https://doi.org/10.1016/j.jhydrol.2014.04.058)

<h3 id="mod-tanque-calibrar">Modelo de tanques: calibrar y comprobar</h3>

Busca los 12 parámetros con una parte de la serie y los comprueba con la otra.

`mod.tanque_calibrar`, versión 1.0

**Ecuación.** máx KGE = 1 − √[(r − 1)² + (α − 1)² + (β − 1)²]

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Series diarias | `series` |  | Lluvia (mm), ETP (mm), Observado (m³/s) |  |
| Área de la cuenca | `area` | km² | 0.01 a 200000 |  |
| Que se parezca en | `objetivo` |  | Todo el caudal (KGE), Las crecidas (NSE), El estiaje (NSE de logaritmos), Un punto medio (KGE de raíces) |  |
| Búsqueda | `algoritmo` |  | Evolución diferencial, SCE-UA, Algoritmo genético, Enjambre de partículas |  |
| Parte de la serie para calibrar | `parte` | % | 20 a 100 |  |
| Calibrar desde el día | `cal_ini` |  | 0 a 200000 |  |
| Calibrar hasta el día | `cal_fin` |  | 0 a 200000 |  |
| Simulaciones de la búsqueda | `evaluaciones` |  | 200 a 200000 |  |
| Nieve | `nieve` |  | No contar la nieve, CemaNeige, Grados-día |  |
| Temperatura media de cada día | `temperatura` | °C | lista |  |
| Altitud de esa temperatura | `z` | m | -100 a 7000 |  |
| Franjas de altitud | `franjas` |  | Altitud media (m), Área (km²) |  |
| Cambio de temperatura con la altura | `grad_t` | °C/km | -10 a 2 |  |
| Cambio de precipitación con la altura | `grad_p` | %/100 m | -10 a 30 |  |
| Días de calentamiento | `calentamiento` | días | 0 a 3650 |  |

**Supone.** La cuenca es un solo elemento.

**Límites.** Paso diario. Pide lluvia y ETP sin huecos. Sin la opción de nieve no lo use en cuencas con deshielo.

**Fuentes.** Sugawara, M. (1995). Tank model. En V. P. Singh (ed.), Computer Models of Watershed Hydrology, 165-214. Water Resources Publications, Littleton. Valéry, A., Andréassian, V. y Perrin, C. (2014). 'As simple as possible but not simpler': what is useful in a temperature-based snow-accounting routine? Part 2. J. Hydrol., 517, 1176-1187. [doi:10.1016/j.jhydrol.2014.04.058](https://doi.org/10.1016/j.jhydrol.2014.04.058) Gupta, H. V., Kling, H., Yilmaz, K. K. y Martinez, G. F. (2009). Decomposition of the mean squared error and NSE performance criteria. J. Hydrol., 377, 80-91. [doi:10.1016/j.jhydrol.2009.08.003](https://doi.org/10.1016/j.jhydrol.2009.08.003) Klemeš, V. (1986). Operational testing of hydrological simulation models. Hydrol. Sci. J., 31, 13-24. [doi:10.1080/02626668609491024](https://doi.org/10.1080/02626668609491024) Storn, R. y Price, K. (1997). Differential evolution: a simple and efficient heuristic for global optimization over continuous spaces. J. Glob. Optim., 11, 341-359. [doi:10.1023/A:1008202821328](https://doi.org/10.1023/A:1008202821328) Duan, Q., Sorooshian, S. y Gupta, V. (1992). Effective and efficient global optimization for conceptual rainfall-runoff models. Water Resour. Res., 28, 1015-1031. [doi:10.1029/91WR02985](https://doi.org/10.1029/91WR02985) Deb, K. y Agrawal, R. B. (1995). Simulated binary crossover for continuous search space. Complex Systems, 9, 115-148. Clerc, M. y Kennedy, J. (2002). The particle swarm: explosion, stability, and convergence in a multidimensional complex space. IEEE Trans. Evol. Comput., 6, 58-73. [doi:10.1109/4235.985692](https://doi.org/10.1109/4235.985692)

<h3 id="mod-comparar">Comparar modelos, también en años secos</h3>

Calibra varios modelos con unos años y los prueba con otros: la segunda mitad, los secos y los húmedos.

`mod.comparar`, versión 1.0

**Ecuación.** Klemeš: muestra partida y prueba diferencial

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Series diarias | `series` |  | Lluvia (mm), ETP (mm), Observado (m³/s) |  |
| Área de la cuenca | `area` | km² | 0.01 a 200000 |  |
| Modelos | `modelos` |  | GR4J, GR5J, GR6J y HBV, Todos, salvo TOPMODEL |  |
| Que se parezca en | `objetivo` |  | Todo el caudal (KGE), Las crecidas (NSE), El estiaje (NSE de logaritmos), Un punto medio (KGE de raíces) |  |
| Búsqueda | `algoritmo` |  | Evolución diferencial, SCE-UA, Algoritmo genético, Enjambre de partículas |  |
| Simulaciones de cada búsqueda | `evaluaciones` |  | 200 a 50000 |  |
| Nieve | `nieve` |  | No contar la nieve, CemaNeige, Grados-día |  |
| Temperatura media de cada día | `temperatura` | °C | lista |  |
| Altitud de esa temperatura | `z` | m | -100 a 7000 |  |
| Franjas de altitud | `franjas` |  | Altitud media (m), Área (km²) |  |
| Cambio de temperatura con la altura | `grad_t` | °C/km | -10 a 2 |  |
| Cambio de precipitación con la altura | `grad_p` | %/100 m | -10 a 30 |  |
| Días de calentamiento | `calentamiento` | días | 0 a 3650 |  |

**Supone.** Los años se cuentan de 365 en 365 días desde que acaba el calentamiento.

**Límites.** Un modelo que gana aquí puede perder en otra cuenca.

**Fuentes.** Klemeš, V. (1986). Operational testing of hydrological simulation models. Hydrol. Sci. J., 31, 13-24. [doi:10.1080/02626668609491024](https://doi.org/10.1080/02626668609491024) Gupta, H. V., Kling, H., Yilmaz, K. K. y Martinez, G. F. (2009). Decomposition of the mean squared error and NSE performance criteria. J. Hydrol., 377, 80-91. [doi:10.1016/j.jhydrol.2009.08.003](https://doi.org/10.1016/j.jhydrol.2009.08.003)

<h3 id="mod-propio">Escribir mi modelo</h3>

Sus propias ecuaciones de cuenca, simuladas día a día, calibradas y comprobadas con el caudal medido.

`mod.propio`, versión 1.0

**Ecuación.** S(t+1) = S(t) + P − ET − Q

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Series diarias | `series` |  | Lluvia (mm), ETP (mm), Observado (m³/s) |  |
| Área de la cuenca | `area` | km² | 0.01 a 200000 |  |
| Ecuaciones, una por renglón | `modelo` |  | ecuaciones, una por renglón |  |
| Qué hacer | `hacer` |  | Simular con los valores escritos, Buscar los parámetros |  |
| Que se parezca en | `objetivo` |  | Todo el caudal (KGE), Las crecidas (NSE), El estiaje (NSE de logaritmos), Un punto medio (KGE de raíces) |  |
| Búsqueda | `algoritmo` |  | Evolución diferencial, SCE-UA, Algoritmo genético, Enjambre de partículas |  |
| Parte de la serie para calibrar | `parte` | % | 20 a 100 |  |
| Simulaciones de la búsqueda | `evaluaciones` |  | 200 a 200000 |  |
| Nieve | `nieve` |  | No contar la nieve, CemaNeige, Grados-día |  |
| Temperatura media de cada día | `temperatura` | °C | lista |  |
| Altitud de esa temperatura | `z` | m | -100 a 7000 |  |
| Franjas de altitud | `franjas` |  | Altitud media (m), Área (km²) |  |
| Cambio de temperatura con la altura | `grad_t` | °C/km | -10 a 2 |  |
| Cambio de precipitación con la altura | `grad_p` | %/100 m | -10 a 30 |  |
| Factor grados-día | `factor` | mm/°C/día | 0.1 a 20 | origen |
| Nieva por debajo de | `t_nieve` | °C | -3 a 5 |  |
| Inercia del calor de la nieve, CTG | `ctg` |  | 0 a 1 |  |
| Factor de fusión, Kf | `kf` | mm/°C/día | 0.1 a 20 | origen |
| Días de calentamiento | `calentamiento` | días | 0 a 3650 |  |

**Supone.** Las ecuaciones se calculan en el orden en que están escritas.

**Límites.** El programa comprueba el balance de agua, no si las ecuaciones tienen sentido en su cuenca.

**Fuentes.** Gupta, H. V., Kling, H., Yilmaz, K. K. y Martinez, G. F. (2009). Decomposition of the mean squared error and NSE performance criteria. J. Hydrol., 377, 80-91. [doi:10.1016/j.jhydrol.2009.08.003](https://doi.org/10.1016/j.jhydrol.2009.08.003) Klemeš, V. (1986). Operational testing of hydrological simulation models. Hydrol. Sci. J., 31, 13-24. [doi:10.1080/02626668609491024](https://doi.org/10.1080/02626668609491024)

<h3 id="mod-varios-objetivos">Calibrar con dos objetivos: NSGA-II</h3>

Busca a la vez el mejor ajuste en crecidas y en estiaje, y enseña cuánto se pierde en uno por ganar en el otro.

`mod.varios_objetivos`, versión 1.0

**Ecuación.** máx {KGE(Q), NSE(ln Q)}

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Modelo | `modelo` |  | GR4J, GR5J, GR6J, HBV, Sacramento (SAC-SMA), TOPMODEL, Modelo de tanques |  |
| Series diarias | `series` |  | Lluvia (mm), ETP (mm), Observado (m³/s) |  |
| Área de la cuenca | `area` | km² | 0.01 a 200000 |  |
| Nieve | `nieve` |  | No contar la nieve, CemaNeige, Grados-día |  |
| Temperatura media de cada día | `temperatura` | °C | lista |  |
| Altitud de esa temperatura | `z` | m | -100 a 7000 |  |
| Franjas de altitud | `franjas` |  | Altitud media (m), Área (km²) |  |
| Cambio de temperatura con la altura | `grad_t` | °C/km | -10 a 2 |  |
| Cambio de precipitación con la altura | `grad_p` | %/100 m | -10 a 30 |  |
| Índice topográfico de la cuenca | `topografia` |  | ln(a/tan β), Parte del área (%) |  |
| Parte de la serie para calibrar | `parte` | % | 20 a 100 |  |
| Miembros | `poblacion` |  | 8 a 400 |  |
| Generaciones | `generaciones` |  | 2 a 2000 |  |
| Días de calentamiento | `calentamiento` | días | 0 a 3650 |  |

**Supone.** La mejor solución depende de para qué se usará el modelo.

**Límites.** Tarda más que calibrar con un objetivo.

**Fuentes.** Deb, K., Pratap, A., Agarwal, S. y Meyarivan, T. (2002). A fast and elitist multiobjective genetic algorithm: NSGA-II. IEEE Trans. Evol. Comput., 6, 182-197. [doi:10.1109/4235.996017](https://doi.org/10.1109/4235.996017) Gupta, H. V., Kling, H., Yilmaz, K. K. y Martinez, G. F. (2009). Decomposition of the mean squared error and NSE performance criteria. J. Hydrol., 377, 80-91. [doi:10.1016/j.jhydrol.2009.08.003](https://doi.org/10.1016/j.jhydrol.2009.08.003)

<h3 id="mod-glue">Incertidumbre del modelo: GLUE</h3>

Banda de caudales que dan todos los juegos de parámetros que se aceptan como buenos.

`mod.glue`, versión 1.0

**Ecuación.** wᵢ ∝ KGEᵢ − límite, si KGEᵢ ≥ límite

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Modelo | `modelo` |  | GR4J, GR5J, GR6J, HBV, Sacramento (SAC-SMA), TOPMODEL, Modelo de tanques |  |
| Series diarias | `series` |  | Lluvia (mm), ETP (mm), Observado (m³/s) |  |
| Área de la cuenca | `area` | km² | 0.01 a 200000 |  |
| Nieve | `nieve` |  | No contar la nieve, CemaNeige, Grados-día |  |
| Temperatura media de cada día | `temperatura` | °C | lista |  |
| Altitud de esa temperatura | `z` | m | -100 a 7000 |  |
| Franjas de altitud | `franjas` |  | Altitud media (m), Área (km²) |  |
| Cambio de temperatura con la altura | `grad_t` | °C/km | -10 a 2 |  |
| Cambio de precipitación con la altura | `grad_p` | %/100 m | -10 a 30 |  |
| Índice topográfico de la cuenca | `topografia` |  | ln(a/tan β), Parte del área (%) |  |
| Parte de la serie para calibrar | `parte` | % | 20 a 100 |  |
| Juegos de parámetros | `muestras` |  | 100 a 1e+06 |  |
| KGE mínimo que se acepta | `umbral` |  | -1 a 0.99 |  |
| Banda | `banda` | % | 50 a 99 |  |
| Días de calentamiento | `calentamiento` | días | 0 a 3650 |  |

**Supone.** Antes de ver los datos, todos los valores de cada intervalo son igual de posibles.

**Límites.** No separa el error del modelo del error de los datos.

**Fuentes.** Beven, K. y Binley, A. (1992). The future of distributed models: model calibration and uncertainty prediction. Hydrol. Process., 6, 279-298. [doi:10.1002/hyp.3360060305](https://doi.org/10.1002/hyp.3360060305) Gupta, H. V., Kling, H., Yilmaz, K. K. y Martinez, G. F. (2009). Decomposition of the mean squared error and NSE performance criteria. J. Hydrol., 377, 80-91. [doi:10.1016/j.jhydrol.2009.08.003](https://doi.org/10.1016/j.jhydrol.2009.08.003)

<h3 id="mod-sensibilidad">Sensibilidad de los parámetros: Morris y Sobol</h3>

Qué parámetros mandan en el resultado del modelo y cuáles se pueden fijar.

`mod.sensibilidad`, versión 1.0

**Ecuación.** S₁ = V[E(Y|Xᵢ)]/V(Y);  μ\* = media|EE|

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Modelo | `modelo` |  | GR4J, GR5J, GR6J, HBV, Sacramento (SAC-SMA), TOPMODEL, Modelo de tanques |  |
| Series diarias | `series` |  | Lluvia (mm), ETP (mm), Observado (m³/s) |  |
| Área de la cuenca | `area` | km² | 0.01 a 200000 |  |
| Nieve | `nieve` |  | No contar la nieve, CemaNeige, Grados-día |  |
| Temperatura media de cada día | `temperatura` | °C | lista |  |
| Altitud de esa temperatura | `z` | m | -100 a 7000 |  |
| Franjas de altitud | `franjas` |  | Altitud media (m), Área (km²) |  |
| Cambio de temperatura con la altura | `grad_t` | °C/km | -10 a 2 |  |
| Cambio de precipitación con la altura | `grad_p` | %/100 m | -10 a 30 |  |
| Índice topográfico de la cuenca | `topografia` |  | ln(a/tan β), Parte del área (%) |  |
| Método | `metodo` |  | Morris (rápido, ordena), Sobol (parte de la variación) |  |
| Resultado que se mira | `sobre` |  | El ajuste (KGE), El ajuste en estiaje, El caudal medio, Los caudales altos (Q1), Los caudales bajos (Q95) |  |
| Trayectorias de Morris o muestras de Sobol | `muestras` |  | 4 a 100000 |  |
| Días de calentamiento | `calentamiento` | días | 0 a 3650 |  |

**Supone.** Los parámetros varían en todo su intervalo y por separado.

**Límites.** El orden cambia de una cuenca a otra.

**Fuentes.** Morris, M. D. (1991). Factorial sampling plans for preliminary computational experiments. Technometrics, 33, 161-174. [doi:10.1080/00401706.1991.10484804](https://doi.org/10.1080/00401706.1991.10484804) Saltelli, A., Annoni, P., Azzini, I., Campolongo, F., Ratto, M. y Tarantola, S. (2010). Variance based sensitivity analysis of model output. Comput. Phys. Commun., 181, 259-270. [doi:10.1016/j.cpc.2009.09.018](https://doi.org/10.1016/j.cpc.2009.09.018)

<h3 id="mod-semidistribuido">Cuenca partida en subcuencas</h3>

Corre un modelo en cada subcuenca con su lluvia y lleva el agua por el río hasta la salida.

`mod.semidistribuido`, versión 1.0

**Ecuación.** Q(t) = Σ (Aⱼ/A)·qⱼ(t − Lⱼ/v)

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Modelo | `modelo` |  | GR4J, GR5J, GR6J, HBV, Sacramento (SAC-SMA), Modelo de tanques |  |
| Subcuencas | `subcuencas` |  | Área (km²), Distancia por el río hasta la salida (km), Factor de lluvia (vacío = 1), Factor de ETP (vacío = 1) |  |
| Series diarias | `series` |  | Lluvia (mm), ETP (mm), Observado (m³/s) |  |
| Parámetros | `usar` |  | Buscarlos, Usar los que doy |  |
| Parámetros del modelo y velocidad | `parametros` |  | lista |  |
| Que se parezca en | `objetivo` |  | Todo el caudal (KGE), Las crecidas (NSE), El estiaje (NSE de logaritmos), Un punto medio (KGE de raíces) |  |
| Búsqueda | `algoritmo` |  | Evolución diferencial, SCE-UA, Algoritmo genético, Enjambre de partículas |  |
| Parte de la serie para calibrar | `parte` | % | 20 a 100 |  |
| Simulaciones de la búsqueda | `evaluaciones` |  | 200 a 200000 |  |
| Días de calentamiento | `calentamiento` | días | 0 a 3650 |  |

**Supone.** Todas las subcuencas usan los mismos parámetros. El agua viaja a velocidad constante.

**Límites.** Un caudal medido solo en la salida no dice si cada subcuenca está bien.

**Fuentes.** Beven, K. (2012). Rainfall-Runoff Modelling: The Primer, 2.ª ed. Wiley-Blackwell. [doi:10.1002/9781119951001](https://doi.org/10.1002/9781119951001) Klemeš, V. (1986). Operational testing of hydrological simulation models. Hydrol. Sci. J., 31, 13-24. [doi:10.1080/02626668609491024](https://doi.org/10.1080/02626668609491024)

<h3 id="mod-gr2m">GR2M: simular</h3>

Caudal de cada mes desde la lluvia y la ETP, con dos parámetros.

`mod.gr2m`, versión 1.0

**Ecuación.** Q = R₂²/(R₂ + 60);  R₂ = X₂(R + P₁ + P₂)

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Series mensuales | `meses` |  | Lluvia (mm), ETP (mm), Observado (m³/s) |  |
| Área de la cuenca | `area` | km² | 0.01 a 200000 |  |
| X1, almacén de producción | `X1` | mm | 5 a 9000 | origen |
| X2, intercambio de agua | `X2` |  | 0.1 a 2.1 | origen |
| Mes del primer dato | `mes_inicial` |  | 1 a 12 |  |
| Meses de calentamiento | `calentamiento` | meses | 0 a 120 |  |

**Supone.** La cuenca es un solo elemento.

**Límites.** Paso mensual: no da crecidas. Pide lluvia y ETP sin huecos.

**Fuentes.** Mouelhi, S., Michel, C., Perrin, C. y Andréassian, V. (2006). Stepwise development of a two-parameter monthly water balance model. J. Hydrol., 318, 200-214. [doi:10.1016/j.jhydrol.2005.06.014](https://doi.org/10.1016/j.jhydrol.2005.06.014) Llauca, H., Lavado-Casimiro, W., Montesinos, C., Santini, W. y Rau, P. (2021). PISCO_HyM_GR2M: a model of monthly water balance in Peru (1981-2020). Water, 13, 1048. [doi:10.3390/w13081048](https://doi.org/10.3390/w13081048)

<h3 id="mod-gr2m-ajustar">GR2M: calibrar y comprobar</h3>

Busca los 2 parámetros con una parte de los meses y los comprueba con la otra.

`mod.gr2m_ajustar`, versión 1.0

**Ecuación.** máx KGE = 1 − √[(r − 1)² + (α − 1)² + (β − 1)²]

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Series mensuales | `meses` |  | Lluvia (mm), ETP (mm), Observado (m³/s) |  |
| Área de la cuenca | `area` | km² | 0.01 a 200000 |  |
| Que se parezca en | `objetivo` |  | Todo el caudal (KGE), Los meses altos (NSE) |  |
| Parte de la serie para calibrar | `parte` | % | 20 a 100 |  |
| Simulaciones de la búsqueda | `evaluaciones` |  | 200 a 200000 |  |
| Mes del primer dato | `mes_inicial` |  | 1 a 12 |  |
| Meses de calentamiento | `calentamiento` | meses | 0 a 120 |  |

**Supone.** La cuenca es un solo elemento.

**Límites.** Paso mensual: no da crecidas. Pide lluvia y ETP sin huecos.

**Fuentes.** Mouelhi, S., Michel, C., Perrin, C. y Andréassian, V. (2006). Stepwise development of a two-parameter monthly water balance model. J. Hydrol., 318, 200-214. [doi:10.1016/j.jhydrol.2005.06.014](https://doi.org/10.1016/j.jhydrol.2005.06.014) Llauca, H., Lavado-Casimiro, W., Montesinos, C., Santini, W. y Rau, P. (2021). PISCO_HyM_GR2M: a model of monthly water balance in Peru (1981-2020). Water, 13, 1048. [doi:10.3390/w13081048](https://doi.org/10.3390/w13081048) Gupta, H. V., Kling, H., Yilmaz, K. K. y Martinez, G. F. (2009). Decomposition of the mean squared error and NSE performance criteria. J. Hydrol., 377, 80-91. [doi:10.1016/j.jhydrol.2009.08.003](https://doi.org/10.1016/j.jhydrol.2009.08.003)

<h3 id="mod-temez">Témez mensual: simular</h3>

Balance mensual con suelo y acuífero, con cuatro parámetros.

`mod.temez`, versión 1.0

**Ecuación.** T = (P − P₀)²/(P + δ − 2P₀);  I = I\_max·T/(T + I\_max)

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Series mensuales | `meses` |  | Lluvia (mm), ETP (mm), Observado (m³/s) |  |
| Área de la cuenca | `area` | km² | 0.01 a 200000 |  |
| Hmax, agua que guarda el suelo | `Hmax` | mm | 10 a 2400 | origen |
| C, parte del déficit que se llena antes de escurrir | `C` |  | 0.025 a 1 | origen |
| Imax, infiltración máxima | `Imax` | mm/mes | 2.5 a 1800 | origen |
| α, agotamiento del acuífero | `alfa` | 1/día | 0.00025 a 0.3 | origen |
| Mes del primer dato | `mes_inicial` |  | 1 a 12 |  |
| Meses de calentamiento | `calentamiento` | meses | 0 a 120 |  |

**Supone.** La cuenca es un solo elemento.

**Límites.** Paso mensual: no da crecidas. Pide lluvia y ETP sin huecos.

**Fuentes.** Témez, J. R. (1977). Modelo matemático de transformación precipitación-aportación. ASINEL, Madrid.

<h3 id="mod-temez-ajustar">Témez mensual: calibrar y comprobar</h3>

Busca los 4 parámetros con una parte de los meses y los comprueba con la otra.

`mod.temez_ajustar`, versión 1.0

**Ecuación.** máx KGE = 1 − √[(r − 1)² + (α − 1)² + (β − 1)²]

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Series mensuales | `meses` |  | Lluvia (mm), ETP (mm), Observado (m³/s) |  |
| Área de la cuenca | `area` | km² | 0.01 a 200000 |  |
| Que se parezca en | `objetivo` |  | Todo el caudal (KGE), Los meses altos (NSE) |  |
| Parte de la serie para calibrar | `parte` | % | 20 a 100 |  |
| Simulaciones de la búsqueda | `evaluaciones` |  | 200 a 200000 |  |
| Mes del primer dato | `mes_inicial` |  | 1 a 12 |  |
| Meses de calentamiento | `calentamiento` | meses | 0 a 120 |  |

**Supone.** La cuenca es un solo elemento.

**Límites.** Paso mensual: no da crecidas. Pide lluvia y ETP sin huecos.

**Fuentes.** Témez, J. R. (1977). Modelo matemático de transformación precipitación-aportación. ASINEL, Madrid. Gupta, H. V., Kling, H., Yilmaz, K. K. y Martinez, G. F. (2009). Decomposition of the mean squared error and NSE performance criteria. J. Hydrol., 377, 80-91. [doi:10.1016/j.jhydrol.2009.08.003](https://doi.org/10.1016/j.jhydrol.2009.08.003)

<h3 id="mod-lutz-scholz">Lutz Scholz: caudales mensuales de la sierra</h3>

Caudal de cada mes desde la lluvia, con coeficientes para la sierra peruana. Muy usado en cuencas sin aforos.

`mod.lutz_scholz`, versión 1.0

**Ecuación.** CM = PE + G − A

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Año promedio, de enero a diciembre | `anio` |  | Lluvia (mm), ETP (mm) |  |
| Área de la cuenca | `area` | km² | 0.01 a 200000 |  |
| Coeficiente de escorrentía | `coeficiente` |  | Turc y Pike, Misión Alemana, Déficit de escurrimiento, Lo doy yo |  |
| Coeficiente de escorrentía | `C` |  | 0.01 a 0.99 |  |
| La cuenca se seca | `agotamiento` |  | A velocidad media, Muy rápido: más de 10 °C y poca vegetación, Rápido, Despacio: pastos y suelos que guardan agua, Lo doy yo |  |
| Coeficiente de agotamiento | `a` | 1/día | 0.0005 a 0.1 |  |
| Agua que guarda la cuenca | `retencion` | mm/año | 0 a 300 |  |
| Cuándo se guarda el agua, como en | `region` |  | Cusco, Junín, Huancavelica, Cajamarca |  |
| Lluvia de cada mes, para toda la serie | `lluvia` | mm | 0 a 5000 | opcional |
| Mes del primer dato | `mes_inicial` |  | 1 a 12 |  |
| Variación al azar | `azar` |  | No, Sí, como en el método original |  |

**Supone.** El agua que se guarda en un año sale en el mismo año. La relación del año promedio vale para todos los meses de la serie.

**Límites.** Se hizo para la sierra, sobre los 3000 m: en la costa y en cuencas secas no está comprobado. Paso mensual: no da crecidas. Compruébelo con aforos, aunque sean pocos.

**Fuentes.** Scholz, L. (1980). Generación de caudales mensuales en la sierra peruana. Programa Nacional de Pequeñas y Medianas Irrigaciones, Plan MERIS II, Lima. Pike, J. G. (1964). The estimation of annual run-off from meteorological data in a tropical climate. J. Hydrol., 2, 116-123. [doi:10.1016/0022-1694(64)90022-8](https://doi.org/10.1016/0022-1694(64)90022-8)

<h3 id="mod-sin-aforo">Caudal sin estación de aforo</h3>

Genera el caudal diario desde la lluvia y la ETP cuando nadie lo ha medido, con una banda que dice cuánto puede fallar.

`mod.sin_aforo`, versión 1.0

**Ecuación.** Q = GR4J(P, ETP, X), con X en los intervalos publicados

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Series diarias | `series` |  | Lluvia (mm), ETP (mm) |  |
| Fecha del primer día (AAAAMMDD) | `inicio` |  | 1.50001e+07 a 2.30012e+07 |  |
| Área de la cuenca | `area` | km² | 0.01 a 200000 |  |
| Qué sabe del caudal | `saber` |  | Nada, El caudal medio del año, El caudal medio de cada mes, Parámetros de cuencas vecinas |  |
| Caudal medio del año | `q_medio` | m³/s | 1e-06 a 1e+06 |  |
| Caudal medio de cada mes, de enero a diciembre | `q_meses` | m³/s | lista |  |
| Puede apartarse hasta | `tolerancia` | % | 1 a 100 |  |
| Cuencas vecinas calibradas con GR4J | `vecinas` |  | X1 (mm), X2 (mm/día), X3 (mm), X4 (días), Peso |  |
| Agua que puede entrar de otra cuenca | `ganancia` | % de la lluvia | 0 a 100 |  |
| Juegos de parámetros | `muestras` |  | 200 a 100000 |  |
| Días de la serie que se repiten antes de empezar | `calentamiento` | días | 0 a 7300 |  |

**Supone.** La cuenca es un solo elemento. Los parámetros caen donde caen 8 de cada 10 cuencas de la publicación: X1 de 100 a 1200 mm, X2 de −5 a 3 mm/día, X3 de 20 a 300 mm y X4 de 1.1 a 2.9 días.

**Límites.** No reemplaza a una estación: sirve para tener un orden de magnitud y una serie completa. En cuencas secas y sin un caudal de apoyo puede equivocarse varias veces. No cuenta captaciones, reservorios ni trasvases. No cuenta la nieve. Los picos de un día no están comprobados: para diseñar use el estudio de crecidas. Contra la estación Antapucro, en el río Lurín, dio el volumen cuando se conocía la media del año, pero no acertó el día a día (KGE cercano a cero o negativo).

**Fuentes.** Perrin, C., Michel, C. y Andréassian, V. (2003). Improvement of a parsimonious model for streamflow simulation. J. Hydrol., 279, 275-289. [doi:10.1016/S0022-1694(03)00225-7](https://doi.org/10.1016/S0022-1694(03)00225-7) Oudin, L., Andréassian, V., Perrin, C., Michel, C. y Le Moine, N. (2008). Spatial proximity, physical similarity, regression and ungaged catchments. Water Resour. Res., 44, W03413. [doi:10.1029/2007WR006240](https://doi.org/10.1029/2007WR006240) Blöschl, G., Sivapalan, M., Wagener, T., Viglione, A. y Savenije, H. (eds.) (2013). Runoff prediction in ungauged basins. Cambridge University Press. [doi:10.1017/CBO9781139235761](https://doi.org/10.1017/CBO9781139235761)

<h3 id="mod-ecuacion">Ajustar mi ecuación</h3>

Halla los coeficientes de una ecuación que usted escribe y dice cuánto se puede confiar en ellos.

`mod.ecuacion`, versión 1.0

**Ecuación.** mín Σ[y − f(x; a, b, …)]²

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Ecuación | `ecuacion` |  | ecuaciones, una por renglón |  |
| Datos | `datos` |  | x1, x2, x3, x4, x5, y |  |
| Valores de partida | `partida` |  | ecuaciones, una por renglón | opcional |
| Remuestreos | `remuestreos` |  | 0 a 5000 |  |

**Supone.** El error está en y, no en las x.

**Límites.** Con muchos coeficientes y pocos datos, cualquier ecuación parece buena: mire el R² con filas que no se usaron.

**Fuentes.** Marquardt, D. W. (1963). An algorithm for least-squares estimation of nonlinear parameters. J. SIAM, 11, 431-441. [doi:10.1137/0111030](https://doi.org/10.1137/0111030) Efron, B. y Tibshirani, R. (1993). An Introduction to the Bootstrap. Chapman & Hall.

<h3 id="mod-formula">Incertidumbre de mi fórmula</h3>

Cuánto puede variar el resultado de una fórmula suya y qué dato lo causa.

`mod.formula`, versión 1.0

**Ecuación.** Y = f(X₁, X₂, …), con cada X al azar

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Fórmula | `ecuacion` |  | ecuaciones, una por renglón |  |
| Variables, una por renglón | `variables` |  | ecuaciones, una por renglón |  |
| Muestras | `muestras` |  | 200 a 200000 |  |
| Límite que no debe pasar | `limite` |  | -1e+12 a 1e+12 | opcional |

**Supone.** Las variables no dependen unas de otras.

**Límites.** El resultado vale lo que valgan las distribuciones que ponga.

**Fuentes.** Saltelli, A. et al. (2010). Variance based sensitivity analysis of model output. Comput. Phys. Commun., 181, 259-270. [doi:10.1016/j.cpc.2009.09.018](https://doi.org/10.1016/j.cpc.2009.09.018)

<h3 id="mod-control">Control de lluvia y caudal</h3>

Dice si la lluvia y el caudal cuadran entre sí antes de calibrar un modelo.

`mod.control`, versión 1.0

**Ecuación.** C = ΣQ/ΣP;  E/P = 1 + φ − (1 + φ^ω)^(1/ω)

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Series diarias | `series` |  | Lluvia (mm), ETP (mm), Observado (m³/s) |  |
| Área de la cuenca | `area` | km² | 0.01 a 200000 |  |
| Primer día, AAAAMMDD | `inicio` |  | 1.50001e+07 a 2.30012e+07 |  |
| Mes en que empieza el año hidrológico | `mes_inicial` |  | 1 a 12 |  |

**Supone.** En un año entero, el agua guardada cambia poco frente a la que llueve.

**Límites.** Un balance que cuadra no prueba que los datos sean buenos.

**Fuentes.** Fu, B. P. (1981). On the calculation of the evaporation from land surface. Sci. Atmos. Sin., 5, 23-31. Zhang, L. et al. (2004). A rational function approach for estimating mean annual evapotranspiration. Water Resour. Res., 40, W02502. [doi:10.1029/2003WR002710](https://doi.org/10.1029/2003WR002710)

## Hidrología

<h3 id="hid-vecinas">Caudal desde cuencas vecinas</h3>

Estima el caudal medio y la curva de duración de un punto sin aforo con varias estaciones cercanas, y mide cuánto yerra.

`hid.vecinas`, versión 1.0

**Ecuación.** Q = Σ[Qi·(A/Ai)ⁿ·(P/Pi)/dᵖ]/Σ(1/dᵖ)

| Dato | Clave | Unidad | Intervalo | |
|---|---|---|---|---|
| Estaciones | `estaciones` |  | Este (m), Norte (m), Área (km²), Lluvia anual (mm), Caudal medio (m³/s), Q10 (m³/s), Q50 (m³/s), Q75 (m³/s), Q90 (m³/s), Q95 (m³/s) |  |
| Este del punto | `este` | m | -1e+07 a 1e+07 |  |
| Norte del punto | `norte` | m | -1e+07 a 1e+08 |  |
| Área en el punto | `area` | km² | 0.01 a 1e+06 |  |
| Lluvia media anual en el punto | `lluvia` | mm | 0.1 a 20000 |  |
| Exponente del área | `exponente` |  | 0.3 a 1.2 |  |
| Potencia de la distancia | `potencia` |  | 0 a 6 |  |

**Supone.** Las cuencas se parecen en relieve, suelo y uso.

**Límites.** Las tomas y los embalses de las estaciones se trasladan con ellas.

**Fuentes.** Blöschl, G. et al. (eds.) (2013). Runoff Prediction in Ungauged Basins. Cambridge University Press. [doi:10.1017/CBO9781139235761](https://doi.org/10.1017/CBO9781139235761)

## Terreno y cuenca

`geo.cuenca`, versión 1.0. No es un formulario: se usa desde el mapa.

1. **Paso a UTM.** Si el terreno está en grados se remuestrea con interpolación bilineal a la zona de su centro.
2. **Relleno.** Relleno por prioridad: los hoyos suben hasta su nivel de rebose.
3. **Dirección.** D8: el agua va a la vecina de mayor pendiente sobre el terreno relleno. En los llanos sigue el camino del relleno, que siempre llega a una salida.
4. **Cuenca.** Todas las celdas que drenan a la salida.
5. **Pendiente.** Método de Horn, celda por celda, sobre el terreno sin rellenar.
6. **Cauce principal.** El recorrido más largo hasta la salida.
7. **Red.** Celdas que juntan más área que el umbral, con orden de Strahler.
8. **Perímetro.** Se dan dos: por los bordes de las celdas y suavizado con una media móvil de siete vértices.

**Límites.** D8 no reparte el agua en laderas abiertas. En terreno muy plano la red puede salir en líneas paralelas. Un puente o una presa en el terreno desvía el cauce: revise la red contra una imagen.

**Fuentes.** Barnes, R., Lehman, C. y Mulla, D. (2014). Priority-flood. Computers & Geosciences, 62, 117-127. [doi:10.1016/j.cageo.2013.04.024](https://doi.org/10.1016/j.cageo.2013.04.024) O'Callaghan, J. F. y Mark, D. M. (1984). The extraction of drainage networks from digital elevation data. Comput. Vis. Graph. Image Process., 28, 323-344. Horn, B. K. P. (1981). Hill shading and the reflectance map. Proc. IEEE, 69, 14-47. Strahler, A. N. (1957). Quantitative analysis of watershed geomorphology. Trans. Am. Geophys. Union, 38, 913-920.
