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

#define MAXC        40          /* groesstes Feld 40 x 30 */
#define MAXR        30
#define MAXN        (MAXC * MAXR)
#define MAXA        700         /* hoechstens so viele Pfeile */
#define MAXLEN      48          /* laengster Pfeil */
#define MAXLEVEL    999
#define MAXPATH     (MAXLEN * 2 + MAXC + 4)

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

/* Parameter des Erzeugers */
static byte  pMinLen, pMaxLen, pTurn, pTurnMod, pMinRay;
static Boolean pDense;

/* Zufall: 32-Bit-LCG, Startwert aus der Levelnummer */
static dword gSeed;

static word
Rand(void)
{
    gSeed = gSeed * 1103515245UL + 12345UL;
    return (word) (gSeed >> 16);
}

static word
RandBelow(word n)
{
    return n ? (word) (Rand() % n) : 0;
}

#define IDX(r, c)   ((word) (r) * gCols + (word) (c))

static Boolean
OnBoard(sword r, sword c)
{
    return r >= 0 && c >= 0 && r < (sword) gRows && c < (sword) gCols;
}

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
HeadDir(word a)
{
    return CI_NEXT(cinfo[aHead[a]]) - 1;
}

/* Hoechste Pfeilnummer + 1, deren Spitze (aus beliebiger Entfernung) auf
 * die Zelle zeigt; 0 = keine */
static word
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
CanLeave(word a)
{
    Boolean b;
    FreeAhead(a, &b);
    return !b;
}

/* Pfeil vom Feld nehmen */
static void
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
FindHint(void)
{
    sword a;
    for (a = (sword) nArrows - 1; a >= 0; a--) {
        if (owner[aHead[a]] == (word) a + 1 && CanLeave(a)) return a;
    }
    return -1;
}

static Boolean
Alive(word a)
{
    return owner[aHead[a]] == a + 1;
}
