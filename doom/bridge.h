#ifndef DOOMSPORTS_BRIDGE
#define DOOMSPORTS_BRIDGE
#include <stdint.h>
/* ABI between the freestanding DoomGeneric port and the desktop. */
extern const unsigned char doom_wad_start[], doom_wad_end[];
extern const unsigned doom_wad_bytes __attribute__((weak));
static inline uintptr_t wad_size(void){
    uintptr_t n=(uintptr_t)doom_wad_end-(uintptr_t)doom_wad_start;
    if(!&doom_wad_bytes)return n;
    return doom_wad_bytes<=n?doom_wad_bytes:0;
}
void os_music(const unsigned char *data,unsigned len,int looping);
void game_restore(void);
int game_armor(void);
int game_x(void); /* signed 16.16 fixed-point */
int game_y(void);
unsigned os_millis(void);
void os_putc(char c);
void os_sfx(const char *name,int volume,int sep);
extern unsigned game_pixels[320*200]; /* source application plane, 0x00RRGGBB */
extern int game_status; /* 0 cold, 1 running, 2 quit, -1 engine fault */
void game_init(void);
void game_tick(void); /* one game tic, 35 calls per second */
void game_warp(void);
void game_key(int set1code,int down);
int game_level(void);
int game_hp(void);
int game_ammo(void);
int game_tic(void);
#endif
