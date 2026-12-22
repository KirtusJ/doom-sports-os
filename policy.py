"""Author exact FT01 programs. The link stage consumes the emitted binary files."""
from pathlib import Path
P=Path('policies')
def emit(name,fn):
    data=bytearray(b'FT01\x07')
    for q in range(8):
        prev=None
        for x in range(256):
            a=fn(q,x)
            v,e=a if isinstance(a,tuple) else (a,0)
            assert 0<=v<=7 and e in (0,1)
            if prev==(v,e):data[-3]=x
            else:data.extend([x,v,e])
            prev=v,e
    (P/(name+'.ft01')).write_bytes(data)

# 0 closed, 1 minimized, 2 standard, 3 zoomed, 4 minimized while zoomed.
# Actions 1 activate, 2 close, 3 minimize, 4 zoom, 5 toggle mute, 6 palette.
def window(q,x):
    if x==1:return 3 if q in (3,4) else 2
    if x==2:return 0
    if x==3:return [0,1,1,4,4,0,0,0][q]
    if x==4:return 2 if q==3 else 3
    return q
emit('window',window)
emit('shown',lambda q,x:(q,q in (2,3)))
emit('raise',lambda q,x:min(7,q+1) if q<x else (0 if q==x else q))
emit('front',lambda q,x:min(q,x))
emit('may_raise',lambda q,x:(q,x in (1,4)))
emit('visible_rank',lambda q,x:q if x else 7)
emit('run',lambda q,x:(q,q==x and q>0))
emit('shortcut',lambda q,x:(x-58 if 59<=x<=63 else (6 if x==64 else (7 if x==65 else 0)),x in [66,67,68,87,88]))
emit('dispatch',lambda q,x:(q,q in (2,3) and x not in range(59,69) and x not in (87,88)))
emit('mode',lambda q,x:(q+1)%3 if x==6 else q)
emit('mute_key',lambda q,x:(q,x==5))
emit('accelerator',lambda q,x:{66:4,67:5,68:6,87:3,88:2}.get(x,0))
# Desktop decision to post a tick. The low lane is ticks due (0..3).
# Only credit the foreground job. Byte is number of whole elapsed time slices.
emit('quota',lambda q,x:min(3,x) if q==2 else (min(1,x) if q==3 else 0))
emit('channel',lambda q,x:(q,bool(q==2 and x==0)))

# Ten-pin frame machine. Seed 0 for a regular frame and 2 for frame ten.
# State 1 means second roll, 3 is the second after a strike in ten, 4 is
# the second after a leave in ten, 5 is a fill, 6 is done, and 7 rejects.
# Byte is rack:pinfall in nibbles. Emit on reset to ten standing pins.
def tenpin(q,x):
    rack,pins=divmod(x,16)
    if not 1<=rack<=10 or pins>rack or q>=6:return 7
    if q in (0,2,3) and rack!=10:return 7
    if q==0:return (0,1) if pins==10 else 1
    if q==1:return 0,1
    if q==2:return (3,1) if pins==10 else 4
    if q==3:return 5,pins==10
    if q==4:return (5,1) if pins==rack else (6,1)
    return 6,1
emit('tenpin',tenpin)
# Score two rolls, or three for a strike or spare. First two frame
# deliveries sum to >=10 exactly where the third credit is required.
emit('credits',lambda q,x:3 if x>=10 else 2)
# Fold the pin stream in base 8. One event per carry. Each input is <=5.
emit('pinfall',lambda q,x:((q+x)%8,q+x>=8) if x<8 else q)
