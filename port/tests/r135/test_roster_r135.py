"""Round 135: the cards of the new fighters, the 2048-character tables and the rival books' file."""
import re, subprocess, tempfile
from pathlib import Path
P = Path(__file__).resolve().parents[2]
C = r'''
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "mod_r135_roster.h"
#include "mech_r129.h"
#include "wear_r133.h"
int main(void) {
    int c, t, j, n = 0;
    assert(R135_LAST_ID < 2048);
    assert(sizeof(kR135Cards) / sizeof(kR135Cards[0]) == R135_LAST_ID - R135_FIRST_ID + 1);
    for (c = R135_FIRST_ID; c <= R135_LAST_ID; c++) {
        const R135Card *k = r135_card(c); int any = 0;
        assert(k->id == c && k->twin >= 0 && k->twin < R135_FIRST_ID && k->owner <= c && k->costumes >= 1 && k->costumes <= 8);
        assert(k->tier == c - k->owner && r135_card(k->owner)->tier == 0 && r135_card(k->owner)->owner == k->owner);
        assert(k->row + k->costumes <= (int)(sizeof(kR135Outfits) / sizeof(kR135Outfits[0])));
        for (t = 0; t < k->costumes; t++) {
            const R135Outfit *o = r135_outfit(c, t); int way = 0;
            if (!o) continue;
            any = 1; n++;
            assert(o->hp >= 30000 && o->hp <= 2000000 && o->file >= 30000 && o->file < 31000 && o->moves >= 0 && o->moves < R135_FIRST_ID);
            if (k->tier) assert(r135_outfit(k->owner, t)); /* a form needs its base in that outfit */
            for (j = 0; j < 4; j++) if (o->to[j] != 255) {
                int d = r135_resolve(c, o->to[j]);
                assert(d >= 0 && d != c && r135_form_ok(c, t, d));
                assert(o->down[j] == (d < c));
                if (d < c) way = 1;
            }
            assert(!k->tier || way); /* worn out, it always has somewhere to fall */
            if (k->tier) { assert(r135_form_ok(c, t, r135_down(c, t, 80)) && r135_down(c, t, 10) == k->owner); }
        }
        assert(any);
    }
    assert(r135_card(827) == 0 && r135_card(R135_LAST_ID + 1) == 0 && r135_twin(482) == 482 && r135_resolve(482, 226) == -1);
    assert(mech_r129_tier(159) == 4 && mech_r129_tier(482) == 0);
    assert(wear_r133_own_body(115, 0) == 1);
    printf("R135 cards ok: %d fighters, %d outfits\n", R135_LAST_ID - R135_FIRST_ID + 1, n);
    return 0;
}
'''
with tempfile.TemporaryDirectory() as d:
    s = Path(d) / 'a.c'; s.write_text(C); e = Path(d) / 'a'
    subprocess.check_call(['gcc', '-std=c99', '-Wall', '-Werror', '-Wno-unused-function', '-Wno-unused-variable', '-I', str(P / 'include'), str(s), '-o', str(e)])
    subprocess.check_call([str(e)])
# no table by character is left at 1024: a fighter above it would be read or written outside
bad = []
for f in [*(P / 'include').glob('mod_*'), *(P / 'src').glob('plat_*.c'), *(P / 'src/gs').glob('mod_*'), P / 'src/fight_panels.c', *(P.parent / 'src/menu').glob('*.c'), *(P.parent / 'src/battle').glob('*.c')]:
    if f.suffix not in ('.c', '.h', '.inc'): continue
    for i, l in enumerate(f.read_text('utf-8', 'replace').split('\n'), 1):
        if re.search(r'(chara|cid|\bch|dest|said\w*|sVoiceWarned|sModelBroken|usedChara)\b *(\[|<|>=) *102[34]\b', l, re.I): bad.append('%s:%d %s' % (f.name, i, l.strip()[:120]))
assert not bad, bad
t = (P / 'include/mod_cpu_tactics_native.inc').read_text('utf-8', 'replace')
i = t.index('static void ct_r117_book_load'); b = t[i:t.index('static void ct_r117_book_save')]
assert "k=='#'" in b and b.index('fgetc') < b.index('fscanf'), 'the comment line must be skipped before the numbers'
assert 'RP_R134_CHARA*sizeof' in (P / 'include/mod_roster_presets.inc').read_text('utf-8', 'replace')
print('PASS r135 roster')
