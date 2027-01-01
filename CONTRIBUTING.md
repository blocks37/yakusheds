# Cómo ayudar

Gracias por el interés. No hace falta programar: probar y revisar ayuda tanto como escribir código.

## Sin programar

- **Pruebe el programa en una cuenca con caudal medido.** Cuente qué río es, qué datos usó, qué modelo y qué KGE salió, aunque haya salido mal. Use el formulario «Prueba en otra cuenca».
- **Coteje una ecuación.** Abra la [guía científica](docs/manuales/guia-cientifica.md), compare una ficha con el libro o artículo que cita y diga si coincide, con la página.
- **Avise de un error.** Adjunte el proyecto `.yks` o el archivo que lo produce, y lo que dice **Ver, Registro y consola**. No suba datos que no pueda compartir.

## Con código

1. Haga un *fork* y trabaje en una rama aparte.
2. Lea el [manual de mantenimiento](docs/manuales/manual-de-mantenimiento.md). Un método nuevo es una función con su ficha: la ventana, la ayuda y el informe salen solos.
3. Todo método lleva su publicación, sus límites y un caso de prueba que no venga del mismo código.
4. Corra `ctest --test-dir build`. Todo debe pasar.
5. Abra la propuesta y diga qué cambia y cómo lo comprobó.

Los nombres, los comentarios y los textos van en español.

## Lo que no se acepta

- Código, textos, iconos o datos copiados de otro programa sin permiso.
- Bibliotecas con licencia GPL o de solo uso no comercial.
- Métodos sin fuente, o con una ecuación que no se pudo leer en ella.

Al enviar un cambio acepta que se publique con la licencia Apache 2.0 del proyecto.
