# Checkpoint

- **Fecha:** 27-12-2026.
- **Versiones:** `bash tools/vita.sh` crea `build/vita/alina.vpk` (jugar a mano, ALIN00001, sin guiones ni robot) y `build/vita/alina_pruebas.vpk` (ALIN00002 «Alina PRUEBAS», lee `guion.txt`/`pruebas.txt`, guardado en `guardado_pruebas`). Las dos instaladas en la Vita 79, con las 15 letras en `ux0:data/alina/fuentes`.
- **Tirón del combate:** lo causaba el robot de pruebas (un cuadro de 35 ms cada 30). Sin él se espera 60; falta que el usuario lo confirme jugando.
- **27-12:** las ocho clases probadas en PC (`tools/clases.sh "0 1 2 3" [cuadros]`) y registro sin líneas repetidas (menos escritura en la tarjeta). Los dos VPK compilados con esto; **falta instalarlos**: en la Vita 79 sigue la versión del 25-12.
- **A medias:** nada.

## Siguientes pasos
1. El usuario juega con «Alina of the Arena» en la Vita 79: sonido, toque, textos (si se leen bien, para decidir el tamaño de texto), fluidez.
2. Medir en la Vita el parón al entrar en combate y los guardados tras el arreglo del 27-12: la versión PRUEBAS anota cada cuadro de más de 20 ms (`[lento]`: imágenes, objetos, copias, guardar, limpieza). En PC: `LENTO=ms`, `IMAGENES=1`.
3. Instalar la versión del 27-12 (pedir permiso y reservar).

## Consolas y tareas
Ninguna reservada ni en marcha. En la Vita 79 no queda ningún guion activo.

## Trampas
- Subir a la Vita el mismo archivo al mismo sitio dos veces puede dar «completo» sin crear nada: comprobar con `fs list`.
- `registro.txt` en la Vita acumula las tandas: leer solo desde la última línea «idioma de la consola».
- Tras tocar la pantalla (o usar el puntero en una prueba), el primer botón solo recupera la selección.
- La Vita 76 responde con `~/wsl-agent-rivals.sh`; la 79 con `~/wsl-agent-luna79.sh`.
- El atajo del juego para saltar combates también salta al jefe secreto: para pelearlo, `FINAL=1` en `tools/robots.sh`.
