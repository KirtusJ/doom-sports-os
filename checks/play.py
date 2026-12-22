"""Extra negative test against a frozen or substituted Doom view.
Compare all zoomed game pixels twice against the underlying live application.
Exercise the guest menu and reload a RAM save after firing.
"""
from live import PC,M,ready,wait,foreground,time,array,current
if not __debug__:raise SystemExit("enable assertions")

def match(p):
    # Stop between frames. A tick can land between source and output writes.
    # Retry if sampling an incomplete game update. Never mix separate frames.
    for attempt in range(18):
        time.sleep(.05)
        p.cmd('stop')
        try:
            if int.from_bytes(p.ram(M['display_serial'],8),'little')%2:continue
            buf=p.rgba()
            if not buf:continue
            seq,rgba=buf
            if rgba!=p.ram(M['surface'],len(rgba)):continue
            src=p.ram(M['game_pixels'],320*200*4)
        finally:p.cmd('cont')
        rows=[]
        for i in range(200):
            b=src[i*1280:i*1280+1280]
            out=bytearray(320*8)
            for c in range(3):
                out[2*c::8]=b[2-c::4];out[2*c+1::8]=b[2-c::4]
            out[6::8]=out[7::8]=b'\xff'*320
            row=array.array('Q',out)
            r=array.array('Q',[0]*960)
            for j in range(3):r[j::3]=row
            rows.append(r.tobytes())
        if all(rgba[i*8192+256:i*8192+7936]==rows[(i-24)*5//18] for i in range(24,744)):
            print('PASS native zoom, source agrees at 691200 game pixels, sequence',seq,'sample',attempt+1)
            return src
    raise RuntimeError('no matching zoom view')
with PC(native=True) as pc:
    ready(pc);foreground(pc,'f2',2)
    pc.key('f8');time.sleep(.5)
    first=match(pc)
    pc.key('ctrl',120);time.sleep(.65)
    pc.key('w',350);time.sleep(.8)
    wait(lambda:current(pc)['ammo']==49)
    second=match(pc)
    diff=sum(first[i:i+4]!=second[i:i+4] for i in range(0,len(first),4))
    assert diff>1000
    print('PASS changed pixels at engine resolution',diff,'of 64000')
    time.sleep(1)
    # Save using only PS/2 controls and an ASCII title. No direct game calls.
    for key in ['esc','s','ret','ret','z','ret']:
        pc.key(key);time.sleep(.28)
    time.sleep(.55)
    pc.key('ctrl',130)
    wait(lambda:current(pc)['ammo']==48)
    pc.key('f10')
    wait(lambda:current(pc)['ammo']==49)
    print('PASS menu RAM save 49, after another shot 48, slot zero restores 49')
