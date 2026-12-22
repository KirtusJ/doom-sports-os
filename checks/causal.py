"""Two paired QEMU boots. Only change three legal quota cells plus one
legal pinfall cell in a disposable copy. Never execute untrusted instructions.
This control intentionally runs an incorrect specification.
"""
from live import PC,ready,foreground,current,wait,M,hashlib,Path,time
from panel import ft01
import subprocess as sp
import tempfile
if not __debug__:raise SystemExit('do not use -O')
def measure(path):
    with PC(image=path,native=True) as pc:
        ready(pc)
        before=current(pc)['tic']
        foreground(pc,'f2',2)
        pc.key('ctrl',300)
        wait(lambda:current(pc)['ms']>1800)
        s=current(pc)
        assert s['focus']==2
        foreground(pc,'f3',3)
        pc.key('ctrl')
        t=current(pc)['ms']
        wait(lambda:current(pc)['ms']-t>=1700)
        return (s['tic']-before,s['ammo'],current(pc)['score'])
with tempfile.TemporaryDirectory() as d:
    base=Path('out/os.img');tmp=Path(d)
    disk=bytearray(base.read_bytes())
    assert hashlib.sha256(disk).hexdigest()==M['disk_sha256']
    def part(name):
        _,off,n,sha=M[name]
        a=disk[off:off+n];assert hashlib.sha256(a).hexdigest()==sha
        f=tmp/name;f.write_bytes(a)
        return f
    loop=part('native_p64')
    for name,edits in [('quota',[(2,1,0),(2,2,0),(2,3,0)]),('pinfall',[(5,5,8)])]:
        # State 5 plus another 5 should return 2 and one carry.
        # Deliberately return 1 and one carry, so a strike scores 9.
        row=part('row_'+name)
        data=bytearray(row.read_bytes());original=Path('policies/'+name+'.ft01')
        assert ft01(data)==original.read_bytes()
        off=M['row_'+name][1]
        for q,x,packed in edits:
            if name=='pinfall':packed|=64
            assert data[x*8+q]!=packed
            disk[off+x*8+q]=data[x*8+q]=packed
        row.write_bytes(data)
        alt=tmp/(name+'.ft01');alt.write_bytes(ft01(data))
        reject=sp.run(['receivers/check',original,loop,row],capture_output=True,text=True)
        assert reject.returncode!=0 and 'Mismatch' in reject.stderr
        print(name,'original rejects',reject.stderr.strip(),flush=True)
        sp.run(['receivers/check',alt,loop,row],check=True)
    assert sum(x!=y for x,y in zip(disk,base.read_bytes()))==4
    test=tmp/'control.img';test.write_bytes(disk)
    normal=measure(base);control=measure(test)
    print('Doom tic delta, ammo left, one centered strike')
    print('Released disk',normal,'four-byte alternate',control)
    assert normal[0]>5 and normal[1]<50 and normal[2]==10
    assert control==(0,50,9)
    print('PASS same C, loader, machine instructions, assets and input sequence')
