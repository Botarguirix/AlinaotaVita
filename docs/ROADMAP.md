# Hoja de ruta — Alina of the Arena para PS Vita

Leyenda: ✅ visto en la Vita · 🖥️ solo en PC (incluye Vita3K) · ⬜ pendiente

Actualizado: 25-12-2026. **Menú, mapa y primer combate funcionan en la Vita real, en español. Ahora se está afinando para llegar a 60 fps. La versión con MODS ya se probó en la Vita. El juego completo se recorre hasta el final en PC y Vita3K (saltando combates); en la consola aún no.**

## Hitos
| Hito | Qué significa terminarlo | Estado |
|---|---|---|
| H0 · Estudio | Saber que es posible y por qué camino | 🖥️ hecho |
| H1 · Motor y traductor | El código del juego compila y corre fuera de Unity | 🖥️ hecho (606 de 648 funciones del motor) |
| H2 · Primer combate en la consola | Menú, mapa y un turno en la Vita | ✅ hecho (24-12) |
| H3 · Fluidez | 60 fps en mapa, combate y menús, a 333/111 | ✅ en menú, dificultad, mapa y combate (25-12). Quedan el cartel del tutorial (52), los cambios de pantalla (44–56) y las pantallas sin medir: tienda, descanso, jefes |
| H4 · Juego entero en PC y Vita3K | Tutorial, eventos, tienda, jefes, 3 arenas, final, guardar y continuar, idiomas | 🖥️ recorrido hasta el final, guardar/continuar, los tres campeones y el jefe secreto vencidos peleando (PC), las ocho clases peleando en la primera arena (PC) |
| H5 · Juego entero en la Vita | Una partida completa sin cierres, sonido oído, suspender y volver | 🟡 28-12: partida entera con el robot en la Vita 79, sin cierres. ⬜ a mano, sonido oído, suspender |
| H6 · Extras | Táctil, menú MODS con fuentes y tamaño de texto, logros | ✅ MODS visto en la Vita; 🖥️ logros en MODS y toque; ⬜ toque con el dedo, tamaño de texto (en espera de que el usuario diga si se lee bien) |
| H7 · Publicar | Convertidor en PC, icono y LiveArea | ⬜ |

## Cómo vamos frente a las reglas de los ports
| Regla | Estado |
|---|---|
| RAM < 381 MiB y VRAM < 112 MiB, anotadas en cada build | ✅ VRAM 69 MiB; quedan 136 MiB de RAM libres |
| Sonido < 1 ms por cuadro | ✅ 0,31 ms |
| 60 fps, o 30 fijos cuando no llega (usuario, 28-12) | ✅ menú a 60; combate a 30 (30,0 de media en la Vita 75) |
| Registro con [CPU-bound] / [GPU-bound] y la causa | ✅ |
| Carga por núcleo anotada; usar el cuarto núcleo | 🟡 anotada (39/3/1/20 %); el juego va casi en un solo núcleo, que de momento le sobra |
| Precisión de los sombreadores (lowp/mediump) elegida a propósito | ⬜ todo en mediump |
| Atajos que se puedan apagar y comparar | ✅ orden de guion `modo` |
| Menú MODS con las fuentes comunes | 🖥️ 15 y la original; faltan las del sistema |
| Vita3K en carpeta propia; nada del juego en git ni en VPK público | ✅ |
| Lista de lo visto en la Vita y lo que no | ✅ este archivo |
| Repositorio git y README | ✅ privado en GitHub (AlinaotaVita), solo código propio |

## Qué se puede mejorar (por orden)
1. Comprobar a oído el sonido en la consola.
2. Jugar una partida completa con los robots y luego a mano.
3. Arranque: guardar los sombreadores ya compilados (hoy unos 6 s en la Vita).
4. Tamaño del texto para la pantalla de 5" y táctil.

- ⬜ Regla común: aviso en pantalla al conseguir un logro
- 🖥️ 27-12: pantalla de controles (botón CONTROLES del menú), ayudas de L2/R2 como SELECT + L/R y sin botón de abrir carpeta en el historial. ✅ Visto en la Vita 75 (28-12)
- 🖥️ 27-12: el VPK convierte los datos en la consola desde los archivos originales (`ux0:data/alina/game/`). Vita3K: conversión completa (~10 min) y menú principal; `juego.pak` y letras idénticos a los del PC. ✅ Vita 75 (28-12, 333 MHz): unos 22 min, RAM 229 MiB, VRAM 71 MiB, `juego.pak` idéntico. ⬜ En la pantalla de carga, el logo del fondo estorba al texto
- ⬜ Comprobar el espacio libre antes de convertir: `vita-elf-create` se cae (corrupción de memoria suya) al añadir la llamada; hoy avisa al fallar una escritura
- ⬜ Regla común: pantalla de carga con imagen y versión del juego

## Cambios respecto al original
Botón LOGROS en el menú principal; sin botones de Discord y Steam. Atajos exactos (25-12): no se pinta lo totalmente transparente ni las cámaras que otra borra a continuación ni la arena cuando el fondo del mapa la tapa; el oscurecido de bordes se guarda en una imagen de 128x72; sombreador corto cuando no hay tinte.

## Decisiones del usuario (24-12-2026)
- Ruta A aprobada: [VIABILIDAD](VIABILIDAD.md)
- 60 fps mientras llegue; 30 fijos cuando la carga aprieta
- Descargas aprobadas: .NET SDK, ilspycmd, UnityPy y fsb5

## Fase 0 — Estudio
- 🖥️ Copia legal comprobada: 322 de 322 archivos coinciden con el manifiesto de Steam
- 🖥️ Motor, código, imágenes y sonido medidos
- 🖥️ Informe de viabilidad

## Fase 1 — Preparar
- 🖥️ Vita3K propio en `work/vita3k/` (arranca y ejecuta nuestra prueba)
- 🖥️ Traductor del código del juego (C# → C++): 15.070 funciones, 0 avisos, compila en PC y para Vita
- 🖥️ Base del motor: memoria, textos, números, fechas, errores y guardado. 5.644 de 5.644 comprobaciones bien en PC y en Vita3K (5.640 comparadas con el .NET real y las clases del juego; 4 propias)
- ⬜ Azar igual que Unity: escrito, falta compararlo con el juego original
- 🖥️ Imágenes: 246 de 246 con contenido (67 MiB). `Ending` pierde calidad: revisarla
- 🖥️ Sonidos: 185 de 185 (82,6 MiB, 30 minutos)
- 🖥️ Datos de escenas: 6.075 objetos con código propio leídos exactos, byte a byte. Quedan 42 de sistemas que se sustituyen (mandos, brillo, consola de depuración)
- 🖥️ Conversor de escenas, animaciones, partículas y letras. `letras.py` añade las letras que Unity dibujaba sobre la marcha (tildes, ñ, ruso, japonés, coreano): diferencia media con las originales 1,5 de 255
- 🖥️ Motor: hechas 606 de 648 funciones; de las 42 que faltan, las partidas solo han pedido 3 (vibración, liberar degradados, codificación de texto), más 2 de números decimales, sin efecto visible
- 🖥️ Versión de PC que muestra el juego

## Fase 2 — Primera imagen
- 🖥️ Menú principal (Vita3K). ⬜ Falta escuchar la música: las pruebas van sin sonido
- 🖥️ Textos en español con la letra original (Vita3K); la primera vez usa el idioma de la consola
- 🖥️ Botones y cruceta en menús. 🖥️ Tocar la pantalla: probado en PC con el puntero (menú, MODS y Ajustes); se perdía siempre el primer toque, arreglado. ⬜ En la Vita

## Fase 3 — Un combate completo
- 🖥️ Arena, cartas, enemigos y turnos: combates ganados en PC; en Vita3K, visto el primer turno
- ⬜ Animaciones, partículas y efectos: se ven, falta compararlos con el original
- ⬜ Mismo resultado que el original con el mismo azar
- ✅ Primera medida en la Vita (76, PCH-1101): menú, mapa y primer turno, sin cierres. Con 333/111 no llega: ~42 fps en combate, 29–33 en mapa y entrada. El procesador va sobrado (6,5 ms de 16,7); limita el dibujo (GPU)
- ✅ 25-12: dibujo aligerado (no pinta lo invisible; el oscurecido de bordes se guarda en una imagen de 128x72). Por separado, desde 42,0: solo oscurecido 51,5; solo invisible 46,7; las dos cosas 58,8; sin oscurecido 60,2
- ✅ 25-12: no se pinta la arena tapada por el mapa (de 12 pantallas a 6; 40 → 60 fps) y sombreador corto sin tinte (combate 58 → 60). Imagen idéntica en PC foto a foto
- ⬜ Tutorial (52 fps) y cambios de pantalla (44–56)
- ⬜ Medir a 500/222 (los pone el usuario)
- Diagnóstico: orden de guion `modo N` (1 pinta lo invisible, 2 oscurecido antiguo, 4 sin oscurecido) y `ordenes` (vuelca cada capa y cuánta pantalla cubre)

## Fase 4 — Juego completo en Vita3K
- ⬜ Tutorial, eventos, tienda, mejoras y jefes: en PC abren tutorial, tienda, descanso, meditación y mejoras; en una partida el campeón se saltó, no se combatió
- 🖥️ Las tres arenas y el final normal, saltando combates (PC y Vita3K, 25-12: arena final en el cuadro 24.000 de 45.000, sin cierres, y el juego vuelve al menú)
- 🖥️ 27-12: las ocho clases (Esclava, Guerrera, Mercenaria, Bandida, Cazadora, Piromante, Samurái y Desposeída) se eligen, empiezan y pelean con sus cartas: 70.000 cuadros cada una en PC (`tools/clases.sh`), sin cierres ni atascos, en la primera arena. ⬜ Todas las cartas, objetos y dificultades
- 🖥️ 27-12: causa del parón al entrar en combate: se leían de golpe ~14 MB de imágenes. Ahora 54 imágenes se leen antes, en otro hilo, y se suben de una en una en el menú (PC: 0 imágenes leídas al entrar en combate). Queda un cuadro largo solo en el primer combate de cada sesión (962 objetos de la escena). Guardar la partida va en otro hilo, en orden y esperando al salir (en Vita3K eran 125–225 ms de tirón; ahora nada). ✅ Entrada al combate medida en la Vita 79 (27-12); ⬜ quitar el cuadro de 88 ms de la limpieza de memoria
- 🖥️ 27-12: «Terminar turno» pide mantener X si aún quedan cartas jugables (es del juego). Si el combate acaba mientras se mantiene, el juego original repite un error interno en cada cuadro; no afecta a la partida, pero en la Vita se escribía en la tarjeta cada vez: ahora se anota tres veces. ⬜ Verlo en la Vita
- 🖥️ 25-12: guardar y continuar (PC y Vita3K): mismo mapa, vida y peleas ganadas. El juego guarda al completar cada casilla, no antes de la primera
- 🖥️ Español, inglés, japonés, coreano y ruso vistos en PC. 🖥️ Alemán y chino tradicional vistos en las partidas automáticas. ⬜ Chino simplificado
- ⬜ Partida completa de principio a fin sin saltar ni ayudas

- 🖥️ 25-12: seis partidas automáticas de 45.000 cuadros sin cierres ni errores nuevos; pasaron por combate, recompensas, tienda, descanso, meditación, eventos, un campeón vencido, colección, ajustes y créditos. No pasaron de la primera arena
- 🖥️ 25-12 (tarde): el robot ya sabe en qué pantalla está y no abandona. **Partida recorrida hasta el final**: tres arenas, «Conquistaste la Arena Real» y Modo Brutal desbloqueado, en dos partidas (semillas 73 y 74), sin cierres. Los combates se saltaron con los interruptores del propio juego
- 🖥️ 25-12: los tres campeones vencidos peleando de verdad (enemigos a 1 de vida y Alina curada). Jefe final secreto: aparece, pelea por turnos y cae (4 de 8 partidas; en las otras el robot no lo remató). Para probarlo el robot le da a Alina la entrada que se consigue jugando
- 🖥️ 25-12: arreglado un fallo que cortaba la entrada del jefe secreto (el rugido usaba un filtro de imagen que el port no tiene): ahora el rugido solo lanza las partículas. ⬜ Verlo en la Vita
- 🖥️ 25-12: Ajustes con el modo de consola del propio juego (sin pantalla completa, ratón ni iconos de mando); resolución única 960x544. Los botones de Steam y Discord ya no salen. ✅ PC: el selector de 30 fps ya no sale

- 🖥️ 25-12: arreglado un atasco sin salida: en «Elige una carta» el botón CONFIRMAR dejaba de responder a partir de la segunda vez. Tres partidas abriéndola a propósito una y otra vez: siempre se puede salir
- 🖥️ 25-12: arreglado un cierre que pasaba a veces (la limpieza de memoria leía fuera de la pila)
- 🖥️ 25-12: Vita3K, partida automática de 15.600 cuadros saltando combates: mapa, meditar, mejorar y clonar cartas bien. De dos intentos, en el primero se cerró el propio emulador (c0000374, a mitad); el segundo terminó. Repetido el 25-12 con 45.000 cuadros: sin cierre. ⬜ Seguir vigilando

## Fase 5 — Juego completo en la Vita
- ⬜ Partida completa a los fps elegidos
- ⬜ Texto legible en la pantalla de 5"
- ⬜ Sesión larga sin cierres ni pérdida de memoria
- ⬜ Suspender y reanudar

## Fase 6 — Extras y publicación
- 🖥️ 25-12: menú MODS con la letra original y las 15 comunes (PC): cambia al momento, se guarda y ningún texto se mueve. Lo que una fuente no trae sigue con la original. 25-12: visto igual en Vita3K, con Ajustes y toque. ✅ Visto en la Vita 76 (se elige la letra y cambia todo). ⬜ Las cuatro del sistema de la Vita; ⬜ tamaño de texto
- ✅ 27-12: logros en su propio botón del menú principal (antes de Créditos), con la lista del juego: 42 filas con lo que hay que hacer, casilla marcada si está conseguido y contador. Guardados en `guardado/logros.txt`. El de «todos» lo da el port al juntar los otros 41. ⬜ Aviso en pantalla al conseguir uno. Visto en la Vita 75
- ✅ 27-12 (Vita 75): botones de PlayStation en pantalla; salen al usar los botones y se quitan al tocar (al volver se repintan). L2/R2 son SELECT + L/R
- 🖥️ 27-12: sin enlaces que la Vita no pueda abrir: fuera Discord y Steam del menú principal (no hay de Twitter en el juego). ⬜ Revisar los créditos
- ⬜ Convertidor en PC para que cada uno use su copia
- 🖥️ Icono y LiveArea con las imágenes del usuario (`plataforma/arte` → `plataforma/sce_sys`); el 25-12 el usuario decidió que las imágenes sí se suben al repositorio. Botón de inicio con el borde difuminado. ⬜ Verlos en la Vita

- ✅ 28-12: `genera_vpk.sh`, herramienta para el VPK personal desde la copia de cada uno (regla común 35). Desde una descarga limpia sale el mismo `eboot.bin` que el probado en la Vita 75. ⬜ Sin probar en otro PC. Publicada como 1.0.0 por decisión del usuario; sigue sin jugarse la partida completa en la Vita

## Medidas por build
| Build | Dónde | Relojes | fps | RAM | VRAM | Audio | Núcleos 0/1/2/3 |
|---|---|---|---|---|---|---|---|
| Prueba de código 24-12-2026 | Vita3K | 444/222 | no hay juego que medir | 12,8 MB reservados por la memoria del juego | 0 | 0 | sin medir |
| Combate 24-12-2026 | Vita3K (no mide rendimiento) | 444/222 | sin medir | código y datos 10,5 MB; 40 MiB para vitaGL | imágenes 43 MB (PC: hasta 48) | 0,14–0,28 ms (sin validez en la Vita) | sin medir |
| Combate 24-12-2026, primer turno en reposo | **Vita 76 real** | 333/111 | **41,9** (mapa/entrada 28,6–33) | 40 MiB para vitaGL (usa 25), quedan 136 de 176 MiB libres fuera de la memoria del juego | 69 MiB | 2,4 % de un núcleo; 4,3 % al entrar (0,41 y 0,71 ms por cuadro a 60 fps) | 30/4/1/16–23 % |
| Igual, con el sonido aligerado, 24-12-2026 | **Vita 79 real** (PCH-2000) | 333/111 | **42,1** (mapa/entrada 28,5–33) | igual | 69 MiB | 1,84 % de un núcleo; 3,28 % al entrar (0,31 y 0,55 ms por cuadro a 60 fps); peor bloque 1,74 de 21,3 ms | 30/3/1/15–25 % |
| Igual, 15.000 cuadros seguidos (unos 6 min), 24-12-2026 | Vita 79 real | 333/111 | 41,0 | memoria del juego de 10,2 a 12,8 MB: basura aún sin limpiar, no pérdida (en PC, limpiando en cada medida, fija en 10,3 MB durante 9.000 cuadros). Falta medir cuánto dura una limpieza en la Vita | 69 MiB | 1,84 % de un núcleo | 32/3/1/15–23 % |
| Igual, 40.000 cuadros seguidos (unos 16 min), 24-12-2026 | Vita 76 real | 333/111 (500/222 no se llegó a poner) | 41,0 sin bajar | memoria del juego de 10,7 a 18,1 MB: sube sin llegar a la primera limpieza automática; sigue sin verse una limpieza en la Vita | 69 MiB | 1,83 % de un núcleo (0,31 ms por cuadro a 60 fps) | 31/3/1/14 % |
| **Dibujo aligerado**, mismo combate, 25-12-2026 | Vita 75 real (PCH-1101) | 333/111 | **58,8** (antes 42,0 en la misma partida); 8 de 300 cuadros tarde; entrada y mapa 36–46 | libre fuera del juego 136 MiB al arrancar los gráficos | 69 MiB | 1,84 % de un núcleo (0,31 ms por cuadro a 60) | 39/3/1/20 % |
| Entrada y mapa aligerados, 25-12-2026 | Vita 75 y 76 reales | 333/111 | menú **60**, dificultad 59–60, mapa **60** (antes 40), combate **60** (1–2 de 300 tarde), tutorial 52 | sin cambios | 69 MiB | 0,31 ms | 41/3/1/15 % |
| Versión con MODS, menús, mapa y combate, 25-12-2026 | Vita 76 real | 333/111 | menú y mapa **60**, combate **60** con bajadas cortas a 44–57 en cambios de pantalla y animaciones | 136 MiB libres fuera del juego al arrancar los gráficos | 70 MiB | 0,31 ms | 49/3/1/18 % |
| Logros y arreglo del jefe, combate, 25-12-2026 | Vita 79 real | 333/111 | **58** de media (un cuadro de 35 ms cada 30: lo causaba el robot de pruebas; el juego solo se espera a 60). Entrada al combate ≈1 s de parón, picos de 60–130 ms en las primeras animaciones, bajadas cortas a 48–50 | memoria del juego 15 MB; imágenes 44 MB; VRAM 70 MiB; sonido 0,3–0,9 ms; núcleos 48–65/3–7/1/15–25 % |
| Sin parón de imágenes + guardado en segundo plano, 27-12-2026 (versión PRUEBAS) | Vita 79 real | 333/111 | Combate en reposo **60,1**; mapa 58. Entrada al combate: sin parón de 1 s; un cuadro de 120 ms (88 de limpieza de memoria) y varios de 30–80 ms, **0 imágenes leídas**. Aviso de tutorial 47–52. Primer paso al mapa 0,4 s (962 objetos). Arranque 5,3–6,2 s | VRAM 72 MiB; RAM libre tras gráficos 136 MiB; sonido 0,31–0,37 ms; núcleos 39–56/4/6/22 % |
| Botón LOGROS e iconos PS, 27-12-2026 (versión PRUEBAS) | Vita 75 real | 333/111 | combate **60**; entrada al combate y tutorial 48–57 | VRAM 72 MiB; RAM libre tras gráficos 136 MiB; sonido 0,31 ms en combate; núcleos 58/4/6/14 % |

Sonido: se mide en % de un núcleo, porque trabaja a ritmo fijo; dividirlo por los cuadros dibujados lo infla cuando los fps bajan (el «1,49 ms» de la primera medida). Descompresión acelerada el 24-12 (mismo resultado, la mitad de tiempo en PC): en la Vita el sonido completo gasta un 25 % menos.

## Órdenes
- `tools/traducir.sh -c` traduce · `tools/prueba.sh` prueba en PC · `tools/vita.sh` compila para Vita · `tools/vita3k.ps1` prueba en Vita3K
- `tools/datos/paquete.py` une los datos en `work/datos.paq`: se copia a `ux0:data/alina/` y el juego lo desempaqueta la primera vez (54 s en la Vita)
- `pruebas/guiones/medida.txt` como `ux0:data/alina/guion.txt`: entra solo al combate, mide y se cierra; el resultado queda en `registro.txt`
- `tools/robots.sh "1 2 3 4" 7000` juega solo (`FACIL=9` salta combates, `IDIOMA=34` español)
- `tools/datos/convierte.py img|son` convierte · después `letras.py` y `empaqueta.py` · `tools/datos/comprueba.py` revisa los datos de escenas
- El programa de prueba lleva código derivado del juego: no publicarlo.

## Partida completa con robot en la Vita (28-12-2026)

- ✅ Vita 79, 333/111: de partida nueva al tercer campeón vencido y vuelta a empezar. Sin cierres ni excepciones; en total unos 220.000 cuadros.
- Con ayudas: combates normales saltados, enemigos con 1 de vida y Alina curada. Solo el primer campeón (arañas) lo venció el robot; los otros dos se forzaron a los 9000 cuadros porque no les acertaba. El jefe secreto no se peleó.
- Fluidez antes del cambio: en combate 35–58 fps (media 49). Con el cambio: 60 en menú y 30 en combate.
- Memoria: VRAM máxima 75 MiB. Núcleos en combate a 30: hasta 53/21/18/29 %; a 60 el primero llegaba al 99 %.
- Audio: media 0,46 ms por cuadro de 1/60; ⬜ en 12 de 661 tramos pasó de 1 ms (máximo 1,5).
- ⬜ `vita-elf-create` se cae (0xC0000374) según cómo quede colocado el programa; se enlaza con `--sort-section=alignment`. Si vuelve a pasar, cambiar el orden de enlazado.

