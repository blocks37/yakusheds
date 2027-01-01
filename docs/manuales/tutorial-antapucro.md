# Tutorial: la cuenca del río Lurín en Antapucro

En este tutorial hará un estudio hidrológico completo, desde archivos sueltos hasta el informe. Usa datos reales del río Lurín, en Lima. Cada paso dice qué pulsar, qué debe salir y qué significa.

**Tiempo:** unos 30 minutos si lee todo; 10 si solo sigue los pasos.

**Al terminar sabrá:**

- delimitar una cuenca y leer su morfología;
- revisar una serie de lluvia y una de caudal;
- calcular las crecidas de 2 a 500 años y saber cuánto creerles;
- calibrar un modelo con caudales medidos y comprobarlo;
- sacar las láminas y el informe.

## Antes de empezar

1. Instale el programa. Vea [Instalación](instalacion.md).
2. Baje los datos del tutorial desde la [página del programa](https://blocks37.github.io/yakusheds/#descargar) y descomprímalos en su computadora.

Dentro hay cinco carpetas. En este tutorial se usa la primera; las demás sirven para seguir practicando.

| Carpeta | Qué trae |
|---|---|
| **1 Para empezar** | Los tres archivos del tutorial |
| **2 Mas datos** | Puntos, estaciones, otra estación de aforo |
| **3 Los 157 metodos** | Un libro con los datos y el resultado de cada método |
| **4 Proyecto listo** | El estudio ya hecho, para comparar |
| **5 Resultados esperados** | Las láminas y el informe en PDF |

### El caso

El río Lurín nace a más de 5000 metros, en la sierra de Huarochirí, y llega al mar al sur de Lima. En **Antapucro**, a unos 1000 metros de altitud, el SENAMHI mide su caudal. Por encima de ese punto está casi toda el agua del río: abajo prácticamente no llueve.

Queremos saber tres cosas:

1. Cómo es la cuenca que llega a Antapucro.
2. Qué caudal trae una crecida de 100 años.
3. Si un modelo puede reproducir el caudal de cada día desde la lluvia.

### Los tres archivos

| Archivo | Qué es | Detalle |
|---|---|---|
| **Terreno SRTM del rio Lurin.tif** | Las alturas del terreno | Una celda cada 30 m. 2877 × 1969 celdas |
| **Antapucro - datos diarios.xlsx** | Una fila por día, de 1981 a 2025 | Lluvia, temperatura máxima y mínima, evapotranspiración y caudal |
| **Lluvia maxima anual - parte alta.csv** | El día más lluvioso de cada año | 45 años, de 1981 a 2025 |

Por qué hay dos lluvias: la diaria es el **promedio de toda la cuenca** y sirve para los caudales. La máxima anual es la de **un solo lugar de la parte alta**, donde llueve más, y sirve para las crecidas. Usar la primera para crecidas da valores muy bajos.

En este caso las dos salen de PISCOp, una malla de lluvia de todo el Perú, porque no hay un pluviómetro con tantos años. En un proyecto suyo, use los máximos de una estación.

## Paso 1. Abrir los archivos

![Inicio, con el botón Elegir archivos](../imagenes/inicio.webp)

1. Abra YakuSheds. En **Inicio**, pulse **Elegir archivos…** (1).
2. Entre a la carpeta **1 Para empezar** y elija los tres archivos a la vez, con la tecla Ctrl. También puede arrastrarlos juntos a la ventana.

**Debe salir** el mapa del terreno y, a la izquierda, seis series (1):

![El terreno y las seis series](../imagenes/abiertos.webp)

- Lluvia, mm
- Temperatura máxima y mínima, °C
- Evapotranspiración, mm
- Caudal, m³/s
- Lluvia máxima anual - parte alta, mm

El programa leyó los títulos de las columnas y reconoció cada una. En el mapa, el verde es lo más bajo y el blanco lo más alto. La esquina gris azulada es el mar.

## Paso 2. Delimitar la cuenca

La cuenca es todo el terreno cuya agua pasa por un punto. Ese punto es la **salida**: aquí, la estación Antapucro.

1. En la hoja **Cuenca**, pulse **Por coordenadas…** (2 en la figura de arriba).
2. Escriba Este **322905** y Norte **8669475**. Pulse **Aceptar**.

![Las coordenadas de Antapucro](../imagenes/coordenadas.webp)

En un trabajo suyo puede hacer clic en el río con **Punto de salida**. Junto al cursor verá cuántos km² llegan a cada punto: así sabe que está sobre el cauce y no al lado.

**Debe salir:**

![La cuenca delimitada](../imagenes/cuenca.webp)

| Medida | Valor | Qué dice |
|---|---:|---|
| Área | 951.53 km² | CAMELS-PE publica 950.4 para la misma estación. Coinciden |
| Altitud media | 3497 m | Cuenca de sierra: la mitad está por encima de 3592 m |
| Altitud mínima y máxima | 1003 y 5260 m | Más de 4200 m de desnivel |
| Pendiente media | 44.39 % | Laderas muy fuertes: el agua baja rápido y arrastra suelo |
| Índice de compacidad | 1.468 | Alargada. La crecida llega más repartida que en una redonda |
| Tiempo de concentración | 14.78 h | Lo que tarda el agua del punto más lejano |

> **Si el área le sale muy distinta**, el punto cayó fuera del río. Pulse la × junto a la cuenca y repita.

Guarde ahora el proyecto con **Ctrl+S**. Le servirá para volver a cualquier paso.

### Mirar la cuenca por todos lados

Pulse **En 3D**. Arrastre para girar. Se ve el valle angosto por donde baja el río y cómo se abre hacia la parte alta.

![La cuenca en 3D](../imagenes/tres-d.webp)

Pulse **Morfología** para ver todas las medidas y sus figuras.

![La morfología](../imagenes/morfologia.webp)

- **Curva hipsométrica.** Dice qué parte de la cuenca está por encima de cada altura. Aquí, el 37 % está por encima de los 4000 m.
- **Área por altitud.** La barra más alta está cerca de los 4600 m. Ahí llueve más que abajo.
- **Tiempo de concentración.** En las tablas están las fórmulas, una por una. Van de 5 a 18 horas, y un asterisco marca las que se dedujeron en cuencas de otro tamaño. El programa usa la mediana de las demás; usted puede usar otra si conoce el río.

## Paso 3. Revisar las series

Un cálculo no es mejor que sus datos. Antes de calcular, mírelos.

### La lluvia

En la hoja **Series**, haga clic en **Lluvia, mm**.

![La serie de lluvia](../imagenes/series.webp)

| Cifra | Valor | Qué dice |
|---|---:|---|
| Días | 16 436 | 45 años completos |
| Sin dato | 0 % | No hay huecos |
| Media de cada año | 353.1 mm | Cuenca seca |
| Máximo | 20.93 mm | Bajo para un día de tormenta |

**La franja amarilla es importante.** Dice que esta lluvia parece el promedio de un área: llueve casi todos los días y poco. Es verdad: viene de PISCO, una malla de todo el Perú. Sirve para los caudales. Para las crecidas usaremos la otra serie.

Baje para ver el régimen de cada mes. El 86 % de la lluvia cae entre diciembre y marzo.

### El caudal

Haga clic en **Caudal, m³/s**.

![La serie de caudal](../imagenes/serie-caudal.webp)

| Cifra | Valor | Qué dice |
|---|---:|---|
| Sin dato | 79.2 % | Hay caudal medido solo desde setiembre de 2014 |
| Media | 4.962 m³/s | De los 3418 días medidos |
| Máximo | 80.07 m³/s | Marzo de 2017, El Niño costero |
| Mínimo | 0 m³/s | Hay días sin agua en el río |

El programa avisa que hay menos de ocho años completos y por eso no busca tendencias. Hace bien: con tan pocos años, una tendencia no dice nada.

## Paso 4. Calcular las crecidas

Ahora la segunda pregunta: qué caudal trae una crecida de 100 años.

### Llenar los datos

Vaya a la hoja **Crecidas**.

![Los datos de la crecida](../imagenes/crecidas-datos.webp)

1. **Serie:** ya está elegida la lluvia máxima anual. No use la diaria.
2. **Cómo se leyó:** elija **A hora fija (× 1.13)**. Los pluviómetros con que se hizo esa lluvia se leen una vez al día, así que una tormenta que pasa por la hora de lectura queda partida en dos. El 1.13 lo corrige.
3. **Número de curva:** déjelo vacío. Como hay caudales medidos, el programa lo halla.
4. Pulse **Calcular todo**.

![Las opciones de lectura](../imagenes/como-se-leyo.webp)

Lo demás viene puesto: el área y el tiempo de concentración son los de la cuenca; la tormenta dura 24 horas.

### Leer el resultado

![El resultado de las crecidas](../imagenes/crecidas.webp)

| Periodo de retorno | Caudal, m³/s | Probabilidad en un año |
|---:|---:|---:|
| 2 años | 21.75 | 50 % |
| 5 años | 59.99 | 20 % |
| 10 años | 95.1 | 10 % |
| 25 años | 152.2 | 4 % |
| 50 años | 206.1 | 2 % |
| **100 años** | **270.4** | **1 %** |
| 200 años | 346.5 | 0.5 % |
| 500 años | 467.1 | 0.2 % |

Lea lo que dicen los renglones de abajo, porque ahí está cómo se llegó:

1. Con 100 años de periodo de retorno llueven 46.53 mm y escurren 15.82 mm. El suelo se queda con dos tercios.
2. La lluvia se multiplicó por 1.13. Los caudales medidos, que son medias de un día, se multiplicaron por 1.34 para estimar el pico.
3. **El aviso:** solo hay 10 años de caudal medido. Hasta 10 años de periodo de retorno, el cálculo se apoya en mediciones. De ahí en adelante es extrapolación.
4. Con un número de curva de **83.9**, la tormenta de 10 años da el caudal medido de 10 años. Pulse **Usar 83.9** para guardarlo en el proyecto.

### Las figuras

![Los hidrogramas](../imagenes/hidrogramas.webp)

- **Hidrogramas por periodo de retorno.** El caudal sube en unas 10 horas y baja más despacio. El pico llega a las 22 horas del inicio de la tormenta.
- **Crecida de 500 años.** Arriba, la lluvia de cada hora: en azul la que cae, en naranja la que escurre. Al principio todo se infiltra.
- **Caudal máximo por método.** Compara tres caminos. Para 100 años, el hidrograma da 270 m³/s; los caudales medidos, extrapolados, 212; y la fórmula racional, 661. La racional supone que llueve igual en toda la cuenca a la vez: en 951 km² eso no pasa, y por eso exagera.
- **Logística generalizada.** Es la distribución que mejor se ajustó a los 45 máximos. La banda celeste se abre mucho a la derecha: esa es la incertidumbre de hablar de 500 años con 45 de datos.

> **Para un proyecto real.** El caudal de 100 años de este ejercicio depende de una lluvia de malla y de solo 10 años de aforo. Compare con estaciones cercanas y con huellas de crecidas antes de diseñar.

### Ver las ecuaciones

Pulse la pestaña **Paso a paso**, a la derecha. Elija arriba qué cálculo quiere ver. Cada ecuación sale con sus números.

![Paso a paso](../imagenes/paso-a-paso.webp)

## Paso 5. Calibrar un modelo

La tercera pregunta: ¿puede un modelo dar el caudal de cada día desde la lluvia?

**Calibrar** es buscar los parámetros con que el modelo se parece más a lo medido. **Comprobar** es ver si acierta en años que no usó. Lo segundo es lo que vale.

### Llenar los datos

Vaya a la hoja **Caudales**.

![Los datos de los modelos](../imagenes/caudales-datos.webp)

1. Las tres series vienen puestas.
2. Deje marcados **GR4J**, **GR6J** y **HBV**.

Baje hasta **Ajuste**:

![El periodo de calibración](../imagenes/caudales-periodo.webp)

1. En **Que se parezca en**, elija **Un punto medio (KGE de raíces)**. Así pesan igual las crecidas y el estiaje.
2. En **Calibrar desde** escriba **01/09/2018** y en **Calibrar hasta**, **31/08/2022**. Son los cuatro años que mejor sirven para acertar en los demás. El año hidrológico empieza en setiembre.
3. Pulse **Calibrar y calcular**. Tarda unos segundos.

![Las opciones del ajuste](../imagenes/objetivo.webp)

### Leer el resultado

![El resultado de la calibración](../imagenes/caudales.webp)

| Modelo | KGE en la comprobación | Qué hacer |
|---|---:|---|
| GR4J | 0.259 | No adoptar |
| GR6J | 0.396 | No adoptar |
| **HBV** | **0.696** | Es el que sirve |

1. **El KGE** va de menos infinito a 1. Un 1 es perfecto. Por debajo de 0.5 el programa no recomienda usar el modelo.
2. **Usar este caudal en el proyecto** pasa el caudal de HBV a las series, marcado como simulado. Así tiene 45 años de caudal en vez de los 3418 días medidos.
3. **Caudal observado y simulado.** Lo que está entre las dos líneas de puntos es la calibración. Lo de afuera, la comprobación.

Que dos modelos fallen está bien: por eso se prueban varios.

![Dispersión y curvas de duración](../imagenes/duracion.webp)

- **HBV contra lo observado.** Cada punto es un día. Si está sobre la diagonal, acertó. Aquí hay mucha dispersión en los caudales altos: el modelo acierta mejor el conjunto que un día cualquiera.
- **Curvas de duración.** La línea negra es lo medido. HBV la sigue casi todo el tiempo. GR4J y GR6J dan demasiada agua en el estiaje.

> **Mire el verano de 2023.** Todos los modelos dan el doble o más de lo que midió el río. La estación de Antioquía, aguas arriba, dice lo mismo que Antapucro: la sospecha cae sobre la lluvia de ese verano. Cuando un modelo falla, el error puede estar en el dato.

## Paso 6. Las láminas

Vaya a la hoja **Láminas**.

![Las láminas](../imagenes/laminas.webp)

1. A la derecha, marque las que quiere: ubicación y red, altitudes, pendientes, subcuencas, isócronas.
2. Pulse **Empresa y logo** y llene el cajetín.
3. Pulse **Guardar en un PDF…**.

![El cajetín](../imagenes/cajetin.webp)

Al imprimir, elija **tamaño real** o 100 %. Con «ajustar a la página» la escala deja de ser la que dice la lámina.

## Paso 7. El informe

Vaya a la hoja **Informe**.

![El informe](../imagenes/informe.webp)

Lo que ve es lo que se guarda. Pulse **PDF** para entregarlo o **Word** para seguir editándolo. Trae la cuenca, las crecidas, los caudales, las ecuaciones con sus números y las referencias.

Compare con los archivos de la carpeta **5 Resultados esperados**.

**Ya terminó el estudio.** Para repetirlo con su propia cuenca necesita lo mismo: un terreno, una serie diaria y los máximos de un pluviómetro.

## Si quiere seguir practicando

Están en la carpeta **2 Mas datos**.

### Varios puntos a la vez

En **Cuenca, Varios puntos…**, pulse **Traer de un CSV…** y abra **Puntos de salida**. Pulse **Delimitar todos**.

![Tres puntos del río Lurín](../imagenes/puntos.webp)

**Debe salir:** 1582.3 km² hasta el mar, 950.9 en Antapucro y 805.2 en Antioquía.

### Interpolar la lluvia con la altitud

En **Series, Estaciones…**, pulse **Importar CSV…** y abra **Lluvia media anual - 20 celdas PISCO**. En **Para interpolar**, elija **Gradiente con la altitud y residuos**. Pulse **Interpolar**.

![La lluvia aumenta con la altitud](../imagenes/estaciones.webp)

**Debe salir:** 372 mm de media en la cuenca y 19.3 mm más por cada 100 m de altitud (R² de 0.87).

### Una presa en la salida

En **Balance, Embalse en el terreno**, escriba **60** en la altura y pulse **Calcular otra vez**.

![Una presa de 60 metros](../imagenes/embalse.webp)

**Debe salir:** 77.04 ha de espejo de agua y 17.78 hm³ de volumen. Es un ejercicio con el terreno de 30 m, no el estudio de una presa.

### Sin estación de aforo

En **Caudales**, cambie **Caudal medido** a **No hay: generarlo**. En **Conozco** elija **La media del año** y escriba **4.9**. Pulse **Generar el caudal**.

![Caudal generado desde la lluvia](../imagenes/generado.webp)

Salen 4.96 m³/s de media. El programa avisa que tuvo que multiplicar la lluvia por 2.19 para llegar a ese volumen. Es otra señal de que la lluvia de la malla está subestimada en la parte alta.

### Los 157 métodos

El libro **Entradas y resultados de los 157 metodos**, en la carpeta **3 Los 157 metodos**, trae los datos de cada método y lo que debe salir. Escriba en la columna amarilla lo que le salió: la de al lado dice si coincide. Son ejercicios, no mediciones.

### La prueba automática

Haga doble clic en **Probar YakuSheds.bat**. El programa se abre solo, pasa por todas sus páginas unos minutos y se cierra. No toque la ventana mientras trabaja. El resultado queda en la carpeta **Resultado en mi PC** y debe decir «Recorrido correcto».

## Errores comunes

| Qué pasó | Por qué | Qué hacer |
|---|---|---|
| El área salió de pocos km² o de cero | El punto cayó en una ladera | Borre la cuenca y mire el área junto al cursor antes de hacer clic |
| Las crecidas salieron muy bajas | Usó la lluvia diaria promedio | Elija la lluvia máxima anual en **Serie** |
| Solo salió la lluvia, sin caudal | Falta **Cómo se leyó** | Elija una opción y calcule otra vez |
| El número de curva no salió solo | Hay menos de ocho años de caudal | Escríbalo o pulse **Estimarlo por uso del suelo…** |
| Su KGE no es igual al de aquí | Cambió las fechas, el objetivo o los modelos | Repita con los datos del paso 5 |
| La fecha no se acepta | Va en día/mes/año | 01/09/2018 |

## Cuánto creer en estos resultados

- **La cuenca** es lo más seguro: el área coincide con la publicada dentro del 0.2 %.
- **Las crecidas hasta 10 años** se apoyan en mediciones. Más allá son extrapolación.
- **HBV** reproduce bien el conjunto de los años y mal algunos veranos. El detalle está en [Calibración con aforos](calibracion-lurin.md).
- **Un solo río no prueba un programa.** Antes de usarlo en un estudio, compruebe los modelos en su cuenca.

## De dónde salen los datos

| Dato | Fuente | Licencia |
|---|---|---|
| Terreno | NASA JPL (2013), SRTMGL1, desde OpenTopography | Sin restricciones |
| Lluvia, clima y caudal diarios | Llauca y otros (2026), CAMELS-PE 2.0, [doi:10.5281/zenodo.23890227](https://doi.org/10.5281/zenodo.23890227). El caudal lo midió el SENAMHI | CC BY 4.0 |
| Lluvia máxima anual y lluvia por celda | Calculadas de PISCOp 3.0 (Gutiérrez y Lavado-Casimiro, 2026) | GPL 3.0 o posterior |
| Ejercicios de los 157 métodos | Del propio programa | Apache 2.0 |

**Un aviso sobre PISCOp.** En la desembocadura del Lurín hay una celda con 213 mm al año. No es creíble para la costa de Lima. No está en la cuenca de Antapucro ni en el archivo de las 20 celdas.
