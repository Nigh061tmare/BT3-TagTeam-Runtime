"""The trainer (port/tools/entrenar.py): the same numbers as the game's C, an exam that is not fooled by chance, and the
round trip of its files."""
import random
import subprocess
import sys
import tempfile
from pathlib import Path
R = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(R / 'port/tools'))
sys.dont_write_bytecode = True
import entrenar as E
exe = sys.argv[1]
rnd = random.Random(132)

# 1. learning, one by one, as the game does
tries = [(rnd.randrange(4), rnd.choice([-1, 5, 6, 899, 900]), rnd.randrange(6), rnd.randrange(3), rnd.randrange(8), rnd.randint(-320, 320)) for _ in range(30000)]
t = E.Table()
for x in tries:
    t.learn(*x)
c = subprocess.run([exe, 'l'], input='\n'.join(' '.join(map(str, x)) for x in tries), capture_output=True, text=True).stdout
with tempfile.TemporaryDirectory() as d:
    p = Path(d) / 'x.txt'
    E.write_table(p, t, 'test', ['seat 0 1 2'])
    assert [l for l in p.read_text().splitlines() if l[0] == 'c'] == c.splitlines(), 'not the same table as the C'
    u, other = E.read_table(p)
    assert u.arch == t.arch and u.chara == t.chara and other == ['seat 0 1 2']
    bad = p.read_text().replace('c 0 0 0 0 0 ', 'c 0 0 0 0 0 1', 1)
    p.write_text(bad)
    assert len(E.read_table(p)[0].arch) == len(t.arch) - 1, 'a damaged line is left out'
print('PASS 132 trainer: 30000 choices give the same table as the game')

# 2. the test, and what passes for better
ds = [round(rnd.gauss(35, 208)) for _ in range(700)]
s, mine = E.Sprt(), []
for x in ds:
    s.add(x)
    mine.append(s.verdict())
c = [int(x) for x in subprocess.run([exe, 's'], input='\n'.join(map(str, ds)), capture_output=True, text=True).stdout.split()]
c = [{3: 2}.get(x, x) for x in c]
assert c == mine, 'not the same test as the C'


def exam(true, worse=None):
    ch, pan, conf = E.Sprt(), {m: E.Sprt() for m in range(10, 16)}, E.Sprt()
    while True:
        for _ in range(3):
            ch.add(round(rnd.gauss(true, 208)))
        m = min(pan, key=lambda k: pan[k].n)
        pan[m].add(round(rnd.gauss(-150 if m == worse else true, 208)))
        pan[m].add(round(rnd.gauss(-150 if m == worse else true, 208)))
        v, who = E.judge(ch, pan)
        if v == 1:
            for _ in range(E.CONFIRM_PAIRS):
                conf.add(round(rnd.gauss(true, 208)))
            return int(conf.mean() >= 10), who
        if v:
            return v, who


N = 300
got = {k: sum(exam(k)[0] == 1 for _ in range(N)) / N for k in (0, 30, 60)}
hole = sum(exam(60, 13)[0] == 1 for _ in range(N)) / N
print('crowned when the real difference is', got, '| good on average but beaten by one style:', hole)
assert got[0] <= 0.05 and got[60] >= 0.75 and got[60] > got[30] > got[0] and hole <= 0.05
print('PASS 132 trainer: luck is not crowned, a real improvement is, one bad match-up stops it')

# 3. small things
assert E.rival_weight([0, 20]) > E.rival_weight([10, 20]) > E.rival_weight([20, 20]) >= 80
a = {(0, 0): [100, 0, 0, 0, 0, 0, 0, 0]}
b = {(0, 0): [0, 100, 0, 0, 0, 0, 0, 0]}
assert E.tv_distance(a, b) == (1000, 1) and E.tv_distance(a, a)[0] == 0 and E.tv_distance(a, {})[1] == 0
h = t.scaled(0.5)
assert t.scaled(1.0).chara == t.chara and all(abs(x[0]) <= 10240 for x in h.arch.values())
assert max(abs(x[0]) for x in h.chara.values()) < max(abs(x[0]) for x in t.chara.values())
print('PASS 132 trainer: weights, distance, candidates')
