/* Round 84b/88: costume data checks without the game (gcc -std=c99 -I port/include). */
#include <stdio.h>
#include <string.h>
#include "mod_costume_variants.h"
#include "mod_super_exp.h"
#include "mod_costume_r88.h"
static int total, fails;
#define CHECK(c, m) do { total++; if (!(c)) { fails++; printf("FAIL %s\n", m); } } while (0)
int main(void) {
    const SuperExpCharInfo *d = sx_find(561);
    CHECK(d != NULL && d->costumes == 6, "T84B_561_SIX_COSTUMES");
    CHECK(sx_file_id(561, 5, 0, 0) == sx_file_id(561, 4, 0, 0), "T84B_561_T6_MODEL_EQ_T5");
    CHECK(cv_hp_override(159, 5) == cv_hp_override(159, 4) && cv_hp_override(159, 4) == 150000, "T84B_159_T6_HP");
    CHECK(cv_power_override(159, 5) != NULL && strcmp(cv_power_override(159, 5), "85M") == 0, "T84B_159_T6_POWER");
    CHECK(cv_hp_override(281, 5) == cv_hp_override(281, 4), "T84B_281_T6_EQ_T5");
    /* Round 88 */
    CHECK(r88_stat_costume(14, 4) == 3 && r88_stat_costume(15, 4) == 3 && r88_stat_costume(14, 3) == 3 && r88_stat_costume(14, 2) == 2, "T88_GOHAN_T5_EQ_T4");
    CHECK(r88_stat_costume(41, 5) == 0 && r88_stat_costume(42, 5) == 0 && r88_stat_costume(41, 4) == 4 && r88_stat_costume(40, 5) == 5, "T88_TRUNKS_T6_EQ_T1");
    CHECK(!r88_form_allowed(14, 4, 16) && !r88_form_allowed(15, 4, 16) && r88_form_allowed(14, 4, 15) && r88_form_allowed(14, 3, 16), "T88_GOHAN_T5_UP_TO_SSJ");
    CHECK(!r88_form_allowed(41, 5, 43) && !r88_form_allowed(42, 5, 43) && r88_form_allowed(41, 5, 42) && r88_form_allowed(41, 0, 43), "T88_TRUNKS_T6_UP_TO_DAI_NI");
    CHECK(r88_costume_count(14) == 5 && r88_costume_count(43) == 6 && r88_costume_count(40) == -1, "T88_COUNTS");
    /* Round 90: Cell Traje 5 (1a forma only) and Traje 6 (1a <-> 2a) */
    CHECK(r88_costume_count(105) == 6 && r88_costume_count(106) == 6 && r88_costume_count(107) == -1, "T90_CELL_COUNTS");
    CHECK(r88_stat_costume(105, 4) == 0 && r88_stat_costume(105, 5) == 0 && r88_stat_costume(106, 5) == 0 && r88_stat_costume(105, 3) == 3, "T90_CELL_COPY_T1");
    CHECK(r88_costume_count(428) == 5 && r88_stat_costume(428, 4) == 0 && r88_stat_costume(428, 2) == 2 && !r88_form_allowed(428, 2, 59) && r88_form_allowed(428, 0, 428), "T93_HIT_ANIME_T5");
    CHECK(r88_costume_count(544) == 3 && r88_stat_costume(544, 2) == 0 && r88_stat_costume(544, 1) == 1 && r94_is_dyspo_light(544, 2), "T94_DYSPO_T3");
    CHECK(!r88_form_allowed(105, 4, 106) && r88_form_allowed(105, 5, 106) && !r88_form_allowed(106, 5, 107) && r88_form_allowed(106, 5, 105) && r88_form_allowed(106, 0, 107), "T90_CELL_FORMS");
    printf("%s: %d of %d checks passed\n", fails ? "FAILED" : "PASS costumes", total - fails, total);
    return fails != 0;
}
