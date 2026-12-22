"""DOSP-01 release gates. From the project root on Linux x86-64 with QEMU."""
from vm import PC
from pathlib import Path
import array,hashlib,json,re,struct,sys,time,wave,zlib
if not __debug__:raise SystemExit('do not use -O')
E=Path('out/captures')
E.mkdir(exist_ok=True)
M=json.loads(Path('out/map.json').read_text())
def ready(p):
    wait(lambda:'DESKTOP READY' in p.log(),35)
    assert 'RGBA16 sub-byte 16640 16641' in p.log()
    assert 'engine 1' in p.log() and 'AC97 48000 Hz stereo' in p.log()
def wait(f,timeout=6):
    until=time.monotonic()+timeout
    while time.monotonic()<until:
        r=f()
        if r:return r
        time.sleep(.03)
    raise RuntimeError('timeout waiting for '+repr(f))
def current(p):
    lines=re.findall(r'\nDSM (.+?)\n',p.log())
    return {k:int(v) for k,v in re.findall(r'(\w+)=(-?\d+)',lines[-1])}
def panel(p):
    return p.ram(M['panel'],28)
def png(raw):
    # Serialize native RGBA u16s as PNG 16-bit/color type 6, no scaling.
    def chunk(name,blob):
        return struct.pack('>I',len(blob))+name+blob+struct.pack('>I',zlib.crc32(name+blob))
    a=array.array('H',raw);a.byteswap();b=a.tobytes()
    scan=b''.join(b'\0'+b[i:i+8192] for i in range(0,len(b),8192))
    payload=zlib.compress(scan,4)
    return (b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',1024,768,16,6,0,0,0))
            +chunk(b'IDAT',payload)+chunk(b'IEND',b''))
def rgba_check(p):
    assert 'DS64 PCI' in p.log()
    assert p.ram(0x5300,4)==bytes(4)
    assert not any(dev['class_info']['class']>>8==3 for bus in p.cmd('query-pci') for dev in bus['devices'])
    time.sleep(.12)
    for _ in range(15):
        p.cmd('stop')
        frame=p.rgba()
        if frame and int.from_bytes(p.ram(M['display_serial'],8),'little')%2==0:break
        p.cmd('cont');time.sleep(.04)
    assert frame
    seq,raw=frame
    assert raw==p.ram(M['surface'],1024*768*8)
    p.cmd('cont')
    a=array.array('H',raw);levels=[len(set(a[i::4])) for i in range(4)]
    assert min(levels[:3])>256 and set(a[3::4])=={65535}
    im=png(raw)
    dec=zlib.decompress(im[41:-16])
    r=array.array('H',b''.join(dec[i+1:i+8193] for i in range(0,len(dec),8193)))
    r.byteswap();assert r.tobytes()==raw
    (E/'desktop.png').write_bytes(im)
    print('PASS no VGA adapter, DS64 PCI matches guest, PNG decoded exactly. RGBA levels',levels,
          'RGBA64LE SHA-256',hashlib.sha256(raw).hexdigest())
    return seq
def legacy():
    with PC() as p:
        ready(p)
        for i in range(10):
            time.sleep(.2);p.cmd('stop')
            if int.from_bytes(p.ram(M['display_serial'],8),'little')%2==0:break
            p.cmd('cont')
        data=p.ram(M['surface'],6291456)
        p.shot('out/legacy.ppm')
        ppm=Path('out/legacy.ppm').read_bytes().split(b'\n',3)[3]
        assert all(ppm[i::3]==data[1+i*2::8] for i in range(3))
        print('PASS VGA fallback compared 786432 pixels with high bytes of RGB')
def foreground(p,key,id):
    p.key(key)
    wait(lambda:current(p)['focus']==id)
    time.sleep(.18)
    b=panel(p)
    assert b[12]==id and b[21+id]==1 and sum(b[21:27])==1
def live(perfect=True):
    assert hashlib.sha256(Path('out/os.img').read_bytes()).hexdigest()==M['disk_sha256']
    print('Image',M['disk_sha256'])
    with PC(native=True,audio='out/live.wav') as p:
        try:
            ready(p);seq=rgba_check(p)
            start=current(p)
            foreground(p,'f2',2)
            assert panel(p)[27]==1
            p.key('ctrl',360);time.sleep(.55)
            p.key('w',350)
            wait(lambda:current(p)['ammo']<50 and current(p)['x']!=start['x'])
            after=current(p)
            assert after['level']==1 and after['tic']>start['tic']
            print('PASS game ticks and input',start,'->',after)
            p.key('f8');time.sleep(.32);assert panel(p)[2]==3
            p.key('f8');time.sleep(.32);assert panel(p)[2]==2
            # Leave a real key pressed across focus loss.
            def ctrl(down):
                p.cmd('input-send-event',events=[{'type':'key','data':{'down':down,'key':{'type':'qcode','data':'ctrl'}}}])
            ctrl(True);time.sleep(.15);foreground(p,'f3',3);ctrl(False)
            paused=current(p)
            assert panel(p)[27]==0
            for i in range(12 if perfect else 1):
                p.key('ctrl')
                expected=10*sum(min(3,i-j+1) for j in range(min(10,i+1)))
                wait(lambda:current(p)['score']==expected,5)
                assert current(p)['tic']==paused['tic']
                time.sleep(.99)
            print('PASS Barrel Bowl score',current(p)['score'],'Doom remained at tic',paused['tic'])
            seq,raw=wait(lambda:p.rgba(seq))
            (E/'bowl.png').write_bytes(png(raw))
            foreground(p,'f2',2)
            wait(lambda:current(p)['tic']>=paused['tic']+18)
            ammo=current(p)['ammo']
            wait(lambda:current(p)['tic']>=paused['tic']+70)
            assert current(p)['ammo']==ammo, 'fire key leaked'
            print('PASS resumed at tic',current(p)['tic'],'ammo stable',ammo)
            p.key('f6');time.sleep(.3);b=panel(p);assert b[13]==1 and b[27]==0
            p.key('f6');time.sleep(.3);b=panel(p);assert b[13]==0 and b[27]==1
            foreground(p,'f4',4)
            foreground(p,'f5',5)
            foreground(p,'f11',4)
            foreground(p,'f12',2)
            p.key('f7');time.sleep(.35);assert panel(p)[14]==1
            assert p.proc.poll() is None
            print('PASS mute, channel, minimize, close, palette')
        finally:
            (E/'guest.log').write_text(p.log())
    with wave.open('out/live.wav','rb') as f:
        assert f.getsampwidth()==2 and f.getnchannels()==2
        a=array.array('h',f.readframes(f.getnframes()))
        assert max(a)>1000 and min(a)<-1000
        print('PASS AC97 capture',f.getframerate(),'Hz stereo, signed peak range',min(a),max(a))
if __name__=='__main__':
    live('--quick' not in sys.argv);legacy()
