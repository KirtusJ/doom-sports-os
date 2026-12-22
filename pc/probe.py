"""Build separate device and capacity probes in a temporary directory."""
from pathlib import Path
import os,shutil,subprocess,tempfile,time

os.chdir(Path(__file__).resolve().parents[1])
emulator=shutil.which(os.environ.get("QEMU","qemu-system-x86_64"))
if not __debug__ or not emulator: raise SystemExit('enable Python assertions and put QEMU on PATH')
def run(*args): subprocess.run(args,check=True)
def cc(source,obj):
    run(os.environ.get("CC","gcc"),"-Ipc","-O2","-m64","-mno-red-zone","-ffreestanding","-fno-pie","-fno-stack-protector","-c",source,"-o",obj)
with tempfile.TemporaryDirectory() as folder:
    t=Path(folder)
    cmd=[emulator,"-M","pc","-accel","tcg","-m","256","-display","none","-monitor","stdio","-drive",
         "file="+str(t/"os.img")+",if=ide,format=raw","-vga","std","-serial","none","-debugcon","file:"+str(t/"e9"),
         "-no-reboot","-snapshot","-nic","none","-device","AC97,audiodev=spk","-audiodev","none,id=spk"]
    cc("pc/probe.c",t/"probe.o")
    run("pc/make.sh",t,t/"probe.o")
    p=subprocess.Popen(cmd,stdin=subprocess.PIPE,stdout=subprocess.DEVNULL)
    try:
        start=time.monotonic()
        while not (t/"e9").exists() or b"\nT" not in (t/"e9").read_bytes():
            if p.poll() is not None or time.monotonic()-start>10: raise RuntimeError("probe timeout")
            time.sleep(.05)
        for message in ["sendkey up","sendkey a","mouse_move 34 -26","mouse_button 1","mouse_button 0",
                        "screendump "+str(t/"test.ppm"),"quit"]:
            p.stdin.write((message+"\n").encode())
            p.stdin.flush()
            time.sleep(.15)
        assert p.wait(timeout=5)==0
    finally:
        if p.poll() is None:p.kill();p.wait()
    observed=(t/"e9").read_text()
    print(observed)
    for s in ["VDKM","K000000C8 00000001","K000000C8 00000000","K0000001E 00000001","K0000001E 00000000",
              "M00000022 FFFFFFE6 00000000","M00000000 00000000 00000001","M00000000 00000000 00000000"]:
        assert s in observed,s
    image=(t/"test.ppm").read_bytes()
    assert image.startswith(b"P6\n1024 768\n255\n")
    pixels=bytes(v for y in range(256) for x in range(1024) for v in (x&255,y,(x^y)&255))
    assert image.split(b"\n",3)[3]==pixels*3
    print("1024 x 768 gradient, key transitions, motion and button transitions matched")
    # 63 MiB of 64 KiB labelled chunks, plus 170 MiB of BSS.
    (t/"blob.asm").write_text("""bits 64
section .rodata
global large
large:
%assign i 0
%rep 1008
    times 8192 dq i
%assign i i+1
%endrep
section .bss
global blank
blank: resb 170*1024*1024
""")
    (t/"big.c").write_text(r"""
#include "pc.h"
extern unsigned long large[];
extern unsigned char blank[];
void input_key(int s,int d){}
void input_mouse(int x,int y,int b){}
void kmain(void){
    pc_init();
    unsigned errors=0;
    for(unsigned i=0;i<8192*1008;i++)if(large[i]!=i/8192)errors++;
    for(unsigned i=0;i<170*1024*1024;i++)if(blank[i])errors++;
    pc_putc(errors?'X':'P');pc_putc('\n');
    __asm__ volatile("outb %%al,$0xf4"::"a"(0x1e));
}
""")
    run("nasm","-Werror","-f","elf64",t/"blob.asm","-o",t/"blob.o")
    cc(t/"big.c",t/"big.o")
    run("pc/make.sh",t,t/"big.o",t/"blob.o")
    status=subprocess.run(cmd+["-device","isa-debug-exit,iobase=0xf4,iosize=4"],stdin=subprocess.DEVNULL,
                          stdout=subprocess.DEVNULL,timeout=90)
    assert status.returncode==61 and (t/"e9").read_text().endswith("P\n")
    print("63 MiB initialized data and 170 MiB zero-fill checked in guest")
