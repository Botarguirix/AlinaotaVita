# Datos del juego

El repositorio no trae nada del juego. Hace falta la copia propia de Steam (versión 1.2.2, build 20395701; huellas en [VIABILIDAD](VIABILIDAD.md)). La carpeta de Steam solo se lee: se trabaja con una copia en `work/juego/`.

| Paso | Orden | Resultado (no se sube) |
|---|---|---|
| 1. Traducir el código | `tools/traducir.sh -c` | `generado/` |
| 2. Imágenes y sonidos | `tools/datos/convierte.py img` y `son` | `work/datos/img`, `work/datos/son` |
| 3. Letras | `tools/datos/letras.py` | letras que faltaban en el atlas (tildes, ruso, japonés, coreano) |
| 4. Escenas | `tools/datos/empaqueta.py` | `work/datos/juego.pak` |
| 5. Un solo archivo | `tools/datos/paquete.py` | `work/datos.paq`, se copia a `ux0:data/alina/` |

`tools/datos/comprueba.py` revisa que las escenas se leen enteras, byte a byte.

El convertidor de doble clic para jugadores está pendiente.
