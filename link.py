"""Offline exact binary linker. No evaluator or code generation in the guest."""
from pathlib import Path
import hashlib,json,sys,struct,subprocess,os
P=Path('policies')
def rows(src):
    b=src.read_bytes()
    assert b[:5]==b'FT01\x07'
    d=bytearray(2048);q=x=0
    for k in range(5,len(b),3):
        last,n,e=b[k:k+3]
        assert x<=last and n<8 and e<2 and q<8
        for i in range(x,last+1):d[8*i+q]=8*n+64*e
        x=last+1
        if x==256:x=0;q+=1
    assert q==8 and x==0
    return d
def paths():
    return sorted(P.glob('*.ft01'))
def prepare():
    asm=['bits 64','section .text']
    defs=[];tab=[]
    def label(sym,file):
        asm.extend(['align 16','global '+sym,sym+': incbin "'+str(file)+'"'])
    label('native_p64','receivers/p64f.bin')
    for path in paths():
        name=path.stem; ef=path.with_suffix('.ef01')
        defs.append(name.upper())
        if ef.exists():
            label('native_'+name,ef)
            tab.append('dq native_'+name+',0')
        else:
            p=Path('out/'+name+'.rows');p.write_bytes(rows(path))
            label('row_'+name,p)
            tab.append('dq native_p64,row_'+name)
    asm+=['section .rodata','align 16','global functions','functions:',*tab]
    asm+=['global doom_wad_bytes','doom_wad_bytes: dd '+str(Path('data/game.wad').stat().st_size)]
    for sym,file in [('font_data','data/font.bin'),('doom_wad_start','data/game.wad')]:
        label(sym,file)
        if sym.endswith('_start'): asm+=['global '+sym[:-5]+'end',sym[:-5]+'end:']
    Path('out/objects.asm').write_text('\n'.join(asm)+'\n')
    Path('out/ops.h').write_text('enum Op {'+','.join(defs)+',NOPS};\n')
def audit():
    disk=Path('out/os.img').read_bytes()
    symbols={a[2]:int(a[0],16) for l in subprocess.check_output(['nm','out/kernel.elf'],text=True).splitlines() if len(a:=l.split())==3}
    offsets={}
    def extract(sym,n,ref=None):
        addr=symbols[sym];off=addr-0x200000+8192
        b=disk[off:off+n]
        if ref is not None:assert b==Path(ref).read_bytes(),sym
        file='out/'+sym+'.bytes'; Path(file).write_bytes(b)
        offsets[sym]=[addr,off,n,hashlib.sha256(b).hexdigest()]
        return file
    loop=extract('native_p64',66,'receivers/p64f.bin')
    table=Path(extract('functions',16*len(paths()))).read_bytes()
    for i,p in enumerate(paths()):
        a,b=struct.unpack_from('<QQ',table,i*16)
        name=p.stem; ef=p.with_suffix('.ef01')
        print(name,end=' ',flush=True)
        if ef.exists():
            assert (a,b)==(symbols['native_'+name],0)
            subprocess.run(['receivers/efcheck',p,extract('native_'+name,ef.stat().st_size,ef)],check=True)
        else:
            assert (a,b)==(symbols['native_p64'],symbols['row_'+name])
            subprocess.run(['receivers/check',p,loop,extract('row_'+name,2048)],check=True)
    for sym in ('doom_wad',):
        addr=symbols[sym+'_start']; size=symbols[sym+'_end']-addr
        offsets[sym]=[addr,addr-0x200000+8192,size]
    extract('doom_wad_bytes',4)
    assert struct.unpack_from('<I',disk,offsets['doom_wad_bytes'][1])[0]==offsets['doom_wad'][2]
    offsets.update({k:symbols[k] for k in ('surface','panel','game_pixels','display_serial')})
    offsets['disk_sha256']=hashlib.sha256(disk).hexdigest()
    Path('out/map.json').write_text(json.dumps(offsets,indent=2)+'\n')
    print(len(paths()),'checked programs. Image SHA-256',hashlib.sha256(disk).hexdigest())
if not __debug__: raise SystemExit('Python without -O required')
if __name__=='__main__':prepare() if sys.argv[1]=='prepare' else audit()
