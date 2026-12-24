/* Round 133: a form wears out only if there is a lower one to fall to. Zen Buu, Buu with Gotenks or Gohan absorbed,
   the lone Great Apes and Gas reached the end of the bar hundreds of times ("FORM GIVING WAY!") and nothing could
   follow. Pure: no game types, whole numbers. */
#ifndef WEAR_R133_H
#define WEAR_R133_H
#include "mod_r135_roster.h"
/* dest / df / dt: where each slot leads (255 or less than 0: nowhere), its family and its step in it. 1: some slot may
   be a way down. Unclear ones count as a way: if the end comes and none was found, the game remembers it then. */
static inline int wear_r133_way_down(int cid, int fam, int tier, const int *dest, const int *df, const int *dt, int n) {
    int s;
    for (s = 0; s < n; s++) {
        if (dest[s] < 0 || dest[s] == 255 || dest[s] == cid) continue;
        if (fam > 0 && df[s] == fam && dt[s] >= tier) continue; /* upwards or sideways */
        return 1;
    }
    return 0;
}
/* Bodies that are what they are: absorptions, fifth forms and King Cold's giant one (their sisters never wore out). */
static inline int wear_r133_own_body(int cid, int beta25) {
    cid = r135_twin(cid);
    if (cid == 115 || cid == 116) return 1;
    return !beta25 && (cid == 294 || cid == 295 || cid == 299 || cid == 801 || cid == 802);
}
#endif
