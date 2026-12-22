/* Round 120: Saitama (825, Modo Serio 826) and Shaggy (827), models by Kinnikuchu. The numbers live in mech_r118.h
   (tested in port/tests/r118/test_mech_r118.c); this file feeds them from the fight and back into it:
   - Saitama adapts: his power climbs a share of the gap towards the rival's (hits taken weigh most, hits given and
     time less, more under half life), at most the rival x1.00 (Serious x1.25) and never above x3 his own base. The
     same technique hurts him less each time it lands (Serious more). Serious (826) opens at life <= 60 % or once he
     reaches the rival, never goes back, and hits 15 % harder at life <= 30 %.
   - Shaggy goes 1 % -> 3 % -> 10 % -> 50 % -> 100 %: his life, the time and the rival's Blast 2 / Ultimates push him
     up (100 % needs time and an Ultimate taken, or life <= 25 %). Each step raises his power (x1.00 .. x2.20) and
     the share of hits he slips (5 .. 32 %, never Ultimates). No Kaioken (the user's call).
   Off in netplay and replays, like the rest of the mod mechanics. Included at the end of mod_exhaustion_native.inc. */
#include "mech_r118.h"
extern long long Port_CharaPowerValue(int, int);

static MechR118Saitama sR120Sai[EXH_N];
static MechR118Shaggy sR120Sha[EXH_N];
static int sR120LastTech[EXH_N], sR120LastTechBy[EXH_N], sR120LastQ8[EXH_N], sR120RivalAct[EXH_N];

static int r120_is_saitama(int c) { return !Port_IsBeta25() && (c == 825 || c == 826); }
static int r120_is_shaggy(int c) { return !Port_IsBeta25() && c == 827; }
static int r120_on(void) { return !Port_NetActive() && !BattleReplay_IsActive() && Port_Setting("saitama_shaggy_mechanics", 1); }

static void r120_reset(int i) {
    if (i < 0 || i >= EXH_N) return;
    mech_r118_saitama_reset(&sR120Sai[i]);
    mech_r118_shaggy_reset(&sR120Sha[i]);
    sR120LastTech[i] = -1; sR120LastTechBy[i] = -1; sR120LastQ8[i] = 256; sR120RivalAct[i] = -1;
}

static int r120_hp_pct(int actor) {
    BtlActJChr *c = BtlChar_Get(actor);
    BtlActJGauge *g = c ? BtlMember_GetActiveGauge(c) : NULL;
    int mx;
    if (!g) return -1;
    mx = *(int *)((unsigned char *)g + 4);
    if (mx <= 0) return -1;
    return (int)((long long)g->health * 100 / mx);
}

static int r120_rival(int actor) {
    int t = Port_CamTarget(actor);
    if (t >= 0 && t < EXH_N && t < BtlChar_GetCount() && t != actor && Port_IsEnemy(actor, t)) {
        BtlActJChr *e = BtlChar_Get(t);
        BtlActJGauge *eg = e ? BtlMember_GetActiveGauge(e) : NULL;
        if (eg && eg->health > 0) return t;
    }
    return -1;
}

static long long r120_rival_power(int actor) {
    int t = r120_rival(actor);
    return t >= 0 ? Port_ActorEffectivePower(t) : kk_rival_power(actor);
}

/* Port_ActorEffectivePower: what the adaptation / the phase adds to the base. */
static long long r120_power(int actor, int chara, long long p) {
    if (actor < 0 || actor >= EXH_N || !r120_on()) return p;
    if (r120_is_saitama(chara)) return mech_r118_saitama_effective(&sR120Sai[actor], p);
    if (r120_is_shaggy(chara)) return mech_r118_shaggy_power(&sR120Sha[actor], p);
    return p;
}

/* 1: the rival's current action is a Blast 2, 2: an Ultimate, 0: neither. */
static int r120_tech_kind(int who) {
    BtlActJChr *c = (who >= 0 && who < EXH_N && who < BtlChar_GetCount()) ? BtlChar_Get(who) : NULL;
    int a, k;
    if (!c) return 0;
    a = BtlAct_GetCurrent(c);
    if (!BtlAct_IsTechniqueId(a)) return 0;
    if (BtlAct_GetTechniqueAction(c, 4) == a) return 2; /* slots 2, 3: Blast 2; 4: the Ultimate */
    for (k = 2; k < 4; k++) if (BtlAct_GetTechniqueAction(c, k) == a) return 1;
    return 0;
}

/* Every frame, per fighter (the wear loop). */
static void r120_tick(int actor) {
    BtlActJChr *c; BtlActJMember *m;
    int hp, rv, kind, b2 = 0, ub = 0;
    if (actor < 0 || actor >= EXH_N || !r120_on()) return;
    c = BtlChar_Get(actor); m = c ? BtlMember_GetActive(c) : NULL;
    if (!m) return;
    if (r120_is_saitama(m->chara)) {
        long long own = Port_CharaPowerValue(m->chara, m->costume);
        if (m->chara == 826 && !sR120Sai[actor].serious) {
            mech_r118_saitama_enter_serious(&sR120Sai[actor]);
            battle_log("SAITAMA-SERIOUS actor=%d bonus=%lld", actor, sR120Sai[actor].bonus_ll);
        }
        if (BtlChar_IsFrozen(c) || ChrCam_IsCutActive(c)) return;
        mech_r118_saitama_tick(&sR120Sai[actor], own, r120_rival_power(actor), r120_hp_pct(actor));
        return;
    }
    if (!r120_is_shaggy(m->chara)) return;
    if (BtlChar_IsFrozen(c) || ChrCam_IsCutActive(c)) return;
    hp = r120_hp_pct(actor);
    rv = r120_rival(actor);
    kind = r120_tech_kind(rv);
    if (rv >= 0) {
        BtlActJChr *rc = BtlChar_Get(rv);
        int a = rc ? BtlAct_GetCurrent(rc) : -1;
        if (kind && a != sR120RivalAct[actor]) { if (kind == 1) b2 = 1; else ub = 1; } /* once per technique */
        sR120RivalAct[actor] = kind ? a : -1;
    }
    if (mech_r118_shaggy_tick(&sR120Sha[actor], hp, b2, ub, 0))
        battle_log("SHAGGY-PHASE actor=%d pct=%d hp=%d", actor, mech_r118_shaggy_pct(&sR120Sha[actor]), hp);
}

/* Port_SpecialAdjustDamage, after the attacker's own rules. */
static int r120_adjust_damage(int defSide, int hitIdx, int amount, int maxHp) {
    BtlActJChr *dc, *ac; BtlActJMember *dm, *am;
    int heavy, kind;
    if (defSide < 0 || defSide >= EXH_N || amount <= 0 || !r120_on()) return amount;
    dc = BtlChar_Get(defSide); dm = dc ? BtlMember_GetActive(dc) : NULL;
    ac = (hitIdx >= 0 && hitIdx < EXH_N && hitIdx < BtlChar_GetCount() && hitIdx != defSide) ? BtlChar_Get(hitIdx) : NULL;
    am = ac ? BtlMember_GetActive(ac) : NULL;
    kind = am ? r120_tech_kind(hitIdx) : 0;
    heavy = kind != 0 || (maxHp > 0 && amount * 20 >= maxHp);
    if (am && r120_is_saitama(am->chara)) { /* Saitama hits: he learns from it, and Serious bites harder when low */
        long long own = Port_CharaPowerValue(am->chara, am->costume);
        int hp = r120_hp_pct(hitIdx);
        mech_r118_saitama_on_hit(&sR120Sai[hitIdx], own, r120_rival_power(hitIdx), heavy, hp, 0);
        amount = (int)((long long)amount * mech_r118_saitama_attack_q8(&sR120Sai[hitIdx], hp) / 256);
    }
    if (dm && r120_is_saitama(dm->chara)) { /* Saitama is hit: he adapts, and a technique he has seen hurts less */
        long long own = Port_CharaPowerValue(dm->chara, dm->costume);
        mech_r118_saitama_on_hit(&sR120Sai[defSide], own, r120_rival_power(defSide), heavy, r120_hp_pct(defSide), 1);
        if (ac && BtlAct_IsTechniqueId(BtlAct_GetCurrent(ac))) {
            int a = BtlAct_GetCurrent(ac);
            if (a != sR120LastTech[defSide] || hitIdx != sR120LastTechBy[defSide]) { /* once per technique, not per hit */
                sR120LastTech[defSide] = a; sR120LastTechBy[defSide] = hitIdx;
                sR120LastQ8[defSide] = mech_r118_saitama_tech_resist_q8(&sR120Sai[defSide], (am ? am->chara : 0) * 1024 + a);
            }
            amount = (int)((long long)amount * sR120LastQ8[defSide] / 256);
            if (amount < 1) amount = 1;
        } else sR120LastTech[defSide] = -1;
    }
    if (dm && r120_is_shaggy(dm->chara) && kind != 2) { /* Shaggy slips a share of the hits (never an Ultimate) */
        unsigned int x = (unsigned int)sBattleLogFrame * 2246822519u ^ (unsigned int)(defSide + 7) * 0x9E3779B9u ^ (unsigned int)amount;
        if (x == 0) x = 0x6D2B79F5u;
        x ^= x << 13; x ^= x >> 17; x ^= x << 5;
        if ((int)(x % 100u) < mech_r118_shaggy_dodge_pct(&sR120Sha[defSide])) {
            battle_log("SHAGGY-SLIP actor=%d by=%d amount=%d pct=%d", defSide, hitIdx, amount, mech_r118_shaggy_pct(&sR120Sha[defSide]));
            return 0;
        }
    }
    if (dm && r120_is_shaggy(dm->chara) && kind == 2) sR120Sha[defSide].ub_received++;
    return amount;
}

/* Port_IsFormAllowed: Saitama only takes Serious (826) when it is open for him. */
int Port_R120SeriousAllowed(void) {
    int i, n;
    if (!r120_on()) return 1;
    /* Round 122: only the fighters the fight has (the slots past BtlChar_GetCount() hold no fighter: reading them
       crashed the fight's start, BtlChar_Reset -> Port_PatchSkillText -> Port_IsFormAllowed). */
    n = BtlChar_GetCount();
    if (n > EXH_N) n = EXH_N;
    for (i = 0; i < n; i++) {
        BtlActJChr *c = BtlChar_Get(i);
        BtlActJMember *m = c ? BtlMember_GetActive(c) : NULL;
        if (m && m->chara == 825 &&
            mech_r118_saitama_can_serious(&sR120Sai[i], Port_CharaPowerValue(m->chara, m->costume), r120_rival_power(i), r120_hp_pct(i)))
            return 1;
    }
    return 0;
}

/* Port_MechHud: Saitama 5 (value: bonus %, aux: bar 0..1000, pct: x100 of his base), Shaggy 6. */
void Port_R120MechHud(int actor, int chara, int *o) {
    if (actor < 0 || actor >= EXH_N || !r120_on()) return;
    if (r120_is_saitama(chara)) {
        BtlActJChr *c = BtlChar_Get(actor);
        BtlActJMember *m = c ? BtlMember_GetActive(c) : NULL;
        long long own = m ? Port_CharaPowerValue(m->chara, m->costume) : 0, eff;
        if (own <= 0) return;
        eff = mech_r118_saitama_effective(&sR120Sai[actor], own);
        o[0] = 5; o[2] = 0; o[4] = sR120Sai[actor].serious ? 1 : 0;
        o[5] = mech_r118_saitama_bar_pm(&sR120Sai[actor], own, r120_rival_power(actor));
        o[3] = (int)(own > 1000000000000LL ? (eff / (own / 100)) : (eff * 100 / own)); /* x1.00 = 100 */
        o[1] = o[3] - 100;
    } else if (r120_is_shaggy(chara)) {
        int k = mech_r118_clamp(sR120Sha[actor].pct_idx, 0, 4);
        o[0] = 6; o[1] = k; o[2] = 0; o[3] = MECH_R118_SHAGGY_POW_Q8[k] * 100 / 256;
        o[4] = k >= 4 ? 2 : k >= 3 ? 1 : 0; o[5] = mech_r118_shaggy_bar_pm(&sR120Sha[actor]);
    }
}
