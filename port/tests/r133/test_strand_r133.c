/* Round 133e: when a model change is finished without its fighter (ai_change_strand.h). */
#include <stdio.h>
#include "ai_change_strand.h"
static int bad;
static void check(const char *n, int ok) { printf("%s %s\n", ok ? "PASS" : "FAIL", n); bad += !ok; }
int main(void) {
    int s, t, ok = 1;
    for (s = 0; s < 6; s++) for (t = 0; t < 2000; t += 7) if (s != 3 && s != 4 && ai_change_stranded(s, 0x104, 0x34, t)) ok = 0;
    check("133Q a change still loading is never cut", ok);
    check("133Q dodged out of the scene: 1.5 s", !ai_change_stranded(3, 0x104, 0xB, 44) && ai_change_stranded(3, 0x104, 0xB, 45) && ai_change_stranded(3, 0x12F, 0x34, 45));
    check("133Q inside its scene it waits 12 s", !ai_change_stranded(3, 0x106, 0x106, 359) && ai_change_stranded(3, 0x12F, 0x12F, 360) && !ai_change_stranded(3, 0xEC, 0xEC, 200));
    check("133Q asked from a common action: it keeps its time there", !ai_change_stranded(3, 7, 7, 100) && ai_change_stranded(3, 7, 7, 360));
    check("133Q no vanishing out of a scene or over a change", ai_change_may_vanish(0xC1, 0) && !ai_change_may_vanish(0xC1, 1) && !ai_change_may_vanish(0x104, 0) && !ai_change_may_vanish(0xEC, 0));
    return bad != 0;
}
