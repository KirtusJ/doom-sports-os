#include <stdint.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "bridge.h"
static int effects,music;
unsigned os_millis(void){return 200+game_tic()*1000/35;}
void os_music(const unsigned char*data,unsigned n,int looping){if(data)music++;}
void os_sfx(const char*name,int v,int sep){effects++;}
void os_putc(char c){putchar(c);}
static void step(int n){
  while(n--){game_tick();if(game_status!=1){puts("Doom status failure");exit(1);}}
  unsigned h=0;for(int i=0;i<64000;i++)h=h*33+game_pixels[i];
  printf("tic=%d map=%d HP=%d armor=%d ammo=%d x=%d y=%d frame=%08x sfx=%d music=%d\n",game_tic(),game_level(),game_hp(),game_armor(),game_ammo(),game_x(),game_y(),h,effects,music);
}
static void press(int k){game_key(k,1);step(2);game_key(k,0);step(2);}
int main(void) {
  setbuf(stdout,NULL);
  game_init();step(8);
  assert(game_level()==0 && music);

  game_restore();step(2);
  assert(game_level()==0);
  game_warp();step(25);
  assert(game_level()==1 && game_hp()==100 && game_ammo()==50);
  press(29);step(15);
  assert(game_ammo()==49 && effects);
  press(60);press(28);press(44);press(28);step(8);
  press(29);step(15);
  assert(game_ammo()==48);
  game_restore();step(2);
  assert(game_ammo()==49);
  int x=game_x(),y=game_y();
  game_key(17,1);step(10);game_key(17,0);step(2);
  assert(game_x()!=x || game_y()!=y);
  puts("Host smoke test passed");
  return 0;
}
