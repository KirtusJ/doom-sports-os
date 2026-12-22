"""Small QMP harness for a headless Doom Sports PC. No implied boot wait."""
from pathlib import Path
import json
import os
import subprocess
import tempfile
import mmap,struct


class PC:
    def __init__(self, image='out/os.img', audio=False, native=False):
        self._temp = tempfile.TemporaryDirectory(prefix='doom-sports-')
        self._dir = Path(self._temp.name)
        self.trace = self._dir / 'debug.e9'
        self.trace.touch()
        self._last_log = None
        backend = 'none,id=snd'
        self.plane=None
        display=['-vga','std']
        if native:
            file=self._dir/'display.rgba'
            with file.open('w+b') as d:
                d.truncate(8<<20)
                d.write(struct.pack('<8sQ',b'DSOPS64',8<<20))
                d.flush()
                self.plane=mmap.mmap(d.fileno(),0,access=mmap.ACCESS_READ)
            display=['-vga','none','-object',
                     'memory-backend-file,id=ram64,size=8M,share=on,mem-path='+str(file).replace(',',',,'),
                     '-device','ivshmem-plain,memdev=ram64']
        if isinstance(audio,str) and audio.startswith('backend:'):
            backend=audio[8:]+',id=snd'
        elif audio:
            out = Path('out/sound.wav' if audio is True else audio).absolute()
            out.parent.mkdir(parents=True, exist_ok=True)
            backend = 'wav,id=snd,path=' + str(out).replace(',', ',,')
        drive = 'file=' + str(Path(image).absolute()).replace(',', ',,') + ',if=ide,format=raw'
        self.proc = subprocess.Popen([
            os.environ.get('QEMU', 'qemu-system-x86_64'), '-machine', 'pc',
            *display, '-m', '256', '-accel', 'tcg', '-smp', '1',
            '-drive', drive, '-snapshot', '-nic', 'none', '-serial', 'none',
            '-device', 'AC97,audiodev=snd', '-audiodev', backend,
            '-monitor', 'none', '-qmp', 'stdio', '-display', 'none',
            '-no-reboot', '-debugcon', 'file:' + str(self.trace),
        ], stdin=subprocess.PIPE, stdout=subprocess.PIPE)
        try:
            if 'QMP' not in self._reply():
                raise RuntimeError('missing QMP greeting')
            self.cmd('qmp_capabilities')
        except BaseException:
            self.proc.kill()
            self.proc.wait()
            self._temp.cleanup()
            raise

    def _reply(self):
        raw = self.proc.stdout.readline()
        if not raw:
            raise RuntimeError('QMP closed. Last guest output ' + repr(self.log()[-256:]))
        return json.loads(raw)

    def cmd(self, name, **args):
        self.proc.stdin.write((json.dumps(dict(execute=name, arguments=args)) + '\n').encode())
        self.proc.stdin.flush()
        while True:
            answer = self._reply()
            if 'error' in answer:
                raise RuntimeError(answer['error'])
            if 'return' in answer:
                return answer['return']

    def key(self, k, ms=80):
        k = {' ': 'spc', 'space': 'spc', '\t': 'tab', '\n': 'ret', 'enter': 'ret',
             'escape': 'esc', 'ctrl_l': 'ctrl'}.get(k, k)
        self.cmd('send-key', keys=[dict(type='qcode', data=k)], **{'hold-time': int(ms)})

    def shot(self, filename):
        path = Path(filename).absolute()
        path.parent.mkdir(exist_ok=True, parents=True)
        self.cmd('screendump', filename=str(path))

    def mouse(self, dx, dy):
        self.cmd('input-send-event', events=[
            dict(type='rel', data=dict(axis=axis, value=int(delta)))
            for axis, delta in [('x', dx), ('y', dy)]])

    def button(self, down):
        self.cmd('input-send-event', events=[
            dict(type='btn', data=dict(button='left', down=bool(down)))])

    def ram(self, address, count):
        path = self._dir / 'memory.bin'
        self.cmd('pmemsave', val=int(address), size=int(count), filename=str(path))
        data = path.read_bytes()
        if len(data) != count:
            raise RuntimeError('short physical memory read')
        return data

    def log(self):
        return self.trace.read_text(errors='replace') if self._last_log is None else self._last_log

    def rgba(self, last_seq=None):
        if self.plane is None: return None
        src=self.plane
        seq=struct.unpack_from('<Q',src,16)[0]
        if not seq or seq%2 or seq==last_seq:return None
        if struct.unpack_from('<4Q',src,24)!=(1024,768,8192,4096):
            raise RuntimeError('unexpected display geometry')
        pixels=src[4096:4096+6291456]
        if struct.unpack_from('<Q',src,16)[0]!=seq:return None
        return seq,pixels

    def close(self):
        if self._last_log is not None:
            return
        if self.proc.poll() is None:
            try:
                self.cmd('quit')
            except (BrokenPipeError, RuntimeError):
                self.proc.terminate()
            try:
                self.proc.wait(timeout=5)
            except subprocess.TimeoutExpired:
                self.proc.kill()
                self.proc.wait()
        self.proc.stdin.close()
        self.proc.stdout.close()
        self._last_log = self.log()
        if self.plane is not None:self.plane.close()
        self._temp.cleanup()

    def __enter__(self):
        return self

    def __exit__(self, *args):
        self.close()
