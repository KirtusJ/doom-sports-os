#pragma once
#include <stdint.h>
#include "kernel.h"
#include "../pc/pc.h"
#include "../doom/bridge.h"
#define W 1024
#define H 768
typedef unsigned int Color;
typedef uint16_t Chan;
typedef struct {Chan r,g,b,a;} Pixel;
_Static_assert(sizeof(Pixel)==8,"RGBA16");
extern Pixel surface[H][W];
int native_display(void);
void detect_display(void);
void publish64(int,int,int,int);
extern int ox,oy;
void rect(int,int,int,int,Color);
void tint(int,int,int,int,Color,int);
void line(int,int,int,int,Color);
void circle(int,int,int,Color);
void roundrect(int,int,int,int,int,Color);
void glass(int,int,int,int,int,Color,int);
void text(int,int,const char*,int,Color);
int width(const char*,int);
void center(int,int,const char*,int,Color);
void number(int,int,int,int,Color);
void wallpaper(int);
void background(void);
void flush(int,int,int,int);
void viewport(int,int,int,int);
void frame(int,int,int,int);
void sprite(int,int,int,int,const unsigned *);
void os_print(const char*);
void logn(int);
void graphics_test(void);
void audio_poll(void);
void audio_init(void);
void audio_mute(int);
int audio_ready(void);
void audio_game(int);
void chime(int);
void bowl_key(int,int);
void bowl_tick(unsigned);
void bowl_draw(void);
void bowl_mouse(int,int,int);
int bowl_score(void);
