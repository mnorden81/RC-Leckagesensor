# Changelog

Neueste Version oben. Ein Push auf main mit neuer Version legt automatisch ein Release an.

## v0.20 (RC_Common 1.15.2)
- **Fix: Lua-Menü über Funk lief mit der vorigen Version langsam (RC_Common 1.15.2).** Die neue Sendebremse ließ bei Stau auch Pakete mit Lua-Anfragen aus, der Sender musste dann nachfragen. Pakete mit Lua, Kommandos oder Telemetrie haben jetzt Vorrang (bis 16 statt 6 offene Pakete), nur reine Kanal-Frames werden bei Stau ausgelassen.
- **Funk sendet jetzt mit 6 Mbit/s statt 1 Mbit/s** (wie schon der WM-Modus). Eine Zentrale schickt jedes Paket einzeln an jeden Teilnehmer, bei 4 Teilnehmern 400 Pakete pro Sekunde. Mit 1 Mbit/s war die Luft so voll, dass am D1 Mini rund 40 % davon ausfielen (Verlust-Anzeige beim Teilnehmer). Alle Teile empfangen jede Rate, ältere Firmware bleibt kompatibel. Die Reichweite ist etwas geringer, im Modell spielt das keine Rolle.
- Noch nicht auf Hardware getestet.

## v0.19 (RC_Common 1.15.1)
- **Fix: Funk (ESP-NOW) brach nach 1–2 Minuten dauerhaft ab, alle Sensoren gingen verloren (RC_Common 1.15.1).** Aufgefallen am RC-Modellbauer-Soundmodul (D1 Mini) als Zentrale: Nach einem kurzen Stau im Funkteil startete die Selbstheilung ESP-NOW neu, danach war die Warteschlange sofort wieder voll, und das Modul startete den Funk bis zu 8-mal pro Sekunde neu. Es kam nichts mehr durch, die Teilnehmer gingen in den Failsafe und die WebUI war kaum noch erreichbar.
- Jetzt sind höchstens 6 Pakete gleichzeitig unterwegs. Ist das Funkteil voll, wird ein Paket ausgelassen (das nächste Kanal-Frame kommt wenige ms später), das gilt nicht mehr als Fehler. Neu gestartet wird nur noch, wenn 2 s lang gar keine Quittung kommt oder 50 echte Sendefehler hintereinander auftreten, und höchstens einmal je 10 s.
- Das serielle Protokoll nennt beim ersten Sendefehler und bei jedem Neustart den genauen Fehler, offene Pakete und freien Speicher; `/api/funk` hat dazu `lasterr` und `txbusy`.
- Gleicher Funk-Code in allen Modulen mit Funk, deshalb überall mit dieser Version.
- Noch nicht auf Hardware getestet.

## v0.18 (RC_Common 1.15.0)
- **Neustart einheitlich mit allen Modulen (RC_Common 1.15.0, vorher 1.10.2).** Die Taste „Neustart“ speichert jetzt vorher und startet 0,5 s nach der Antwort neu, die Seite wartet, bis das Modul wieder antwortet, und lädt dann neu. Neues Lua-Feld „Neustart“ (Nein/Jetzt, ID 22). Firmware-Update und Werkseinstellung starten über denselben Ablauf neu.
- **WLAN bleibt nach einem Neustart an.** War das WLAN vor dem Neustart an (auch nur per BOOT-Taste oder Auto-WLAN), ist es danach sofort wieder an. Vorher war es nach „Neustart“ oder einem Update aus, solange ein RC-Signal anlag. Nach Strom aus gilt wie bisher „Dauerhaft an“.
- RC_Common auf denselben Stand wie die anderen Module gebracht (1.15.0). Der Leckagesensor nutzt davon nur CRSF, Lua, LED, WLAN, OTA und Werkseinstellung, die Fühlermessung bleibt im Sketch unverändert.
- **WLAN-Werkseinstellung wie bei allen Modulen:** „Dauerhaft an“ ein, Auto-WLAN ohne RC-Signal aus (bisher ein). Gilt für neue Module und nach einer Werkseinstellung, gespeicherte Einstellungen bleiben.
- Noch nicht auf Hardware getestet.

## v0.17 (RC_Common 1.10.2)
- **WLAN war nach dem Start immer sichtbar, auch bei „Dauerhaft an“ = aus.** Beim Start bereitete die Firmware das WLAN im AP-Betrieb vor, damit der Webserver nicht abstürzt. Dabei startete der ESP32 aber sofort den zuletzt gespeicherten Zugang. Jetzt wird das WLAN beim Start nur im Empfangsbetrieb (STA, sendet nichts) vorbereitet. Der Zugang erscheint erst, wenn das WLAN wirklich eingeschaltet wird („Dauerhaft an“, Lua, BOOT-Taste oder Auto-WLAN bei Signalverlust). Gleicher Fehler wie Multiswitch v5.23.
- Noch nicht auf Hardware getestet.

## v0.16 (RC_Common 1.10.2)
- **WLAN bleibt am Windows-Laptop verbunden (RC_Common 1.10.2):** Das Modul meldet sich beim Verbinden nicht mehr als Router (DHCP ohne Gateway und DNS). Vorher trug Windows 10/11 das Modul als Weg ins Internet ein und trennte nach einigen Minuten, erst Neuverbinden half.
- **Kein langer Hänger mehr, wenn ein Gerät aus dem WLAN fällt:** Die Hauptseite wird mit 3 s Zeitlimit gesendet (vorher bis zu 17 s Stillstand, `errno 11` im Log).
- Gleicher Fix wie Sound-Basis v7.46, dort auf Hardware getestet. In diesem Modul noch nicht auf Hardware getestet.

## v0.15 (RC_Common 1.10.1)
- **Aufgeräumt (RC_Common 1.10.1), keine neue Funktion:** In der CRSF-Bibliothek rund 300 Zeilen ungenutzter Code und auskommentierte Debug-Ausgaben entfernt. Die S.Port-Datei heißt jetzt `sport_bus` statt `sport_lipo`, weil sie seit 1.9.0 den ganzen Bus abfragt.
- Noch nicht auf Hardware getestet.

## v0.14 (RC_Common 1.10.0)
- RC_Common 1.10.0: Nur der Funk-Teil der Module ist neu (Bündel, ELRS-Link-Status, Selbstheilung). Der Leckagesensor nutzt keinen Funk, hier ändert sich nichts außer der Versionsnummer.

## v0.13 (18.12.2026, RC_Common 1.9.3)
- **RC_Common auf 1.9.3**, gleicher Stand wie alle anderen Module. Für den Leckagesensor wirkt davon nur der Fix im Lua-Menü (CRSF_ESP32 1.2.3): Ordner werden in Chunks gesendet, ein großer Ordner passte sonst nicht ins 64-Byte-Paket (in der Sound-Basis führte das zur Neustart-Schleife beim Laden des Lua). Der neue S.Port-Teil betrifft diese Firmware nicht.
- Sonst keine Änderung. Noch nicht auf Hardware getestet.

## v0.12 (18.12.2026, RC_Common 1.8.1)
- **RC_Common von 1.7.0 auf 1.8.1 angehoben**, gleicher Stand wie Multiswitch, Multiswitch-Sound, Sound Mini und CRSF-Router S3. Damit hat auch der Leckagesensor die Längenprüfung im Lua-Puffer (512 Byte statt 256, INFO-Felder auf 64 Byte begrenzt). Die übrigen Neuerungen aus 1.8.0/1.8.1 (UART-Rolle „Leck“ für die anderen Module) betreffen diese Firmware nicht.
- Sonst keine Änderung. Noch nicht auf Hardware getestet.

## v0.11 (09.12.2026, RC_Common 1.7.0)
- **Neu: Werkseinstellung mit Rückhol-Kopie** (gleich in allen Modulen, RC_Common `factory_reset`). Löscht den NVS-Bereich `leck` und startet neu. Vorher legt das Modul eine Rückhol-Kopie an, „Letzten Reset rückgängig“ / Lua „Reset rueckgaengig“ spielt sie zurück.
- Auslöser: WebUI „WLAN & System“, Karte „Werkseinstellung“; Lua-Ordner „Werkseinstellung“ (Felder 18–21, „Sicher?“ und innerhalb von 10 s „JA, jetzt“); BOOT-Taste 10–15 s halten und loslassen (LED blinkt rot, ab 10 s Dauerlicht, über 15 s = Abbruch).
- BOOT-Taste: WLAN jetzt mit 2–5 s halten und **loslassen** (vorher nach 2 s ohne Loslassen).
- Noch nicht auf Hardware getestet.

## v0.10 (07.12.2026, RC_Common 1.6.0)
- Erste Firmware: separates Sensormodul für ESP32-C3 SuperMini und ESP32-S3-Zero (eine Firmware, Pins per Compiler).
- Zwei Fühler, Messung per ADC mit getaktetem Pull-up (1 s, 50 ms), Schwelle 5–95 %, Alarm nach 1–30 s.
- CRSF-Telemetrie als Temperatur-Frame (Alarm, Nässe Fühler 1/2), Lua-Menü, Status-LED, Alarmausgang GPIO 5.
- Weboberfläche: Zustand mit Nässe-Balken, Einstellungen, Alarm testen, WLAN, Export/Import, Firmware-Update.
- Fühlertyp wählbar (Lua Feld 17, WebUI): „Eigenbau 100k“ (50 ms Messzeit, Schwelle 30 %) oder „Grove 1M“ für den Seeed Grove Water Sensor 101020018 (250 ms, Schwelle 50 %). NVS `ftyp`. Anschluss im README.
- Vierter Fühlertyp „Ohne VCC (int. Pull-up)“: nur Signal und GND, interner Pull-up nur zum Messen, Entscheidung digital (nass/trocken), Spannung als Info. Vorbereitung für den Fühler am RX eines UART-Ports der Module. README: Anschluss am UART-Port und Testprotokoll für den C3-Test.
- Dritter Fühlertyp „Modul S8050“ für das rote „Water Level Sensor“-Modul (S, +, −): Spannung steigt mit Wasser, Messung umgedreht (2,6 V = 100 %).
- Build per GitHub Actions. Noch nicht auf Hardware getestet.

## v0.01 (06.12.2026)
- Erster Entwurf: Schaltbild, Einbauskizze im Rumpf, Kammfühler, Teileliste, freie GPIOs je Modul (docs/index.html).
- Noch nicht aufgebaut, keine Firmware.
