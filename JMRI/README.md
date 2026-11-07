# FY-UVB in JMRI – erster Offline-Test (07.11.2026)

## Ausgangspunkt

- **Arbeitsdatei:** `JMRI/UVB.jmri/JMRI_Fiddle_YArd.xml` (JMRI PanelPro 5.14)
- **Foto/Hintergrund:** `JMRI/UVB.jmri/Fiddle_YArd.jpg`
- **Testskript:** `JMRI/scripts/FY_Brueckenanzeige_Demo.py`
- **Memories:** `FY_TargetTrack` (System `IM:AUTO:0001`), `FY_CurrentTrack` (`IM:AUTO:0002`)

Es gibt **eine feste Einfahrt**, **fuenf Gleise auf einer gemeinsamen
Schiebebuehne** und **neun feste Abstellgleise**. Der gewoehnliche JMRI-Traverser
mit nur einem bewegten Gleis stellt diese Mechanik nicht korrekt dar.
Die grafische Buehnenlage ist daher eine Anzeige ueber das FY-Istgleis,
**keine eigenstaendige Fahrlogik**.

## Test ohne ESP32 und ohne aufgebaute Hardware

1. Das JMRI-Profil und den LayoutEditor `Fiddle_YArd.any` mit der
   **aktuellen** `JMRI_Fiddle_YArd.xml` laden.
2. In PanelPro **Scripting → Run Script…** oeffnen und
   `FY_Brueckenanzeige_Demo.py` waehlen.
3. Es erscheint ein separates, kleines Testpult mit zwei Reihen:
   - **ZIEL BG1–BG5** schreibt nur `FY_TargetTrack`;
   - **IST BG1–BG5** schreibt testweise `FY_CurrentTrack` und
     soll die fuenf Gleise der Buehne im LayoutEditor gemeinsam verschieben.
4. **Pruefen:** ZIEL aendern darf die Buehne **nicht** bewegen.
   Erst eine simulierte IST-Aenderung muss die komplette Buehne verschieben.
   Die feste Einfahrt und alle rechten Abstellgleise muessen stehenbleiben.
5. Das **Testpult schliessen**. Das Skript entfernt seine Listener und
   restauriert die urspruenglichen Gleispunkt-Koordinaten.

### Wichtige Grenzen des Prototyps

- **Kein Motorbefehl!** Das Skript ruft keine ESP32-Schnittstelle auf.
  JMRI-Memories enthalten hier **simulierte** Werte. Testpult nicht zusammen
  mit einer produktiven JMRI/FY-Verbindung nutzen.
- **Gleisplan waehrend der Demo NICHT speichern**: Die Koordinaten der zehn
  JMRI-Punkte werden im Arbeitsspeicher verschoben. Das normale Speichern
  waehrend einer Demo koennte diese Testpositionen in die XML schreiben.
  Das Skript selbst schreibt keine Datei.
- **Der Hintergrund `Fiddle_YArd.jpg` enthaelt die Brueckengleise als
  fest eingezeichnete Linien.** Deswegen koennen vorerst Doppelgleise
  sichtbar sein: Der Test prueft die *dynamischen JMRI-Gleissegmente*, noch
  nicht die endgueltige Grafik. Spaeter muss das statische Hintergrundbild
  im Brueckenbereich angepasst oder durch eine dynamische Ebene ersetzt
  werden, ohne den Originalplan zu zerstoeren.
- Keine fiktive Fahrtanimation: `FY_CurrentTrack` soll spaeter ausschliesslich
  aus **bestaetigter realer Position** abgeleitet werden, nicht aus
  `FY_TargetTrack` oder einem HTTP-ACK.
- Nicht in `main` mergen, bevor der JMRI-5.14-Test auf dem Rechner
  und die spaetere ESP32-HW3-Integration bestanden sind.

## Zuordnung im vorhandenen LayoutEditor

| Brueckengleis | JMRI-Segment | Punkte links/rechts | Linker Basis-Y-Wert |
| --- | --- | --- | ---: |
| BG1 | F5-S-0 | EB7 / EB8 | 130 |
| BG2 | F16-S-0 | EB1 / EB2 | 190 |
| BG3 | F17-S-0 | EB21 / EB22 | 251.04 |
| BG4 | F18-S-0 | EB17 / EB18 | 300 |
| BG5 | F19-S-0 | EB3 / EB4 | 360 |

Die konstante Einfahrt liegt bei Y=255. Fuer die Visualisierung gilt
`Versatz = 255 - Basis-Y des gewaehlten BG`.
Alle zehn Bruecken-Endpunkte erhalten **denselben Versatz**.

## Danach: echter JMRI-Anschluss

1. Status vom ESP32 lesen und `FY_CurrentTrack` nur bei tatsaechlich
   bestaetigter Position setzen (bei ungueltiger REF/unbekannter Lage
   kein willkuerliches Istgleis).
2. JMRI-AUTO-Bedienhoheit/Authentifizierung/Heartbeat nach
   `FY_ESP32_Web/docs/BEDIENHOHEIT_JMRI.md` im ESP32 implementieren.
3. Gleiswahl, Referenzfahrt, GO/STOP und Fehler-/Statusrueckmeldung
   durch den vorhandenen FY-Kommandokern. STOP bleibt unabhaengig von
   Bedienhoheit verfuegbar.
4. Ende eines Fahrbefehls nur durch bestaetigten FY-Motorstatus,
   **nicht** durch HTTP-ACK, erkennen.
5. Auf realer HW3 verifizieren und erst dann JMRI-Automatisierung
   freigeben.

Das ist eine **Zwischenstufe** und kein fertiger JMRI-Controller.
