# GeoArrows für FreeGEOS

Denkspiel mit Pfeilen nach dem Vorbild der iPhone-Pfeil-Rätsel
(„Amaze GO! – Pfeil Rätsel“ von Oakever Games). Eigene Umsetzung in GOC/C
für FreeGEOS / PC/GEOS 2.x und neuer – es wurde kein fremder Code
übernommen. Die Spiellogik entspricht
[GeoArrows 1.2 für GeoWorks 1](https://github.com/JMGeithain/geoworks-1-geoarrows).

![Level 60](bilder/level60.png)

## Spielregeln

Das Feld ist voller Pfeile. Jeder Pfeil ist ein geknickter Linienzug mit
einer Spitze. Angeklickt gleitet er mit der Spitze voran seinen eigenen Weg
entlang und verlässt das Feld geradeaus in Richtung der Spitze. Liegt dort
ein anderer Pfeil, stößt er an, leuchtet rot auf, gleitet zurück und kostet
eines der drei Leben. Ziel: alle Pfeile vom Feld schicken. Jedes Level ist
lösbar – es kommt nur auf die Reihenfolge an.

## Neu gegenüber der GeoWorks-1-Ausgabe

- **Ganzer Bildschirm:** Das Fenster startet maximiert. Die Zellgröße
  richtet sich nach der Größe der Ansicht – auf 1024 × 768 wird das Feld
  entsprechend größer als auf 640 × 480, und auch beim Ändern der
  Fenstergröße wird neu eingeteilt.
- **Bis 40 × 30 Felder:** Das Feld wächst bis Level 30 auf 16 × 12, danach
  weiter bis 40 × 30 (ab Level 102). Die Pfeile werden länger (bis 40 Felder),
  biegen öfter ab und zeigen tiefer ins Feld, so dass sie sich gegenseitig
  stärker blockieren. Ab Level 20 werden die Lücken zusätzlich mit kurzen
  Pfeilen gefüllt und Schwänze verlängert.
- **Stufen:** Leicht (1–9), Mittel (10–29), Hart (30–59), Sehr hart
  (60–119), Extrem (ab 120) – oben unter der Levelnummer angezeigt.
- **Tipp:** Knopf **Tipp**, Menü *Spiel ▸ Tipp* oder Taste **T** färbt den
  Pfeil grün, der als Nächstes frei hinausfliegen kann (immer ein Pfeil der
  vorgesehenen Lösungsreihenfolge). Beliebig oft nutzbar.
- **Drei Aussehen** (*Optionen*): Pfeile auf Creme (mit Tropfen als Leben),
  Pfeile auf Mint, Schlangen auf der Wiese (mit Herzen).
- **16 Farben / Echtfarben**: bei 16-Farben-Treibern wird automatisch
  „16 Farben“ gewählt.

![Schlangen](bilder/schlangen.png)

## Bedienung

| Eingabe | Wirkung |
|---|---|
| Mausklick auf einen Pfeil | Pfeil losschicken |
| Klick / Leertaste nach Erfolg | nächstes Level |
| Pfeiltasten | roten Auswahlrahmen zeigen bzw. bewegen |
| Leertaste oder Eingabe | Pfeil im Rahmen losschicken |
| **T** | Tipp |
| **R** | Level neu starten |
| **N** / **P** | nächstes (wenn freigeschaltet) / voriges Level |
| **G** | Raster (Punkte auf leeren Feldern) ein/aus |
| F1 | Hilfe |
| F3 | GeoArrows beenden |

Menüs: **Spiel** (Neu starten, Tipp, Info über GeoArrows, Beende GeoArrows  F3),
**Level** (Erstes, Voriges, Nächstes, Höchstes, Level wählen …),
**Optionen** (Aussehen, Farben, Raster, Ton). Darunter die Knopfleiste mit
**Neu starten**, **Tipp**, **< Voriges Level** und **Nächstes Level >**.
Oben im Spielfeld: Leben, Level mit Stufe, verbleibende Pfeile und ein
Fortschrittsbalken.

Ein gelöstes Level schaltet das nächste frei (bis Level 999). Fortschritt
und Einstellungen stehen in der GEOS.INI:

```
[GeoArrows]
MaxLevel = …   (höchstes freigeschaltetes Level)
Level = …      (zuletzt gespieltes Level)
Aussehen = 0/1/2, Farben = 0/1, Raster = 0/1, Ton = 0/1
```

![640 x 480, 16 Farben](bilder/vga-16farben.png)

## Installation

`fertig/geoarrow.geo` (oder `geoarrowec.geo`, die Fehlerprüf-Version) in den
Ordner `WORLD` der FreeGEOS-Installation kopieren und im GeoManager
„GeoArrows“ starten.

## Aufbau

| Datei | Inhalt |
|---|---|
| `GeoArrow/geoarrow.goc` | Oberfläche, Zeichnen, Animation, Klänge |
| `GeoArrow/galogic.h` | Spiellogik in reinem C: Level-Erzeuger, Prüfungen, Tipp |
| `GeoArrow/gaicon.goh` | Programmsymbol – erzeugt mit `tools/make_icon.py` |
| `GeoArrow/galogo.goh` | Logo im Info-Fenster |
| `test/solve.c` | Prüfstand: erzeugt alle 999 Level und leert sie vollständig |
| `hilfe/HILFE-VORSCHLAG.TXT` | Text für die Hilfe (in GeoWrite setzen) |

Der Erzeuger legt die Pfeile in umgekehrter Lösungsreihenfolge: ein neuer
Pfeil bleibt nur, wenn die Gerade vor seiner Spitze bis zum Rand frei ist.
Der zuletzt gelegte noch vorhandene Pfeil kann also immer hinaus – darauf
beruht auch der Tipp. Jede Levelnummer ergibt immer dasselbe Feld.

Das Spielfeld ist ein `VisContent` mit `VCNA_SAME_WIDTH_AS_VIEW |
VCNA_SAME_HEIGHT_AS_VIEW`; bei `MSG_META_CONTENT_VIEW_SIZE_CHANGED` wird die
Zellgröße neu berechnet. Jedes Pfeilstück bleibt in seiner Zelle, deshalb
zeichnet die Animation nur die Zellen neu, die sich ändern.

### Prüfstand

```
cd test && gcc -O2 -o solve solve.c && ./solve
```

Ergebnis: alle 999 Level lösbar, Tipp immer vorhanden. Kennzahlen (Mittel
je Pfeil): Level 1–9 etwa 3 Felder, Level 30–40 etwa 6–7 Felder mit
2–3 Haken, ab Level 102 (40 × 30) etwa 10–12 Felder mit 5–6 Haken bei
75–85 % Füllung.

### Bauen

Wie Rechner, Metronom und GeoBounce mit dem FreeGEOS-SDK und Open Watcom –
siehe `.github/workflows/bauen.yml`. Alle Texte stehen in der Ressource
`StringsUI` und lassen sich im ResEdit übersetzen. Geprüft in FreeGEOS
(Build 1728, Motif Redux) mit 1024 × 768 in 64K Farben und 640 × 480 in
16 Farben.

Kennung `GARF`, Hersteller-ID 16506.

---
2026 © by Möllerjaner – Johannes Möller, Syhra · Apache-2.0
