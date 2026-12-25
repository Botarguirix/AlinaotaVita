# Viabilidad — Alina of the Arena para PS Vita

24-12-2026. «Medido» sale de los archivos del juego. «Estimado» no se ha probado en ninguna Vita.

## Copia
- Versión 1.2.2 · Steam App ID 1668690 · depot 1668692 · build 20395701 · 268 MiB
- 322 de 322 archivos coinciden (SHA-1) con el manifiesto que guardó Steam. Firmas de Valve y Unity válidas; ningún rastro de crack.

| Archivo | SHA-256 |
|---|---|
| Alina of the Arena.exe | `DCD983F271F42BA7904D5C802E2CBB5932CD1B2245DA120F339F96A6605F3347` |
| UnityPlayer.dll | `D678A1A008EDC92FD3885E4EC5D2526D9A8DACEFC8CEADFF67023B8BEF45634D` |
| Assembly-CSharp.dll | `52C2AADA4D06DE6EDE0A667B53A3086792C02C56CD4EB4026D222B7177654296` |
| Assembly-CSharp-firstpass.dll | `E4E22935CBB47D1689CA5DC002161FC41564EB31F94C1778D04B436236A060BE` |
| sharedassets0.assets | `E878D73348D8F42654EF7F11BDF94EBA96B4D126CFDFFBB185DF20DF1D2E4D62` |
| sharedassets0.assets.resS | `2E2DA22EAD08297A5BC3272145CA8EFE2AE23A07AA763702CECE4FC576816E9E` |
| sharedassets0.resource | `E0C6B04CBEB7CF4AA2C24CC820F89557373C2D05A23F36444457A4808B0CBB8F` |
| sharedassets1.assets | `DFA2F420B7ACB8701764D1493E1B2FF93BA3C0C6966E51AA39132FA8414C7425` |
| resources.assets | `CAA812D65A0DA7CF81CB26FC60F50866BEDC5A381011E49AD38B3E28BF3102DA` |
| level0 | `195B95A5CCAA57050476D1E492A59EEB4EAABADFAABBD2A51A69FA931759AF55` |
| level1 | `B3D08A973005AF878249E5F54A469F496283062AFC43A2D6DF85ADE2949BFAC6` |
| globalgamemanagers | `CE31D3F0894264D5F2C2DF2F280257036EFD8E7F531C02744410E37C35430CCD` |
| globalgamemanagers.assets | `0B786E71FEB3EDC6A001F46D4CF7591411DBFCA191863C56EDC60F39F900659B` |

## Qué es por dentro (medido)
| Pieza | Dato |
|---|---|
| Motor | Unity 2021.3.3f1, 64 bits, C# con Mono (no IL2CPP): el código conserva nombres y se puede traducir |
| Código propio | `Assembly-CSharp`: 1264 tipos, 9987 métodos, 664 KB de instrucciones; 24 `Update` y 12 `FixedUpdate` |
| Código de apoyo | firstpass 53 KB, DOTween 71 KB, TextMeshPro 218 KB, UGUI 100 KB |
| Uso de Unity | 419 funciones distintas de 113 clases desde el código del juego |
| Escenas | 2 (`Main`, `GamePlay`) |
| Imágenes | 248 texturas; ~67 MiB en total con formatos de la Vita, sin recortar calidad |
| Letra | Atlas SDF de 4096×4096 (16 MiB), justo el lado máximo de la Vita |
| Partículas | 802 sistemas (casi todos plantillas de efectos) |
| Animación | 369 clips; 11 controladores |
| Efectos de pantalla | Bloom, viñeta, corrección de color; aberración cromática en un efecto |
| Shaders | 49 en los datos del juego (sin los del motor); se estiman unos 10 que reescribir |
| Audio | 185 sonidos, 1802 s, Vorbis en contenedor FSB5; 17 músicas (1514 s) |
| Diseño | Interfaz de 1920×1080; arte pixelado pensado para unos 640×360 (deducido de la cámara y de una captura) |
| Mando | El juego ya trae navegación con mando y sus iconos |
| Idiomas | 8, español incluido |

## Rutas
| Ruta | Resultado |
|---|---|
| **A. Traducir el C# a C++ y escribir un motor pequeño compatible con lo que usa (propuesta)** | Reglas, IA y cartas originales; el trabajo está en el motor |
| B. Reescribir el juego | Riesgo de reglas distintas en 458 cartas y 65 enemigos |
| C. Ejecutar el C# con un Mono para Vita | Depende de una pieza antigua (2022) sin garantía; queda de reserva |
| D. Usar Unity para Vita | Unity 2021 no exporta a Vita y harían falta herramientas de Sony sin licencia: descartada |

## Dibujo
**vitaGL**, tras una capa propia pequeña. El original usa Direct3D, no Vulkan, así que vkvita no aporta (además es experimental y GPL-3).
vitaGL es LGPL/GPL-3: hay que respetarlo al publicar. Otros ports nuestros ya lo usan en Vita3K 4713 y en consola.
Si una medida en la Vita demuestra que no llega, se pasa a sceGxm directo solo la parte que lo necesite.
Precauciones: pocas superficies (< 10; el límite es 48), nada de crearlas y borrarlas, y recortes agrupados.

## Presupuesto a 500/222 MHz (estimado)
| Recurso | Estimación | Límite | Riesgo |
|---|---|---|---|
| CPU, hilo principal | 5–10 ms normal; picos al redibujar cartas y textos | 16,7 ms | Medio |
| GPU | 7–12 ms con todos los efectos | 16,7 ms | Medio (bloom y capas transparentes) |
| RAM | 130–200 MiB | 381 MiB | Bajo |
| VRAM | 80–95 MiB con todo cargado | 112 MiB | Bajo |
| Audio | 0,2–0,6 ms por frame en ADPCM (~82 MiB en tarjeta) | 1 ms | Bajo |
| Núcleos | 0 lógica · 1 dibujo · 2 audio y carga · 3 partículas (CapUnlocker) | — | — |

## Qué irá justo
1. **Texto pequeño:** la interfaz pasa de 1920×1080 a 960×540, la mitad. Hará falta una opción de texto más grande.
2. **Píxeles desiguales:** de 640×360 a 960×540 es 1,5 veces, no un número entero. Hará falta un suavizado de bordes para que el arte no se vea irregular.
3. **Tirones** al repartir cartas (textos y cajas se recalculan) y al limpiar memoria de C#.
4. **Partículas y bloom** en ataques grandes.
5. **Fidelidad del motor:** animaciones, partículas e interfaz deben comportarse como en Unity. Es el mayor trabajo.

## Qué se podrá publicar
- **Sí:** traductor, motor propio y convertidor de PC, sin nada del juego.
- **No:** un VPK ya hecho, porque llevaría el código del juego traducido. Tampoco sus imágenes, sonidos o textos.
- Cada persona generaría su VPK desde su copia ([convertidor en PC](../../_VitaComun/conocimiento/16_CONVERTIDOR_EN_PC.md)). El permiso de los autores es cosa aparte.

## Fuera del port
Taller de Steam y nube de Steam. Los logros pueden ser locales.

## Descargas (aprobadas el 24-12-2026)
| Nombre | Origen | Tamaño | Para qué |
|---|---|---|---|
| .NET SDK 10.0.405 (zip, sin instalar) | builds.dotnet.microsoft.com | 290 MiB | Hacer el traductor |
| ilspycmd 11.3 | nuget.org | 9 MiB | Leer el código del juego |
| UnityPy 1.25.4 y sus dependencias | pypi.org | ~13 MiB | Leer escenas e imágenes |
| fsb5 1.0 | pypi.org | 8 KiB | Sacar el sonido |
