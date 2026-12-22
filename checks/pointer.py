"""Drive the released PC with relative PS/2 packets through QMP.

From DoomSports run python3 checks/pointer.py after a build. No keyboard,
serial or guest-memory writes are used. Observe the live panel, cursor
and titlebar locations in the 64-bpp compositor. These fixed coordinates
are acceptance fixtures for the 1024x768 release layout.
"""
import hashlib
import json
from pathlib import Path
import re
from tempfile import TemporaryDirectory
from time import monotonic, sleep

from vm import PC


class Pointer:
    def __init__(self, vm, symbols):
        self.vm = vm
        self.symbols = symbols
        self.wait(lambda: 'DESKTOP READY' in vm.log(), 'startup', 30)
        self.wait(lambda: 'cursor=' in vm.log(), 'boot pointer')
        self.x, self.y = map(int, re.findall(r'cursor=(\d+),(\d+)', vm.log())[-1])
        self.state(1, 1, 2)

    def wait(self, check, name, seconds=4):
        deadline = monotonic()+seconds
        while monotonic()<deadline:
            if self.vm.proc.poll() is not None:
                break
            if check():
                return
            sleep(.015)
        raise RuntimeError('timeout waiting for '+name+'\n'+self.vm.log()[-900:])

    def rgb(self, x, y):
        p = self.vm.ram(self.symbols['surface'] + 8*(y*1024+x), 8)
        return p[1] << 16 | p[3] << 8 | p[5]

    def panel(self):
        return self.vm.ram(self.symbols['panel'], 28)

    def state(self, focus, app, mode, muted=0, wall=0):
        def match():
            p = self.panel()
            return (p[app] == mode and p[12:15] == bytes((focus, muted, wall))
                    and p[15+app] == (mode in (2, 3))
                    and p[22:27] == bytes(focus == i for i in range(1, 6))
                    and p[27] == (focus == 2 and not muted))
        self.wait(match, f'focus={focus}, window[{app}]={mode}, mute={muted}, theme={wall}')

    def move(self, x, y):
        while self.x != x or self.y != y:
            dx, dy = [min(100, max(-100, v)) for v in (x-self.x, y-self.y)]
            self.vm.mouse(dx, dy)
            self.x += dx
            self.y += dy
            sleep(.017)
        # Ensure the guest processed the final relative packet before pressing.
        self.wait(lambda: self.rgb(x, y) == 0x101124 and self.rgb(x+1, y+6) == 0xffffff,
                  f'pointer at {x},{y}')

    def click(self, x, y, hold=.055):
        self.move(x, y)
        self.vm.button(True)
        sleep(hold)
        self.vm.button(False)
        sleep(.06)


def run(vm, symbols):
    p = Pointer(vm, symbols)
    p.click(207, 315)
    p.state(2, 2, 2)
    # The signal must have reached Doom: a held left click spends ammunition.
    def ammo():
        return int(re.findall(r'focus=2 .*?ammo=(\d+)', vm.log())[-1])
    p.wait(lambda: 'focus=2 ' in vm.log(), 'Doom foreground trace')
    start = ammo()
    p.click(478, 311, hold=.38)
    p.wait(lambda: ammo()<start, 'Doom shot')
    print(f'PASS Clubhouse to Doom, mouse shot decreased ammo {start} -> {ammo()}')

    p.move(424, 106)
    vm.button(True)
    sleep(.07)
    p.move(484, 146)
    vm.button(False)
    sleep(.07)
    p.wait(lambda: p.rgb(292,147)==0xff5e56 and p.rgb(312,147)==0xffbc30
           and p.rgb(232,107)!=0xff5e56, 'titlebar dragged +60,+40')
    p.click(312,147)
    p.state(1,2,1)
    p.click(450,714)
    p.state(2,2,2)
    p.click(292,147)
    p.state(1,2,0)
    print('PASS drag, minimize, Dock restore at moved position, close')

    p.click(128,135)
    p.state(1,1,3)
    p.click(235,180)
    p.state(1,1,2)
    p.click(79,15)
    p.click(94,118)
    p.state(3,3,2)
    p.click(218,177)
    p.state(3,3,3)
    p.click(192,162)
    p.state(1,3,4)
    p.click(512,716)
    p.state(3,3,3)
    p.click(172,162)
    p.state(1,3,0)
    print('PASS green zoom and restore, application menu launch, minimized zoom preserved')

    p.click(210,15)
    p.click(234,118)
    p.state(1,1,2, muted=1)
    p.click(851,15)
    p.state(1,1,2)
    old = p.rgb(920,300)
    p.click(272,15)
    p.click(303,86)
    p.state(1,1,2, wall=1)
    p.wait(lambda: p.rgb(920,300)!=old, 'landscape visibly changed')
    p.click(272,15)
    p.click(305,118)
    p.state(5,5,2, wall=1)
    print('PASS Game menu mute, menu bar unmute, View landscape change and System launch')


if __name__=='__main__':
    with TemporaryDirectory(prefix='dosp-ps2-') as tmp:
        symbols = json.loads(Path('out/map.json').read_text())
        image = Path(tmp)/'guest.img'
        data = Path('out/os.img').read_bytes()
        digest = hashlib.sha256(data).hexdigest()
        if digest != symbols['disk_sha256']:
            raise RuntimeError('rebuild or wait for map matching out/os.img')
        print('PS/2 guest image', digest, flush=True)
        image.write_bytes(data)
        with PC(image) as guest:
            run(guest, symbols)
