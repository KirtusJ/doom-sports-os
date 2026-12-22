"""Boot a separate audio-only test guest using the project PC code and linked WAD."""
import array, math, os, tempfile, wave, subprocess, time
from pathlib import Path
os.chdir(Path(__file__).resolve().parents[1])
if not __debug__:
    raise SystemExit('Assertions required')
with tempfile.TemporaryDirectory() as temp:
    t=Path(temp)
    def build(*args):
        subprocess.run(args,check=True)
    (t/'wad.asm').write_text('bits 64\nsection .rodata\nglobal doom_wad_start,doom_wad_end\ndoom_wad_start: incbin "data/game.wad"\ndoom_wad_end:\n')
    build('nasm','-Werror','-f','elf64',t/'wad.asm','-o',t/'wad.o')
    build('gcc','-O2','-ffreestanding','-mno-red-zone','-fno-pie','-fno-stack-protector','-Werror','-Wall','-Wextra','-c','audio/probe.c','-o',t/'probe.o')
    build('sh','pc/make.sh',t,t/'probe.o',t/'wad.o')
    proc=subprocess.Popen([os.environ.get('QEMU','qemu-system-x86_64'),'-m','256','-machine','pc','-vga','std','-display','none','-drive',f'file={t}/os.img,if=ide,format=raw','-debugcon',f'file:{t}/log','-monitor','stdio','-no-reboot','-serial','none','-snapshot','-device','AC97,audiodev=snd','-audiodev',f'wav,id=snd,path={t}/test.wav'],stdin=subprocess.PIPE,stdout=subprocess.DEVNULL)
    start=time.monotonic()
    try:
        while True:
            trace=(t/'log').read_text() if (t/'log').exists() else ''
            if 'probe done' in trace:break
            if proc.poll() is not None or time.monotonic()-start>45:
                raise RuntimeError('Audio probe startup or playback timeout: '+trace)
            time.sleep(.05)
    finally:
        if proc.poll() is None:
            proc.stdin.write(b'quit\n');proc.stdin.flush()
            try:proc.wait(timeout=3)
            except subprocess.TimeoutExpired:proc.kill();proc.wait()
    print(trace,end='')
    assert 'AC97 DMX voices active' in trace
    with wave.open(str(t/'test.wav'),'rb') as f:
        assert f.getsampwidth()==2 and f.getnchannels()==2
        x=array.array('h',f.readframes(f.getnframes()))[::2]
        rate=f.getframerate()
    def rms(a,b):
        data=x[round(a*rate):round(b*rate)]
        assert len(data)>rate*.04
        return round(math.sqrt(sum(n*n for n in data)/len(data)))
    regions=[(.2,.7),(1.5,1.7),(2.35,2.55),(3.65,4.7),(5.2,5.4),(5.9,6.4)]
    sig=[rms(a,b) for a,b in regions]
    print('RMS at boot chord / pistol / strike / level / suspended / resumed:',sig)
    assert sig[4]<=2
    assert all(sig[k]>25 for k in [0,1,2,3,5])
    print('PASS: AC97 PCM, effects and level score, foreground pause/resume on the probe image')
