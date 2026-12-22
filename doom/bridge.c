/* Doom Sports guest binding, GPL-2.0-or-later. December 2026. */
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "bridge.h"
#include "doomgeneric.h"
#include "doomdef.h"
#include "doomstat.h"
#include "doomkeys.h"
#include "g_game.h"
#include "d_main.h"
#include "d_loop.h"
#include "i_system.h"
#include "m_menu.h"
#include "p_saveg.h"

unsigned game_pixels[320*200];
int game_status;
static intptr_t emergency[5];
extern boolean advancedemo,menuactive;
extern int saveStringEnter,vanilla_savegame_limit;
extern void M_ClearMenus(void);
extern void ram_start(const char *name);
void port_exit(int status){
    game_status=status?-1:2;
    __builtin_longjmp(emergency,1);
}
static uint32_t get32(const unsigned char *x) {
    return (uint32_t)x[0]|x[1]<<8|x[2]<<16|(uint32_t)x[3]<<24;
}
static char *iwad(void) {
    uintptr_t size=wad_size();
    if(size<12 || strncmp((const char*)doom_wad_start,"IWAD",4)) I_Error("No embedded IWAD");
    uint32_t n=get32(doom_wad_start+4),off=get32(doom_wad_start+8);
    if(off>size || !n || n>(size-off)/16) I_Error("Invalid IWAD directory");
    int d2=0,d1=0,registered=0,freegame=0;
    for(unsigned i=0;i<n;i++) {
        const unsigned char *l=doom_wad_start+off+i*16;
        const char *name=(const char*)(l+8);
        if(get32(l+4) && (get32(l)>size || get32(l+4)>size-get32(l))) I_Error("Invalid IWAD extent");
        if(!strncmp(name,"MAP01",8))d2=1;
        if(!strncmp(name,"E1M1",8))d1=1;
        if(!strncmp(name,"E2M1",8))registered=1;
        if(!strncmp(name,"FREEDOOM",8))freegame=1;
    }
    if(d2)return freegame?"freedoom2.wad":"doom2.wad";
    if(d1)return freegame?"freedoom1.wad":registered?"doom.wad":"doom1.wad";
    I_Error("Needs a Doom-format IWAD with E1M1 or MAP01");
    return NULL;
}
static void clear_input(void);
void game_init(void) {
    if(game_status==2){clear_input();game_status=1;return;}
    if(game_status)return;
    if(__builtin_setjmp(emergency))return;
    static char *args[]={"doom","-iwad",NULL,"-nogui","-mb","16",NULL};
    args[2]=iwad(); ram_start(args[2]);
    singletics=true;
    game_status=1;
    doomgeneric_Create(6,args);
    vanilla_savegame_limit=0;

}
void game_tick(void) {
    if(game_status!=1||__builtin_setjmp(emergency))return;
    doomgeneric_Tick();
}
void game_warp(void) {
    if(game_status!=1||__builtin_setjmp(emergency))return;
    clear_input(); M_ClearMenus(); saveStringEnter=0;
    advancedemo=false;
    G_DeferedInitNew(sk_medium,1,1);
}
int game_level(void){return game_status==1 && gamestate==GS_LEVEL?gamemap:0;}
int game_hp(void){return game_level()?players[0].health:0;}
int game_ammo(void){return game_level()?players[0].ammo[am_clip]:0;}
int game_tic(void){return gametic;}
void DG_Init(void){}
void DG_DrawFrame(void){memcpy(game_pixels,DG_ScreenBuffer,sizeof(game_pixels));}
void DG_SetWindowTitle(const char *s){printf("title=%s\n",s);}
void DG_SleepMs(uint32_t n){(void)n;}
uint32_t DG_GetTicksMs(void){return os_millis();}
static const unsigned char keys[128]={
    [1]=KEY_ESCAPE,'1','2','3','4','5','6','7','8','9','0','-','=',KEY_BACKSPACE,KEY_TAB,
    'q','w','e','r','t','y','u','i','o','p','[',']',KEY_ENTER,KEY_FIRE,
    'a','s','d','f','g','h','j','k','l',';',39,96,KEY_RSHIFT,92,'z','x','c','v','b','n','m',',','.','/',
    KEY_RSHIFT,'*',KEY_LALT,KEY_USE,KEY_CAPSLOCK,KEY_F1,KEY_F2,KEY_F3,KEY_F4,KEY_F5,KEY_F6,
    KEY_F7,KEY_F8,KEY_F9,KEY_F10,[72]=KEY_UPARROW,[75]=KEY_LEFTARROW,[77]=KEY_RIGHTARROW,
    [80]=KEY_DOWNARROW,[87]=KEY_F11,[88]=KEY_F12,
};
static unsigned short ring[128];
static int in,out;
static unsigned char held[256];
static void clear_input(void){in=out=0;memset(held,0,sizeof(held));}
void game_key(int scan,int down) {
    if(game_status!=1||(unsigned)scan>255)return;
    unsigned char k=keys[scan&127];
    if(down && held[scan])return;
    if(!down){k=held[scan];held[scan]=0;}
    else {
        if(saveStringEnter){if(k==KEY_USE)k=' ';}
        else if(!menuactive){
            if(k=='w')k=KEY_UPARROW;
            if(k=='s')k=KEY_DOWNARROW;
            if(k=='a')k=KEY_STRAFE_L;
            if(k=='d')k=KEY_STRAFE_R;
        }
        held[scan]=k;
    }
    if(k && ((in+1)&127)!=out) {ring[in]=k|((!!down)<<8);in=(in+1)&127;}
}
int DG_GetKey(int *p,unsigned char *k) {
    if(in==out)return 0;
    *k=ring[out]&255;*p=ring[out]>>8;
    out=(out+1)&127;return 1;
}
int game_armor(void){return game_level()?players[0].armorpoints:0;}
void game_restore(void){
    if(game_status!=1||__builtin_setjmp(emergency))return;
    char *name=P_SaveGameFile(0);
    FILE*f=fopen(name,"rb");if(!f)return;fclose(f);
    clear_input(); M_ClearMenus();saveStringEnter=0;advancedemo=false;
    G_LoadGame(name);
}
int game_x(void){return game_level()&&players[0].mo?players[0].mo->x:0;}
int game_y(void){return game_level()&&players[0].mo?players[0].mo->y:0;}
