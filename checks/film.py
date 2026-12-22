"""Record Phobos Club with native shared RGBA16 output and emulated AC97 sound.
Run at project root with ffmpeg on PATH and 4 GB spare temporary space.
Wall clock pacing is approximate and the game needn't match the original run.
"""
from live import ready,wait,PC,Path,time,current
import subprocess,wave,tempfile,shutil
fps=24
length=25
actions=[
    (2.25,'l+'),(2.46,'l-'),(3.16,'l+'),(3.92,'l-'),
    (4.54,'f8'),(4.99,'ctrl',400),(5.60,'w',1100),
    (6.89,'space'),(7.43,'w',840),(8.40,'ctrl',610),(9.18,'right',258),
    (9.78,'f8'),(10.60,'f3'),(11.55,'ctrl'),(13.65,'ctrl'),
    (15.38,'right'),(15.72,'space'),(16.53,'space'),
    (18.52,'f4'),(19.8,'f7'),(20.65,'f5'),(22.50,'f1')]
glides=[(1.40,2.15,(775,546),(225,380)),(2.52,3.12,(225,380),(431,106)),
        (3.25,3.84,(431,106),(531,178)),(3.98,4.46,(531,178),(915,497))]
def movie(tmp):
    pcm='out/film.wav'
    dx=775;dy=546
    # The temporary stream contains the native scanout, no decorations or edits.
    with PC(native=True,audio=pcm) as p,tmp.open('wb') as video:
        ready(p)
        seq,pixels=wait(p.rgba)
        print('start',current(p),flush=True)
        epoch=time.monotonic()
        events=list(actions)
        changes=0;worst=0
        for i in range(length*fps):
            t=i/fps
            time.sleep(max(0,epoch+t-time.monotonic()))
            worst=max(worst,time.monotonic()-epoch-t)
            for a,b,start,end in glides:
                if a<=t<=b+.0416666:
                    f=min(1,(t-a)/(b-a));f=f*f*(3-2*f)
                    x,y=(round(s+f*(e-s)) for s,e in zip(start,end))
                    p.mouse(x-dx,y-dy);dx,dy=x,y
            while events and t>=events[0][0]:
                ev=events.pop(0)
                if ev[1] in ('l+','l-'):p.button(ev[1]=='l+')
                else:p.key(*ev[1:])
            upto=min(.009,epoch+t+.02-time.monotonic())
            until=time.monotonic()+upto
            while True:
                buf=p.rgba(seq)
                if buf:
                    seq,pixels=buf;changes+=1
                    break
                if time.monotonic()>=until:break
                time.sleep(.001)
            video.write(pixels)
        print('end',current(p),'updates',changes,'late max',round(worst,3))
        Path('out/film.log').write_text(p.log())
    with wave.open(pcm,'rb') as f:offset=max(0,f.getnframes()/f.getframerate()-length+1/fps)
    print('estimated audio head',offset)
    subprocess.run(['ffmpeg','-loglevel','error','-y','-f','rawvideo','-pixel_format','rgba64le',
        '-video_size','1024x768','-framerate',str(fps),'-i',str(tmp),'-ss',str(offset),'-i',pcm,
        '-c:v','libx264','-threads','4','-vf','scale=out_color_matrix=bt709:out_range=tv,format=yuv420p',
        '-colorspace','bt709','-color_primaries','bt709','-color_trc','bt709',
        '-crf','15','-preset','fast','-c:a','aac','-af','volume=2.0,apad','-b:a','192k','-t',str(length),
        '-movflags','+faststart','out/Doom-Sports.mp4'],check=True)
if __name__=='__main__':
    if shutil.disk_usage('out').free<4e9:raise SystemExit('Need 4 GB free in out/')
    with tempfile.TemporaryDirectory(dir='out') as d:movie(Path(d)/'native.raw')
