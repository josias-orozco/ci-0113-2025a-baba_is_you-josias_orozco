# Proyecto programado #3: Baba Is You

## Introducción

Baba Is You es un juego de acertijos independiente creado por Arvi Teikari (Hempuli) en 2019. Es reconocido por su originalidad y por presentar una mecánica única: en este juego, las reglas son objetos físicos que pueden moverse, combinarse y modificarse para alterar por completo el comportamiento del mundo.

Cada nivel plantea un escenario con un objetivo: alcanzar una condición `WIN`. Lo particular del juego es que las reglas que determinan qué se puede hacer, qué se puede mover, qué representa un obstáculo o qué permite ganar, están escritas como palabras dentro del mismo nivel. Estas plabras, como `BABA IS YOU`, `FLAG IS WIN` o `WALL IS STOP`, están compuestas por bloques de texto que se manipulan igual que cualquier otro objeto.

Al reorganizar estas palabras, es posible modificar la lógica interna del nivel. Por ejemplo, al cambiar `BABA IS YOU` por `ROCK IS YOU`, el control pasa de Baba a todas las rocas del escenario. Si se elimina `WALL IS STOP`, las paredes dejan de ser un obstáculo.

## Instrucciones de uso

La interacción con el programa es relativamente sencilla. Al iniciar el juego, se le mostrará un nivel con reglas definidas por defecto; usted podrá controlar al (o los) personajes que las reglas le permitan. El movimiento se realiza usando las teclas `UP`, `DOWN`, `LEFT`, `RIGHT`, respectivamente. Asimismo, puede hacer uso de la tecla `Z` para regresar a un movimiento anterior.

El objetivo del juego, tal y como la introducción lo explica, es lograr alcanzar el objetivo `IS WIN`, el cual usted, como jugador, deberá conseguir manipulando las reglas y objetos hasta llegar a él. Aún así, ¡cuidado! Ya que existen reglas o interacciones que pueden hacerlo perder. La más obvia es dejar al nivel sin una regla que defina quién es el jugador (o mejor dicho, quién `IS YOU`).

## Instrucciones de compilación

Para compilar y ejecutar el proyecto, primero debe ubicarse en el directorio raíz del proyecto. Posteriormente y, con la ayuda de **makefile** puede ejecutar `make clean` para limpiar archivos anteriores en caso de ser necesario. `make` para compilar todos los archivos `.hpp` y `.cpp`. Finalmente, usted puede usar el comando `make run` para iniciar el juego.

## Créditos

- **Nombres:** Josías Orozco Rivera, Esteban Higuera Muñoz
- **Carnet:** C4I127, C4G098
- **Contacto:** [josias.orozco at ucr.ac.cr](josias.orozco@ucr.ac.cr), [esteban.higuera at ucr.ac.cr](esteban.higuera@ucr.ac.cr)
- I-2025
