/* Round 84b/88: costume data checks without the game (gcc -std=c99 -I port/include). */
#include <stdio.h>
#include <string.h>
#include "mod_costume_variants.h"
#include "mod_super_exp.h"
static int total, fails;
#define CHECK(c, m) do { total++; if (!(c)) { fails++; printf("FAIL %s\n", m); } } while (0)
int main(void) {
    const SuperExpCharInfo *d = sx_find(561);
    CHECK(d != NULL && d->costumes == 6, "T84B_561_SIX_COSTUMES");
    CHECK(sx_file_id(561, 5, 0, 0) == sx_file_id(561, 4, 0, 0), "T84B_561_T6_MODEL_EQ_T5");
    CHECK(cv_hp_override(159, 5) == cv_hp_override(159, 4) && cv_hp_override(159, 4) == 150000, "T84B_159_T6_HP");
    CHECK(cv_power_override(159, 5) != NULL && strcmp(cv_power_override(159, 5), "85M") == 0, "T84B_159_T6_POWER");
    CHECK(cv_hp_override(281, 5) == cv_hp_override(281, 4), "T84B_281_T6_EQ_T5");
    printf("%s: %d of %d checks passed\n", fails ? "FAILED" : "PASS costumes", total - fails, total);
    return fails != 0;
}
