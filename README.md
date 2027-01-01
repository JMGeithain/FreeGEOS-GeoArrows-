# GeoArrows für FreeGEOS

**Version 1.0.3 (29. Dezember 2026):** Ursache der Schraffur beim wiederholten Info-Öffnen behoben: Der GString des Info-Logos fehlte die Endemarke `GSEndString()` (die Programmsymbole hatten sie schon). Minimal-App unter ISUI 1280×1024: ohne Endemarke 8/8 Varianten mit Artefakten ab dem 2. Öffnen, mit Endemarke zweimal 5× pixelgleich sauber, Logo sichtbar und transparent. Nur diese eine Zeile im Logo plus Versionsnummer geändert, sonst unverändert. Lokal, nichts hochgeladen; Johannes' Retest entscheidet.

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
| `hilfe/geoarrows.txt` | Text der Hilfe, mit `tools/hilfe.py` zur Hilfedatei gebaut |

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
## Version 1.0.2 (28. Dezember 2026)

Info-Fenster ergänzt: „Programmiert mit Hilfe von KI (Muse, ChatGPT und Claude)“. Übrige Info-Inhalte, Logo und ESC/OK unverändert; nur die Patch-Version ist erhöht. Noch nicht hochgeladen; Johannes’ Retest steht aus.

2026 © by Möllerjaner – Johannes Möller, Syhra · Apache-2.0

## Echte GeoWrite-Hilfe (25. Dezember 2026)

Aus `hilfe/geoarrows.txt` wurde die compilierte Hilfedatei `fertig/GARROWH.000` („GeoArrows Hilfe“) erzeugt (mit `tools/hilfe.py`; Inhaltsverzeichnis mit blauen Pfeilen). Sie gehört nach `USERDATA\HELP`; F1 bzw. das Fragezeichen öffnet sie. Nur eine Sprachfassung mit demselben Langnamen darf dort liegen. Version 1.0.1 (25. Dezember 2026): F1 löst die Hilfe nicht mehr selbst per `HelpSendHelpNotification()` aus – diese Routine alloziert zuerst ihren Block (bewegliche Ressourcen können dabei wandern) und kopiert die Text-Literale erst danach über die alten Zeiger, was bei GeoWeihnacht 1.3 mit KR-09 abstürzte, sobald die Hilfedatei installiert war. F1 geht jetzt wie eine unbekannte Taste per `MSG_META_FUP_KBD_CHAR` an die Oberfläche, die die Hilfe über `ATTR_GEN_HELP_FILE` (Programmobjekt) und `ATTR_GEN_HELP_CONTEXT "TOC"` (Hauptfenster) öffnet – derselbe Weg wie der Fragezeichen-Knopf, kein Doppel-Öffnen. Dabei fiel in Basebox auf: F3 stürzte mit KR-09 ab, weil die Tastenmethode des Spielfelds das Beenden selbst aufrief, während die Tasten-Nachricht noch lief; F3 wird jetzt gar nicht mehr selbst behandelt und die Oberfläche beendet das Programm über ihren F3-Menüpunkt. Nur lokal gebaut und in Basebox geprüft, noch nicht hochgeladen; Johannes' Retest steht aus.
