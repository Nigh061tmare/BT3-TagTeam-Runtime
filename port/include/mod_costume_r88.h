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
/* the costume whose model, power and health this one uses */
static inline int r88_stat_costume(int chara, int costume) {
    if (r88_is_teen_gohan(chara) && costume == 4) return 3;
    if (r88_is_cell_trunks(chara) && costume == 5) return 0;
    if (r90_is_early_cell(chara) && (costume == 4 || costume == 5)) return 0;
    return costume;
}
/* costumes of the chain (-1: unchanged) */
static inline int r88_costume_count(int chara) {
    if (r88_is_teen_gohan(chara)) return 5;
    if (r88_is_cell_trunks(chara)) return 6;
    if (r90_is_early_cell(chara)) return 6;
    return -1;
}
/* 0: this form is cut from the new costume */
static inline int r88_form_allowed(int base, int costume, int target) {
    if ((base == 14 || base == 15) && costume == 4 && target == 16) return 0;
    if ((base == 41 || base == 42) && costume == 5 && target == 43) return 0;
    if (base == 105 && costume == 4) return 0;                       /* Round 90: Cell Traje 5, no forms */
    if (base == 106 && costume == 4) return 0;
    if ((base == 105 || base == 106) && costume == 5 && target != 105 && target != 106) return 0; /* Traje 6: 1a <-> 2a */
    return 1;
}
#endif
