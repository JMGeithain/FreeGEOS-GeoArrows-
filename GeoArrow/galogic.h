/***********************************************************************
 *
 *  PROJEKT:   GeoArrows 1.0 fuer FreeGEOS
 *  DATEI:     galogic.h  -  Spiellogik (reines C, ohne GEOS-Aufrufe)
 *
 *  Wird von geoarrow.goc eingebunden und vom Pruefstand (test/) mit
 *  gcc uebersetzt.
 *
 *  Das Feld besteht aus Zellen. Jeder Pfeil ist eine Kette benachbarter
 *  Zellen vom Schwanz bis zur Spitze. Angeklickt gleitet er mit der
 *  Spitze voran hinaus; liegt vor der Spitze ein anderer Pfeil, stoesst
 *  er an und kostet ein Herz.
 *
 *  Der Erzeuger legt die Pfeile in umgekehrter Loesungsreihenfolge (wie
 *  GeoArrows 1.2 fuer GeoWorks 1): ein neuer Pfeil bleibt nur, wenn die
 *  Gerade vor seiner Spitze bis zum Rand frei ist. Der zuletzt gelegte
 *  noch vorhandene Pfeil kann also immer hinaus - jedes Level ist loesbar.
 *
 *  SPDX-License-Identifier: Apache-2.0
 *  2026 (c) Johannes Moeller, Syhra
 *
 ***********************************************************************/

/* Lesehilfe: Diese Datei kennt nur das Feld und die Pfeile darauf.
 * Die Oberflaeche (geoarrow.goc) ruft Generate beim Levelstart,
 * FreeAhead/CanLeave fuer die Fluganimation und RemoveArrow,
 * wenn ein Pfeil hinaus ist. Gezeichnet wird hier nichts.
 * Wichtigste Invariante: owner[] und cinfo[] beschreiben dieselbe
 * Belegung; aTail/aHead/aLen sind nur der schnelle Einstieg in
 * einen Pfeil, die Kette selbst steht in cinfo[]. */
#define MAXC        40          /* groesstes Feld 40 x 30 */
#define MAXR        30
#define MAXN        (MAXC * MAXR)
#define MAXA        700         /* hoechstens so viele Pfeile */
#define MAXLEN      48          /* laengster Pfeil */
#define MAXLEVEL    999
#define MAXPATH     (MAXLEN * 2 + MAXC + 4)

/* Die Obergrenzen sind fest, damit alle Felder statisch bleiben
 * (kein malloc im Spiel). MAXA = 700 reicht, weil selbst auf dem
 * groessten Feld (1200 Zellen) jeder Pfeil mindestens eine Zelle
 * belegt und dichte Level die Pfeile eher laenger machen;
 * MAXLEN = 48 begrenzt zugleich die Puffer der Oberflaeche.
 * Woher 40 x 30 als groesstes Feld stammt, ist nicht vermerkt;
 * es ist der in LevelParams angestrebte Endwert der Kurve. */
/* Richtungen: 0 rechts, 1 hoch, 2 links, 3 runter */
static const sbyte dirDR[4] = { 0, -1, 0, 1 };
static const sbyte dirDC[4] = { 1, 0, -1, 0 };
#define OPP(d)      (((d) + 2) & 3)

/* Zellinfo: Bits 0-2 Richtung zur vorigen Zelle + 1 (0 = Schwanz),
 * Bits 3-5 Richtung zur naechsten Zelle + 1 (bei der Spitze: Flugrichtung),
 * Bit 6 = Spitze */
#define CI_PREV(i)  ((i) & 7)
#define CI_NEXT(i)  (((i) >> 3) & 7)
#define CI_HEAD     0x40

/* OPP(d) ist die Gegenrichtung: +2 modulo 4, als & 3 geschrieben,
 * damit kein teurer Modulo noetig ist. Die Richtungsnummern sind
 * so gewaehlt (rechts, hoch, links, runter), dass Gegenrichtungen
 * genau 2 auseinanderliegen und Drehen ein +1/-1 ist. */
/* Zustand des Levels */
static word  gLevel = 1;
static word  gCols, gRows, gN;
static word  owner[MAXN];       /* Pfeil + 1, 0 = leer */
static byte  cinfo[MAXN];
static word  aTail[MAXA];       /* Schwanzzelle jedes Pfeils */
static word  aHead[MAXA];
static byte  aLen[MAXA];
static word  nArrows;           /* gelegt */
static word  nAlive;            /* noch auf dem Feld */
static word  nCells;            /* belegte Zellen beim Start */

/* owner[] traegt Pfeilnummer + 1, damit 0 = leer sein kann und
 * ein frisch genulltes Feld schon gueltig ist. nArrows zaehlt alle
 * je gelegten Pfeile (auch entfernte), nAlive nur die noch
 * vorhandenen; FindHint braucht nArrows, weil die Lege-Reihenfolge
 * die Loesungsreihenfolge ist. nCells ist der Startwert fuer die
 * Prozentanzeige der Oberflaeche. */
/* Parameter des Erzeugers */
static byte  pMinLen, pMaxLen, pTurn, pTurnMod, pMinRay;
static Boolean pDense;

/* Zufall: 32-Bit-LCG, Startwert aus der Levelnummer */
static dword gSeed;

static word
/* Die p*-Werte setzt LevelParams je Level neu; der Erzeuger liest
 * sie nur. pTurn/pTurnMod ist die Abbiege-Wahrscheinlichkeit als
 * Bruch (pTurn von pTurnMod Faellen), pMinRay die Mindestlaenge
 * der freien Geraden vor einer neuen Spitze in der strengen
 * Phase, pDense schaltet das Lueckenschliessen am Ende ein. */
Rand(void)
{
    gSeed = gSeed * 1103515245UL + 12345UL;
    return (word) (gSeed >> 16);
}

static word
/* Kleiner Zufallsgenerator (LCG) statt rand(): Das Level soll auf
 * jedem Rechner und in der Host-Pruefung aus der Levelnummer
 * allein wiederholbar entstehen. Die Konstanten 1103515245 und
 * 12345 sind die ueblichen glibc-Werte; genommen werden die hohen
 * 16 Bit, weil die tiefen Bit eines LCG kurze Perioden haben. */
RandBelow(word n)
{
    return n ? (word) (Rand() % n) : 0;
}

/* RandBelow(0) gibt 0 statt zu teilen; Aufrufer muessen den
 * Sonderfall leerer Auswahl nicht extra abfangen. Das Ergebnis
 * ist leicht ungleichmaessig (Modulo), was fuer das Legen von
 * Pfeilen keine Rolle spielt. */
#define IDX(r, c)   ((word) (r) * gCols + (word) (c))

static Boolean
OnBoard(sword r, sword c)
{
    return r >= 0 && c >= 0 && r < (sword) gRows && c < (sword) gCols;
}

/* IDX rechnet Zeile/Spalte in den flachen Index von owner[] und
 * cinfo[] um; OnBoard ist die einzige Randpruefung und arbeitet
 * mit vorzeichenbehafteten Werten, damit ein Schritt ueber den
 * Rand als -1 bzw. gCols/gRows auffliegt statt umzubrechen. */
/* Feldgroesse und Schwierigkeit eines Levels */
static void
LevelParams(word lv)
{
    word k;

    if (lv < 30) {
        gCols = 5 + (lv - 1) / 2;
        if (gCols > 16) gCols = 16;
        gRows = 4 + (lv - 1) / 3;
        if (gRows > 12) gRows = 12;
        pMaxLen = 4 + lv / 3;
        if (pMaxLen > 12) pMaxLen = 12;
        pMinLen = 2;
        pTurn = 2;
        pTurnMod = 5;
        pMinRay = 0;
        pDense = (lv >= 20);
    } else {
        k = lv - 30;
        gCols = 16 + k / 3;
        if (gCols > MAXC) gCols = MAXC;
        gRows = 12 + k / 4;
        if (gRows > MAXR) gRows = MAXR;
        pMaxLen = 12 + k / 8;
        if (pMaxLen > MAXLEN - 8) pMaxLen = MAXLEN - 8;
        pMinLen = 4 + k / 20;
        if (pMinLen > 8) pMinLen = 8;
        pTurn = 5 + k / 15;
        if (pTurn > 7) pTurn = 7;
        pTurnMod = 10;
        pMinRay = 3 + k / 30;
        if (pMinRay > 6) pMinRay = 6;
        pDense = TRUE;
    }
    gN = gCols * gRows;
}

/* LevelParams ist eine reine Kurve aus der Levelnummer: Bis 29
 * waechst das Feld langsam (alle zwei Level eine Spalte, alle
 * drei eine Zeile) und die Pfeile werden laenger; ab 30 ist das
 * Feld schon gross, dafuer steigen Mindestlaenge, Abbiegen und
 * pMinRay weiter. Jede Groesse hat eine Kappe, damit hoehere
 * Level nicht aus den statischen Feldern laufen, sondern nur
 * dichter werden. Die einzelnen Steigungen sind Erfahrungswerte
 * ohne vermerkte Herleitung; geprueft wird die Loesbarkeit im
 * Pruefstand (test/solve.c), nicht die Kurve selbst. */
/* Stufe fuer die Anzeige: 0 leicht, 1 mittel, 2 hart, 3 sehr hart, 4 extrem */
static word
LevelStage(word lv)
{
    if (lv < 10) return 0;
    if (lv < 30) return 1;
    if (lv < 60) return 2;
    if (lv < 120) return 3;
    return 4;
}

/* ---------- Erzeuger ---------- */

/* LevelStage fasst die Levelnummer nur fuer die Anzeige in fuenf
 * Stufen zusammen; die eigentliche Schwierigkeit steckt in
 * LevelParams. Die Grenzen 10/30/60/120 sind Anzeige-Werte. */
static word  wR[MAXLEN + 2], wC[MAXLEN + 2];   /* Zellen des Laufs */
static word  wLen;
static dword gTries, gStrict;

/* Gerade vor der Spitze (r,c) in Richtung d frei bis zum Rand?
 * In der strengen Phase muessen mindestens pMinRay Zellen frei sein. */
static Boolean
RayFree(sword r, sword c, word d, Boolean strict)
{
    word n = 0;
    for (;;) {
        r += dirDR[d];
        c += dirDC[d];
        if (!OnBoard(r, c)) break;
        if (owner[IDX(r, c)]) return FALSE;
        n++;
    }
    return !(strict && n < pMinRay);
}

static word
/* DirTo sagt, in welcher Richtung (r1,c1) von (r0,c0) aus liegt.
 * Aufrufer geben immer Nachbarzellen; bei gleichen Zellen kaeme
 * 3 (runter) heraus, dieser Fall kommt im Erzeuger nicht vor. */
DirTo(sword r0, sword c0, sword r1, sword c1)
{
    if (c1 > c0) return 0;
    if (r1 < r0) return 1;
    if (c1 < c0) return 2;
    return 3;
}

/* Lauf wR/wC (Schwanz ... Spitze) als Pfeil nArrows ablegen;
 * hdir = Flugrichtung, wenn der Pfeil nur eine Zelle hat */
static void
Commit(word hdir)
{
    word i, idx, a = nArrows, info, d;

    for (i = 0; i < wLen; i++) {
        info = 0;
        if (i > 0) info = DirTo(wR[i], wC[i], wR[i - 1], wC[i - 1]) + 1;
        if (i + 1 < wLen) {
            d = DirTo(wR[i], wC[i], wR[i + 1], wC[i + 1]);
        } else {
            d = (wLen > 1) ? DirTo(wR[i - 1], wC[i - 1], wR[i], wC[i]) : hdir;
            info |= CI_HEAD;
        }
        info |= (d + 1) << 3;
        idx = IDX(wR[i], wC[i]);
        owner[idx] = a + 1;
        cinfo[idx] = (byte) info;
    }
    aTail[a] = IDX(wR[0], wC[0]);
    aHead[a] = IDX(wR[wLen - 1], wC[wLen - 1]);
    aLen[a] = (byte) wLen;
    nArrows++;
}

/* Flugrichtung eines Pfeils */
static word
/* Commit schreibt einen fertigen Lauf in owner[]/cinfo[]: Jede
 * Zelle bekommt die Richtung zum Vorgaenger und zum Nachfolger
 * (jeweils +1, damit 0 = kein Vorgaenger am Schwanz bedeutet).
 * Nur die Spitzenzelle traegt CI_HEAD und als Nachfolger-Richtung
 * die Flugrichtung - bei mehr als einer Zelle ist das die
 * Richtung vom vorletzten zum letzten Punkt, beim Einzelpfeil
 * der uebergebene hdir-Wert. Erst danach zaehlt der Pfeil als
 * gelegt (nArrows++), seine Nummer ist der alte nArrows-Wert. */
HeadDir(word a)
{
    return CI_NEXT(cinfo[aHead[a]]) - 1;
}

/* Hoechste Pfeilnummer + 1, deren Spitze (aus beliebiger Entfernung) auf
 * die Zelle zeigt; 0 = keine */
static word
/* HeadDir liest die Flugrichtung aus der Spitzenzelle zurueck;
 * sie steht nirgends sonst, damit es nur eine Wahrheit gibt. */
HeadsAt(sword r, sword c)
{
    word  d, best = 0, idx, i;
    sword rr, cc;

    for (d = 0; d < 4; d++) {
        rr = r;
        cc = c;
        for (;;) {
            rr += dirDR[d];
            cc += dirDC[d];
            if (!OnBoard(rr, cc)) break;
            idx = IDX(rr, cc);
            i = cinfo[idx];
            if (owner[idx] && (i & CI_HEAD) && CI_NEXT(i) - 1 == OPP(d) &&
                owner[idx] > best) {
                best = owner[idx];
            }
        }
    }
    return best;
}

/* Freie Zellen neben einem Schwanz werden zum neuen Schwanz - wenn kein
 * spaeter gelegter Pfeil (und nicht der Pfeil selbst) mit der Spitze auf
 * sie zielt. Spaetere Pfeile fliegen frueher, ihre Gerade muss frei
 * bleiben; fruehere fliegen nach diesem. */
static void
/* HeadsAt schaut von einer freien Zelle in alle vier Richtungen
 * und merkt die hoechste Pfeilnummer, deren Spitze auf diese
 * Zelle zielt. Hoechste Nummer heisst: zuletzt gelegt, fliegt
 * also zuerst. ExtendTails benutzt das als Schranke - eine Zelle
 * darf nur an einen Pfeil wachsen, der spaeter fliegt als alle
 * Spitzen, die auf sie zielen, sonst versperrte sie deren Gerade. */
ExtendTails(void)
{
    Boolean chg;
    word    idx, d, nb, a, hmax;
    sword   r, c, nr, nc;

    do {
        chg = FALSE;
        for (idx = 0; idx < gN; idx++) {
            if (owner[idx]) continue;
            r = idx / gCols;
            c = idx % gCols;
            hmax = HeadsAt(r, c);
            for (d = 0; d < 4; d++) {
                nr = r + dirDR[d];
                nc = c + dirDC[d];
                if (!OnBoard(nr, nc)) continue;
                nb = IDX(nr, nc);
                if (!owner[nb] || owner[nb] <= hmax) continue;
                a = owner[nb] - 1;
                if (aTail[a] != nb || aLen[a] >= MAXLEN) continue;
                /* neue Schwanzzelle idx, alter Schwanz nb in Richtung d */
                owner[idx] = a + 1;
                cinfo[idx] = (byte) ((d + 1) << 3);
                cinfo[nb] |= (byte) (OPP(d) + 1);
                aTail[a] = idx;
                aLen[a]++;
                chg = TRUE;
                break;
            }
        }
    } while (chg);
}

/* Luecken schliessen: Pfeile aus zwei Zellen oder nur einer Spitze */
static void
/* ExtendTails laesst Schwaenze in freie Nachbarzellen wachsen,
 * bis sich nichts mehr aendert (do/while). Die neue Zelle wird
 * Schwanz (kein Vorgaenger, Nachfolger ist der alte Schwanz),
 * der alte Schwanz bekommt seinen Vorgaenger nachgetragen.
 * Pro Zelle und Durchlauf waechst hoechstens ein Pfeil, damit
 * zwei Schwaenze nicht dieselbe Zelle beanspruchen. */
FillGaps(void)
{
    word  idx, d;
    sword r, c, nr, nc;

    for (idx = 0; idx < gN && nArrows < MAXA; idx++) {
        if (owner[idx]) continue;
        r = idx / gCols;
        c = idx % gCols;
        for (d = 0; d < 4; d++) {
            nr = r + dirDR[d];
            nc = c + dirDC[d];
            if (!OnBoard(nr, nc) || owner[IDX(nr, nc)]) continue;
            if (RayFree(nr, nc, d, FALSE)) {            /* Schwanz hier */
                wR[0] = r; wC[0] = c; wR[1] = nr; wC[1] = nc;
                break;
            }
            if (RayFree(r, c, OPP(d), FALSE)) {         /* Spitze hier */
                wR[0] = nr; wC[0] = nc; wR[1] = r; wC[1] = c;
                break;
            }
        }
        if (d < 4) {
            wLen = 2;
            Commit(0);
            continue;
        }
        for (d = 0; d < 4; d++) {
            if (RayFree(r, c, d, FALSE)) {
                wR[0] = r; wC[0] = c;
                wLen = 1;
                Commit(d);
                break;
            }
        }
    }
}

static void
/* FillGaps setzt in Luecken noch kleine Pfeile: bevorzugt einen
 * Zweierpfeil (Schwanz hier, Spitze daneben oder umgekehrt),
 * sonst einen Einzelpfeil. Entscheidend ist immer RayFree: Auch
 * diese spaeten Pfeile muessen ihre Gerade frei haben, damit die
 * Loesbarkeits-Invariante aus dem Dateikopf erhalten bleibt.
 * Commit(0) bei Zweierpfeilen: hdir wird dann nicht gebraucht. */
Generate(word lv)
{
    word   i, idx, target, dir, k, nd, j, t;
    sword  r, c, nr, nc;
    Boolean strict;

    gLevel = lv;
    LevelParams(lv);
    gSeed = (dword) lv * 2654435761UL + 0x2b5dUL;
    for (i = 0; i < gN; i++) {
        owner[i] = 0;
        cinfo[i] = 0;
    }
    nArrows = 0;
    gTries = (dword) gN * 32;
    gStrict = (dword) gN * 8;           /* letztes Viertel: weniger streng */

    while (gTries-- && nArrows < MAXA) {
        strict = (gTries >= gStrict) && pMinRay;
        idx = RandBelow(gN);
        if (owner[idx]) continue;
        wR[0] = idx / gCols;
        wC[0] = idx % gCols;
        owner[idx] = 0xFFFF;                /* Lauf markieren */
        wLen = 1;
        target = pMinLen + RandBelow(pMaxLen - pMinLen + 1);
        dir = Rand() & 3;
        while (wLen < target) {
            if (RandBelow(pTurnMod) < pTurn) {
                dir = (dir + ((Rand() & 0x100) ? 1 : 3)) & 3;
            }
            for (k = 0; k < 3; k++) {
                nd = (dir + (k == 0 ? 0 : (k == 1 ? 1 : 3))) & 3;
                nr = (sword) wR[wLen - 1] + dirDR[nd];
                nc = (sword) wC[wLen - 1] + dirDC[nd];
                if (OnBoard(nr, nc) && !owner[IDX(nr, nc)]) break;
            }
            if (k == 3) break;
            owner[IDX(nr, nc)] = 0xFFFF;
            wR[wLen] = nr;
            wC[wLen] = nc;
            wLen++;
            dir = nd;
        }
        /* Lauf wieder austragen, RayFree soll ihn als frei sehen ... */
        for (i = 0; i < wLen; i++) owner[IDX(wR[i], wC[i])] = 0;
        if (wLen < 2 || (pMinRay && gTries >= gStrict && wLen < pMinLen)) continue;
        /* ... ausser sich selbst: Gerade darf den eigenen Lauf nicht kreuzen */
        for (i = 0; i < wLen; i++) owner[IDX(wR[i], wC[i])] = 0xFFFF;
        r = wR[wLen - 1];
        c = wC[wLen - 1];
        {
            word hd = DirTo(wR[wLen - 2], wC[wLen - 2], r, c);
            if (RayFree(r, c, hd, strict)) {
                for (i = 0; i < wLen; i++) owner[IDX(wR[i], wC[i])] = 0;
                Commit(0);
                continue;
            }
            hd = DirTo(wR[1], wC[1], wR[0], wC[0]);
            if (RayFree(wR[0], wC[0], hd, strict)) {
                for (i = 0; i < wLen; i++) owner[IDX(wR[i], wC[i])] = 0;
                for (i = 0, j = wLen - 1; i < j; i++, j--) {    /* umdrehen */
                    t = wR[i]; wR[i] = wR[j]; wR[j] = t;
                    t = wC[i]; wC[i] = wC[j]; wC[j] = t;
                }
                Commit(0);
                continue;
            }
        }
        for (i = 0; i < wLen; i++) owner[IDX(wR[i], wC[i])] = 0;
    }
    if (pDense) {
        /* Luecken schliessen, Schwaenze wachsen lassen - zweimal */
        for (i = 0; i < 2; i++) {
            ExtendTails();
            FillGaps();
        }
        ExtendTails();
    }
    nAlive = nArrows;
    nCells = 0;
    for (i = 0; i < gN; i++) if (owner[i]) nCells++;
}

/* ---------- Spielen ---------- */

/* Zellen eines Pfeils (Schwanz ... Spitze) in out[]; Anzahl zurueck */
static word
/* Generate baut ein Level in drei Schritten: erst zufaellige
 * Laeufe legen (jeder nur, wenn die Gerade vor einer seiner
 * beiden Enden frei ist - notfalls umgedreht), dann bei dichten
 * Leveln Luecken schliessen und Schwaenze wachsen lassen, zuletzt
 * Zaehler fuer die Anzeige setzen. Der Startwert des Zufalls
 * haengt nur an der Levelnummer (2654435761 ist die uebliche
 * Knuth-Konstante zum Verteilen, 0x2b5d ein fester Zusatz), darum
 * ist jedes Level auf jedem Rechner dasselbe.
 * Die Versuchsgrenze gTries = 32 je Zelle verhindert, dass ein
 * fast volles Feld endlos weiterprobiert; im letzten Viertel
 * (gStrict) faellt die Mindest-Strahl-Laenge, damit auch der
 * Rest des Feldes noch gefuellt wird. Beides sind Erfahrungswerte.
 * Waerend ein Lauf waechst, sind seine Zellen mit 0xFFFF in
 * owner[] markiert, damit er sich nicht selbst kreuzt; vor der
 * RayFree-Pruefung wird die Markierung kurz entfernt und fuer
 * die Selbstkreuzungs-Pruefung wieder gesetzt. */
ArrowCells(word a, word *out)
{
    word  idx = aTail[a], n = 0, d;
    for (;;) {
        out[n++] = idx;
        if ((cinfo[idx] & CI_HEAD) || n >= MAXLEN) break;
        d = CI_NEXT(cinfo[idx]) - 1;
        idx = IDX(idx / gCols + dirDR[d], idx % gCols + dirDC[d]);
    }
    return n;
}

/* Freie Zellen vor der Spitze; *blocked = TRUE, wenn ein Pfeil im Weg ist */
static word
/* ArrowCells folgt der cinfo-Kette vom Schwanz zur Spitze und
 * sammelt die Zellen fuer Zeichnen und Entfernen. Die
 * MAXLEN-Schranke ist eine Notbremse gegen eine beschaedigte
 * Kette, im Normalfall endet die Kette an CI_HEAD. */
FreeAhead(word a, Boolean *blocked)
{
    word  h = aHead[a], d = HeadDir(a), n = 0;
    sword r = h / gCols, c = h % gCols;

    *blocked = FALSE;
    for (;;) {
        r += dirDR[d];
        c += dirDC[d];
        if (!OnBoard(r, c)) break;
        if (owner[IDX(r, c)]) {
            *blocked = TRUE;
            break;
        }
        n++;
    }
    return n;
}

static Boolean
/* FreeAhead zaehlt die freien Zellen vor der Spitze und meldet
 * getrennt, ob ein Pfeil im Weg steht: Die Oberflaeche braucht
 * beides - die Zahl fuer die Flugstrecke, blocked fuer das
 * Anstossen (Herzverlust). Am Rand ist blocked FALSE. */
CanLeave(word a)
{
    Boolean b;
    FreeAhead(a, &b);
    return !b;
}

/* Pfeil vom Feld nehmen */
static void
/* CanLeave ist die Ja/Nein-Frage dazu, wenn die Strecke egal ist
 * (Tipp-Suche). */
RemoveArrow(word a)
{
    word cells[MAXLEN], n, i;
    n = ArrowCells(a, cells);
    for (i = 0; i < n; i++) {
        owner[cells[i]] = 0;
        cinfo[cells[i]] = 0;
    }
    if (nAlive) nAlive--;
}

/* Tipp: der zuletzt gelegte noch vorhandene Pfeil ist immer frei */
static sword
/* RemoveArrow loescht alle Zellen des Pfeils aus beiden Feldern
 * und zaehlt nAlive herunter. aTail/aHead bleiben stehen; ob ein
 * Pfeil noch da ist, entscheidet Alive ueber owner[] an der
 * Spitze, nicht ein eigenes Flag. */
FindHint(void)
{
    sword a;
    for (a = (sword) nArrows - 1; a >= 0; a--) {
        if (owner[aHead[a]] == (word) a + 1 && CanLeave(a)) return a;
    }
    return -1;
}

static Boolean
/* FindHint geht die Pfeile rueckwaerts durch: Der zuletzt gelegte
 * noch vorhandene Pfeil hat nach der Erzeuger-Invariante immer
 * eine freie Gerade, also ist der erste Treffer von hinten ein
 * gueltiger Tipp. -1 heisst: kein Pfeil mehr (Level leer). */
Alive(word a)
{
    return owner[aHead[a]] == a + 1;
}
