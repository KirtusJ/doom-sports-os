#!/usr/bin/env python3
"""View the native DMA display in an RGBA16 texture. See pc/MONITOR.md."""
import argparse
import ctypes as C
from ctypes.util import find_library
import hashlib
import os
import struct
import sys
import time

W, H = 1024, 768
BYTES = W * H * 8
TEXTURE, RGBA, SHORT, RGBA16 = 0x0de1, 0x1908, 0x1403, 0x805b
p, i, u, f, s = C.c_void_p, C.c_int, C.c_uint, C.c_float, C.c_char_p


def fn(lib, name, ret, *args):
    proc = getattr(lib, name)
    proc.restype = ret
    proc.argtypes = list(args)
    return proc


class Display:
    def __init__(self, hidden):
        if sys.byteorder != 'little':
            raise RuntimeError('RGBA64LE transport requires a little-endian viewer')
        a = C.CDLL(find_library('SDL2') or find_library('SDL2-2.0') or 'libSDL2-2.0.so.0')
        self.sdl = a
        fn(a, 'SDL_GetError', s)
        fn(a, 'SDL_GL_SetAttribute', i, i, i)
        fn(a, 'SDL_GL_GetDrawableSize', None, p, p, p)
        fn(a, 'SDL_GL_SetSwapInterval', i, i)
        fn(a, 'SDL_GL_SwapWindow', None, p)
        fn(a, 'SDL_GL_DeleteContext', None, p)
        fn(a, 'SDL_SetRelativeMouseMode', i, i)
        fn(a, 'SDL_SetWindowTitle', None, p, s)
        fn(a, 'SDL_DestroyWindow', None, p)
        fn(a, 'SDL_PollEvent', i, p)
        fn(a, 'SDL_Quit', None)
        if fn(a, 'SDL_Init', i, u)(0x20) != 0:
            raise RuntimeError(a.SDL_GetError())
        self.win = self.ctx = None
        try:
            # SDL attributes 17 and 18 request desktop OpenGL 2.1, for a compatibility quad.
            a.SDL_GL_SetAttribute(17, 2)
            a.SDL_GL_SetAttribute(18, 1)
            a.SDL_GL_SetAttribute(5, 1)
            flags = 0x02 | 0x20 | 0x2000 | (8 if hidden else 4)
            self.win = fn(a, 'SDL_CreateWindow', p, s, i, i, i, i, u)(
                b'Doom Sports  /  starting the 64-bit display...', 0x2fff0000,
                0x2fff0000, W, H, flags)
            if not self.win:
                raise RuntimeError(a.SDL_GetError())
            self.ctx = fn(a, 'SDL_GL_CreateContext', p, p)(self.win)
            if not self.ctx:
                raise RuntimeError(a.SDL_GetError())
            a.SDL_GL_SetSwapInterval(0 if hidden else 1)
            self.setup()
        except BaseException:
            self.close()
            raise

    def setup(self):
        g = self.gl = C.CDLL(find_library('GL') or 'libGL.so.1')
        fn(g, 'glGetString', s, u)
        fn(g, 'glGetError', u)
        fn(g, 'glGenTextures', None, i, p)
        fn(g, 'glBindTexture', None, u, u)
        fn(g, 'glTexParameteri', None, u, u, i)
        fn(g, 'glGetTexLevelParameteriv', None, u, i, u, p)
        fn(g, 'glTexImage2D', None, u, i, i, i, i, i, u, u, p)
        fn(g, 'glTexSubImage2D', None, u, i, i, i, i, i, u, u, p)
        fn(g, 'glGetTexImage', None, u, i, u, u, p)
        fn(g, 'glEnable', None, u)
        fn(g, 'glClear', None, u)
        fn(g, 'glViewport', None, i, i, i, i)
        fn(g, 'glBegin', None, u)
        fn(g, 'glTexCoord2f', None, f, f)
        fn(g, 'glVertex2f', None, f, f)
        fn(g, 'glEnd', None)
        print('OpenGL renderer', g.glGetString(0x1f01).decode(errors='replace'), flush=True)
        obj = u()
        g.glGenTextures(1, C.byref(obj))
        g.glBindTexture(TEXTURE, obj)
        for param in (0x2800, 0x2801):  # magnification, minification
            g.glTexParameteri(TEXTURE, param, 0x2600)  # GL_NEAREST
        g.glTexImage2D(TEXTURE, 0, RGBA16, W, H, 0, RGBA, SHORT, None)
        bits = []
        for field in range(0x805c, 0x8060):
            value = i()
            g.glGetTexLevelParameteriv(TEXTURE, 0, field, C.byref(value))
            bits.append(value.value)
        self.check()
        if bits != [16, 16, 16, 16]:
            raise RuntimeError('Unexpected texture bit widths ' + str(bits))
        print('RGBA texture channel widths', bits, flush=True)
        g.glEnable(TEXTURE)

    def check(self):
        err = self.gl.glGetError()
        if err:
            raise RuntimeError('OpenGL error ' + hex(err))

    def upload(self, data):
        if len(data) != BYTES:
            raise RuntimeError('Unexpected frame length ' + str(len(data)))
        self.gl.glTexSubImage2D(TEXTURE, 0, 0, 0, W, H, RGBA, SHORT, data)
        self.check()

    def draw(self):
        # Preserve 4:3. Vertical texture coordinate 0 is the top guest row.
        x, y = i(), i()
        self.sdl.SDL_GL_GetDrawableSize(self.win, C.byref(x), C.byref(y))
        size = min(x.value // 4, y.value // 3)
        g = self.gl
        g.glClear(0x4000)
        g.glViewport((x.value-4*size)//2, (y.value-3*size)//2, 4*size, 3*size)
        g.glBegin(7)
        for a, b in [(0, 0), (1, 0), (1, 1), (0, 1)]:
            g.glTexCoord2f(a, b)
            g.glVertex2f(2*a-1, 1-2*b)
        g.glEnd()
        self.check()
        self.sdl.SDL_GL_SwapWindow(self.win)

    def verify(self, data):
        dst = C.create_string_buffer(BYTES)
        self.gl.glGetTexImage(TEXTURE, 0, RGBA, SHORT, dst)
        self.check()
        raw = dst.raw
        if raw != data:
            pos = next(n for n, pair in enumerate(zip(data,raw)) if pair[0] != pair[1])
            raise RuntimeError(f'RGBA16 readback mismatch at byte {pos}')
        unequal = sum(a != b for a, b in zip(raw[::2], raw[1::2]))
        print('GL texture round trip matched', len(raw), 'bytes, SHA-256', hashlib.sha256(raw).hexdigest())
        print('Channels outside the 8-bit expansion grid', unequal, 'of', BYTES//2)
        return unequal

    def close(self):
        if self.ctx:
            self.sdl.SDL_GL_DeleteContext(self.ctx)
        if self.win:
            self.sdl.SDL_DestroyWindow(self.win)
        self.sdl.SDL_Quit()


# SDL physical scancodes (USB keyboard usage IDs) to QMP QKeyCode names.
CODES = {4+n: chr(97+n) for n in range(26)}
CODES.update({30+n: k for n,k in enumerate('1234567890')})
CODES.update({58+n: 'f'+str(n+1) for n in range(12)})
CODES.update({
    40:'ret',41:'esc',42:'backspace',43:'tab',44:'spc',45:'minus',46:'equal',
    47:'bracket_left',48:'bracket_right',49:'backslash',51:'semicolon',52:'apostrophe',
    53:'grave_accent',54:'comma',55:'dot',56:'slash',57:'caps_lock',73:'insert',
    74:'home',75:'pgup',76:'delete',77:'end',78:'pgdn',79:'right',80:'left',
    81:'down',82:'up',88:'kp_enter',224:'ctrl',225:'shift',226:'alt',
    229:'shift_r',230:'alt_r'
})


class Controls:
    def __init__(self, display, machine):
        self.d, self.a, self.pc = display, display.sdl, machine
        self.buf = C.create_string_buffer(64)
        self.held = set()
        self.grab = False
        self.title = None

    def titlebar(self, ready):
        text = (b'Doom Sports  /  RGBA16  /  ' +
                (b'Right Ctrl releases the mouse' if self.grab else b'Click to capture mouse'))
        if not ready:
            text = b'Doom Sports  /  loading disk...'
        if text != self.title:
            self.a.SDL_SetWindowTitle(self.d.win, text)
            self.title = text

    def switch(self, kind, name, down):
        k = (kind, name)
        if (k in self.held) == down:
            return
        if kind == 'key':
            args = dict(key=dict(type="qcode",data=name), down=down)
        else:
            args = dict(button=name,down=down)
        self.pc.cmd('input-send-event',events=[dict(type=kind,data=args)])
        if down:
            self.held.add(k)
        else:
            self.held.remove(k)

    def release(self):
        for kind, name in tuple(self.held):
            self.switch(kind,name,False)
        self.a.SDL_SetRelativeMouseMode(0)
        self.grab = False

    def poll(self):
        while self.a.SDL_PollEvent(self.buf):
            ev = self.buf.raw
            kind = struct.unpack_from('<I',ev)[0]
            if kind == 0x100 or (kind == 0x200 and ev[12] == 14):
                return False
            if kind == 0x200 and ev[12] == 13:  # focus lost
                self.release()
            elif kind in (0x300,0x301):
                scan = struct.unpack_from('<i',ev,16)[0]
                if scan == 228 and kind == 0x300:  # Right Ctrl
                    self.release()
                elif scan in CODES and not ev[13]:
                    self.switch('key',CODES[scan],kind==0x300)
            elif kind in (0x401,0x402):
                if kind == 0x401 and not self.grab:
                    if self.a.SDL_SetRelativeMouseMode(1) != 0:
                        print("Relative capture unavailable. Pointer motion is limited to the window.", file=sys.stderr)
                    self.grab = True
                elif self.grab and ev[16] in (1,2,3):
                    self.switch('btn',('left','middle','right')[ev[16]-1],kind==0x401)
            elif kind == 0x400 and self.grab:
                dx,dy = struct.unpack_from('<ii',ev,28)
                if dx or dy:
                    self.pc.mouse(dx,dy)
        return True


def view(display, args):
    from checks.vm import PC
    with PC(image=args.image,native=True,audio=('backend:'+args.audio) if args.audio else False) as pc:
        controls = Controls(display,pc)
        last = None
        deadline = time.monotonic()+90
        while controls.poll():
            if pc.proc.poll() is not None:
                raise RuntimeError('Guest exited. '+pc.log()[-256:])
            packet = pc.rgba(last) if last is not None else pc.rgba()
            if packet is not None:
                last, data = packet
                display.upload(data)
                display.draw()
                if args.smoke:
                    print('Real guest frame sequence',last)
                    display.verify(data)
                    return
            elif last is None:
                if time.monotonic()>deadline:
                    raise RuntimeError('No complete guest frame. '+pc.log()[-256:])
                display.gl.glClear(0x4000)
                display.sdl.SDL_GL_SwapWindow(display.win)
                time.sleep(.01)
            else:
                display.draw()
                time.sleep(.003)
            controls.titlebar(last is not None)
        if args.smoke:
            raise RuntimeError('Closed before first guest frame')


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--image',default='out/os.img',help='path to native-display disk')
    ap.add_argument('--audio',metavar='BACKEND',help='QEMU audio backend name, e.g. pa or alsa')
    tests = ap.add_mutually_exclusive_group()
    tests.add_argument('--test',action='store_true',help='offscreen GL-only ramp round trip')
    tests.add_argument('--smoke',action='store_true',help='boot and check one guest texture')
    args = ap.parse_args()
    hidden = args.smoke or args.test
    if hidden and sys.platform.startswith('linux'):
        os.environ.setdefault('SDL_VIDEODRIVER','offscreen')
        os.environ.setdefault('LIBGL_ALWAYS_SOFTWARE','1')
    d = Display(hidden)
    try:
        if args.test:
            # Exercise all 65,536 channel values with staggered R/G/B/A.
            raw = struct.pack('<65536H',*range(65536))*(BYTES//131072)
            d.upload(raw)
            d.draw()
            if d.verify(raw) == 0:
                raise RuntimeError('test pattern lost all low-bit variation')
        else:
            view(d,args)
    finally:
        d.close()


if __name__ == '__main__':
    try:
        main()
    except KeyboardInterrupt:
        pass
