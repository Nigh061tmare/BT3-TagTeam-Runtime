#ifndef MOD_COSTUME_R88_H
#define MOD_COSTUME_R88_H
/* Round 88: costumes added by copying another one (model, power, health), with fewer forms.
   - Gohan (Joven, Saga de Cell, 14 / SSJ 15 / SSJ2 16) Traje 5 (index 4) = Traje 4 (index 3), up to SSJ (no 16).
   - Trunks (Saga de Cell, 29M, 41 / Dai Ni 42 / Dai San 43) Traje 6 (index 5) = Traje 1 (index 0), up to Dai Ni (no 43).
   - (Round 84b) Gohan del Futuro Traje 6 shares Traje 5 through cv_find / mod_super_exp.h. */
static inline int r88_is_teen_gohan(int chara) { return chara >= 14 && chara <= 16; }
static inline int r88_is_cell_trunks(int chara) { return chara >= 41 && chara <= 43; }
/* Round 90: Cell 1a forma (105) Traje 5 (index 4) = Traje 1 with no form at all; Traje 6 (index 5) = Traje 1 up to
   the 2a forma (106, also Traje 1's model, power and health), never Perfecto (107). */
static inline int r90_is_early_cell(int chara) { return chara == 105 || chara == 106; }
/* Round 93: Hit (428) Traje 5 (index 4) = Traje 1, "Hit (Anime)" with Pure Progress (Trajes 1..4 are "Hit (Manga)").
   Round 94: Dyspo (544) Traje 3 (index 2) = Traje 1, Velocidad de la Luz Maxima. */
static inline int r93_is_hit_anime(int chara, int costume) { return chara == 428 && (costume == 2 || costume == 3); } /* Round 113: Traje 3 (Traje 1's look) and Traje 4 (Traje 2's) */
static inline int r94_is_dyspo_light(int chara, int costume) { return chara == 544 && costume == 2; }
/* the costume whose model, power and health this one uses */
/* Round 119: Gohan (AF) Traje 6 / 7 (index 5 / 6) = Traje 5 (index 4) in route, power and health; only the SSJ4
   (613) wears another model (Port_Beta8FileId). */
static inline int r119_is_gohan_af_copy(int chara, int costume) {
    return ((chara >= 17 && chara <= 19) || chara == 564 || chara == 613) && (costume == 5 || costume == 6);
}
static inline int r88_stat_costume(int chara, int costume) {
    if (r119_is_gohan_af_copy(chara, costume)) return 4;
    if (r88_is_teen_gohan(chara) && costume == 4) return 3;
    if (r88_is_cell_trunks(chara) && costume == 5) return 0;
    if (r90_is_early_cell(chara) && (costume == 4 || costume == 5)) return 0;
    if (r93_is_hit_anime(chara, costume)) return costume == 3 ? 1 : 0;
    if (r94_is_dyspo_light(chara, costume)) return 0;
    return costume;
}
/* costumes of the chain (-1: unchanged) */
static inline int r88_costume_count(int chara) {
    if (r88_is_teen_gohan(chara)) return 5;
    if (r88_is_cell_trunks(chara)) return 6;
    if (r90_is_early_cell(chara)) return 6;
    if (chara == 428) return 4; /* Round 113: the old Trajes 3 and 4 are gone */
    if (chara == 544) return 3;
    return -1;
}
/* 0: this form is cut from the new costume */
static inline int r88_form_allowed(int base, int costume, int target) {
    if ((base == 14 || base == 15) && costume == 4 && target == 16) return 0;
    if ((base == 41 || base == 42) && costume == 5 && target == 43) return 0;
    if (base == 105 && costume == 4) return 0;                       /* Round 90: Cell Traje 5, no forms */
    if (base == 106 && costume == 4) return 0;
    if ((base == 105 || base == 106) && costume == 5 && target != 105 && target != 106) return 0; /* Traje 6: 1a <-> 2a */
    if (base == 428 && target != 428) return 0; /* Round 93: Hit's Traje 3 carried Goku's forms (59, 58, 54, 110) */
    return 1;
}
#endif
