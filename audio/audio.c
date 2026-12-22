// Signal room — single-producer foreground sound for QEMU's Intel 82801AA.
// See README.md for launch flags, scope, validation and external references.
#include <stdint.h>
typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
extern void os_putc(char);
#include "../doom/bridge.h"

enum { RATE=48000, FRAMES=480, LEAD=7, VOICES=16 };
enum { BD=0x10, CIV=0x14, LVI=0x15, CR=0x1b };
static struct {u32 addr, n;} bdl[32] __attribute__((aligned(128)));
static int16_t pcm[32][2*FRAMES] __attribute__((aligned(128)));
static int mix[2*FRAMES];
static u16 bm,codec;
static int muted, online;
static int game_active=1;
void audio_game(int playing) {game_active=!!playing;}
static unsigned last,rotate;
static void logline(const char *s) {while (*s) os_putc(*s++);}
static void putb(u16 p,u8 a) {__asm__ volatile("outb %0,%1"::"a"(a),"Nd"(p):"memory");}
static void port16(u16 p,u16 a) {__asm__ volatile("outw %0,%1"::"a"(a),"Nd"(p):"memory");}
static void putd(u16 p,u32 a) {__asm__ volatile("outl %0,%1"::"a"(a),"Nd"(p):"memory");}
static u8 getb(u16 p) {u8 a; __asm__ volatile("inb %1,%0":"=a"(a):"Nd"(p):"memory");return a;}
static u32 getd(u16 p) {u32 a; __asm__ volatile("inl %1,%0":"=a"(a):"Nd"(p):"memory");return a;}
static u32 pci(u32 reg) {putd(0xcf8,0x80000000u | reg);return getd(0xcfc);}
static int clamp(int n,int lo,int hi) {return n<lo?lo:n>hi?hi:n;}
typedef struct {
    const u8 *sample;
    u32 frames, wait, step;
    u64 pos;
    int left, right;
    u32 phase, inc, random;
    int sweep, hiss, level;
} Voice;
static Voice voices[VOICES];

void audio_init(void) {
    if (online) return;
    // QEMU i440fx, bus 0. This driver is specific to the emulated PCI ID.
    unsigned reg;
    for (reg=0;reg<65536;reg+=256)
        if (pci(reg)==0x24158086u) break;
    if (reg==65536) {logline("AC97 absent\n");return;}
    u32 a=pci(reg+16), b=pci(reg+20);
    if (!(a&1) || !(b&1) || a<0x100 || b<0x40 || a>65535 || b>65535) return;
    codec=a&0xfffc; bm=b&0xfffc;
    u32 command=pci(reg+4);
    port16(0xcfc,(u16)command|5);
    putd(bm+0x2c,2); // release codec reset
    port16(codec,0);
    port16(codec+2,muted?0x8000:0);
    port16(codec+0x18,0x0808);
    port16(codec+0x2a,0); // fixed 48 kHz
    putb(bm+CR,0);
    putb(bm+CR,2);
    for (unsigned i=0;i<32;++i) {
        bdl[i].addr=(u32)(uintptr_t)pcm[i];
        bdl[i].n=FRAMES*2;
    }
    putd(bm+BD,(u32)(uintptr_t)bdl);
    last=LEAD-1;
    putb(bm+LVI,last);
    putb(bm+CR,1);
    online=1;
    logline("AC97 48000 Hz stereo\n");
}
int audio_ready(void) {return online;}
void audio_mute(int yes) {
    muted=!!yes;
    if (online) port16(codec+2,muted?0x8000:0);
}
static Voice *slot(void) {
    unsigned n=0;
    while (n<VOICES && voices[n].frames) ++n;
    if (n==VOICES) n=(rotate++)%VOICES;
    voices[n]=(Voice){0};
    return &voices[n];
}
static u32 word(const u8 *p) {return p[0]+(p[1]<<8);}
static u32 dword(const u8 *p) {return word(p)|(word(p+2)<<16);}
static u8 upper(u8 v) {return v>='a' && v<='z'? v-32:v;}

// A DSxxxx lump in a linked IWAD. Search backwards so that later entries win.
// Name is the unprefixed sfxinfo name, at most six characters.
void os_sfx(const char *name,int volume,int sep) {
    if (!online || !name || !*name || volume<=0) return;
    const u8 *w=doom_wad_start;
    uintptr_t end=(uintptr_t)w+wad_size();
    if (end<(uintptr_t)w) return;
    uintptr_t len=end-(uintptr_t)w;
    if (len<12 || (w[0]!='I' && w[0]!='P') || w[1]!='W' || w[2]!='A' || w[3]!='D') return;
    u32 count=dword(w+4), dir=dword(w+8);
    if (dir>len || count>(len-dir)/16 || count>65536) return;
    u8 key[8]={'D','S'};
    for (int i=0;i<6 && name[i];++i) key[i+2]=upper((u8)name[i]);
    while (count) {
        const u8 *entry=w+dir+(--count)*16;
        int k=0;
        while (k<8 && upper(entry[8+k])==key[k]) ++k;
        if (k<8) continue;
        u32 off=dword(entry),size=dword(entry+4);
        if (off>len || size>len-off || size<8) return;
        const u8 *p=w+off;
        u32 rate=word(p+2), samples=dword(p+4);
        if (word(p)!=3 || samples>size-8 || samples<=48 || rate<4000 || rate>48000) return;
        Voice *v=slot();
        v->sample=p+8+16;
        v->frames=samples-32;
        v->step=(u32)(((u64)rate<<16)/RATE);
        sep=clamp(sep,0,255);
        volume=clamp(volume,0,127);
        v->left=volume*(255-sep)/128;
        v->right=volume*sep/128;
        static int first;
        if (!first) {logline("AC97 DMX voices active\n");first=1;}
        return;
    }
}

// An original triangle + noise synthesizer for the desktop. All times in ms.
static void note(unsigned delay,unsigned ms,unsigned hz,unsigned end_hz,
                 unsigned level,int hiss,int pan) {
    Voice *v=slot();
    v->frames=ms*(RATE/1000);v->wait=delay*(RATE/1000);
    v->inc=(u32)(((u64)hz<<32)/RATE);
    int end=(int)(((u64)end_hz<<32)/RATE);
    v->sweep=(end-(int)v->inc)/(int)v->frames;
    v->random=0xe51821u+hz;
    v->hiss=hiss;
    v->level=(int)level;
    v->left=128-pan;v->right=128+pan;
}
void chime(int type) {
    if (!online) return;
    switch(type) {
    case 0: // open fifth with a ninth, staggered across the stereo field
        note(0,520,294,294,1650,0,-22);
        note(60,490,440,440,1350,0,22);
        note(125,650,659,659,940,0,-10);
        note(220,700,880,880,670,0,18);
        break;
    case 1:note(0,45,690,920,1400,12,0); break;
    case 2:
        note(0,105,154,65,3600,52,-20);
        note(14,425,80,120,950,116,0);
        break;
    case 3:
        for (int i=0;i<6;++i)
            note(i*23,91,888+i*119,278+i*27,1320,144,(i&1)?49:-49);
        break;
    case 4:
        note(0,170,523,523,2200,0,-20);
        note(95,200,659,659,2300,0,0);
        note(195,300,784,784,1500,0,20);
        note(280,570,1047,1047,1900,0,-10);
        break;
    case 5: note(0,96,490,310,1050,0,0); break;
    }
}
#include "sequencer.inc"
static void render(unsigned i) {
    for (int j=0;j<2*FRAMES;++j) mix[j]=0;
    synth();
    for (int k=0;k<VOICES;++k) {
        Voice *v=&voices[k];
        if (!v->frames) continue;
        if (v->sample && !game_active) {v->frames=0;continue;}
        if (v->wait>=FRAMES) {v->wait-=FRAMES;continue;}
        int first=(int)v->wait;v->wait=0;
        for (int t=first;t<FRAMES;++t) {
            int x;
            if (v->sample) {
                u32 idx=(u32)(v->pos>>16);
                if (idx>=v->frames) {v->frames=0;break;}
                int a=v->sample[idx]-128;
                int b=(idx+1<v->frames)?v->sample[idx+1]-128:a;
                x=(a*65536+(b-a)*(int)(v->pos&65535))/1024;
                v->pos+=v->step;
            } else {
                unsigned time=(unsigned)v->pos;
                if (time>=v->frames) {v->frames=0;break;}
                int val=(int)(v->phase>>16);
                val=val<32768 ? val-16384 : 49151-val;
                v->random=1664525u*v->random+1013904223u;
                int noise=(int)(v->random>>17)-16384;
                int shape=val+(noise-val)*v->hiss/256;
                int fade=clamp((int)time*4,0,256)*
                         (int)(v->frames-time)/(int)v->frames;
                x=(shape*v->level/16384)*fade/256;
                v->phase+=v->inc;
                v->inc+=v->sweep;
                ++v->pos;
            }
            mix[t*2]+=x*v->left/128;
            mix[t*2+1]+=x*v->right/128;
        }
    }
    for (int j=0;j<2*FRAMES;++j) pcm[i][j]=(int16_t)clamp(mix[j],-28000,28000);
}
void audio_poll(void) {
    if (!online) return;
    unsigned cur=getb(bm+CIV)&31;
    // Write only descriptors *after* the last valid one. A stopped DMA stream
    // resumes on publication of a new LVI. A single read bounds foreground work.
    unsigned queued=((last-cur)&31)+1;
    while (queued++<LEAD) {
        last=(last+1)&31;
        render(last);
        putb(bm+LVI,last);
    }
}
