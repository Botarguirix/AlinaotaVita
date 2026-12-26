# Checkpoint

- **Fecha:** 25-12-2026, 21:10.
- **Versión buena:** la instalada en la Vita 79 (logros en MODS, sin 30 fps, jefe secreto arreglado): combate 58 fps a 333/111. La Vita 76 tiene la anterior (portada nueva).
- **Dos versiones (pedido del usuario, 25-12):** `bash tools/vita.sh` crea `build/vita/alina.vpk` (jugar a mano, ALIN00001, sin guiones ni robot) y `build/vita/alina_pruebas.vpk` (ALIN00002 «Alina PRUEBAS», lee `guion.txt`/`pruebas.txt` y usa `guardado_pruebas`). Las dos probadas en Vita3K.
- **A medias:** instalar las dos en la Vita 79 (en espera de turno). Luego medir el tirón del combate con la de pruebas (líneas `[lento]`, guion `work/guion_v2.txt`).

## Siguientes pasos
1. Medir con la versión que anota `[lento]` y arreglar la causa.
2. El usuario mira en la consola: sonido, toque, textos (si se leen bien, para decidir el tamaño de texto), icono y portada, fluidez a 500/222.
3. Probar el juego con las demás clases de personaje.

## Consolas y tareas
Ninguna reservada ni en marcha. En la Vita 79, `ux0:data/alina` tiene mis guiones sin activar (`guion_v2.txt`, `guion_antes.txt`) y el guardado de la prueba (`guardado_prueba2512`); el guardado anterior está en su sitio.

## Trampas
- Tras tocar la pantalla (o usar el puntero en una prueba), el primer botón solo recupera la selección.
- La Vita 76 responde con `~/wsl-agent-rivals.sh`; la 79 con `~/wsl-agent-luna79.sh`.
- El atajo del juego para saltar combates también salta al jefe secreto: para pelearlo, `FINAL=1` en `tools/robots.sh`.
