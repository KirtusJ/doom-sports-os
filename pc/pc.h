#ifndef SPORTS_PC_H
#define SPORTS_PC_H
/* Guest callbacks, implemented by the caller. pc_poll() owns dispatch. */
void kmain(void);
void input_key(int scan,int down);       /* Set 1, extended as scan|128 */
void input_mouse(int dx,int dy,int buttons); /* Right/down positive, L/R/M bits */
/* PC API. Call pc_init() once from kmain, before using the clock or keyboard. */
unsigned *pc_vram(void);                 /* 1024 x 768, pitch 4096, 0x00RRGGBB */
unsigned pc_ms(void);
void pc_init(void);
void pc_idle(void);
void pc_poll(void);
void pc_putc(char c);
extern char __heap_start[],__heap_end[];
#endif
