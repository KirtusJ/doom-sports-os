/* Standalone machine smoke test. Build separately from the OS. */
#include "pc.h"
static void hex(unsigned x){
    for(int i=7;i>=0;i--)pc_putc("0123456789ABCDEF"[(x>>(4*i))&15]);
    pc_putc(' ');
}
void input_key(int scan,int down){pc_putc('K');hex(scan);hex(down);pc_putc('\n');}
void input_mouse(int x,int y,int b){pc_putc('M');hex(x);hex(y);hex(b);pc_putc('\n');}
void kmain(void){
    pc_init();
    hex((unsigned)(unsigned long)pc_vram());pc_putc('\n');
    for(unsigned y=0;y<768;y++)for(unsigned x=0;x<1024;x++)
        pc_vram()[1024*y+x]=((x&255)<<16)|((y&255)<<8)|(x^y)%256;
    unsigned then=pc_ms();
    for(;;){
        pc_idle();pc_poll();
        if(pc_ms()-then>=500){then=pc_ms();pc_putc('T');hex(then);pc_putc('\n');}
    }
}
