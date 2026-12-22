// Standalone guest for the audio diagnostic, excluded from normal kernel builds.
#include "../pc/pc.h"
#include "audio.c"
void input_key(int a,int b) {(void)a;(void)b;}
void input_mouse(int a,int b,int c) {(void)a;(void)b;(void)c;}
void os_putc(char c) {pc_putc(c);}
static void pausems(unsigned ms) {
    unsigned t=pc_ms();
    while(pc_ms()-t<ms) {audio_poll();pc_idle();}
}
static int first_song(void) {
    const u8 *w=doom_wad_start;
    uintptr_t len=(uintptr_t)doom_wad_end-(uintptr_t)w;
    if (len<12) return 0;
    u32 count=dword(w+4),dir=dword(w+8);
    if (dir>len || count>(len-dir)/16) return 0;
    for (u32 i=0;i<count;++i) {
        const u8 *e=w+dir+i*16;
        u32 pos=dword(e),size=dword(e+4);
        if(e[8]=='D' && e[9]=='_' &&
           ((e[10]=='E' && e[11]=='1' && e[12]=='M' && e[13]=='1') ||
           (e[10]=='R' && e[11]=='U' && e[12]=='N' && e[13]=='N')) &&
           pos<=len && size<=len-pos) {
            os_music(w+pos,size,1);
            return song.raw!=0;
        }
    }
    return 0;
}
void kmain(void) {
    pc_init();
    audio_init();
    if (!audio_ready()) for (;;) pc_idle();
    chime(0);pausems(1300);
    os_sfx("pistol",127,128); pausems(720);
    chime(4);pausems(1200);
    if (!first_song()) for (;;) pc_idle();
    pausems(1700);audio_game(0);pausems(550);audio_game(1);pausems(1100);
    logline("probe done\n");
    for (;;) pc_idle();
}
