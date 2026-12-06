# RC-Leckagesensor

Leckagesensor für RC-Modellboote: zwei blanke Fühler an der tiefsten Stelle im Rumpf (Bilge) melden Wasser an einen ESP32.

**Schaltplan, Einbauskizze und Teileliste:** [docs/index.html](docs/index.html)
(im Browser öffnen, z. B. über GitHub Pages aus dem Ordner `docs/`)

## Prinzip

- Ein **Takt-GPIO** speist einmal pro Sekunde für ca. 50 ms über **R1 = 100 kΩ** den Messknoten.
- Ein **Mess-GPIO** liest den Knoten: HIGH = trocken, LOW = nass (Wasser verbindet Fühler A mit GND).
- **C1 = 100 nF** nach GND entstört, **R2 = 1 kΩ** in der Messleitung schützt den Eingang (optional).
- Zwischen den Messungen liegen beide Fühler auf 0 V: kaum Korrosion, keine Elektrolyse.
- Alarm erst nach 3 nassen Messungen hintereinander (Spritzer lösen nichts aus).

## Freie GPIOs an den PiperPilot-Modulen (Stand 06.12.2026)

| Modul | Board | Mess-GPIO | Takt-GPIO | Hinweis |
|---|---|---|---|---|
| Sound Mini S3 | ESP32-S3-Zero | 9 | 10 | GPIO 9–13 frei, ADC-fähig |
| Sound Mini C3 | ESP32-C3 Pro Mini | 10 | 7 | frei nur 0, 7, 10 |
| Multiswitch-Sound S3 | ESP32-S3-DevKitC-1 | 8 | 9 | auf der Platine nicht beschaltet, an der DevKit-Leiste anlöten |
| Multiswitch S3 | ESP32-S3-Zero | 3 | – | Ein-Pin-Variante mit internem Pull-up, oder 1/2 wenn Port C frei |
| Multiswitch C3 | ESP32-C3 SuperMini | – | – | kein Pin frei |

## Stand

Entwurf. Schaltung nicht aufgebaut und nicht getestet. Noch keine Firmware-Unterstützung in den Modulen.

Autor: PiperPilot
