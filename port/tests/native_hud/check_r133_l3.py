"""Round 133: L3 in a fight nobody plays: spectator camera -> each standing fighter -> spectator camera again.
Compiles Port_UpdateComView as it is in btl_char_flag_opp.c against small stand-ins."""
import pathlib, re, subprocess, sys, tempfile

root = pathlib.Path(__file__).resolve().parents[3]
src = (root / "src/battle/btl_char_flag_opp.c").read_text(encoding="utf-8")
body = re.search(r"^s32 Port_ComViewChosen\(void\) \{.*?^static void Port_UpdateSpectate", src, re.S | re.M).group(0)
body = body.rsplit("static void Port_UpdateSpectate", 1)[0]
code = r"""
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef int s32; typedef unsigned u32;
#define PORT_FIGHTERS 16
static s32 sComView = -1, N = 3, dead[16], human = -1, press, spect = 1, cycle = 1;
static s32 BtlChar_GetCount(void) { return N; }
static int Port_TargetHuman(int k) { return k == human; }
static int Port_NetActive(void) { return 0; }
static int BattleReplay_IsActive(void) { return 0; }
static int BtlSeq_GetState(void) { return 3; }
static int Port_Setting(const char *k, int d) { (void)d; return strcmp(k, "spectator_camera") ? cycle : spect; }
static int BtlChar_Get(int c) { return c; }
static int BtlChar_IsDead(int c) { return dead[c]; }
static void Port_SpectateLog(int p, int f, int w) { (void)p; (void)f; (void)w; }
u32 Port_PadPressed(s32 pad) { return pad == 0 && press ? 2 : 0; }
""" + body + r"""
static int hit(void) { press = 1; Port_UpdateComView(); press = 0; return Port_ComViewChosen(); }
static int idle(void) { Port_UpdateComView(); return Port_ComViewChosen(); }
int main(void) {
    assert(idle() == -1);
    assert(hit() == 0 && hit() == 1 && idle() == 1 && hit() == 2 && hit() == -1 && idle() == -1 && hit() == 0);
    puts("PASS 133 L3 goes round and returns to the spectator camera");
    dead[1] = 1; assert(hit() == 2); assert(hit() == -1); assert(hit() == 0);
    dead[0] = 1; assert(idle() == 2);
    dead[0] = 0; dead[2] = 1; assert(idle() == 0);
    puts("PASS 133 L3 skips the fallen and leaves one that falls");
    dead[1] = 0; dead[0] = 1; dead[1] = 1; dead[2] = 1; idle(); hit();
    memset(dead, 0, sizeof dead); sComView = -1; spect = 0;
    assert(hit() == 1 && hit() == 2 && hit() == 0 && hit() == 1);
    puts("PASS 133 L3 without the spectator camera as before");
    spect = 1; human = 0; assert(hit() == -1); human = -1; cycle = 0; assert(hit() == -1);
    puts("PASS 133 L3 stays out of a player's fight");
    return 0;
}
"""
with tempfile.TemporaryDirectory() as d:
    c = pathlib.Path(d) / "t.c"; c.write_text(code, encoding="utf-8")
    exe = pathlib.Path(d) / "t"
    subprocess.run(["gcc", "-std=gnu99", "-Wall", "-Wno-unused-function", "-fsanitize=address,undefined", str(c), "-o", str(exe)], check=True)
    sys.exit(subprocess.run([str(exe)]).returncode)
