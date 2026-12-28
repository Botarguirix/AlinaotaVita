# Alina of the Arena PSVITA

**ULTRA IA VIBECODED!**

[Español](#español) · [English](#english)

![Mapa de controles de PS Vita / PS Vita control map](docs/controls.png)

## Español

**Qué es:** port nativo de *Alina of the Arena* para PS Vita. No es un emulador: el código C# del juego se traduce a C++ en tu PC, desde tu propia copia, y corre sobre un motor propio con vitaGL.

**En desarrollo, sin versión publicada** · Title ID de prueba `ALIN00001` · Estado: menú, mapa y primer combate vistos en la consola; el juego completo todavía no se ha jugado en ella. Detalle en la [hoja de ruta](docs/ROADMAP.md).

### 🤖 Proyecto 100 % "vibecoded"
Todo (código, herramientas, pruebas y documentación) lo escribió una IA. El usuario dirige, prueba en la Vita real y da su opinión. Puede haber errores que nadie ha revisado a mano.

| Modelo de IA | Uso |
|---|---|
| **Claude Opus 5.6** (Anthropic) | Modelo principal: diseño, código, depuración y documentación |
| **Claude Sonnet 5.6** (Anthropic) | Parte del trabajo de las sesiones |

Herramienta: Claude Code.

### ⚠️ Aviso legal
- **Este proyecto NO apoya, promueve ni facilita la piratería.** Hace falta tu propia copia legal. No pidas ni compartas archivos del juego.
- El repositorio **no incluye el juego**: ni código, gráficos, música, textos ni ejecutable.
- El programa compilado lleva código traducido del juego: es **solo para uso personal** y no se comparte.
- *Alina of the Arena* es de sus autores. Proyecto de fans sin ánimo de lucro, sin relación con ellos, con la tienda ni con Sony.

### Versión de Steam necesaria
| Juego | App ID | Versión | Build | `Assembly-CSharp.dll` (SHA-256) |
|---|---|---|---|---|
| Alina of the Arena | 1668690 | 1.2.2 | 20395701 | `52C2AADA4D06DE6EDE0A667B53A3086792C02C56CD4EB4026D222B7177654296` |

```powershell
Get-FileHash "<carpeta del juego>\Alina of the Arena_Data\Managed\Assembly-CSharp.dll" -Algorithm SHA256
```
El resto de huellas está en [VIABILIDAD](docs/VIABILIDAD.md).

### Requisitos
PS Vita con HENkaku/Enso y `libshacccg.suprx`. Subir los relojes es decisión tuya: da más calor y desgaste.

### Instalación
Aún no hay descarga: el VPK se compila en tu PC (lleva código traducido del juego, no se comparte). Los datos **los prepara la propia consola**:
1. Instala el VPK.
2. Copia de tu carpeta de Steam a `ux0:data/alina/game/` estas dos carpetas: `Alina of the Arena_Data` y `Localization`.
3. Abre el juego. La primera vez comprueba la copia y convierte los datos (unos 22 minutos en la consola, a 333 MHz; no la apagues). Hacen falta unos 220 MB libres además de la copia.
4. Cuando llegues al menú ya puedes borrar `ux0:data/alina/game/`.

### Controles
| Botón | Acción |
|---|---|
| Cruceta / stick izquierdo | Moverse por casillas, cartas y menús |
| ✕ / ◯ | Aceptar / cancelar |
| □ | Ver carta |
| △ | Usar objeto o ver mejora |
| L / R | Paneles superiores |
| Stick derecho | Paneles |
| START | Ver la arena |
| SELECT + L / R | Equipo izquierdo / derecho |
| Táctil | Un dedo, ratón; dos dedos, clic derecho (sin probar) |

Dentro del juego, el botón **CONTROLES** del menú principal muestra esta tabla.

La imagen se rehace con `python -I tools/make_controls.py`.

### Compilar
Hacen falta VitaSDK con vitaGL, .NET SDK, Python con UnityPy, y MSYS2 con SDL2 para la versión de PC.
1. Para la versión de PC, preparar los datos: [DATA](docs/DATA.md) (la de Vita los prepara sola).
2. `tools/pc.sh O1` (PC) o `tools/vita.sh` (Vita; necesita además las fuentes libres de `_VitaComun/recursos/fuentes`).
3. Pruebas: [TESTING](docs/TESTING.md).

### Créditos
Autores de *Alina of the Arena* · VitaSDK · vitaGL (Rinnegatamante) · Vita3K · SDL2 · UnityPy, fsb5 e ILSpy (solo en local).

### Documentación
[Hoja de ruta](docs/ROADMAP.md) · [Viabilidad](docs/VIABILIDAD.md) · [Datos](docs/DATA.md) · [Pruebas](docs/TESTING.md) · [Estructura](docs/ESTRUCTURA_REPOS.md) · [LiveArea](docs/LIVEAREA.md)

## English

**What it is:** a native PS Vita port of *Alina of the Arena*. Not an emulator: the game's C# code is translated to C++ on your PC, from your own copy, and runs on a custom engine using vitaGL.

**Work in progress, no release yet.** Menu, map and first fight were seen running on real hardware; the full game has not been played on the console yet. See the [roadmap](docs/ROADMAP.md) (Spanish).

**100% vibecoded:** all code, tools, tests and docs were written by AI — **Claude Opus 5.6** (main model) and **Claude Sonnet 5.6** (part of the session work), both by Anthropic, using Claude Code. The user directs, tests on real hardware and gives feedback. Expect bugs nobody has reviewed by hand.

**Legal:** this project does **not** support piracy. You need your own legal copy. The repository contains no game code, art, music, text or executable. Compiled builds contain translated game code: personal use only, do not share them. Non-profit fan project, not affiliated with the game's authors, the store or Sony.

**Required Steam version:** App ID 1668690, version 1.2.2, build 20395701 (hashes in [VIABILIDAD](docs/VIABILIDAD.md)).

**Controls:** D-pad / left stick navigate · ✕ accept · ◯ cancel · □ view card · △ use item / view upgrade · L/R top panels · right stick panels · START view arena · SELECT+L/R left/right gear · touch = mouse (untested).

**Install:** copy `Alina of the Arena_Data` and `Localization` from your Steam folder to `ux0:data/alina/game/`; the console converts them on first run (about 22 minutes on hardware at 333 MHz; do not turn it off).

**Build:** prepare data ([DATA](docs/DATA.md)), then `tools/pc.sh O1` (PC) or `tools/vita.sh` (Vita).
