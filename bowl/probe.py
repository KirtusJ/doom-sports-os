"""Boot a device-only QEMU probe. Exercise the real hardware input and timer
path with the bowling application but no desktop, compositor or sound."""
from pathlib import Path
import os
import shutil
import subprocess
import tempfile
from time import monotonic, sleep

if not __debug__:
    raise SystemExit("Assertions required")
os.chdir(Path(__file__).resolve().parents[1])
qemu = shutil.which(os.getenv("QEMU", "qemu-system-x86_64"))
if not qemu:
    raise SystemExit("QEMU missing")
test = r"""
#include "pc.h"
#include "bowl.c"
void rect(int x,int y,int w,int h,unsigned c) {}
void line(int x,int y,int x1,int y1,unsigned c) {}
void circle(int x,int y,int r,unsigned c) {}
void roundrect(int x,int y,int w,int h,int r,unsigned c) {}
void text(int x,int y,const char *s,int size,unsigned c) {}
int width(const char*s,int n){return 0;}
void chime(int t) {}
void input_key(int key,int held){bowl_key(key,held);}
void input_mouse(int x,int y,int b){}
void kmain(void){
    pc_init();
    int waiting=0;
    for(;;){
        pc_idle();pc_poll();bowl_tick(pc_ms());
        if(!waiting&&(phase==AIM||phase==COMPLETE)){
            int v=bowl_score();
            pc_putc('#');pc_putc('0'+v/100);pc_putc('0'+v/10%10);
            pc_putc('0'+v%10);pc_putc(10);
            waiting=1;
        }
        if(phase==IMPACT) waiting=0;
    }
}
"""
with tempfile.TemporaryDirectory(dir="bowl") as tmp:
    d = Path(tmp)
    src = d/"probe.c"
    src.write_text(test)
    subprocess.run([os.getenv("CC", "gcc"),"-O2","-m64","-ffreestanding","-mno-red-zone",
                    "-fno-pie","-fno-stack-protector","-Ipc","-Ibowl","-Iout","-c",src,
                    "-o",d/"probe.o"],check=True)
    subprocess.run([os.getenv("CC","gcc"),"-O2","-m64","-ffreestanding","-mno-red-zone",
                    "-fno-pie","-fno-stack-protector","-Iout","-c","desk/kernel.c","-o",d/"kernel.o"],check=True)
    subprocess.run(["pc/make.sh",d,d/"probe.o",d/"kernel.o","out/objects.o"],check=True)
    trace = d/"e9"
    trace.write_bytes(b"")
    with subprocess.Popen([qemu,"-accel","tcg","-machine","pc","-m","256","-display","none",
                           "-monitor","stdio","-drive",f"file={d}/os.img,if=ide,format=raw",
                           "-vga","std","-serial","none","-debugcon",f"file:{trace}",
                           "-snapshot","-no-reboot","-nic","none"],
                          stdin=subprocess.PIPE,stdout=subprocess.DEVNULL) as pc:
        try:
            # Each new roll earns one score per due bonus, up to 30.
            targets = (0, 10, 30, 60, 90, 120, 150, 180, 210, 240, 270, 290, 300)
            for i, expected in enumerate(targets):
                due = monotonic()+30
                while trace.read_bytes().count(b"\n") < i+2:
                    if pc.poll() is not None or monotonic()>due:
                        raise RuntimeError(trace.read_bytes())
                    sleep(.02)
                assert f"#{expected:03d}".encode() in trace.read_bytes(), trace.read_bytes()
                if i<12:
                    pc.stdin.write(b"sendkey ctrl 40\n")
                    pc.stdin.flush()
            print("Hardware probe:",trace.read_text().splitlines())
        finally:
            if pc.poll() is None:
                pc.terminate()
                pc.wait(timeout=5)
