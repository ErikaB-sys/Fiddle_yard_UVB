# -*- coding: utf-8 -*-
"""
FY-UVB: Gleisbuehnen-Anzeige im JMRI LayoutEditor 5.14 testen.

Nur Simulation / Anzeige! Keine HTTP-Anfragen und keine Motorbefehle.
Die beiden Memories sind aus JMRI_Fiddle_YArd.xml:
  FY_TargetTrack  = vorgewaehltes BG1..BG5
  FY_CurrentTrack = tatsaechlich erreichtes BG1..BG5

WICHTIG: Dieses Skript veraendert die Punkt-Koordinaten des geoeffneten
LayoutEditors nur zur Laufzeit. Solange die Demo laeuft, den Gleisplan NICHT
in JMRI speichern. Nach Schliessen des Testpults werden alle Punkte
zurueckgesetzt. Die XML-Datei wird niemals durch das Skript geschrieben.
"""

from java.awt import BorderLayout, GridLayout
from java.awt.event import ActionListener, WindowAdapter
from java.awt.geom import Point2D
from java.beans import PropertyChangeListener
from java.lang import Runnable
from javax.swing import JButton, JFrame, JLabel, JPanel, SwingUtilities, JOptionPane
from jmri.jmrit.display.layoutEditor import LayoutEditor
from jmri.util import JmriJFrame

TITLE = "FY-UVB | Brueckenanzeige - NUR SIMULATION"
PANEL_NAME = "Fiddle_YArd"
TARGET_NAME = "FY_TargetTrack"
CURRENT_NAME = "FY_CurrentTrack"

# Fuenf Gleise der beweglichen Buehne (je zwei Endpunkte).
# Ursprung: JMRI/UVB.jmri/JMRI_Fiddle_YArd.xml, Commit d3f5e82.
# Alle anderen Gleise - besonders Einfahrt und Abstellgleise - bleiben fest.
BRIDGE_POINT_IDS = (
    "EB7", "EB8",       # Brueckengleis 1: F5-S-0
    "EB1", "EB2",       # Brueckengleis 2: F16-S-0
    "EB21", "EB22",     # Brueckengleis 3: F17-S-0
    "EB17", "EB18",     # Brueckengleis 4: F18-S-0
    "EB3", "EB4",       # Brueckengleis 5: F19-S-0
)

# Y der linken Brueckengleis-Enden im gespeicherten Layout (Pixel).
# Ziel: ausgewähltes Brueckengleis liegt vor der festen Einfahrt bei Y=255.
# Die Abstaende bleiben erhalten: Es verschiebt sich die ganze Buehne.
BRIDGE_TRACK_Y = {1: 130.0, 2: 190.0, 3: 251.04,
                  4: 300.0, 5: 360.0}
ENTRANCE_Y = 255.0


def find_layout_editor():
    editors = list(JmriJFrame.getFrameList(LayoutEditor))
    matches = [e for e in editors if PANEL_NAME.lower() in
               str(e.getTitle()).lower()]
    if len(matches) == 1:
        return matches[0]
    if len(matches) == 0 and len(editors) == 1:
        return editors[0]
    raise RuntimeError(
        "Bitte genau den LayoutEditor '%s' oeffnen; gefunden: %d"
        % (PANEL_NAME, len(editors)))


def track_number(memory):
    value = memory.getValue()
    try:
        number = int(str(value).strip())
        if number in BRIDGE_TRACK_Y:
            return number
    except (ValueError, TypeError):
        pass
    return None


class RefreshTask(Runnable):
    def __init__(self, controller):
        self.controller = controller

    def run(self):
        self.controller.refresh()


class DemoButton(ActionListener):
    def __init__(self, memory, track):
        self.memory = memory
        self.track = track

    def actionPerformed(self, event):
        # Nur Memory-Simulation. Keine Controller-Kommunikation!
        self.memory.setValue(str(self.track))


class MemoryWatcher(PropertyChangeListener):
    def __init__(self, controller):
        self.controller = controller

    def propertyChange(self, event):
        if self.controller.active:
            SwingUtilities.invokeLater(RefreshTask(self.controller))


class DemoClosed(WindowAdapter):
    def __init__(self, controller):
        self.controller = controller

    def windowClosed(self, event):
        self.controller.close()


class FYBridgeDemo(object):
    def __init__(self):
        self.active = False
        self.layout = find_layout_editor()
        self.target = memories.getMemory(TARGET_NAME)
        self.current = memories.getMemory(CURRENT_NAME)
        if self.target is None or self.current is None:
            raise RuntimeError(
                "FY_TargetTrack und FY_CurrentTrack muessen im Profil "
                "vorhanden sein. Zuerst JMRI_Fiddle_YArd.xml laden.")

        # Kein zweites Exemplar zulassen: sonst wuerden Offsets addiert.
        for frame in JFrame.getFrames():
            if frame.isDisplayable() and frame.getTitle() == TITLE:
                raise RuntimeError(
                    "Testpult laeuft bereits. Bitte zuerst schliessen.")

        self.points = {}
        for view in self.layout.getPositionablePointViews():
            ident = str(view.getPoint().getId())
            if ident in BRIDGE_POINT_IDS:
                self.points[ident] = view

        missing = set(BRIDGE_POINT_IDS) - set(self.points)
        if missing:
            raise RuntimeError(
                "Buehnenpunkte fehlen im geoeffneten Gleisplan: %s"
                % ", ".join(sorted(missing)))

        # Unveraenderte Ausgangskoordinaten genau einmal speichern.
        self.original = {}
        for ident, view in self.points.items():
            p = view.getCoordsCenter()
            self.original[ident] = (float(p.getX()), float(p.getY()))

        # Schutz vor versehentlicher Anwendung auf eine andere Geometrie.
        for ident, expected in (("EB7", 130.0), ("EB1", 190.0),
                                ("EB21", 251.04), ("EB17", 300.0),
                                ("EB3", 360.0)):
            if abs(self.original[ident][1] - expected) > 12.0:
                raise RuntimeError(
                    "Layout-Geometrie abweichend bei %s. "
                    "Demo nicht gestartet." % ident)

        self.status = JLabel("")
        self.window = JFrame(TITLE)
        self.window.setDefaultCloseOperation(JFrame.DISPOSE_ON_CLOSE)

        controls = JPanel(GridLayout(2, 6, 5, 5))
        for name, memory in (("ZIEL", self.target), ("IST", self.current)):
            controls.add(JLabel(name))
            for track in (1, 2, 3, 4, 5):
                button = JButton("BG%d" % track)
                button.addActionListener(DemoButton(memory, track))
                controls.add(button)
        content = self.window.getContentPane()
        content.setLayout(BorderLayout(8, 8))
        content.add(JLabel("TEST: kein ESP32 / keine Fahrbefehle"), BorderLayout.NORTH)
        content.add(controls, BorderLayout.CENTER)
        content.add(self.status, BorderLayout.SOUTH)
        self.window.addWindowListener(DemoClosed(self))

        self.watcher = MemoryWatcher(self)
        self.target.addPropertyChangeListener(self.watcher)
        self.current.addPropertyChangeListener(self.watcher)
        self.active = True
        self.refresh()
        self.window.pack()
        self.window.setLocationByPlatform(True)
        self.window.setVisible(True)

    def refresh(self):
        if not self.active:
            return

        requested = track_number(self.target)
        reached = track_number(self.current)
        target_text = "BG%d" % requested if requested is not None else "?"
        if reached is None:
            # Kein erfundenes Ist-Gleis: Anzeige bleibt am letzten
            # gueltigen Ort, ist aber ausdruecklich NICHT bestaetigt.
            self.status.setText(
                "Ziel %s | Ist UNBEKANNT - Gleislage nicht bestaetigt"
                % target_text)
            return

        offset = ENTRANCE_Y - BRIDGE_TRACK_Y[reached]
        for ident, view in self.points.items():
            x, y = self.original[ident]
            view.setCoordsCenter(Point2D.Double(x, y + offset))
        self.layout.redrawPanel()
        self.status.setText(
            "Ziel %s | Ist BG%d | Buehne um %.1f Pixel verschoben"
            % (target_text, reached, offset))

    def close(self):
        if not self.active:
            return
        self.active = False
        self.target.removePropertyChangeListener(self.watcher)
        self.current.removePropertyChangeListener(self.watcher)
        for ident, view in self.points.items():
            x, y = self.original[ident]
            view.setCoordsCenter(Point2D.Double(x, y))
        self.layout.redrawPanel()
        print("FY-JMRI Demo geschlossen: urspruengliche Gleispunkte restauriert.")


# Die Fenster- und Gleisoperationen gehoeren auf den Swing-EDT.
class StartDemo(Runnable):
    def run(self):
        try:
            FYBridgeDemo()
        except BaseException as exc:
            # Fehler im Swing-Event-Thread erscheinen in JMRI Script Output
            # nicht immer zuverlaessig. Daher sichtbar im Dialog melden.
            import traceback
            details = traceback.format_exc()
            print("FY-JMRI Demo Startfehler:\\n%s" % details)
            JOptionPane.showMessageDialog(
                None, details,
                "FY-JMRI: Skriptfehler (keine Motorbefehle)",
                JOptionPane.ERROR_MESSAGE)


SwingUtilities.invokeLater(StartDemo())
