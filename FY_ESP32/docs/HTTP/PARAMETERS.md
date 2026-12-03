# FY-ESP32 – Web-Parameter (#195), Entwicklungsstand 03.12.2026

**Status: im Branch `feature/FY_Web_Parameters` implementiert; ein PlattformIO-Build und ein HW3-Test sind noch nicht nachgewiesen. Nicht ungeprüft auf der eingebauten FY flashen.** Die bereits installierte Firmware bleibt bis zum bewussten OTA-Update unverändert.

## Oberfläche

- Bestehendes Design und Menü beibehalten: Bedienung | Diagnose | Parameter | Netzwerk | Info.
- `/parameters`: Gleispositionen BG1–BG5, Fahren (Geschwindigkeiten, ACC/BRE, Intervalle, Rampenlängen, Mindeststrecken), Referenzieren (vier Geschwindigkeiten, Kalibrierwerte lesend).
- Spalten: Parameter, aktueller Muninn-Wert, editierbarer Wert, Einheit/Grenzen, Status. Geändert=gelb, ungültig=rot. `Abbrechen` verwirft Entwürfe.
- Browser hält Änderungen lokal bis `Speichern`. Ohne REMOTE-Bedienhoheit (selbe Registerkarte), im Fahrzustand oder bei ungültigen Werten kein Speichern.
- Beim Speichern werden die bestehenden `SET_PARAM`-Befehle an Muninn geschickt; danach je geändertem Bereich `SAVE` und Rücklesen.
- Segmentweise Speicherung ist **keine Gesamttransaktion**: NACK, Timeout oder unterbrochene Verbindung können Teilübernahmen hinterlassen. Kein automatischer Retry; vor erneutem Versuch `Abbrechen`/Neu laden.
- REMOTE-Token bleibt beim Wechsel Bedienung → Parameter innerhalb derselben Browser-Registerkarte über `sessionStorage` erhalten. Die Parameterausgabe ist im Heimnetz lesbar, Änderungen sind nur für den REMOTE-Besitzer zulässig. Keine Web-Authentifizierung im fremden Netzwerk.

## Motor- und NVM-Schema

Das bisherige Segment `motor` **Version 2, 34 Byte** (17 uint16-Werte) wird nicht migriert. Neu: separat angehängtes NVM-Segment `refs` **Version 1, 8 Byte** (4 uint16-Werte, Little Endian, CRC32). Bei `NOT_FOUND` werden die bisherigen Referenzgeschwindigkeiten einmalig mit CRC gespeichert. Fehlerhafte CRC/Version überschreibt der Boot **nicht** stillschweigend; NVM-Fehlerbit 3. Gültigkeitsbit 3 meldet den neuen Bereich. `RESTORE_DEFAULT` für Segment 3 ermöglicht gezielte Wiederherstellung; Kalibrierung bleibt ausschließlich über lange REF reparierbar.

| ParamId | Name | Referenzphase | Default | Bereich |
| --- | --- | --- | ---: | --- |
| 0x04 | V_REF_MIN | FIRST_PASS, BACKOFF, SECOND_PASS | 80 Schritte/s | 40–800 |
| 0x14 | V_REF_SEEK | SEEK_MOTOR, erste Endschaltersuche | 160 Schritte/s | 40–800 |
| 0x15 | V_REF_APPROACH | APPROACH, Grobannäherung | 200 Schritte/s | 40–800 |
| 0x05 | V_REF | SEEK_OPPOSITE, schnelle Gegenfahrt | 300 Schritte/s | 40–800 |

Die schnelle Nachfahrt auf BG3 verwendet weiterhin das normale **Fahrprofil**, nicht die REF-Frequenzen.

## Fahrprofil: V_MAX bis 1500 Schritte/s

`V_MAX` (ID 0x02) ist von 40 bis 1500 Schritte/s einstellbar. Der bisherige Default bleibt **800 Schritte/s**. `V_MIN` und `V_POS` bleiben bei 40–800 Schritte/s, und die vier REF-Frequenzen bleiben bei 40–800. Das Motor-`rampValid()` und `stepTimerConfigureProfile()` haben dieselbe neue Obergrenze; die langsameren direkten Start- und Referenz-Timerpfade werden nicht aufgeweitet. Aufgrund der Nano-Timer-Reload-Quantisierung ist die reale Ausgangsfrequenz nur angenähert (bei 1500 ergibt der Reload 20 und damit ungefähr 1488 Schritte/s). **Mechanische Freigabe und Hardwaretest bei zunehmender Geschwindigkeit bleiben erforderlich.**


`SAVE` und `RESTORE_DEFAULT` benutzen die bestehende Datenfolge `[0x7F/0x7E, Bereich, 0xAA, 0x55]` mit neuem Bereich 3. Ein erfolgreicher SAVE tatsächlich geänderter Fahr- oder Referenzwerte entwertet wie bisher die aktuelle Referenz.

## Neue HTTP-Routen

- `GET /api/v1/parameters?token=...` – nur Muninn-RAM-Snapshots und Berechtigung/Stillstand, keine WLAN-Einstellungen.
- `POST /api/v1/parameters/set` – Formularfelder `token`, `id`, `value`, in REMOTE und Stillstand; sendet `CMD_SET_PARAM`.
- `POST /api/v1/parameters/save` – Formularfelder `token`, `area` (1 Tracks, 2 Motor, 3 REF); sendet `CMD_SET_PARAM` mit SAVE-Muster.

ACK stammt erst aus passender Muninn-Antwort; Timeout gilt als UNKNOWN und verlangt Statusprüfung. Die bestehende STOP-Prioritätsqueue und die Motor-/Fahr-Routen bleiben unverändert.

## Gezielte Abnahme vor Merge

1. `pio run -e esp32dev`; Kompilierung und Flashbelegung prüfen. Kein `esp32dev_ota_bench` auf HW3 verwenden.
2. Bestehende Werte vor dem Test über UART/Status dokumentieren. Motor-, Tracks- und Kalibrierwerte dürfen durch das neue REF-Segment nicht verändert werden.
3. Im Browser `/parameters` laden. Alle 5 Track-, 17 Motor-, 4 REF-Parameter und 3 lesbare Kalibrierwerte prüfen. Referenz-Defaultwerte **ohne eigene Änderungen** zuerst gegen die bisherige mechanische REF vergleichen.
4. REMOTE auf Bedienseite einschalten, per Hauptnavigation zu Parameter wechseln. Nur der besitzende Tab darf editieren; zweiter Tab nur lesen. Lease nach Netzverlust prüfen.
5. Leere/ungültige Werte, 39/801 für REF, `V_MIN > V_MAX`, Gleise außerhalb LSR: Speichern muss blockieren. Abbrechen darf keine RAM-/NVM-Änderung auslösen.
6. Im Stillstand einzeln einen ungefährlichen Wert ändern, SAVE, Rücklesen und Power-Cycle prüfen; Werte mit dokumentiertem Ausgangszustand wiederherstellen.
7. Parameterwechsel/Save während REF oder Fahrbetrieb muss mit NACK/BUSY abgewiesen werden. STOP muss möglich bleiben. Diese Konkurrenztests nur beaufsichtigt.
8. Erst nach bestandener Abnahme kleine, dokumentierte Änderungen an den vier REF-Frequenzen und beaufsichtigte kurze/lange REF testen. `V_REF_SEEK`, `V_REF`, `V_REF_APPROACH` und `V_REF_MIN` müssen tatsächlich unterschiedliche Phasen beeinflussen.
9. CRC-Fehler und NVM-Recovery ausschließlich auf einem Testaufbau prüfen, nicht an der produktiven FY.

**Noch kein CI-/Hardwarebeleg:** dieser Branch darf nicht als bereits abgenommen gekennzeichnet werden.
