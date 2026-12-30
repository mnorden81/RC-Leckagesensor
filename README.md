# RC-Leckagesensor

Leckagesensor für RC-Modellboote: zwei blanke Fühler an der tiefsten Stelle im Rumpf (Bilge) melden Wasser an einen ESP32.

**Empfohlener Fühler:** Seeed Grove Water Sensor (Art.-Nr. 101020018), ca. 20 × 40 mm, fertiges Kabel mit Grove-Stecker ([Seeed Wiki](https://wiki.seeedstudio.com/Grove-Water_Sensor/)). Er funktioniert am eigenen Leckagesensor-Modul und an jedem freien UART-Port der PiperPilot-Module (Port-Rolle „Leck“, siehe unten).

**Schaltplan, Einbauskizze und Teileliste:** [docs/index.html](docs/index.html)
(im Browser öffnen, z. B. über GitHub Pages aus dem Ordner `docs/`)

## Firmware-Video

[![Firmware-Video Teil 6: Leckagesensor und Werkzeuge (zum Abspielen anklicken)](https://github.com/mnorden81/RC-CRSF-Router-ESP32-S3/raw/main/docs/video/firmware/vorschau-teil6.jpg)](https://github.com/mnorden81/RC-CRSF-Router-ESP32-S3/blob/main/docs/video/firmware/PiperPilot_Firmware_Teil6_Leckagesensor_Werkzeuge.mp4)

Teil 6 zeigt den Leckagesensor, die Sound-Aufbereitung und den Web-Flasher mit Sprecher (ca. 2 Minuten). Alle sechs Teile der Reihe „PiperPilot Firmware im Überblick“ liegen im Repo [RC-CRSF-Router-ESP32-S3](https://github.com/mnorden81/RC-CRSF-Router-ESP32-S3/tree/main/docs/video/firmware).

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

## Eigene Firmware (v0.11)

Separates Sensormodul mit ESP32-C3 SuperMini oder ESP32-S3-Zero, Sketch in `firmware/RC_Leckagesensor/`. Eine Firmware für beide Boards, der Compiler wählt die Pins. Arduino IDE: Board „ESP32C3 Dev Module“ bzw. „ESP32S3 Dev Module“, **USB CDC On Boot: Enabled**. Fertige Dateien baut GitHub Actions (Reiter Actions, Artefakt `RC_Leckagesensor-C3` / `-S3`).

| Anschluss | ESP32-C3 SuperMini | ESP32-S3-Zero |
|---|---|---|
| CRSF vom Empfänger/Router (RX / TX) | GPIO 20 / 21 | GPIO 44 / 43 |
| Fühler 1: Mess (ADC) / Takt | GPIO 3 / 4 | GPIO 9 / 10 |
| Fühler 2: Mess (ADC) / Takt | GPIO 1 / 0 | GPIO 7 / 8 |
| Alarmausgang (HIGH = Alarm) | GPIO 5 | GPIO 5 |
| Status-LED | GPIO 8 (blau, Onboard) | GPIO 21 (RGB, Onboard) |
| WLAN an/aus (2–5 s halten und loslassen), Werkseinstellung (10–15 s) | BOOT-Taste (GPIO 9) | BOOT-Taste (GPIO 0) |

**Werkseinstellung (ab v0.11):** WebUI „WLAN & System“ → Karte „Werkseinstellung“, Lua-Ordner „Werkseinstellung“ (erst „Sicher?“, dann innerhalb von 10 s „JA, jetzt“) oder BOOT 10–15 s halten und loslassen (LED blinkt rot, ab 10 s Dauerlicht; länger als 15 s = abgebrochen). Setzt alle Einstellungen zurück und startet neu, WLAN danach wieder „RC-Leckagesensor“, Passwort `12345678`, http://192.168.1.1. Vorher legt das Modul eine Rückhol-Kopie an, „Letzten Reset rückgängig“ bzw. Lua „Reset rueckgaengig“ holt sie zurück.

Je Fühler: 100 kΩ vom Takt-GPIO zum Knoten, 100 nF vom Knoten nach GND, 1 kΩ (optional) vom Knoten zum Mess-GPIO, Fühler A am Knoten, Fühler B an GND. Der Alarmausgang liefert nur wenige mA: Summer oder Lampe über einen Transistor (z. B. BC337 mit 1 kΩ an der Basis) schalten.

**Fertiger Fühler: Seeed Grove Water Sensor (101020018).** Ca. 20 × 40 mm, Kammstruktur mit 1 MΩ Pull-up auf der Platine. Seeed gibt 5 V an, er läuft aber genauso an 3,3 V. **Nie an 5 V anschließen**, sonst liegt der Ausgang trocken auf 5 V und schadet dem ESP32. Anschluss ohne eigenen 100 kΩ:

| Grove-Kabel | an |
|---|---|
| Rot (VCC) | Takt-GPIO (Spannung nur während der Messung, kaum Korrosion) |
| Gelb (SIG) | Mess-GPIO (optional über 1 kΩ) |
| Schwarz (GND) | GND |
| Weiß (NC) | frei |

Dazu 10 nF von SIG nach GND (statt 100 nF). In Lua oder WebUI **„Fühlertyp: Grove 1M“** wählen: die Messung wartet 250 ms statt 50 ms, die Schwelle springt auf 50 %. Wegen des hohen Widerstands ist er sehr empfindlich, Kondenswasser kann schon melden; dann die Schwelle erhöhen. Einbau: Kammfläche nach unten zum Boden, Stecker nach oben, Rückseite, Widerstand und Stecker mit Klarlack schützen (die Platine ist nicht wasserdicht). Quelle: [Seeed Wiki](https://wiki.seeedstudio.com/Grove-Water_Sensor/).

**Fertiger Fühler: rotes „Water Level Sensor“-Modul (Pins S, +, −, Transistor S8050).** Etwa 62 × 20 mm, oft als „Wasserstandssensor“ angeboten. Es hat einen Verstärker an Bord: Wasser lässt den Ausgang S **steigen** (trocken ca. 0 V, nass bis ca. 2,6 V). Anschluss ohne R1 und C1:

| Pin | an |
|---|---|
| + | Takt-GPIO (3,3 V, nie 5 V, Spannung nur während der Messung) |
| S | Mess-GPIO (optional über 1 kΩ) |
| − | GND |

In Lua oder WebUI **„Fühlertyp: Modul S8050“** wählen, die Firmware dreht die Messung dann um (Schwelle 30 %). Flach mit den Leiterbahnen nach unten einbauen, Transistor und Stecker lackieren. Die blanken Kupferbahnen korrodieren schneller als beim Grove; Versionen mit Power-LED ziehen ein paar mA aus dem Takt-GPIO, das ist in Ordnung.

**Ohne VCC (Fühlertyp „Ohne VCC (int. Pull-up)“).** Nur Signal und GND, VCC des Fühlers bleibt frei. Zum Messen schaltet der ESP32 kurz seinen internen Pull-up (ca. 45 kΩ) ein, liest den Pin digital (LOW = nass) und zieht ihn danach auf LOW, damit der Fühler spannungslos ist. Die Spannung wird zur Info mitgemessen (WebUI). Weniger empfindlich als mit Takt-GPIO, weil 45 kΩ statt 1 MΩ: das Wasser muss zwischen den Bahnen unter etwa 15 kΩ haben. Für den Grove: Gelb (SIG) an den Mess-GPIO, Schwarz an GND, Rot und Weiß frei.

### Fühler am UART-Port der Module (Port-Rolle „Leck“)

Seit RC_Common 1.8.0 kann jeder freie UART-Port der PiperPilot-Module einen Wasserfühler auswerten: Port-Rolle **„Leck“** wählen, neu starten, fertig. Ein eigenes Modul ist dafür nicht nötig.

**Ausführlicher Bauplan mit beiden Varianten, Pin-Tabelle je Modul, Einbau und Fehlersuche:** [docs/bauplan.html](docs/bauplan.html) ([im Browser öffnen](https://raw.githack.com/mnorden81/RC-Leckagesensor/main/docs/bauplan.html))

![Testaufbau: Multiswitch S3 mit Grove Water Sensor an UART C](docs/bilder/testaufbau-multiswitch-s3.jpg)

*Erster Test am Multiswitch S3, UART C. Auf dem Foto steckt Rot noch auf +5V, das ist falsch: Rot gehört an TX oder bleibt frei.*

**Fühler:** Seeed Grove Water Sensor (Art.-Nr. 101020018), ca. 20 × 40 mm, Kammstruktur mit 1 MΩ Pull-up auf der Platine, Kabel mit vier Adern: gelb = SIG, weiß = NC (frei), rot = VCC, schwarz = GND. Bezug z. B. über Seeed oder Elektronik-Händler, Infos im [Seeed Wiki](https://wiki.seeedstudio.com/Grove-Water_Sensor/).

![Grove Water Sensor, passend zum Rumpf schräg gekürzt](docs/bilder/grove-water-sensor-gekuerzt.jpg)

*Den Fühler kann man passend zur Einbausituation im Rumpf zuschneiden, hier unten schräg gekürzt. Die Kammbahnen bleiben ganz; die Schnittkante entgraten, mit Isopropanol reinigen und mit Lack versiegeln, sonst kann sie einen Fehlalarm auslösen.*

| Variante | Grove-Ader → Port-Pin | Empfindlichkeit |
|---|---|---|
| A: TX als VCC (empfohlen) | gelb → RX, rot → TX, schwarz → GND | Grove 1 MΩ, erkennt auch sehr sauberes Wasser |
| B: Ohne VCC | gelb → RX, schwarz → GND, rot frei | interner Pull-up ca. 45 kΩ, reicht für Bilge-, Teich- und Salzwasser |

Der **+5V-Pin des Ports bleibt immer frei**, weiß wird nicht gebraucht. Einstellungen in Lua und WebUI: Versorgung, Alarm nach 1–30 s, Schwelle 1,0–3,0 V (nur RX-Pins mit ADC, sonst digital), Telemetrie-ID (Werkseinstellung 5), Test-Alarm 10 s. Telemetrie als CRSF-Temperatur, Wert 1 = Alarm (0/100).

Ab Version: Multiswitch S3/C3 v5.11, Multiswitch-Sound v1.23, Sound Mini v0.21, Sound-Basis v7.32 (V3), CRSF-Router S3 v0.4.5. Port-Rolle „Leck“ auf Hardware getestet (13.12.2026) an Multiswitch S3/C3, Multiswitch-Sound, Sound Mini, Sound-Basis und CRSF-Router S3, Leck-Aktion am Ausgang ab Multiswitch v5.12 / Multiswitch-Sound v1.24. Messwerte Multiswitch S3: trocken ca. 3,15 V, nass 0,7–1,9 V, Alarm in beiden Varianten; Telemetrie am TX16S bestätigt (Router S3).

**Neu: Leck-Aktion am Ausgang (Multiswitch S3/C3 ab v5.12, Multiswitch-Sound ab v1.24).** Am Schaltmodul kann der Fühler nicht nur melden, sondern direkt Ausgänge schalten. Für jeden der 8 Ausgänge gibt es „Bei Leck-Alarm“: Keine Wirkung (Werkseinstellung), An (z. B. Lenzpumpe), Blinken langsam / schnell / Blitz (z. B. Warnlicht) oder Aus (z. B. Motor-Relais), bei An/Blinken mit eigenem PWM-Wert. Ein gemeinsamer **Nachlauf** (0–250 s, Werkseinstellung 30 s) lässt die Aktion nach dem Trocknen weiterlaufen. Die Leck-Aktion wirkt immer, auch ohne Funksignal, und hat Vorrang vor dem Failsafe. Einstellbar im Lua-Menü (Ordner Ausgänge bzw. UART B/C) und in der WebUI (Ausgang-Details, sichtbar sobald ein Port die Rolle „Leck“ hat). Der Fühler wirkt nur auf die Ausgänge des Moduls, an dem er hängt; ein anderes Modul lässt sich über einen Logikschalter am Sender („Leck > 50“) schalten.

Tipp: Fehlen nach einem Update die Leck-Zeilen in der WebUI, hat der Browser noch eine alte Datei zwischengespeichert (alle Module haben 192.168.1.1): Seite mit **Strg+F5** neu laden.

### Test am C3 (Stand 07.12.2026)

ESP32-C3 SuperMini mit dieser Firmware, CRSF an 20/21. Grove: Gelb → GPIO 3, Schwarz → GND, Rot frei. Fühlertyp „Ohne VCC (int. Pull-up)“. Zum Vergleich danach Rot → GPIO 4 und Fühlertyp „Grove 1M“ (Variante B).

| Wasser | Variante | Spannung trocken (mV) | Spannung nass (mV) | Alarm ja/nein |
|---|---|---|---|---|
| Leitungswasser | A ohne VCC | | | |
| Leitungswasser | B TX/Takt | | | |
| Teichwasser | A ohne VCC | | | |
| Teichwasser | B TX/Takt | | | |

Spannungen stehen in der WebUI unter Übersicht neben dem Fühler. Ein paar Tropfen auf die Kammfläche reichen, Fühler danach abtrocknen.

**Messung:** einmal pro Sekunde 50 ms takten, Spannung per ADC lesen. Nässe 0 % = trocken (3,3 V), 100 % = Kurzschluss. Alarm, wenn ein Fühler die Schwelle (Werkseinstellung 30 %) so viele Sekunden hintereinander überschreitet wie eingestellt (Werkseinstellung 3 s). Der Alarm endet, wenn es genauso lange trocken ist.

**Meldung an den Sender:** CRSF-Temperatur-Frame (0x0D) einmal pro Sekunde, Quelle = „Telemetrie ID“ (Werkseinstellung 0). Wert 1 = Alarm (0 oder 100), Wert 2 und 3 = Nässe von Fühler 1 und 2 in %. In EdgeTX „Sensoren suchen“, den Alarm-Sensor z. B. „Leck“ nennen und einen Logikschalter „Leck > 50“ mit Sprachansage oder Vibration anlegen. Braucht EdgeTX mit Unterstützung für CRSF-Temperatur-Frames (ab 2.10).

**Vor Ort:** LED rot blinkend (C3: Dauerlicht) bei Alarm, sonst das gemeinsame Schema der PiperPilot-Module (grün langsam = RC-Signal OK). Alarmausgang wahlweise Aus, Dauer oder Blinken.

**Einstellungen:** Lua-Menü am Sender (Gerät „Leckagesensor@12“) oder Weboberfläche. WLAN „RC-Leckagesensor“, Passwort `12345678`, http://192.168.1.1. Ab Werk ist das WLAN dauerhaft an, Auto-WLAN ohne RC-Signal ist aus (einstellbar, 60 s). Lua und WebUI: Status, Nässe beider Fühler, Fühlertyp, Schwelle, Alarmzeit, Fühler 2, Alarmausgang, Alarm 10 s testen, Moduladresse (Werkseinstellung 12), Telemetrie ID, WLAN. WebUI zusätzlich Export/Import und Firmware-Update.

Grundlage ist eine unveränderte Kopie von RC_Common 1.9.3 (`src/RC_Common/`, CI prüft `MANIFEST.sha256`).

## Stand

Firmware v0.11 kompiliert (CI), noch nicht auf Hardware getestet. Die Fühler-Schaltung ist noch nicht aufgebaut.

Autor: PiperPilot
