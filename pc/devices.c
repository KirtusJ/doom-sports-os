#include "pc.h"
#include <stdint.h>
static inline void out8(unsigned short port, unsigned char value) {
    __asm__ volatile("outb %0,%1"::"a"(value),"Nd"(port));
}
static inline unsigned char in8(unsigned short port) {
    unsigned char value;
    __asm__ volatile("inb %1,%0":"=a"(value):"Nd"(port));
    return value;
}
static volatile unsigned elapsed;
static volatile unsigned head,tail;
static volatile unsigned short events[1024];
static unsigned *frame;
struct gate { uint16_t lo,selector,flags,mid; uint32_t hi,reserved; };
static struct gate idt[256] __attribute__((aligned(16)));
extern void pc_irq0(void);
extern unsigned char pc_faults[];
unsigned pc_ms(void){return elapsed;}
unsigned *pc_vram(void){return frame;}
void pc_idle(void){__asm__ volatile("sti;hlt":::"memory");}
void pc_putc(char c){
    out8(0xe9,c);
    if(in8(0x3fd)&32)out8(0x3f8,c);
}
void pc_irq_body(void){
    elapsed+=4;
    /* IRQ0 drains a small batch from the shared controller. No application work on IRQ. */
    for (unsigned i=0;i<32;i++){
        unsigned s=in8(0x64);
        if (!(s&1)) break;
        unsigned n=(head+1)&1023;
        if(n==tail)break;
        unsigned b=in8(0x60);
        if(s&0xc0)continue;
        events[head]=(unsigned short)(b|((s&32)<<3));
        head=n;
    }
}
static int ready(int read){
    for(unsigned i=0;i<100000;i++){
        unsigned s=in8(0x64);
        if(read ? (s&1) : !(s&2))return 1;
    }
    return 0;
}
static void cmd(unsigned char n){if(ready(0))out8(0x64,n);}
static void data(unsigned char n){if(ready(0))out8(0x60,n);}
static int mouse_cmd(unsigned char n){
    cmd(0xd4);data(n);
    for(unsigned i=0;i<32;i++){
        if(!ready(1))break;
        unsigned s=in8(0x64), b=in8(0x60);
        if(s&32)return b==0xfa;
    }
    return 0;
}
void pc_init(void){
    __asm__ volatile("cli":::"memory");
    frame=(unsigned*)(uintptr_t)*(volatile uint32_t*)0x5300;
    for(unsigned i=0;i<256;i++){
        uintptr_t p=i==32?(uintptr_t)pc_irq0:(uintptr_t)(pc_faults+16*i);
        idt[i]=(struct gate){p,24,0x8e00,p>>16,p>>32,0};
    }
    struct __attribute__((packed)) {uint16_t limit;uintptr_t base;} idtr={sizeof(idt)-1,(uintptr_t)idt};
    __asm__ volatile("lidt %0"::"m"(idtr):"memory");
    out8(0x3f9,0);out8(0x3fb,128);out8(0x3f8,1);out8(0x3f9,0);
    out8(0x3fb,3);out8(0x3fa,7);out8(0x3fc,3);
    cmd(0xad);cmd(0xa7);
    for(unsigned i=0;i<64 && (in8(0x64)&1);i++)(void)in8(0x60);
    cmd(0x60);data(0x44); /* translated scan codes, mouse and keyboard IRQ lines off */
    cmd(0xae);cmd(0xa8);
    int mouse=mouse_cmd(0xf6)&&mouse_cmd(0xf4);
    pc_putc(mouse?'M':'?');pc_putc('\n');
    out8(0x20,0x11);out8(0xa0,0x11);out8(0x21,32);out8(0xa1,40);
    out8(0x21,4);out8(0xa1,2);out8(0x21,1);out8(0xa1,1);
    out8(0x21,0xfe);out8(0xa1,0xff);
    out8(0x43,0x34);out8(0x40,4773&255);out8(0x40,4773>>8);
    __asm__ volatile("sti":::"memory");
}
void pc_poll(void){
    static unsigned char extended,skip,part,packet[3];
    unsigned stop=head;
    while(tail!=stop){
        unsigned entry=events[tail];
        tail=(tail+1)&1023;
        unsigned b=entry&255;
        if(entry&256){
            if(!part && !(b&8))continue;
            packet[part++]=b;
            if(part!=3)continue;
            part=0;
            unsigned f=packet[0];
            int x=packet[1]-((f&16)?256:0);
            int y=packet[2]-((f&32)?256:0);
            input_mouse((f&64)?0:x,(f&128)?0:-y,f&7);
        }else{
            if(skip){--skip;continue;}
            if(b==0xe1){skip=5;extended=0;continue;}
            if(b==0xe0){extended=128;continue;}
            int code=(b&127)|extended;
            extended=0;
            if(code && code!=170 && code!=182)input_key(code,!(b&128));
        }
    }
}
