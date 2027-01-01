# Manual de la interfaz

Este manual explica cada parte de la ventana: qué hace cada botón, qué significa cada dato y cómo leer lo que sale. Está en el mismo orden que las hojas del programa.

Si es su primera vez, empiece por el [Tutorial del río Lurín](tutorial-antapucro.md). Ahí se hace un estudio completo, paso a paso, con datos reales. Vuelva aquí cuando quiera saber qué es un botón o un parámetro.

Versión 0.7.0. Autor: Juan Pablo Sebastián Chavarría Castillo.

## La ventana

![La ventana con sus partes numeradas](../imagenes/ventana.webp)

| | Parte | Para qué sirve |
|---|---|---|
| 1 | Accesos rápidos | Nuevo, abrir, guardar, deshacer y rehacer. Al centro, el nombre del proyecto y si está guardado |
| 2 | Buscador | Escriba lo que quiere hacer. Encuentra cualquier orden o método (Ctrl+K) |
| 3 | Hojas | Inicio, Cuenca, Series, Crecidas, Caudales, Balance, Métodos, Láminas, Informe y Ver. Siguen el orden del trabajo |
| 4 | Cinta | Los botones de la hoja elegida, en grupos. Ctrl+F1 los esconde |
| 5 | Panel izquierdo | Explorador, Guía y Capas |
| 6 | Centro | El mapa, o las figuras y tablas del estudio |
| 7 | Gráficos del mapa | Perfil del cauce, curva hipsométrica y área por altitud de la cuenca elegida |
| 8 | Panel derecho | Los datos que usted llena y lo que sale de ellos |
| 9 | Pestañas del panel derecho | Datos, Resultados, Paso a paso, Fuentes y Avisos |
| 10 | Barra de estado | Mensajes, coordenadas, altitud, escala, sistema de coordenadas y botones para esconder paneles |

El orden de trabajo es casi siempre el mismo: **terreno → cuenca → series → crecidas o caudales → láminas e informe**. No hace falta hacerlo todo. Para unas crecidas basta la cuenca y los máximos de lluvia.

### El buscador

Pulse **Ctrl+K** y escriba una palabra. No hace falta saber en qué hoja está cada cosa.

![El buscador con la palabra infil](../imagenes/buscador.webp)

### El panel izquierdo

![Explorador, Guía y Capas](../imagenes/paneles-izquierda.webp)

- **Explorador.** Todo lo que tiene el proyecto: cuencas, series, estudios, datos que comparten los métodos y resultados guardados. Un clic lo abre.
- **Guía.** Qué está hecho y qué falta, en orden. El círculo verde es listo; el triángulo, que falta algo; el signo de pregunta, que todavía no empieza.
- **Capas.** Solo aparece con el mapa. Arriba, qué se ve; abajo, los mapas temáticos con sus datos y las capas que usted agregue.

### El panel derecho

![Las cinco pestañas del panel derecho](../imagenes/paneles-derecha.webp)

- **Datos.** Lo que usted llena antes de calcular. En el mapa se llama **Propiedades** y muestra las medidas de la cuenca.
- **Resultados.** Todos los valores, aunque no estén en las figuras. **Copiar para Excel** los lleva al portapapeles.
- **Paso a paso.** Cada ecuación, la misma con sus números y el resultado.
- **Fuentes.** Qué supone el método, sus límites y la publicación de donde sale.
- **Avisos.** Lo que debe revisar antes de usar el resultado. El número rojo dice cuántos hay.

### Las figuras

Cada figura lleva tres botones arriba a la derecha:

- **▶** la anima: la crecida avanza, los años pasan.
- **Copiar** lleva la imagen o los datos a Word o Excel.
- **Ampliar** la abre a toda la ventana.

Pase el ratón para leer los valores. Haga clic en un nombre de la leyenda para apagar esa serie. Con el botón derecho puede guardar la figura en un archivo.

### Abrir y guardar

![El menú Archivo](../imagenes/archivo.webp)

Todo el trabajo va en un archivo `.yks`. El terreno no va dentro, porque pesa mucho: el proyecto recuerda dónde está. Si lo mueve, el programa avisa que falta: ábralo desde su lugar nuevo.

- **Abrir el ejemplo del río Lurín** carga un estudio completo para mirar.
- **Historial del proyecto** dice qué se hizo y cuándo.
- **Ctrl+Z** deshace, también al borrar una cuenca o una serie.

## Inicio

![Los botones de la hoja Inicio](../imagenes/cinta-inicio.webp)

| Botón | Qué hace |
|---|---|
| **Nuevo, Abrir, Guardar** | El proyecto |
| **Abrir terreno** | Un GeoTIFF con las alturas (Ctrl+T) |
| **Importar series** | Lluvia, temperatura, evapotranspiración, caudal (Ctrl+I) |
| **Ver el ejemplo** | El estudio del río Lurín ya hecho |
| **Cómo deben venir los datos** | Ejemplos de archivos, con plantillas para guardar |
| **Manual de la interfaz** | Este manual (F1). El tutorial está en el menú **Archivo** |

En el centro hay un recuadro para **arrastrar todos sus archivos juntos**: el terreno, las series, un límite en SHP o KML, o un proyecto. El programa reconoce qué es cada uno.

Debajo, **Qué tiene y qué falta** hace la cuenta por usted.

![Inicio con los datos del río Lurín](../imagenes/que-tiene.webp)

- **Listo**: ya está.
- **Opcional**: se puede trabajar sin eso. Si falta, el programa lo calcula o lo avisa.
- **Falta**: sin eso no se puede seguir. Solo la lluvia no puede faltar.

**Calcular todo con lo que hay** corre las crecidas y los caudales de una vez, con los datos que tenga.

## Cuenca

![Los botones de la hoja Cuenca](../imagenes/cinta-cuenca.webp)

| Grupo | Botón | Qué hace |
|---|---|---|
| Terreno | **Abrir terreno** | Abre el GeoTIFF |
| Delimitar | **Punto de salida** | Haga clic en el río donde termina la cuenca (Ctrl+D) |
| | **Por coordenadas…** | Escribe la salida en vez de hacer clic |
| | **Varios puntos…** | Muchas salidas de una vez |
| | **Detalle de los ríos…** | Desde qué área se dibuja un río |
| | **Subcuencas** | Divide la cuenca en sus tributarios |
| Analizar | **Morfología** | Todas las medidas y figuras de la cuenca |
| | **Perfil trazado** | Perfil del terreno por donde usted trace |
| | **Medir** | Distancias y áreas |
| | **Promedio de un ráster…** | Media de otro mapa dentro de la cuenca |
| | **Mapas temáticos** | Los 24 mapas de la cuenca |
| Fondo | **Altitud, Relieve, Curvas de nivel** | Qué se ve debajo |
| | **Mapa base** | Calles, relieve o satélite |
| Vista | **En 3D** | El relieve en tres dimensiones |
| | **Ver la cuenca, Ver todo** | Encuadran el mapa |
| | **Agua en movimiento** | Anima los ríos |
| Seguir | **Exportar la cuenca…** | A GeoPackage, SHP, GeoJSON, KML o KMZ |

### Qué terreno sirve

Un GeoTIFF, un ASCII Grid (`.asc`), un `.hgt` o un `.img` que diga en qué sistema de coordenadas está. Si está en grados, pasa a la zona UTM de su centro. Copernicus GLO-30 y SRTM funcionan bien.

El terreno debe cubrir la cuenca con margen. Si la cuenca toca el borde, el resultado lo avisa.

### Delimitar una cuenca

Con **Punto de salida**, pase el ratón por el mapa. Junto al cursor se ve cuánta área llega a cada punto. Haga clic en el río, donde termina la cuenca.

Con **Por coordenadas…** escriba el este y el norte, o la longitud y la latitud en grados decimales. En el Perú las dos van con signo menos.

![Escribir la salida](../imagenes/coordenadas.webp)

El punto se lleva al río más cercano. El límite, los ríos, la morfología, los tiempos de concentración y el distrito salen solos.

Cada salida nueva agrega una cuenca. Para borrar una, pulse la **×** junto a su nombre o la tecla **Supr**. Con doble clic en el nombre, lo cambia.

### Las herramientas del mapa

Están en la barra de la izquierda del mapa: mover, marcar la salida, medir, perfil, acercar, alejar y encuadrar la cuenca. La rueda del ratón acerca y aleja. **Esc** suelta la herramienta.

### Qué significa cada medida

**Morfología** reúne las medidas y sus figuras.

![La página de morfología](../imagenes/morfologia.webp)

| Medida | Qué dice |
|---|---|
| **Área** | Superficie que junta agua hasta la salida |
| **Perímetro, contorno suavizado** | El que se compara con otros estudios. El borde de las celdas es más largo porque va en escalera |
| **Índice de compacidad** (Gravelius) | 1 es un círculo. Cuanto más alto, más alargada, y la crecida llega más repartida |
| **Factor de forma** | Ancho medio entre longitud. Bajo, cuenca alargada |
| **Circularidad, elongación** | Otras dos formas de medir lo mismo |
| **Altitud media y mediana** | La mitad de la cuenca está por encima de la mediana |
| **Integral hipsométrica** | Cerca de 0.5, cuenca madura. Más alta, joven y con mucho por erosionar. Más baja, vieja |
| **Pendiente media** | Manda en la velocidad del agua y en la erosión |
| **Orden de Strahler** | Cuántas veces se juntan ríos del mismo orden. Depende del detalle de los ríos |
| **Densidad de drenaje** | Kilómetros de río por km². También depende del detalle |
| **Tiempo de concentración** | Horas que tarda en llegar el agua del punto más lejano. Es la mediana de las fórmulas: mire la tabla, porque entre ellas hay mucha diferencia |

### Detalle de los ríos

Un río empieza donde el terreno junta cierta área. El programa la elige según el tamaño de la cuenca. Con un número menor salen más quebradas.

![Área desde la que se dibuja un río](../imagenes/detalle-rios.webp)

El orden de Strahler y la densidad de drenaje cambian con ese número. Indíquelo en sus informes.

### Varios puntos de una vez

Sirve para los cruces de una carretera, tomas o estaciones. Escriba, pegue o traiga de un CSV un punto por renglón: nombre, este, norte.

![Lista de puntos](../imagenes/puntos-lista.webp)

**Buscar el río hasta** es la distancia máxima a la que cada punto se mueve para caer en un cauce. De cada uno salen el área, el cauce, el tiempo de concentración y las pendientes.

![Resultado de los puntos](../imagenes/puntos.webp)

Mire la columna **Se movió al río**. Si se movió mucho, puede haber caído en otro cauce. Si ya calculó las crecidas, sale también el caudal de cada punto, con la misma lluvia y el mismo número de curva.

### Mapas temáticos

![Seis de los 24 mapas](../imagenes/tematicos.webp)

| Grupo | Mapas |
|---|---|
| Relieve | Altitud, bandas de altitud, pendiente, clases de pendiente, orientación, curvatura en el perfil y en planta |
| Red | Subcuencas, unidades de Pfafstetter, distancia a la salida, isócronas, altura sobre el río |
| Flujo | Área que drena por D8, D-infinito y flujo múltiple, índice de humedad, potencia del flujo |
| Erosión | Factor LS y pérdida de suelo por RUSLE |
| Balance del agua | Lluvia, evapotranspiración real y escorrentía anuales |
| Embalse | Embalse en la salida |
| Otros | Un mapa suyo: SSEBop, MOD16, GLEAM, PISCO, suelos |

Al elegir uno, sus datos y su tabla aparecen en **Capas**. Ahí se cambia la opacidad, se calcula otra vez con otros datos y se guarda en GeoTIFF. Cada mapa se ve en planta y en 3D, y puede ir en una lámina.

**Las isócronas** reparten el tiempo de concentración según el recorrido del agua en cada celda. Muestran qué parte de la cuenca aporta a cada hora.

**La altura sobre el río** ayuda a ver zonas bajas. No es un mapa de inundación.

**La escorrentía anual** resta a la lluvia la evapotranspiración real. Cada dato puede ser un número con su altitud y su gradiente, o un ráster. Si no da la evapotranspiración, se calcula con Turc.

![Escorrentía anual](../imagenes/escorrentia.webp)

### En 3D

![La cuenca en tres dimensiones](../imagenes/tres-d.webp)

Arrastre para girar y use la rueda para acercar. Arriba están: qué colores se ven, **Alturas** para exagerar el relieve, **Alrededores**, **Girar** para que dé vueltas sola y **Agua** para ver correr los ríos.

### Mapa base

Pone debajo calles, relieve o imagen de satélite. Necesita internet la primera vez; lo que ya vio queda guardado. **Otra dirección de teselas…** acepta un servicio propio.

### Capas propias y límites

En **Capas, Agregar…** abra SHP, GeoPackage, GeoJSON, KML o KMZ. Si tiene puntos, dice cuántos caen dentro de la cuenca.

**Límites políticos (INEI)** dibuja provincias y distritos. Son de referencia: no sirven para demarcar.

### Sistema de coordenadas

Haga clic en el nombre del sistema, en la barra de estado.

![Cambiar el sistema de coordenadas](../imagenes/sistema.webp)

Puede elegir WGS 84, Peru96 o PSAD56 en las zonas 17, 18 y 19, o cualquier código EPSG en metros. Las cuencas se trazan otra vez en el mismo lugar. Esto no se deshace con Ctrl+Z, pero puede volver a elegir el anterior.

## Series

![Los botones de la hoja Series](../imagenes/cinta-series.webp)

| Grupo | Botón | Qué hace |
|---|---|---|
| Datos | **Importar series** | Uno o varios CSV o Excel (Ctrl+I) |
| | **Ejemplo de archivo** | Cómo deben venir sus datos |
| | **Pegar máximos anuales** | Año y valor, copiados desde Excel |
| | **Estaciones…** | Tabla de estaciones para ver o interpolar |
| | **Mis fuentes** | Las páginas de donde usted baja sus datos |
| | **Serie de un NetCDF…** | Media de la cuenca en cada fecha |
| | **Corregir un dato…** | Cambia un valor y guarda el motivo |
| | **Aforos** | Correntómetro, flotador, trazador y curva de gasto |
| Revisar | **Completar** | Rellena días sin dato |
| | **Consistencia** | Saltos, doble masa, control de calidad |
| | **Tendencia** | Cambios a lo largo de los años |
| Lluvia y frecuencia | **Lluvia de la cuenca** | Media, Thiessen, gradiente, satélite, clima futuro |
| | **Frecuencia** | Distribuciones y periodos de retorno |
| | **IDF y tormenta** | Intensidades y hietogramas |
| | **Caudales** | Duración, recesión, caudal base y pronóstico |

Con la ventana angosta, los últimos botones de la cinta se ven solo con su icono. Deje el ratón encima para leer el nombre.

### Cómo debe venir el archivo

Un CSV, un texto o un libro de Excel (`.xlsx`). Los títulos de encima se saltan solos.

![Ejemplos de archivo](../imagenes/ejemplo-archivo.webp)

| Formato | Ejemplo |
|---|---|
| Fecha y columnas | `01/09/2015, 0.0, 18.4, 3.2, 0.91` |
| Año, mes y día (SENAMHI) | `2015 9 1 0.0 18.4 3.2` |
| Máximos anuales de lluvia o de caudal | `2012, 35.0` |
| Libros de CAMELS-PE | Tal como se descargan |

- Cuentan como hueco: celda vacía, `NA`, `S/D`, -99, -99.9, -999, -999.9 y -9999.
- Una fecha repetida detiene la importación.
- En los máximos anuales, el título o el nombre del archivo dice si es lluvia o caudal. Si es la media de un día, escríbalo: «Caudal máximo, media del día».

### Cómo reconoce cada columna

Mira el título de la columna, después el nombre del archivo y, si no basta, los valores. Cuando no está seguro, pregunta.

![El programa pregunta qué es cada columna](../imagenes/columnas.webp)

Para cambiar el nombre de una serie o decir qué es, pulse el lápiz junto a ella, en la lista de la derecha.

En los archivos de CAMELS-PE el caudal viene en milímetros por día: el programa pide el área de la cuenca de esa estación y lo pasa a m³/s. El caudal simulado y las columnas de control no entran como si fueran mediciones.

### La página de una serie

![La serie de lluvia](../imagenes/series.webp)

Arriba, las cifras: días, parte sin dato, media de cada año, desviación, mínimo y máximo. Abajo, las figuras: la serie, el régimen de cada mes, el total de cada año, la tendencia y los índices de sequía. En un caudal sale además la curva de duración.

**Si la franja amarilla dice que su lluvia parece el promedio de un área**, tómelo en serio. Una lluvia de PISCO o de otra malla sirve para balances y caudales. Para crecidas de diseño da valores muy bajos: use los máximos de una estación.

### La evapotranspiración es opcional

Si no la trae, se calcula con la temperatura (Oudin). Si la trae y termina antes que la lluvia, los días que faltan se completan con la temperatura, corregida para seguir su serie.

### Corregir un dato

![Corregir un dato](../imagenes/corregir.webp)

El valor de antes, el motivo, quién lo hizo y la fecha quedan en la serie, en el informe y en el paquete del estudio. Si deja vacío **Debe decir**, ese día queda sin dato. Después, vuelva a calcular lo que usaba esa serie.

### Mis fuentes

Las páginas de datos cambian de dirección o dejan de funcionar. Por eso el programa no trae una lista fija: **usted guarda las suyas, con su enlace**.

![Agregar una fuente con su enlace](../imagenes/fuente-nueva.webp)

1. En **Series, Mis fuentes**, elija **Agregar una fuente…**.
2. Escriba el nombre, pegue el enlace y, si quiere, para qué sirve.
3. Desde entonces sale en el menú. Un clic la abre en su navegador.

![El menú con las fuentes guardadas](../imagenes/fuentes-menu.webp)

Quedan en su computadora y sirven para todos sus proyectos. **Cambiar o quitar…** abre la lista completa.

![La lista de fuentes](../imagenes/mis-fuentes.webp)

El programa no descarga nada solo: baje el archivo y arrástrelo a la ventana.

### Estaciones

![La tabla de estaciones](../imagenes/estaciones-tabla.webp)

Pegue desde Excel, importe un CSV o escriba una fila por estación. **En la cuenca** dice cuáles caen dentro. **Terreno** es la altitud que da el terreno: si se aparta mucho de la suya, la coordenada puede estar mal.

| Para interpolar | Cuándo conviene |
|---|---|
| **Distancia inversa** | Pocas estaciones, sin más información |
| **Kriging ordinario** | Diez estaciones o más, bien repartidas |
| **Spline de lámina delgada** | Variables suaves, como la temperatura |
| **Gradiente con la altitud y residuos** | Montaña: la lluvia o la temperatura cambian con la altura |

![Lluvia interpolada con la altitud](../imagenes/estaciones.webp)

Salen la media de la cuenca, el cambio cada 100 m, el R² y el error al quitar una estación cada vez. Ese último número es el que dice cuánto confiar.

### Series de un NetCDF

**Serie de un NetCDF…** saca la media de la cuenca en cada fecha, de un archivo como los de PISCO. Si es diaria, entra como serie del proyecto.

## Crecidas

![Los botones de la hoja Crecidas](../imagenes/cinta-crecidas.webp)

**Crecidas de diseño** hace el estudio completo: máximos anuales, distribución, lluvia de cada periodo de retorno, curvas IDF, tormenta, lluvia que escurre e hidrograma. Los botones de **Por partes** hacen un solo paso, con más opciones.

| Botón | Métodos que reúne |
|---|---|
| **Tiempo de concentración** | Diez fórmulas con sus límites, y por recorridos |
| **Lluvia que escurre** | Número de curva, Horton, Green y Ampt, Philip, Holtan, índices Φ y W |
| **Hidrogramas** | Unitarios de SCS, Snyder, Clark y Nash, ModClark, convolución, curva S |
| **Caudal máximo** | Racional, Témez, Mac Math, Creager y Fuller |
| **Tránsito** | Manning, Muskingum, Muskingum-Cunge, onda cinemática, embalse y vertedero |

### Los datos

| Dato | Qué es | Qué poner |
|---|---|---|
| **Serie** | Los máximos anuales de lluvia, o una lluvia diaria de la que el programa los saca | Los de una estación, no el promedio de un área |
| **Distribución** | La curva que se ajusta a los máximos | «La que mejor se ajuste» compara doce y elige. Si su norma pide una, escójala |
| **Cómo se leyó** | Si el pluviómetro se lee una vez al día o registra de corrido | Casi todas las estaciones convencionales son **A hora fija** |
| **Área, tiempo de concentración** | De la cuenca delimitada | Vienen puestos. Cámbielos si tiene mejores |
| **Número de curva** | Cuánto escurre el suelo. 30 casi nada, 100 todo | Vacío si tiene caudales medidos. Si no, pulse **Estimarlo por uso del suelo…** |
| **Forma** | Cómo se reparte la lluvia en la tormenta | **Bloques alternos** usa su propia IDF. Los tipos SCS son para otras zonas del mundo: el IA y el II son los más usados en proyectos |
| **Duración** | Horas de la tormenta | 24 es lo habitual. No menos que el tiempo de concentración |
| **Intervalo** | Cada cuántos minutos se reparte | Vacío: el programa lo elige |
| **Caudales medidos** | Serie diaria o máximos de cada año | Si no tiene, «No tengo» |

![Las opciones de Cómo se leyó](../imagenes/como-se-leyo.webp)

**Cómo se leyó** cambia mucho el resultado. El día más lluvioso rara vez empieza a las 7 de la mañana, así que una lectura diaria parte la tormenta en dos y da menos. Se corrige con 1.13 (Weiss, 1964). Sin esta respuesta el programa llega hasta la lluvia de diseño y no da un caudal.

### El número de curva

Hay dos caminos:

- **Con caudales medidos**, deje el campo vacío. El programa halla el número con que la tormenta da los caudales máximos medidos. Hacen falta ocho años o más. Si son medias de un día, los lleva al pico con Fuller.
- **Por uso del suelo**, con la tabla TR-55.

![Número de curva por uso del suelo](../imagenes/numero-curva.webp)

Escriba qué parte de la cuenca ocupa cada uso y elija su suelo:

| Grupo | Suelo | Infiltra |
|---|---|---|
| **A** | Arena, grava | Mucho |
| **B** | Franco arenoso | Bastante |
| **C** | Franco arcilloso | Poco |
| **D** | Arcilla, roca o suelo muy delgado | Casi nada |

No hace falta que sume 100: el programa saca la media de lo que escriba y lo avisa. Los valores son para humedad media.

### Lo que sale

![Resultado de las crecidas](../imagenes/hidrogramas.webp)

- **Las tarjetas** dan el caudal de cada periodo de retorno, de 2 a 500 años.
- **Hidrogramas por periodo de retorno**: cómo sube y baja el río en cada crecida.
- **Crecida de 500 años**: la lluvia, la parte que escurre y el caudal.
- **Caudal máximo por método**: compara el hidrograma con la fórmula racional de Témez y con los caudales medidos. Si se separan mucho, busque por qué antes de elegir.
- **La distribución ajustada**, con su banda. La banda ancha de la derecha es la incertidumbre de extrapolar.

Más abajo están la prueba de tendencia, la comparación de distribuciones, las curvas IDF y las tablas.

> **Periodo de retorno.** Una crecida de 100 años no llega cada 100 años: tiene 1 % de probabilidad en cualquier año. En 50 años de vida de una obra, la probabilidad de verla es 39 %. **Frecuencia, Riesgo de falla** hace esa cuenta.

## Caudales

![Los botones de la hoja Caudales](../imagenes/cinta-caudales.webp)

| Botón | Qué hace |
|---|---|
| **Caudales diarios** | El estudio: calibra, comprueba y compara modelos, o genera el caudal sin estación |
| **Simular** | Corre un modelo con parámetros que usted conoce |
| **Calibrar uno** | Un solo modelo, con todas sus opciones, o varios objetivos a la vez |
| **Sin aforos y mensuales** | Lutz Scholz, GR2M, Témez, cuencas vecinas, traslado de caudales |
| **Incertidumbre** | Banda de caudales con GLUE |
| **Sensibilidad** | Qué parámetro pesa más |
| **Mi fórmula** | Incertidumbre de una ecuación suya |
| **Medido contra simulado** | NSE, KGE, sesgo y otros |
| **Curva de duración, Caudal base** | Con cualquier serie de caudal |

### Los modelos

| Modelo | Parámetros | Para qué es bueno |
|---|---:|---|
| **GR4J** | 4 | Punto de partida. Pocos datos |
| **GR5J** | 5 | Mejora el estiaje de GR4J |
| **GR6J** | 6 | El mejor de la familia en caudales bajos |
| **HBV** | 9 | Montaña, suelo y nieve |
| **Sacramento** | 17 | Muchos años de datos buenos |
| **TOPMODEL** | 5 | Laderas húmedas: usa el relieve de la cuenca |
| **Tanques** | 12 | Respuestas lentas y rápidas mezcladas |

Más parámetros no es mejor. Con pocos años, un modelo con muchos parámetros se aprende los errores del dato. Marque varios y deje que la comprobación decida.

### Los datos del ajuste

| Dato | Qué es | Qué poner |
|---|---|---|
| **Lluvia, evapotranspiración, caudal medido** | Las series del proyecto | Vienen puestas. Sin evapotranspiración, se calcula |
| **Área, latitud** | De la cuenca delimitada | Vienen puestas |
| **Que se parezca en** | Qué parte del caudal debe imitar mejor | Ver la tabla de abajo |
| **Búsqueda** | Cómo se buscan los parámetros | Evolución diferencial sirve casi siempre |
| **Simulaciones** | Cuántas combinaciones se prueban | 4000. Súbalo a 10 000 para Sacramento |
| **Calibrar desde, hasta** | El periodo para ajustar | Los años mejor medidos. Lo que queda fuera comprueba |
| **O los primeros, %** | Si no da fechas, qué parte se usa | 70 |
| **Calentamiento** | Días del inicio que no cuentan, mientras los almacenes se llenan | 365 |
| **Nieve** | Contar la nieve y el deshielo | «No» si no nieva. Si nieva, CemaNeige |

![Las opciones de Que se parezca en](../imagenes/objetivo.webp)

| Que se parezca en | Da más peso a |
|---|---|
| **Todo el caudal (KGE)** | El volumen, la variación y la forma. Mandan las crecidas |
| **Las crecidas (NSE)** | Los días de caudal alto |
| **El estiaje (NSE de logaritmos)** | Los días de caudal bajo |
| **Un punto medio (KGE de raíces)** | Crecidas y estiaje por igual. Buena elección para empezar |

### Lo que sale

![Resultado de la calibración](../imagenes/duracion.webp)

- **El KGE de cada modelo en la comprobación.** Es el que importa: mide años que el modelo no vio. Cerca de 1 es muy bueno. Por debajo de 0.5 el programa lo marca **No adoptar**.
- **Caudal observado y simulado.** Las líneas de puntos separan la calibración de la comprobación.
- **Modelo contra lo observado.** Cada punto es un día. Sobre la diagonal, acierto.
- **Curvas de duración.** Muestran si falla en caudales altos o bajos.
- **Usar este caudal en el proyecto** lo pasa a las series, marcado como simulado, para la curva de duración, el caudal ecológico o un reservorio.

### Sin estación de aforo

Deje **Caudal medido** en «No hay: generarlo». El programa genera el caudal desde la lluvia y la evapotranspiración. Es un caudal **simulado**: da una serie completa y un orden de magnitud, no reemplaza a una estación.

![Caudal generado](../imagenes/generado.webp)

| Conozco | Qué hace el programa |
|---|---|
| **Nada** | Prueba GR4J con los parámetros habituales de cientos de cuencas. En cuencas secas el volumen puede equivocarse varias veces |
| **La media del año** | Se queda con los juegos de parámetros que dan ese volumen |
| **La media de cada mes** | Además, respeta el reparto en el año |

Ese dato puede venir de la ANA, de un estudio anterior, de aforos o de una estación del mismo río. Es lo que más mejora el resultado.

Otros datos: **Puede apartarse hasta** es cuánto puede diferir el volumen del que usted dio. **Agua de otra cuenca** es cuánta agua subterránea puede entrar. **Juegos de parámetros** es cuántas combinaciones se prueban.

En el resultado, mire:

- **La banda.** Ocho de cada diez juegos de parámetros caen dentro. Si es muy ancha, hace falta un caudal de apoyo.
- **Lluvia multiplicada por.** Aparece cuando la lluvia no alcanza para el caudal que usted dio. Un 2 o 3 suele decir que la lluvia está subestimada en la parte alta.
- **Los picos.** No están comprobados. Para diseñar use **Crecidas**.

En el río Lurín se probó contra lo medido en Antapucro: el volumen sale bien si se conoce la media del año, pero el día a día no. Está en [Calibración con aforos](calibracion-lurin.md).

## Balance

![Los botones de la hoja Balance](../imagenes/cinta-balance.webp)

| Botón | Métodos que reúne |
|---|---|
| **Evapotranspiración** | Penman-Monteith FAO-56, cinco métodos mensuales, Oudin, Blaney-Criddle, cultivos, espejo de agua |
| **Balance hídrico** | De la cuenca y del suelo (Thornthwaite y Mather) |
| **Sequías** | SPI, SPEI, RDI, SDI, SSI, Palmer, relación con el río y con El Niño |
| **Nieve y altura** | Nieve, glaciares, bofedales, qochas y zanjas |
| **Oferta y demanda** | Cuánta agua hay, cuánta se pide, caudal ecológico y riego |
| **Reservorios** | Operación, volumen necesario, curva de embalse y colmatación |
| **Embalse en el terreno** | Una presa en la salida de la cuenca |
| **Sedimentos** | RUSLE, MUSLE, gasto sólido, arrastre y colmatación |
| **Agua subterránea** | Darcy, Thiem, Theis, prueba de bombeo, recuperación y recarga |

Elija un método del menú o de la lista del centro. Cada uno se usa como se explica en [Métodos](#metodos).

### Embalse en el terreno

![Una presa de 60 m en la salida](../imagenes/embalse.webp)

Escriba la altura de la presa y pulse **Calcular otra vez**. Salen el espejo de agua, el volumen y la tabla por cota. Esa tabla se lleva al cálculo del vertedero.

El volumen sale del terreno tal como está, sin excavar. Con alturas enteras o de radar, use presas de más de unos 10 metros.

## Métodos

![Los botones de la hoja Métodos](../imagenes/cinta-metodos.webp)

![La lista de los 157 métodos](../imagenes/metodos.webp)

Están los 157, con un buscador arriba. Las otras hojas de la cinta reúnen los que les tocan.

### Usar un método

![El descenso de Theis](../imagenes/metodo.webp)

1. Los datos que ya conoce el proyecto vienen puestos: la cuenca, las series y los parámetros ya calibrados.
2. **Datos de ejemplo** llena todo con un caso que funciona. El botón **Ejemplo** de cada lista o tabla enseña cómo debe venir.
3. **Calcular**, o F5.
4. **Guardar copia** lo deja en **Resultados** con su número, para compararlo con otro.

Los datos que mandan en el resultado piden su **origen**, con una letra junto al campo:

| Letra | Origen | Qué pasa |
|---|---|---|
| **M** | Medido en campo o laboratorio | |
| **C** | Calculado en otro paso | |
| **T** | De una tabla o una norma | |
| **S** | Supuesto | Deja un aviso en el resultado y en el informe |

### Estados del resultado

| Estado | Qué hacer |
|---|---|
| **Calculado** | Puede usarlo |
| **Con avisos** | Lea los avisos antes de usarlo |
| **No adoptar** | Incumple una condición del método. Cambie los datos o el método |
| **Desactualizado** | Cambió un dato del proyecto que usaba. Calcule otra vez |

### Paso a paso

![Las ecuaciones con sus números](../imagenes/paso-a-paso.webp)

Muestra cada ecuación, la misma ecuación con sus números y el resultado. Arriba se elige qué cálculo ver. Va también en el informe, así quien revise puede seguirlo.

### ¿Cuánto puede variar?

Repite el cálculo muchas veces moviendo los datos que usted no conoce bien. Da el intervalo del resultado y qué dato pesa más: ese es el que conviene medir mejor.

### Sus propias ecuaciones

| Método | Para qué sirve |
|---|---|
| **Ajustar mi ecuación** | Halla los coeficientes de una ecuación que usted escribe, con su intervalo |
| **Incertidumbre de mi fórmula** | Cuánto varía una fórmula suya y qué dato pesa más |
| **Escribir mi modelo** | Un modelo de cuenca con sus ecuaciones, simulado día a día y calibrado |

![Un modelo propio](../imagenes/modelo.webp)

Se escriben como en Python: `+ - * / ^`, `raiz`, `exp`, `ln`, `log10`, `min`, `max` y `si(condición, a, b)`. En **Escribir mi modelo**, el programa comprueba que no se pierda agua.

## Láminas

![Los botones de la hoja Láminas](../imagenes/cinta-laminas.webp)

![Armar una lámina](../imagenes/laminas.webp)

1. A la derecha, marque los mapas que quiere. Haga clic en un nombre para verlo.
2. Elija el papel: A4, A3, A2 o A1, y si lleva rejilla de coordenadas y curvas de nivel.
3. Llene el **cajetín**.
4. Guarde en **Un solo PDF** o en **Imágenes PNG** a 300 puntos por pulgada.

Cada lámina lleva el mapa, tres mapas de ubicación (Perú, departamento, provincia y distritos), la leyenda, las medidas de la cuenca, la escala, el norte y el cajetín.

![Llenar el cajetín](../imagenes/cajetin.webp)

| Campo | Qué poner |
|---|---|
| **Empresa, logo** | Los suyos. El logo puede ser PNG, JPG o SVG |
| **Proyecto, cliente** | El nombre completo, como debe salir |
| **Responsable, CIP** | Quien firma y su colegiatura |
| **Elaboró, revisó** | Las iniciales o el nombre |
| **Fuentes** | De dónde salen el terreno y los límites |
| **Código** | Va delante del número de lámina |

El cajetín se escribe una vez: queda en el proyecto, sirve para el siguiente y va en la portada del informe.

La escala se elige sola entre las normales y es la verdadera si imprime en el papel indicado, **sin ajustar a la página**.

**Una hoja por subcuenca** escribe un PDF con la cuenca dividida y una lámina de cada parte, con sus medidas. Las que reciben agua de otra se rotulan como intercuencas.

## Informe

![Los botones de la hoja Informe](../imagenes/cinta-informe.webp)

![El informe antes de guardarlo](../imagenes/informe.webp)

Lo que se ve es lo que se guarda: portada, cuenca, estudios, métodos con su paso a paso, datos con su origen y las referencias que de verdad se usaron.

| Botón | Para qué |
|---|---|
| **PDF** | Para entregar |
| **Word** | Para seguir editándolo |
| **Página web** | Un HTML para abrir en el navegador |
| **Resultados que incluye** | Qué métodos guardados van |
| **Resultados guardados** | La lista de todo lo calculado. Marque dos o más y pulse **Comparar** |
| **Todo a Excel** | Un libro con una hoja por tabla |
| **Paquete del estudio** | Un zip con todo lo necesario para revisar o repetir el trabajo |

El **paquete** trae el proyecto, el informe, las tablas, cada serie con sus correcciones, las figuras, las referencias y un programa de Python, `repetir.py`, que vuelve a hacer los cálculos y dice si salen iguales. El terreno no va dentro: `LEAME.txt` dice cuál se usó.

## Ver

![Los botones de la hoja Ver](../imagenes/cinta-ver.webp)

- **Claro u oscuro** cambia el tema. También está arriba a la derecha.
- **Paneles** esconde o muestra cada lado.
- **Distribución** guarda qué paneles se ven y su ancho, para volver a ellos.

### La consola

Sirve para calcular escribiendo. Se abre con Ctrl+J. `ayuda` enseña las órdenes.

![La consola](../imagenes/consola.webp)

```
calcula sub.theis
calcula est.riesgo {"buscar": "riesgo", "vida": 50, "T": 100}
```

La pestaña **Registro** guarda lo que pasó. Cópielo si va a informar un problema.

## Atajos

| Teclas | Acción |
|---|---|
| Ctrl+K | Buscar método u orden |
| F5 | Calcular |
| Ctrl+. | Detener los cálculos |
| Ctrl+1 a Ctrl+9 | Ir a cada hoja |
| Ctrl+T | Abrir terreno |
| Ctrl+D | Marcar la salida |
| Ctrl+I | Importar series |
| Ctrl+N, Ctrl+O | Proyecto nuevo, abrir |
| Ctrl+S, Ctrl+Mayús+S | Guardar, guardar como |
| Ctrl+Z, Ctrl+Y | Deshacer, rehacer |
| Ctrl+Mayús+C | Copiar los valores del resultado |
| Ctrl+M, Ctrl+P | Láminas, informe |
| Ctrl+B, Ctrl+L, Ctrl+J | Panel izquierdo; registro; consola |
| Ctrl+F1 | Esconder los botones de la cinta |
| F1 | Este manual |
| Supr | Borrar la cuenca elegida en el mapa |

## Lo que esta versión no hace

- No corre SWAT+ ni MODFLOW 6.
- No calcula SEBAL ni METRIC. Use mapas ya hechos de SSEBop, MOD16 o GLEAM con **Un mapa suyo**.
- No abre proyectos de otros programas.
- No reemplaza el criterio de un profesional. Los resultados se entregan sin garantía.

Lo que todavía no se ha comprobado está en [Validación](validacion.md): léalo antes de firmar un estudio.

## Si algo falla

| Qué pasa | Qué hacer |
|---|---|
| Windows dice que protegió su PC | El instalador no está firmado. Vea [Instalación](instalacion.md) |
| «El terreno no dice en qué sistema de coordenadas está» | Asigne el sistema en QGIS y vuelva a exportarlo |
| La cuenca sale muy pequeña | El clic cayó fuera del río. Bórrela con Supr y mire el área junto al cursor antes de hacer clic |
| «Falta el terreno» al abrir un proyecto | Se movió el archivo. Ábralo desde su lugar nuevo |
| Un campo sale en rojo | El mensaje de abajo dice qué falta |
| Las crecidas no dan caudal, solo lluvia | Falta **Cómo se leyó** o el número de curva |
| El caudal generado sale casi en cero | La cuenca es seca o la lluvia está subestimada. Dé un caudal conocido |
| Todos los modelos salen «No adoptar» | Revise el caudal: años malos, unidad, área. Calibre con los mejores años |
| Una serie entró como lo que no es | Pulse el lápiz junto a ella y elija qué es |
| No se ve el mapa base | Revise la conexión. El resto del programa no la necesita |
| «El programa encontró un fallo que no esperaba» | Guarde el proyecto con otro nombre, vuelva a abrir el programa y copie el detalle para informarlo |
