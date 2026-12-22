"""Optional glyph ROM rebuild using FreeType via Pillow, Latin printable subset."""
from PIL import ImageFont
from pathlib import Path
import struct
font=Path('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf')
table=bytearray(37*96*8)
data=bytearray()
for sz in range(9,37):
    f=ImageFont.truetype(str(font),sz)
    for n in range(32,127):
        g,pos=f.getmask2(chr(n),mode='L',anchor='lt')
        l,t,r,b=f.getbbox(chr(n),anchor='ls')
        w,h=g.size
        struct.pack_into('<IBBBB',table,(96*sz+n-32)*8,len(table)+len(data),round(f.getlength(chr(n))),w,h,(int(sz*.78)+t)&255)
        data.extend(bytes(g))
Path('data/font.bin').write_bytes(table+data)
