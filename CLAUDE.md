# AlinaoftheArenaVita — reglas del proyecto

**Leer primero:** [reglas básicas de todos los ports](../_VitaComun/conocimiento/20_REGLAS_BASICAS.md) y su [índice](../_VitaComun/conocimiento/00_INDICE.md).
Retomar: [docs/CHECKPOINT.md](docs/CHECKPOINT.md) · Estado: [docs/ROADMAP.md](docs/ROADMAP.md) · Números: [docs/VIABILIDAD.md](docs/VIABILIDAD.md)

## Trato con el usuario
- En español y sin tecnicismos. El usuario dice qué quiere y qué ve; la IA hace la ingeniería.
- Prioridad: **jugabilidad** y un port completo al 100 %, **primero en Vita3K** y después en la consola.
- Preguntar antes de cada descarga (nombre, origen, tamaño), commit, push o release.

## Reglas propias
- **Ruta aprobada (24-12-2026):** traducir el C# a C++ + motor propio compatible, dibujo con vitaGL.
- Objetivo (usuario, 28-12-2026): **60 fps mientras la Vita llegue; cuando la carga aprieta, 30 fijos** (lo hace solo `plataforma/vita.cpp`).
- **Vita3K siempre en carpeta propia:** `work/vita3k/` (emulador, `fs` y configuración). No usar ni modificar la de otro proyecto.
- Vita3K comprueba que el juego se comporta bien; **no mide rendimiento**. Nada «funciona» hasta verlo en la Vita.
- La carpeta del juego en Steam es de solo lectura. Las pruebas usan una copia en `work/`.
- Todo lo del juego y lo generado a partir de él (también su código traducido) va en `work/` o `generado/`: nunca en git ni en un VPK público. Excepción (usuario, 25-12-2026): las imágenes (icono, LiveArea, portada, capturas) sí se pueden subir.
- No editar a mano el código traducido: se arregla el traductor o se añade un reemplazo propio.
- Relojes: 500/222 MHz, los sube el usuario (más calor y desgaste). Anotar con cuáles se midió.
- En cada build informar: RAM (< 381 MiB), VRAM (< 112 MiB), audio (< 1 ms por frame) y carga de cada núcleo.
- Fallos: diagnóstico → arreglo → volver a probar.
- Consolas indicadas por el usuario: 73, 74, 75, 76, 79. Reservar y soltar según [turnos](../_VitaComun/guias/TURNOS_DE_VITAS.md).
- El menú MODS debe llevar las [fuentes comunes](../_VitaComun/conocimiento/14_FUENTES_EN_MODS.md).
- Lo útil para otros ports se añade a `_VitaComun` sin cambiar lo que escribieron otros.

## Copia admitida
Alina of the Arena 1.2.2 (Steam, App ID 1668690, build 20395701). Huellas en VIABILIDAD.
