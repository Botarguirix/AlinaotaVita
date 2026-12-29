# Alina of the Arena PSVITA

**ULTRA IA VIBECODED!**

[Español](#español) · [English](#english)

![Mapa de controles de PS Vita / PS Vita control map](docs/controls.png)

## Español

**Qué es:** port nativo de *Alina of the Arena* para PS Vita. No es un emulador: el código C# del juego se traduce a C++ en tu PC, desde tu propia copia, y corre sobre un motor propio con vitaGL.

**[Versión 1.0.1](https://github.com/Botarguirix/AlinaotaVita/releases/tag/v1.0.1)** · Trae el generador, sin VPK: [genéralo con tu copia](#generar-tu-vpk) · Title ID `ALIN00001` · 60 fps en menús y 30 fijos cuando la carga aprieta (combates). Estado: en la consola un robot de pruebas, con ayudas, recorrió la partida entera sin cierres; a mano todavía no se ha jugado completa. Detalle en la [hoja de ruta](docs/ROADMAP.md).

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

### Generar tu VPK
No hay VPK para descargar: lleva código traducido del juego, así que cada uno genera el suyo con su copia. En Windows necesitas:

| Herramienta | De dónde |
|---|---|
| Git para Windows (trae Git Bash) | https://git-scm.com |
| VitaSDK en `C:\vitasdk`, con vitaGL, vitaShaRK, mathneon, libvorbis, libogg, FreeType, libpng, bzip2, zlib y taiHEN | https://vitasdk.org (bibliotecas con `vdpm`) |
| SDK de .NET 10 | https://dotnet.microsoft.com/download |
| Python 3 y Pillow (`pip install pillow`) | https://python.org |
| ninja, en `C:\msys64` (`pacman -S mingw-w64-ucrt-x86_64-ninja`) | https://www.msys2.org |

Descarga `alina-generador-vpk-1.0.1.zip` de la [versión 1.0.1](https://github.com/Botarguirix/AlinaotaVita/releases/tag/v1.0.1), descomprímelo, abre Git Bash en esa carpeta y ejecuta, con la ruta de tu juego:

```bash
bash genera_vpk.sh "C:/Program Files (x86)/Steam/steamapps/common/Alina of the Arena"
```

El script avisa si falta algo, comprueba que tu copia sea la 1.2.2, traduce el código y deja `build/vita/alina.vpk`. Tu carpeta de Steam solo se lee. Se ha probado desde una descarga limpia en el PC del autor; en otro PC puede pedir algún ajuste.

Para poner tus propias imágenes en la LiveArea, sustituye antes las de `plataforma/sce_sys/` (mismo tamaño, PNG de 256 colores).

### Instalación
1. Instala tu `alina.vpk`.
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

### Para desarrollar
La versión de PC necesita además SDL2 (MSYS2) y preparar los datos con Python y UnityPy: [DATA](docs/DATA.md). Luego `tools/pc.sh O1`. Pruebas: [TESTING](docs/TESTING.md). Las fuentes libres de `plataforma/fuentes/` llevan sus [licencias](plataforma/fuentes/LICENCIAS.md).

### Créditos
Autores de *Alina of the Arena* · VitaSDK · vitaGL (Rinnegatamante) · Vita3K · SDL2 · UnityPy, fsb5 e ILSpy (solo en local).

### Documentación
[Hoja de ruta](docs/ROADMAP.md) · [Viabilidad](docs/VIABILIDAD.md) · [Datos](docs/DATA.md) · [Pruebas](docs/TESTING.md) · [Estructura](docs/ESTRUCTURA_REPOS.md) · [LiveArea](docs/LIVEAREA.md)

## English

**What it is:** a native PS Vita port of *Alina of the Arena*. Not an emulator: the game's C# code is translated to C++ on your PC, from your own copy, and runs on a custom engine using vitaGL.

**Version 1.0.1.** The release ships the VPK generator only, no VPK. 60 fps in menus, locked 30 when the load is heavy (fights). On real hardware a test robot, with cheats, got through a whole run without crashes; nobody has played it through by hand yet. See the [roadmap](docs/ROADMAP.md) (Spanish).

**100% vibecoded:** all code, tools, tests and docs were written by AI — **Claude Opus 5.6** (main model) and **Claude Sonnet 5.6** (part of the session work), both by Anthropic, using Claude Code. The user directs, tests on real hardware and gives feedback. Expect bugs nobody has reviewed by hand.

**Legal:** this project does **not** support piracy. You need your own legal copy. The repository contains no game code, art, music, text or executable. Compiled builds contain translated game code: personal use only, do not share them. Non-profit fan project, not affiliated with the game's authors, the store or Sony.

**Required Steam version:** App ID 1668690, version 1.2.2, build 20395701 (hashes in [VIABILIDAD](docs/VIABILIDAD.md)).

**Controls:** D-pad / left stick navigate · ✕ accept · ◯ cancel · □ view card · △ use item / view upgrade · L/R top panels · right stick panels · START view arena · SELECT+L/R left/right gear · touch = mouse (untested).

**Install:** copy `Alina of the Arena_Data` and `Localization` from your Steam folder to `ux0:data/alina/game/`; the console converts them on first run (about 22 minutes on hardware at 333 MHz; do not turn it off).

**Build your VPK (Windows):** install Git for Windows, VitaSDK in `C:\vitasdk` (with vitaGL, vitaShaRK, mathneon, vorbis, ogg, FreeType, libpng, bzip2, zlib, taiHEN), .NET 10 SDK, Python 3 with Pillow, and ninja from MSYS2. Then in Git Bash: `bash genera_vpk.sh "<your game folder>"`. Output: `build/vita/alina.vpk`.
