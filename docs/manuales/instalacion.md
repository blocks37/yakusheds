# Instalación

## Qué necesita

- Windows 10 versión 1809 o más nuevo, o Windows 11, de 64 bits.
- 150 MB libres en disco.
- 4 GB de memoria. Con terrenos de más de 20 millones de celdas, 8 GB.

No necesita internet ni permisos de administrador.

## Instalar

1. Baje el instalador de la [página del programa](https://blocks37.github.io/yakusheds/#descargar) y abra `YakuSheds-0.7.0-instalador.exe`.
2. Windows puede mostrar «Windows protegió su PC», porque el instalador no tiene firma digital. Pulse **Más información** y luego **Ejecutar de todas formas**. Hágalo solo si lo bajó de la página del programa.
3. Siga los pasos. Se instala en `%LOCALAPPDATA%\Programs\YakuSheds`.

Quedan un acceso en el escritorio y otro en el menú Inicio. Los archivos `.yks` se abren con doble clic.

## Comprobar que quedó bien

En la carpeta del programa abra una terminal y escriba:

```
yakusheds-cli version
YakuSheds --prueba %TEMP%\yakusheds-prueba
```

La segunda orden abre el programa y hace sola un recorrido de unos minutos: abre el terreno del Lurín, delimita, calcula, arma las láminas, guarda, escribe el informe y abre la página de los 157 métodos. Deja en esa carpeta las capturas y `resultado.txt`, que dice «Recorrido correcto» o en qué paso se detuvo.

## Actualizar

Instale la versión nueva encima. Los proyectos no se tocan: están donde usted los guardó.

## Quitar

**Configuración → Aplicaciones → YakuSheds → Desinstalar**. Sus proyectos se quedan.

## Quitar el aviso de Windows

El aviso desaparece si el instalador lleva una firma digital de código. Se compra cada año a una entidad certificadora. Mientras tanto, la página de descarga da la huella SHA-256 del instalador. Compárela con la de su archivo:

```
certutil -hashfile YakuSheds-0.7.0-instalador.exe SHA256
```
