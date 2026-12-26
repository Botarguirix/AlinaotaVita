# Checkpoint

- **Fecha:** 25-12-2026, 21:35.
- **Versiones:** `bash tools/vita.sh` crea `build/vita/alina.vpk` (jugar a mano, ALIN00001, sin guiones ni robot) y `build/vita/alina_pruebas.vpk` (ALIN00002 «Alina PRUEBAS», lee `guion.txt`/`pruebas.txt`, guardado en `guardado_pruebas`). Las dos instaladas en la Vita 79, con las 15 letras en `ux0:data/alina/fuentes`.
- **Tirón del combate:** lo causaba el robot de pruebas (un cuadro de 35 ms cada 30). Sin él se espera 60; falta que el usuario lo confirme jugando.
- **A medias:** nada.

## Siguientes pasos
1. El usuario juega con «Alina of the Arena» en la Vita 79: sonido, toque, textos (si se leen bien, para decidir el tamaño de texto), fluidez.
2. Mirar el parón al entrar en combate (≈1 s) y los picos de 60–130 ms en las primeras animaciones.
3. Probar las demás clases de personaje.

## Consolas y tareas
Ninguna reservada ni en marcha. En la Vita 79 no queda ningún guion activo.

## Trampas
- Subir a la Vita el mismo archivo al mismo sitio dos veces puede dar «completo» sin crear nada: comprobar con `fs list`.
- `registro.txt` en la Vita acumula las tandas: leer solo desde la última línea «idioma de la consola».
- Tras tocar la pantalla (o usar el puntero en una prueba), el primer botón solo recupera la selección.
- La Vita 76 responde con `~/wsl-agent-rivals.sh`; la 79 con `~/wsl-agent-luna79.sh`.
- El atajo del juego para saltar combates también salta al jefe secreto: para pelearlo, `FINAL=1` en `tools/robots.sh`.
