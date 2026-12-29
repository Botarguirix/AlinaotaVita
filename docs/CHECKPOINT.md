# Checkpoint

- **Fecha:** 27-12-2026.
- **Versiones:** `bash tools/vita.sh` crea `build/vita/alina.vpk` (jugar a mano, ALIN00001, sin guiones ni robot) y `build/vita/alina_pruebas.vpk` (ALIN00002 «Alina PRUEBAS», lee `guion.txt`/`pruebas.txt`, guardado en `guardado_pruebas`). Las dos instaladas en la Vita 79, con las 15 letras en `ux0:data/alina/fuentes`.
- **Tirón del combate:** lo causaba el robot de pruebas (un cuadro de 35 ms cada 30). Sin él se espera 60; falta que el usuario lo confirme jugando.
- **27-12:** instaladas en la Vita 79 las dos versiones nuevas (ALIN00001 y ALIN00002). Copia de las partidas del usuario en `work/copia_vita79_1227`. Combate a 60 fps medido (`work/medidas/vita79_c..e.txt`). El guardado de pruebas anterior quedó en `guardado_pruebas_hasta2512`.
- **A medias:** nada.

## Siguientes pasos
1. El usuario juega con «Alina of the Arena» en la Vita 79: sonido, toque, textos (para decidir el tamaño), fluidez.
2. Limpieza de memoria: para un cuadro de ~88 ms (una vez cada bastante rato); ver si puede repartirse o hacerse en un momento quieto. Aviso de tutorial a 47–52.
3. Medir a 500/222 cuando el usuario suba los relojes.

## Consolas y tareas
Ninguna reservada ni en marcha. En la Vita 79 no queda ningún guion activo.

## Trampas
- Subir a la Vita el mismo archivo al mismo sitio dos veces puede dar «completo» sin crear nada: comprobar con `fs list`.
- `registro.txt` en la Vita acumula las tandas: leer solo desde la última línea «idioma de la consola».
- Tras tocar la pantalla (o usar el puntero en una prueba), el primer botón solo recupera la selección.
- La Vita 76 responde con `~/wsl-agent-rivals.sh`; la 79 con `~/wsl-agent-luna79.sh`.
- El atajo del juego para saltar combates también salta al jefe secreto: para pelearlo, `FINAL=1` en `tools/robots.sh`.

- Para entrar a pelear en un guion: `1100 clic izq 480 478` (botón «Pelea» del mapa inicial); el robot puede quedarse en el mapa. Las capturas `.rgba` se convierten con `-pix_fmt rgb0` y `vflip`.
- **27-12 (tarde):** instalada en la 79 la versión con botones de PlayStation (partidas copiadas a `work/copia_vita79_1227b`). ⬜ Sin ver en la consola: el control remoto dejó de contestar. Quedó `ux0:data/alina/guion.txt` puesto (solo lo lee «Alina PRUEBAS»): renombrarlo a la próxima, y recoger `registro.txt`, `f1/f2.bmp.rgba`. Guardado de pruebas anterior en `guardado_pruebas_2712`.
- **27-12 (noche):** botón LOGROS en el menú principal (`motor/mods.cpp`) e iconos PS sin «ver atajos». VPK compilados 20:40, prueba general bien, **sin instalar** en la Vita. De las reglas comunes faltan: aviso al conseguir un logro (`guias/LOGROS_LOCALES.md`), pantalla de carga con imagen y versión (`conocimiento/26`), letras del sistema.
- **27-12 (noche, Vita 75 = reserva 62, agente `~/wsl-agent-seasalt.sh`):** instaladas las dos versiones con LOGROS e iconos PS, visto en consola. Allí la copia de partidas previa está en `work/copia_vita75_1227`. Ojo: a veces subir un archivo dice «complete» y no queda; comprobar con `fs list`. La Vita 79 (partidas del usuario) sigue con la versión de las 18 h: falta actualizarla.

## 27-12, conversor en el VPK
- `motor/conv_*.cpp` + `plataforma/vita_carga.cpp`; en PC `tools/conv.sh` (sin FreeType en el PC: las letras solo se prueban en Vita/Vita3K).
- Originales en `ux0:data/alina/game/`; convierte si falta `juego.pak`. Vita3K: completo en 635 s, menú principal visto. `juego.pak` idéntico al del PC.
- Copia de esa prueba en `work/vita3k/fs/ux0/data/alina_convertida`.
- ✅ 28-12, Vita 75 (333/111): conversión completa en unos 22 min; `juego.pak` idéntico al del PC; menú a 60 fps; RAM usada 229 MiB, VRAM de vitaGL 71 MiB; pantalla de controles vista. En la pantalla de carga, el logo del fondo queda detrás del texto (arreglo pendiente, solo estético).
- Pendiente: release (el repositorio es PÚBLICO: el VPK no puede ir ahí).

## 28-12, partida con robot y ritmo 60/30

- Ritmo: 60 mientras llegue, 30 con `eglSwapInterval` cuando no (`ritmo()` en `plataforma/vita.cpp`). Visto en la Vita 75. VPK de `build/vita` al día; ⬜ sin instalar el de jugar a mano ni publicar (la 1.0.0 publicada va sin esto).
- Partida entera con `FACIL=101` en la Vita 79 (ver ROADMAP). En la 79 y la 75 queda instalada «Alina PRUEBAS» sin guion activo.

