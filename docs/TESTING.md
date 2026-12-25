# Pruebas

| Qué | Orden |
|---|---|
| Base del motor contra el .NET real | `tools/prueba.sh O0` |
| Un guion de botones con fotos, en PC | `tools/pj.sh pruebas/guiones/combate.txt` |
| Partidas automáticas en PC | `tools/robots.sh "1 2 3" 50000` |
| Lo mismo en el Vita3K propio | `pwsh tools/vita3k.ps1 -Guion pruebas/guiones/combate.txt -Segundos 85` |

## Partidas automáticas
`FACIL` decide qué se salta: `1` nada (enemigos a 1 de vida y Alina curada), `100` todos los combates y recompensas, `101` todo menos los campeones. `DIAG_NAV=1` anota en qué pantalla está. `IDIOMA=34` español. Solo se dibujan los cuadros cercanos a las fotos (`LIGERO=` lo apaga).

Sirven para encontrar cierres y pantallas rotas; no sustituyen a jugar.

## Qué cuenta como hecho
Vita3K comprueba el comportamiento, no la velocidad. Nada se da por bueno hasta verlo en la consola.
