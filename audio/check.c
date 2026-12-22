// Host-only sound checks. Never invoke the port-I/O paths on the host.
#include <stdio.h>
#include <assert.h>
#include <string.h>
#include "audio.c"
__asm__(".pushsection .rodata\n"
        ".globl doom_wad_start,doom_wad_end\n"
        "doom_wad_start: .incbin \"data/game.wad\"\n"
        "doom_wad_end:\n.popsection\n");
void os_putc(char c) {(void)c;}
static int energy(int n) {
    int loud=0;
    for(int k=0;k<n;++k) {
        render(0);
        for(int i=0;i<FRAMES*2;++i) {
            int v=pcm[0][i];
            if (v<0) v=-v;
            if (v>loud)loud=v;
        }
    }
    return loud;
}
int main(void) {
    // DS effects are silent without a device, audible through the simulated mixer path.
    assert(energy(5)==0);
    os_sfx("pistol",127,128);
    assert(!energy(30));
    online=1;
    os_sfx("pistol",127,128);
    int peak=energy(35);
    assert(peak>50);
    printf("Pistol peak %d\n",peak);
    audio_game(0);
    assert(!energy(50));
    chime(0);
    assert(energy(150)>500);
    assert(!energy(10));
    audio_game(1);
    // One note, 70 ticks, then release and end. One tick is 1/140 second.
    const u8 mus_sample[]={
        'M','U','S',26,7,0,16,0,1,0,0,0,0,0,0,0,
        0x90,0x80+69,127,70,0,69,0x60
    };
    os_music(mus_sample,sizeof mus_sample,0);
    assert(energy(45)>50);
    energy(15);
    assert(!energy(5));
    for(unsigned n=0;n<sizeof mus_sample;++n) {
        os_music(mus_sample,n,0);
        assert(!energy(2));
    }
    const u8 *w=doom_wad_start;
    uintptr_t len=(uintptr_t)doom_wad_end-(uintptr_t)w;
    assert(len>=12);
    u32 count=dword(w+4), dir=dword(w+8);
    assert(dir<=len && count<=(len-dir)/16);
    unsigned total=0,started=0,playing=0;
    for (u32 i=0;i<count;++i) {
        const u8 *entry=w+dir+i*16;
        if (entry[8]!='D' || entry[9]!='_') continue;
        u32 pos=dword(entry),n=dword(entry+4);
        assert(pos<=len && n<=len-pos);
        if(n<4 || (memcmp(w+pos,"MThd",4) && memcmp(w+pos,"MUS\032",4))) continue;
        ++total;
        os_music(w+pos,n,1);
        if (song.raw)++started;
        int vol=energy(250);
        if (vol>0)++playing;
        audio_game(0);
        assert(!energy(6));
        audio_game(1);
    }
    printf("Scores %u recognized, %u initialized, %u audible in first 2.5 s\n",total,started,playing);
    assert(total && started==total && playing);
    os_music(0,0,0);
    assert(!energy(10));
    puts("PASS: software mixer, pause, SFX onset, MUS, chimes, WAD score starts");
}
