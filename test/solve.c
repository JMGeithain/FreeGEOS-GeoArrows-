/* Pruefstand: jedes Level erzeugen und vollstaendig leeren (immer einen
 * zufaelligen freien Pfeil nehmen). Dazu Kennzahlen zur Schwierigkeit. */
#include "types.h"
#include "../GeoArrow/galogic.h"

int main(int argc, char **argv)
{
    int from = argc > 1 ? atoi(argv[1]) : 1, to = argc > 2 ? atoi(argv[2]) : MAXLEVEL;
    int lv, bad = 0;
    for (lv = from; lv <= to; lv++) {
        word a, i, nfree0 = 0, rounds = 0, bends = 0;
        word cells[MAXLEN];
        Generate(lv);
        /* Kette pruefen */
        for (a = 0; a < nArrows; a++) {
            word n = ArrowCells(a, cells);
            if (n != aLen[a] || cells[n-1] != aHead[a]) { printf("L%d: Pfeil %d kaputt\n", lv, a); bad++; }
            for (i = 0; i < n; i++) if (owner[cells[i]] != a+1) { printf("L%d: owner\n", lv); bad++; }
            for (i = 2; i < n; i++) {
                int d1 = CI_NEXT(cinfo[cells[i-2]]), d2 = CI_NEXT(cinfo[cells[i-1]]);
                if (d1 != d2) bends++;
            }
            if (CanLeave(a)) nfree0++;
        }
        /* leeren: Runden = wie oft alle freien auf einmal */
        while (nAlive) {
            word fr[MAXA], nf = 0;
            for (a = 0; a < nArrows; a++) if (Alive(a) && CanLeave(a)) fr[nf++] = a;
            if (!nf) { printf("L%d: NICHT LOESBAR, %d uebrig\n", lv, nAlive); bad++; break; }
            if (FindHint() < 0) { printf("L%d: kein Tipp\n", lv); bad++; }
            for (i = 0; i < nf; i++) RemoveArrow(fr[i]);
            rounds++;
        }
        if (lv <= 40 || lv % 10 == 0)
            printf("L%3d %2dx%2d Pfeile %3d Fuell %3d%% Laenge %4.1f Haken %3.1f frei %3d Runden %3d\n",
                   lv, gCols, gRows, nArrows, nCells*100/gN, (double)nCells/nArrows,
                   (double)bends/nArrows, nfree0, rounds);
    }
    printf(bad ? "FEHLER: %d\n" : "alle Level loesbar\n", bad);
    return bad != 0;
}
