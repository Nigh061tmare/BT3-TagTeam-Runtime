/* Round 124: the adaptation wheel over the head (mech_r124_wheel.h; design and first code by Neon, fitted to this
   HUD): a dharma wheel of 8 spokes lit one by one as the adaptation fills; on a turn it snaps 1/8 round (anticipation,
   overshoot, settle), with a shock ring, a gold-white flash, metal sparks off the rim and the heal rising ("+10%");
   turns as I..V (V: a steady aura); cracked (Hildegarn): cracks, a short shake, dim. Shaggy: a percentage dial that
   rolls like an odometer. Moro / Broly / Ego: the bar breathes when full and sends a wave at each quarter.
   Everything follows t and the event counter (o[6]), so a skipped HUD frame never loses or repeats a turn; no
   allocation, no texture; with reduced effects the state still reads (shapes and thickness, not colour alone).
   Included in mod_battle_hud.inc before mh_mech_bar. */
struct WheelView {
 int kind, style, fillPm, turns, eventSeq, eventType, lastHealPct, residuePct;
 bool broken, hasWheel;
};
struct WheelHudAnim { int kind; unsigned char initialized, lastSeq, lastType, lastHealPct; int prevPhase, lastTurns; float eventT; };
static WheelHudAnim g_mh_wheel_anim[FP_ACTORS];

static inline ImU32 mh_col_rgba(unsigned int rgb, float a01) {
 int a = (int)(a01 * 255.0f + 0.5f); if (a < 0) a = 0; if (a > 255) a = 255;
 return IM_COL32((rgb >> 16) & 0xFFu, (rgb >> 8) & 0xFFu, rgb & 0xFFu, a);
}
static inline WheelView mh_wheel_view_from_actor(const FpActor &a) {
 WheelView v{}; unsigned int p6 = (unsigned int)a.mechWheelPack, p7 = (unsigned int)a.mechWheelFill;
 v.kind = a.mechKind; v.style = a.mechStyle;
 v.turns = (int)(p6 & 0xFFu); v.eventSeq = (int)((p6 >> 8) & 0xFFu); v.eventType = (int)((p6 >> 16) & 0x07u);
 v.broken = ((p6 >> 19) & 1u) != 0u; v.lastHealPct = (int)((p6 >> 20) & 0x7Fu); v.hasWheel = ((p6 >> 27) & 1u) != 0u;
 v.fillPm = (int)(p7 & 0x3FFu); v.residuePct = (int)((p7 >> 10) & 0x7Fu);
 return v;
}
/* A new event (the counter moved) starts its animation now; a new fighter in the slot or no event yet: settled. */
static inline void mh_wheel_sync_anim(WheelHudAnim &st, const WheelView &v, float t) {
 unsigned char seq = (unsigned char)(v.eventSeq & 0xFF);
 if (!st.initialized || t < st.eventT || st.kind != v.kind || v.eventType == 0) {
  st.initialized = 1; st.kind = v.kind; st.lastSeq = seq; st.lastType = (unsigned char)v.eventType;
  st.lastHealPct = (unsigned char)v.lastHealPct; st.prevPhase = v.turns; st.lastTurns = v.turns; st.eventT = t - 10.0f; return;
 }
 if (seq != st.lastSeq) {
  st.prevPhase = st.lastTurns;
  st.lastSeq = seq; st.lastType = (unsigned char)v.eventType; st.lastHealPct = (unsigned char)v.lastHealPct; st.eventT = t;
 }
 st.lastTurns = v.turns;
}
/* Anticipation (-0.14), a fast snap past the mark (+1.12), a mechanical settle (1.0). */
static inline float mh_wheel_ease_turn(float u) {
 if (u <= 0.0f) return 0.0f; if (u >= 1.0f) return 1.0f;
 if (u < 0.16f) { float p = u / 0.16f; return -0.14f * sinf(p * 1.5707963f); }
 if (u < 0.62f) { float p = (u - 0.16f) / 0.46f; float e = 1.0f - (1.0f - p) * (1.0f - p) * (1.0f - p); return -0.14f + 1.26f * e; }
 { float p = (u - 0.62f) / 0.38f; return 1.12f - 0.12f * (p * p * (3.0f - 2.0f * p)); }
}
struct WheelPalette { unsigned int rim, lit, glow, dim, heal; };
static inline WheelPalette mh_wheel_palette(int kind, int style) {
 if (kind == 5) { if (style == 1) return { 0xFFD27Au, 0xFF3B30u, 0xFFF4D6u, 0x5A2E2Bu, 0xFFE27Au }; /* Saitama, Serious */
                  return { 0xF2B830u, 0xFFF5D6u, 0xFFE38Au, 0x5B4E33u, 0x7CFF9Bu }; }                 /* Saitama */
 if (kind == 2) return { 0x9B4DFFu, 0xE6CCFFu, 0xC68BFFu, 0x3D2959u, 0x8EFFC1u };                     /* Gomah */
 if (kind == 7) return { 0x9F5CFFu, 0x39E59Au, 0xB8FFE0u, 0x3A3549u, 0x6BFFB8u };                     /* Hildegarn */
 return { 0xE0B850u, 0xFFFFFFu, 0xFFEAA0u, 0x4A4A55u, 0x7CFF9Bu };
}
static inline const char *mh_wheel_roman(int turns) {
 static const char *const r[6] = { "", "I", "II", "III", "IV", "V" };
 return r[turns < 0 ? 0 : turns > 5 ? 5 : turns];
}

/* k: the line scale (the HUD's k x 0.6 for a wheel of about 7 HUD units). */
static void mh_wheel(ImDrawList *d, ImVec2 center, float r, const WheelView &v, float t, bool effects, int actor, float k) {
 const float kPi = 3.14159265f, kTwoPi = 6.28318530f, kEighth = kTwoPi / 8.0f;
 if (!d || r < 4.0f) return;
 WheelHudAnim &anim = g_mh_wheel_anim[actor >= 0 && actor < FP_ACTORS ? actor : 0];
 mh_wheel_sync_anim(anim, v, t);
 WheelPalette pal = mh_wheel_palette(v.kind, v.style);
 float dt = t - anim.eventT; if (dt < 0.0f) dt = 10.0f;
 bool isTurn = anim.lastType == 1 || anim.lastType == 3, isBreak = anim.lastType == 2;
 ImVec2 c = center;
 if (effects && isBreak && dt < 0.30f) c.x += sinf(dt * 85.0f) * (2.6f * k) * (1.0f - dt / 0.30f);
 float baseAngle = (float)v.turns * kEighth;
 if (isTurn && dt < 0.28f && effects) baseAngle = ((float)(v.turns - 1) + mh_wheel_ease_turn(dt / 0.28f)) * kEighth;
 if (v.turns >= 5 && !v.broken) { /* the steady aura of V */
  if (effects) {
   float spin = t * 1.4f, pulse = 0.55f + 0.35f * sinf(t * 5.0f);
   d->AddCircleFilled(c, r * 1.38f, mh_col_rgba(pal.rim, 0.16f * pulse), 24);
   mh_arc(d, c, r * 1.24f, spin, spin + 1.85f, mh_col_rgba(pal.glow, 0.72f * pulse), 1.6f * k);
   mh_arc(d, c, r * 1.24f, spin + kPi, spin + kPi + 1.85f, mh_col_rgba(pal.rim, 0.78f * pulse), 1.6f * k);
  } else d->AddCircle(c, r * 1.22f, mh_col_rgba(pal.glow, 0.85f), 24, 1.4f * k);
 }
 d->AddCircleFilled(ImVec2(c.x, c.y + 1.2f * k), r * 1.12f, IM_COL32(0, 0, 0, 150), 24);
 d->AddCircleFilled(c, r * 1.04f, IM_COL32(16, 18, 26, 205), 24);
 float rimThick = (r >= 22.0f ? 2.2f : 1.7f) * k;
 d->AddCircle(c, r, mh_col_rgba(v.broken ? pal.dim : pal.rim, v.broken ? 0.45f : 0.92f), 28, rimThick);
 d->AddCircle(c, r * 0.84f, mh_col_rgba(pal.dim, v.broken ? 0.30f : 0.65f), 24, 1.0f * k);
 float units = v.broken ? 0.0f : (float)v.fillPm / 125.0f; int full = (int)units; float frac = units - (float)full;
 float hubR = r * 0.28f, finR = r * 0.14f > 1.5f ? r * 0.14f : 1.5f;
 for (int i = 0; i < 8; i++) {
  float ang = baseAngle - kPi * 0.5f + (float)i * kEighth, ca = cosf(ang), sa = sinf(ang);
  ImVec2 p0(c.x + ca * hubR, c.y + sa * hubR), p1(c.x + ca * r, c.y + sa * r), pf(c.x + ca * (r + finR * 0.65f), c.y + sa * (r + finR * 0.65f));
  bool lit = !v.broken && i < full, active = !v.broken && i == full && frac > 0.01f;
  d->AddLine(p0, p1, mh_col_rgba(pal.dim, v.broken ? 0.35f : 0.72f), 1.1f * k);
  d->AddCircleFilled(pf, finR, IM_COL32(20, 22, 30, 220), 10);
  d->AddCircle(pf, finR, mh_col_rgba(pal.dim, v.broken ? 0.40f : 0.85f), 10, 1.1f * k);
  if (lit) {
   d->AddLine(p0, p1, mh_col_rgba(pal.lit, 0.98f), 1.9f * k);
   mh_arc(d, c, r, ang, ang + kEighth, mh_col_rgba(pal.lit, 0.96f), rimThick + 0.6f * k);
   d->AddCircleFilled(pf, finR * 1.05f, mh_col_rgba(pal.lit, 0.98f), 10);
   d->AddCircleFilled(pf, finR * 0.42f, IM_COL32(255, 255, 255, 235), 8);
  } else if (active) {
   float gp = effects ? 0.75f + 0.25f * sinf(t * 10.0f) : 0.90f, cr = hubR + (r - hubR) * frac;
   ImVec2 pm(c.x + ca * cr, c.y + sa * cr);
   d->AddLine(p0, pm, mh_col_rgba(pal.glow, gp), 1.8f * k);
   mh_arc(d, c, r, ang, ang + kEighth * frac, mh_col_rgba(pal.glow, gp), rimThick + 0.4f * k);
   d->AddCircleFilled(pm, 1.6f * k, IM_COL32(255, 255, 255, 220), 8);
  }
 }
 d->AddCircleFilled(c, hubR, IM_COL32(18, 20, 28, 240), 16);
 d->AddCircle(c, hubR, mh_col_rgba(v.broken ? pal.dim : pal.lit, 0.95f), 16, 1.5f * k);
 d->AddCircleFilled(c, hubR * 0.52f, mh_col_rgba(pal.glow, v.broken ? 0.15f : 0.35f + 0.65f * ((float)v.fillPm / 1000.0f)), 12);
 if (v.broken) { /* the cracks */
  static const float kCracks[4][4] = { { -0.95f, -0.35f, -0.15f, 0.10f }, { -0.15f, 0.10f, 0.85f, -0.45f },
                                       { 0.20f, -0.90f, -0.05f, 0.05f }, { -0.05f, 0.05f, 0.55f, 0.85f } };
  for (int i = 0; i < 4; i++) {
   ImVec2 a0(c.x + kCracks[i][0] * r, c.y + kCracks[i][1] * r), a1(c.x + kCracks[i][2] * r, c.y + kCracks[i][3] * r);
   d->AddLine(a0, a1, IM_COL32(10, 8, 16, 230), 2.4f * k);
   d->AddLine(a0, a1, IM_COL32(235, 195, 255, 215), 1.1f * k);
  }
 }
 if (isTurn && dt < 0.42f && effects) { /* shock ring, flash, sparks */
  float u = dt / 0.42f, inv = 1.0f - u;
  d->AddCircle(c, r * (0.95f + 1.25f * (1.0f - inv * inv)), mh_col_rgba(pal.glow, 0.85f * inv), 28, (2.4f * inv + 0.6f) * k);
  if (dt < 0.16f) { float fu = 1.0f - dt / 0.16f; d->AddCircleFilled(c, r * (0.75f + 0.45f * (1.0f - fu)), IM_COL32(255, 248, 220, (int)(180.0f * fu)), 20); }
  for (int i = 0; i < 10; i++) {
   float seed = (float)(anim.lastSeq * 31 + i * 17);
   float a0 = mh_hash(seed) * kTwoPi, spd = 0.75f + mh_hash(seed + 0.5f);
   float dist = r * (1.02f + 1.15f * spd * u), tang = a0 + 0.35f * u, back = dist - 3.5f * k * inv;
   d->AddLine(ImVec2(c.x + cosf(tang) * dist, c.y + sinf(tang) * dist), ImVec2(c.x + cosf(tang - 0.12f) * back, c.y + sinf(tang - 0.12f) * back),
              mh_col_rgba((i & 1) ? 0xFFFFFFu : pal.rim, 0.95f * inv), 1.4f * k);
  }
 }
 if (isTurn && anim.lastHealPct > 0 && dt < 0.95f) { /* the heal rising */
  float hu = dt / 0.95f, alpha = hu < 0.70f ? 1.0f : 1.0f - (hu - 0.70f) / 0.30f;
  float rise = effects ? 16.0f * k * (1.0f - (1.0f - hu) * (1.0f - hu)) : 4.0f * k;
  char hb[16]; snprintf(hb, sizeof(hb), "+%u%%", (unsigned)anim.lastHealPct);
  mh_text(d, ImVec2(c.x, c.y - r - 12.0f * k - rise), 10.0f * k, mh_col_rgba(pal.heal, alpha), hb, true, 0.0f);
 }
 const char *rom = mh_wheel_roman(v.turns);
 if (rom[0]) { /* the turns, left of the wheel */
  float bw = 7.5f * k, bh = 5.5f * k; ImVec2 b(c.x - r - finR - bw - 2.0f * k, c.y);
  d->AddRectFilled(ImVec2(b.x - bw, b.y - bh), ImVec2(b.x + bw, b.y + bh), v.turns >= 5 ? mh_col_rgba(pal.rim, 0.35f) : IM_COL32(14, 16, 24, 200), 2.5f * k);
  d->AddRect(ImVec2(b.x - bw, b.y - bh), ImVec2(b.x + bw, b.y + bh), mh_col_rgba(v.turns >= 5 ? pal.glow : pal.rim, 0.90f), 2.5f * k, 0, 1.1f * k);
  mh_text(d, ImVec2(b.x, b.y - 4.4f * k), 8.5f * k, mh_col_rgba(v.turns >= 5 ? 0xFFFFFFu : pal.lit, 0.98f), rom, true, bw * 2.0f);
 }
}

/* Shaggy: 1% -> 3% -> 10% -> 50% -> 100%, the number rolling like an odometer. */
static void mh_shaggy_dial(ImDrawList *d, ImVec2 center, float r, const WheelView &v, float t, bool effects, int actor, float k) {
 static const int kPhases[5] = { 1, 3, 10, 50, 100 };
 if (!d || r < 4.0f) return;
 WheelHudAnim &anim = g_mh_wheel_anim[actor >= 0 && actor < FP_ACTORS ? actor : 0];
 mh_wheel_sync_anim(anim, v, t);
 int cur = v.turns < 0 ? 0 : v.turns > 4 ? 4 : v.turns, prev = anim.prevPhase < 0 ? 0 : anim.prevPhase > 4 ? 4 : anim.prevPhase;
 float dt = t - anim.eventT; bool rolling = effects && anim.lastType == 4 && dt >= 0.0f && dt < 0.26f;
 unsigned int accent = cur >= 4 ? 0xFFE36Eu : cur >= 2 ? 0x9EEBFFu : 0x8AFFC1u;
 const float kStart = 2.3561945f, kSweep = 4.7123890f;
 d->AddCircleFilled(center, r * 1.06f, IM_COL32(14, 18, 28, 220), 24);
 d->AddCircle(center, r, mh_col_rgba(accent, 0.45f), 24, 1.5f * k);
 mh_arc(d, center, r, kStart, kStart + kSweep * (cur >= 4 ? 1.0f : (float)v.fillPm / 1000.0f), mh_col_rgba(accent, 0.96f), 2.3f * k);
 if (cur >= 4 && effects) { float p = 0.55f + 0.45f * sinf(t * 6.0f); d->AddCircle(center, r * 1.22f, mh_col_rgba(accent, 0.6f * p), 24, 1.2f * k); }
 float sz = r * 0.78f; char ct[12]; snprintf(ct, sizeof(ct), "%d%%", kPhases[cur]);
 if (rolling) {
  float u = dt / 0.26f, e = 1.0f - (1.0f - u) * (1.0f - u), shift = r * 0.8f; char pt[12];
  snprintf(pt, sizeof(pt), "%d%%", kPhases[prev]);
  d->AddCircle(center, r * (1.0f + 0.7f * u), mh_col_rgba(accent, 0.85f * (1.0f - u)), 24, 1.8f * k);
  mh_text(d, ImVec2(center.x, center.y - sz * 0.5f - shift * e), sz, mh_col_rgba(accent, 1.0f - e), pt, true, r * 1.8f);
  mh_text(d, ImVec2(center.x, center.y - sz * 0.5f + shift * (1.0f - e)), sz, IM_COL32(255, 255, 255, (int)(255.0f * e)), ct, true, r * 1.8f);
 } else mh_text(d, ImVec2(center.x, center.y - sz * 0.5f), sz, IM_COL32(255, 255, 255, 245), ct, true, r * 1.8f);
}

/* Moro / Broly / Ego: the bar breathes when full; a wave at each quarter. */
static void mh_mech_pulse(ImDrawList *d, ImVec2 bc, float barW, float barH, const WheelView &v, float t, bool effects, int actor, float k) {
 if (!d) return;
 WheelHudAnim &anim = g_mh_wheel_anim[actor >= 0 && actor < FP_ACTORS ? actor : 0];
 mh_wheel_sync_anim(anim, v, t);
 unsigned int col = v.kind == 1 ? 0x5CE1E6u : v.kind == 3 ? 0x5BFF6Eu : 0xC65CFFu;
 float hw = barW * 0.5f, hh = barH * 0.5f;
 if (v.fillPm >= 980) {
  float p = effects ? 0.55f + 0.45f * sinf(t * 7.5f) : 0.85f;
  d->AddRect(ImVec2(bc.x - hw - 1.5f * k, bc.y - hh - 1.5f * k), ImVec2(bc.x + hw + 1.5f * k, bc.y + hh + 1.5f * k), mh_col_rgba(col, p), 2.5f * k, 0, 1.6f * k);
 }
 float dt = t - anim.eventT;
 if (effects && anim.lastType == 5 && dt >= 0.0f && dt < 0.35f) {
  float u = dt / 0.35f, pad = (2.0f + 7.0f * u) * k;
  d->AddRect(ImVec2(bc.x - hw - pad, bc.y - hh - pad), ImVec2(bc.x + hw + pad, bc.y + hh + pad), mh_col_rgba(col, 0.85f * (1.0f - u)), 3.0f * k, 0, 1.5f * k);
 }
}

/* In mh_mech_bar, after the bar: the wheel / the dial left of the bar, or the pulse around it. */
static void mh_mech_bar_wheel_hook(ImDrawList *d, const FpActor &a, float cx, float y, float k, float t, bool effects, int actor) {
 if (!a.mechWheelPack && !a.mechWheelFill) return; /* the wheel option off, or nothing yet */
 WheelView wv = mh_wheel_view_from_actor(a);
 float barW = 58.0f * k, barH = 4.2f * k, r = 7.0f * k;
 if (r < 9.0f) r = 9.0f;
 ImVec2 side(cx - barW * 0.5f - r - 5.0f * k, y + 12.0f * k);
 if (wv.hasWheel) mh_wheel(d, side, r, wv, t, effects, actor, k * 0.6f);
 else if (wv.kind == 6) mh_shaggy_dial(d, side, r, wv, t, effects, actor, k * 0.6f);
 else if (wv.kind == 1 || wv.kind == 3 || wv.kind == 4) mh_mech_pulse(d, ImVec2(cx, y + 10.0f * k + barH * 0.5f), barW, barH, wv, t, effects, actor, k);
}
