# FY UVB – Release 3.5.0

**03. Dezember 2026 · ESP32 / HW3 · Stand für den praktischen Betrieb**

Die Steuerung der FY-Schiebebühne erreicht mit 3.5.0 einen neuen, nachvollziehbaren Erprobungsstand. Webbedienung, Parameterpflege, Diagnose und Firmware-Updates sind im Alltag nutzbar. Als Nächstes folgen die präzise Gleisverlegung, reale Übergabefahrten mit Wagen und die anschließende JMRI-Anbindung.

> **„Bananensoftware – sie reift beim Kunden.“** Hier bedeutet das: Weiterentwicklung anhand unserer echten Betriebserfahrungen, nicht das Überspringen notwendiger Prüfungen.

## Neu in diesem Stand

- **Konsistente Webnavigation:** Bedienung, Diagnose, Parameter, Netzwerk, Info; bisherige Bedienoberfläche bleibt erhalten.
- **Parameterseite mit zentralem Speichern/Abbrechen:** Gleispositionen BG1–BG5, Fahrprofil sowie Referenzfahrgeschwindigkeiten. Aktuelle und neue Werte nebeneinander, verständliche Eingabe- und Statusmeldungen, kontrolliertes Speichern und Rücklesen.
- **Konfigurierbare Referenzgeschwindigkeiten:** vier REF-Fahrphasen mit eigenen persistenten Parametern; bisherige Standardwerte bleiben bestehen.
- **Fahrprofil:** `V_MAX` lässt sich bis 1500 Schritte/s konfigurieren (bisher max. 800); der **Default bleibt 800 Schritte/s**. `V_MIN`, `V_POS` und Referenzgeschwindigkeiten bleiben bei höchstens 800.
- **Firmware-Update in der Diagnose:** OTA-Status, lokale Freigabe, Firmwaredatei, Fortschrittsanzeige und Ergebnis direkt auf der Diagnoseseite; die bewährte Adresse `/ota` bleibt erreichbar.
- **Netzwerk- und Diagnoseseiten:** weiter im einheitlichen Webdesign. Die redundante Rohdatenansicht wurde aus der Diagnose entfernt.

## Bewährter Funktionsumfang aus früheren Versionen

- Lokale Bedienung über Keyboard/OLED sowie Webbedienung mit kontrollierter Bedienhoheit.
- Referenzfahrt und positionsbezogene Fahrbefehle der Bühne (BG1–BG5).
- STOP-Verriegelung, Zustands-/Sensoranzeigen sowie die persistente Ablage von Motor-, Gleis- und Kalibrierungsdaten.
- WLAN-Konfiguration sowie OTA-Firmwareupdate.

## Abnahme und Erprobungsstand

Die Web-/OTA-Funktionen und die Parameterpflege wurden an der eingebauten FY praktisch verwendet. Ein umfassender Nachweis für **alle** Fehlerfälle, Grenzwerte und Fahrzustände liegt noch nicht vor.

**Vor einer Freigabe der letzten Versionsänderungen:** Clean-Build von `FY_ESP32` mit PlatformIO (Environment `esp32dev`), anschließend kontrollierter Hardwaretest. Die zuletzt angehobene `V_MAX`-Obergrenze bis 1500 Schritte/s ist in der aktuellen Codebasis statisch geprüft, aber noch **nicht** im realen Fahrbetrieb bei 1500 Schritte/s abgenommen. Diese Änderung betrifft nicht die voreingestellte Fahrgeschwindigkeit.

Geplanter nächster Einsatz: Einfahrgleis verlegen, fünf Brückengleise exakt auf Länge bringen, erste Fahrprobe mit rollendem Material und schrittweiser Aufbau der Abstellgleise. Danach folgen nach Bedarf praxisbedingte Korrekturen und die JMRI-Anbindung.

## Offene Arbeiten

- **#97 Mechanik:** Gleisbau, Übergänge, Befestigungen – für den vollen Fahrbetrieb noch offen.
- **#160 JMRI:** Anbindung/Betriebsart AUTO bleibt ein eigenes Entwicklungsprojekt.
- **#158 NVM:** spezielle Persistenz- und Recovery-Nachweise sind noch offen; die Referenzgeschwindigkeiten sind inzwischen implementiert.
- **#152 / #187:** gezielte Queue-, STOP- und Robustheitsprüfungen, keine pauschale Vollabnahme.
- **#163 / #179 / #12:** statische Prüfung, Doxygen und Dokumentations-Nacharbeiten.
- **#181:** übergreifender Fehlerspeicher noch nicht implementiert.
- **#168:** weitere Referenzieroptimierung nach Messungen entscheiden.
- **#196:** zusätzliche Nachbau-/Löttabellen-Dokumentation.
- **PR #194:** getrennte Änderung zum mDNS-/IP-Hinweis, noch nicht in `main`.

## Versionierung und Rückverfolgung

- Letztes zuvor veröffentlichtes GitHub-Release: **3.2.0_OTA** vom 06.11.2026.
- Die Versionsnummer **3.5.0** benennt den nun zusammengeführten Projektstand; die Bezeichnung impliziert **keine separat veröffentlichten Releases 3.3.0/3.4.0**.
- Die Arbeiten an der Parameterseite wurden mit **PR #197** nach `main` übernommen; **Issue #195** ist abgeschlossen.
- Ein GitHub-Release-/Tag-Verweis wird erst nach Erstellung des endgültigen Releases ergänzt.

> Kein Firmware-Binary wird mit diesem Dokument als getestet ausgegeben. Ein Release-Tag bezeichnet zunächst einen nachvollziehbaren Quellcode-Stand.
