"""Host-side differential bowling rules check, plus skill-shot playthroughs.
C does not choose any expected scores. The Python reference grows a queue of
unpaid bonus obligations, while the guest looks ahead on a flat throw list.
"""
import ctypes as C
import os
from pathlib import Path
from random import Random
import subprocess
import tempfile

if not __debug__:
    raise SystemExit("Assertions required")

HOST = r"""
#include "bowl.c"
void rect(int x,int y,int w,int h,unsigned c) {}
void line(int x,int y,int x1,int y1,unsigned c) {}
void circle(int x,int y,int r,unsigned c) {}
void roundrect(int x,int y,int w,int h,int r,unsigned c) {}
void text(int x,int y,const char *s,int size,unsigned c) {}
int width(const char*s,int n){return 0;}
void chime(int t) {}
void fresh(void){reset();}
int put(int n){return roll(&card,n);}
int frame(void){return card.frame;}
int total(int f){return card.total[f];}
int standing(void){return card.rack;}
int on(int f,int j){return mark(f,j);}
int stage(void){return phase;}
"""


def trial(lib, frames, target=None):
    assert len(frames) == 10
    lib.fresh()
    assert lib.put(-1) == lib.put(11) == -1
    earned = [0] * 10
    debts = []
    check_count = 0
    for f, seq in enumerate(frames):
        fresh = 10
        for j, pins in enumerate(seq):
            assert lib.frame() == f and lib.standing() == fresh
            assert lib.put(fresh + 1) == -1
            assert lib.put(pins) >= 0
            symbol = ("X" if pins == 10 and (not j or seq[j-1] == 10 or (j == 2 and seq[0] != 10)) else "/" if fresh == pins
                      else str(pins) if pins else "-")
            assert chr(lib.on(f, j)) == symbol
            fresh = fresh-pins or 10
            earned[f] += pins
            for debtor, _ in debts:
                earned[debtor] += pins
            debts = [(owner, left-1) for owner, left in debts if left > 1]
            if f < 9 and symbol in ("X", "/"):
                debts.append((f, 2 if symbol == "X" else 1))
            assert lib.bowl_score() == sum(earned)
            for k in range(max(0, f-2), f+1):
                owes = any(i == k for i, _ in debts)
                unfinished = k == f and j+1 < len(seq)
                assert lib.total(k) == (-1 if owes or unfinished else sum(earned[:k+1]))
            check_count += 1
    assert lib.frame() == 10 and lib.put(0) == -1 and not debts
    assert lib.total(9) == lib.bowl_score() == sum(earned)
    if target is not None:
        assert lib.bowl_score() == target
    return check_count


def suite(lib):
    fixtures = [
        ([[10]]*9 + [[10,10,10]], 300),
        ([[0,0]]*10, 0), ([[9,0]]*10, 90),
        ([[5,5]]*9 + [[5,5,5]], 150),
        ([[10],[7,3],[9,0],[10],[0,8],[8,2],[0,6],[10],[10],[10,8,1]], 167),
        ([[0,0]]*9 + [[10,0,10]], 20),
        ([[0,0]]*9 + [[0,10,10]], 20),
        ([[0,0]]*9 + [[10,10,0]], 20),
    ]
    count = sum(trial(lib, f, s) for f, s in fixtures)
    draw = Random(0xB0A1)
    for _ in range(5000):
        card = []
        for f in range(10):
            first = draw.choice([0, 10, draw.randrange(11), draw.randrange(11)])
            row = [first]
            if first != 10:
                row.append(draw.randrange(11-first))
            if f == 9:
                if first == 10:
                    b = draw.randrange(11)
                    row += [b, draw.randrange(11 if b == 10 else 11-b)]
                elif sum(row) == 10:
                    row.append(draw.randrange(11))
            card.append(row)
        count += trial(lib, card)
    print("Barrel Bowl:", len(fixtures), "fixtures + 5000 seeded games,", count, "rolls matched")

    def tap(k):
        lib.bowl_key(k, 1)
        lib.bowl_key(k, 0)

    def shot(time):
        lib.bowl_tick(time)
        tap(57)
        lib.bowl_tick(time+760)
        tap(57)
        lib.bowl_tick(time+1500)
        lib.bowl_tick(time+2500)

    tap(19)
    for i in range(12):
        shot(3000*i)
    assert lib.stage() == 4 and lib.bowl_score() == 300
    tap(19)
    for i in range(20):
        for _ in range(12):
            tap(205)
        shot(40000+i*3000)
    assert lib.stage() == 4 and lib.bowl_score() == 0
    tap(19)
    lib.bowl_tick(100000)
    lib.bowl_mouse(360, 244, 1)
    lib.bowl_mouse(360, 244, 0)
    lib.bowl_tick(100800)
    lib.bowl_mouse(360, 244, 1)
    lib.bowl_mouse(360, 244, 0)
    lib.bowl_tick(101600)
    assert lib.frame() == 1 and lib.bowl_score() == 10
    tap(19)
    lib.bowl_key(56, 1)
    for _ in range(4):
        tap(205)
    lib.bowl_key(56, 0)
    for _ in range(4):
        tap(203)
    for i in range(12):
        start = 105000+i*1600
        lib.bowl_tick(start)
        tap(29)
        lib.bowl_tick(start+600)
        lib.bowl_tick(start+1500)
    assert lib.stage() == 4 and lib.bowl_score() == 300
    print("Legacy: Alt slide, re-aim, twelve Ctrl rolls = 300")
    print("Guest control paths on host: 12 strikes = 300, 20 gutters = 0, mouse strike = 10")


with tempfile.TemporaryDirectory() as temp:
    output = Path(temp) / "trial.so"
    # The table contains absolute function addresses resolved by the dynamic loader.
    obj=Path(temp)/"policies.o"
    subprocess.run(["objcopy","--rename-section",".rodata=.data.rel.ro,alloc,load,contents,data",
                    "out/objects.o",obj],cwd=Path(__file__).resolve().parents[1],check=True)
    subprocess.run([os.getenv("CC", "gcc"), "-O2", "-fPIC", "-shared", "-x", "c",
                    "-I../out","-","../desk/kernel.c","-x","none",str(obj),"-Wl,-Bsymbolic,-z,noexecstack","-o", str(output)], input=HOST.encode(),
                   cwd=Path(__file__).resolve().parent, check=True)
    suite(C.CDLL(str(output)))
