/* A dedicated shared-memory display. QEMU PCI ivshmem-plain revision 1.
   BAR2 is the entire device ABI. The host creates an 8 MiB mapping,
   primes its tag, and never writes again. No general guest RAM access. */
#include "gui.h"
static volatile uint64_t *port;
static uint32_t read_config(unsigned reg){
    uint32_t data;
    __asm__ volatile ("outl %0,%1"::"a"(0x80000000u|reg),"Nd"((uint16_t)0xcf8):"memory");
    __asm__ volatile ("inl %1,%0":"=a"(data):"Nd"((uint16_t)0xcfc):"memory");
    return data;
}
int native_display(void){return port!=0;}
void detect_display(void){
    for(unsigned r=0;r<65536;r+=256){
        if(read_config(r)!=0x11101af4||(read_config(r+8)&255)!=1)continue;
        unsigned bar=read_config(r+24);
        if((bar&7)!=4||read_config(r+28)!=0)continue;
        unsigned base=bar&~15u;
        if(base<0x10000000u || (base&0x7fffff))continue;
        /* Only the explicit launcher's device can receive pixels. */
        if(!(read_config(r+4)&2))continue;
        volatile uint64_t *p=(void*)(uintptr_t)base;
        if(p[0]!=0x00343653504f5344ull || p[1]!=8388608)continue;
        p[2]=0;p[3]=W;p[4]=H;p[5]=8*W;p[6]=4096;
        port=p;
        os_print("DS64 PCI 1024x768 RGBA16 LE\n");
        return;
    }
    if(!pc_vram()){
        os_print("No display. Use the DS64 adapter or -vga std\n");
        for(;;)pc_idle();
    }
}
void publish64(int x,int y,int x2,int y2){
    if(!port||x>=x2||y>=y2)return;
    __atomic_add_fetch(port+2,1,__ATOMIC_SEQ_CST);
    for(int j=y;j<y2;j++){
        const Pixel *s=&surface[j][x];
        volatile uint64_t *d=port+512+j*W+x;
        unsigned long n=x2-x;
        __asm__ volatile("rep movsq":"+D"(d),"+S"(s),"+c"(n)::"memory");
    }
    __atomic_add_fetch(port+2,1,__ATOMIC_SEQ_CST);
}
