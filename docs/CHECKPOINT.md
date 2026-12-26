# Checkpoint

- **Fecha:** 25-12-2026, 21:10.
- **Versión buena:** la instalada en la Vita 79 (logros en MODS, sin 30 fps, jefe secreto arreglado): combate 58 fps a 333/111. La Vita 76 tiene la anterior (portada nueva).
- **A medias:** buscar el tirón regular del combate en la Vita (unos 20 cuadros tarde de cada 300; en PC no sale). `build/vita/alina_prueba.vpk` actual ya anota líneas `[lento]` (recogidas de memoria incluidas): instalar en una Vita libre, jugar `work/guion_v2.txt` y leer el registro.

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
