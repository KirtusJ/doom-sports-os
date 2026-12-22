#include "gui.h"

#define INK 0x1b2034
#define GREY 0x62667a
#define WHITE 0xffffff
#define NIGHT 0x12152a
#define RED 0xff532a
#define AQUA 0x55e0d5

typedef struct {int x,y,w,h;} Box;
static Box win[]={{0},{68,116,674,414},{212,88,640,480},{158,158,720,450},{498,222,426,300},{254,146,506,368}};
static const char*name[]={"Desktop","Clubhouse","DOOM","Barrel Bowl","Locker","System"};
static int mx=775,my=546,buttons,drag,grabx,graby,menu,dirty=1,rollHeld,hot=-1;
static int best=0,original=0;
static unsigned bowling_ms,frames,refreshed,then,clock0,credit,paint_count;
static U owners[256],isdown[256];
static int inside(int x,int y,int w,int h){return mx>=x&&mx<x+w&&my>=y&&my<y+h;}
static int clamp(int x,int a,int b){return x<a?a:x>b?b:x;}
static void desktop(void){viewport(0,0,W,H);}
static Box placement(int i){
    Box b=win[i];
    if(panel.mode[i]==3){
        if(i==2)return (Box){32,24,960,720};
        b.x=(W-b.w)/2;b.y=(H-32-b.h)/2;
    }
    return b;
}
unsigned os_millis(void){return pc_ms();}
void os_putc(char c){pc_putc(c);}
void os_print(const char*s){while(*s)pc_putc(*s++);}
void logn(int n){
    if(n<0){pc_putc('-');n=-n;}
    if(n>9)logn(n/10);
    pc_putc('0'+n%10);
}
static void field(const char *label,int n){os_print(label);logn(n);}
static void status(void){
    os_print("\nDSM");field(" ms=",pc_ms());field(" focus=",panel.focus);
    field(" tic=",game_tic());field(" level=",game_level());field(" hp=",game_hp());
    field(" armor=",game_armor());field(" ammo=",game_ammo());
    field(" x=",game_x());field(" y=",game_y());field(" score=",bowl_score());
    field(" calls=",calls);field(" frames=",frames);field(" cursor=",mx);field(",",my);pc_putc('\n');
}
static void key_to(int i,int k,int down){
    if(i==2)game_key(k,down);
    if(i==3)bowl_key(k,down);
}
static void act(int op,int id){
    int old=panel.focus;
    menu=0;drag=0;dirty=1;
    event(op,id);
    if(old!=panel.focus){
        for(int k=0;k<256;k++)if(owners[k]){key_to(owners[k],k,0);owners[k]=0;}
        if(rollHeld)bowl_mouse(-1,-1,0);
        rollHeld=0;credit=0;
    }
    if(panel.run[2]&&game_status==2)game_init();
    audio_game(panel.music);audio_mute(panel.muted);
    if(op==6)wallpaper(panel.wall);
    if(op!=1 || old!=id)chime(op==2?5:1);
    status();
}
static void shortcut(int a){
    if(a==5||a==6){
        act(1,2);
        if(a==5)game_warp();else {game_restore();game_tick();status();}
    }else if(a==2||a==3||a==4){if(panel.focus)act(a,panel.focus);}
}
void input_key(int k,int down){
    if(k<0||k>255)return;
    if(!down){isdown[k]=0;if(owners[k])key_to(owners[k],k,0);owners[k]=0;return;}
    if(isdown[k])return;
    isdown[k]=1;
    unsigned route=emperor_step(SHORTCUT,panel.focus,k),id=route&7;
    if(id){if(id<6)act(1,id);else act(id-1,0);return;}
    if(route>>3){shortcut(emperor_step(ACCELERATOR,0,k)&7);return;}
    if(k==1&&menu){menu=0;dirty=1;return;}
    if(k==1&&panel.focus!=2){if(panel.focus)act(3,panel.focus);return;}
    if(menu)return;
    if(!panel.focus||panel.focus==1){
        if(k==28||k==2)act(1,2);else if(k==3)act(1,3);
    }else if(emperor_step(DISPATCH,panel.focus,k)>>3){
        owners[k]=panel.focus;key_to(panel.focus,k,1);
    }
}

static void mark(int x,int y,int s,Color ink){
    for(int j=-s;j<=s;j++){
        int a=s-(j<0?-j:j),b=(a*a+s)/(2*s);
        rect(x-b,y+j,2*b+1,1,ink);
    }
}
static void emblem(int i,int x,int y){
    static const unsigned colors[]={0,0xf55b2c,0x4c1f39,0x2767b6,0xe99726,0x4d596e};
    roundrect(x,y,48,48,12,colors[i]);
    glass(x+1,y+1,46,23,11,WHITE,6500);
    if(i==1){
        for(int n=0;n<3;n++)for(int j=0;j<21;j++)
            rect(x+6+n*10+(20-j)/3,y+14+j,6,1,WHITE);
    }else if(i==2){
        circle(x+24,y+24,16,RED);circle(x+24,y+24,13,0x311531);
        rect(x+22,y+3,4,11,0xffcf77);rect(x+22,y+34,4,11,0xffcf77);
        rect(x+3,y+22,11,4,0xffcf77);rect(x+34,y+22,11,4,0xffcf77);circle(x+24,y+24,3,WHITE);
    }else if(i==3){
        circle(x+24,y+24,17,0xffcca4);
        circle(x+16,y+19,3,0x23345d);circle(x+24,y+15,3,0x23345d);circle(x+24,y+24,3,0x23345d);
    }else if(i==4){
        roundrect(x+9,y+12,15,9,3,0xffd684);roundrect(x+8,y+16,32,22,5,0xffefcf);
        mark(x+24,y+27,8,0xf1872c);
    }else{
        for(int j=0;j<4;j++)roundrect(x+9+j*8,y+32-6*j,5,6*j+5,2,j%2?WHITE:AQUA);
    }
}
static void rounded_pin(int x,int y,int r){
    circle(x+3,y+3,r,0x153054);
    roundrect(x-r,y-r,r*2,r*3,r,0xfffbf2);
    roundrect(x-r/2,y-r*3,r,r*3,r/2,0xfffbf2);
    rect(x-r/2,y-r*2,r,4,0xf15445);rect(x-r/2,y-r*2+6,r,3,0xf15445);
}
static void home(void){
    roundrect(0,0,674,414,17,0xf7f7fb);rect(0,0,674,25,0xf7f7fb);
    text(24,18,"After hours",29,INK);
    text(25,57,"PHOBOS CLUB    /    SEASON 01",11,GREY);
    roundrect(552,26,98,28,14,0xe1f1ed);
    circle(566,40,4,0x16ab84);text(578,34,"Local play",11,0x207463);
    // Live Doom frame and a bespoke Phobos Lanes miniature.
    for(int k=0;k<2;k++){
        int x=24+k*321;
        roundrect(x,89,305,250,14,k?0x13365f:0x201729);
        if(!k){
            sprite(x+8,97,289,156,game_pixels);
            for(int a=0;a<54;a++)tint(x+8,199+a,289,1,0x201729,(a+1)*1200);
        }else{
            roundrect(x+8,97,289,152,10,0x1f5180);
            for(int n=0;n<64;n++)rect(x+14+(n*83)%271,102+(n*17)%82,2,1,0x96cfe6);
            circle(x+207,166,55,0x4195bb);
            for(int n=0;n<53;n++)rect(x+96-n*3/2,196+n,115+n*3,1,0xef955a+n*0x000101);
            for(int n=0;n<3;n++)rounded_pin(x+108+48*n,176,18);
            circle(x+117,214,33,0x222849);circle(x+111,209,27,0xe96752);
            circle(x+101,195,5,INK);circle(x+115,192,5,INK);circle(x+111,206,5,INK);
        }
        roundrect(x+16,108,35,21,6,0x141626);center(x+33,113,k?"F3":"F2",11,WHITE);
        text(x+16,264,k?"Barrel Bowl":"DOOM",21,WHITE);
        text(x+16,303,k?"Phobos Lanes  /  10 frames":(original?"Shareware 1.9  /  E1M1":"Freedoom  /  Phase 1"),12,0xd7d7e3);
        circle(x+273,282,17,k?AQUA:0xff8757);
        for(int n=0;n<10;n++)rect(x+269+n,275+n*7/10,1,15-n*14/10,INK);
    }
    rect(24,356,626,1,0xdedee9);
    text(24,375,"F4   Locker",13,INK);text(159,375,"F5   System",13,INK);
    text(407,375,"F7   Change landscape",13,GREY);
    mark(635,382,10,0xed5628);
}
static void locker(void){
    roundrect(0,0,426,300,17,0x181932);rect(0,0,426,24,0x181932);
    text(24,23,"Personal locker",23,WHITE);
    text(25,64,"DOOM    /    CURRENT SESSION",11,0xffae78);
    roundrect(23,86,380,110,13,0x31334f);
    text(40,99,original?"Doom shareware":"Freedoom",21,WHITE);
    text(40,131,"HEALTH",12,AQUA);number(108,131,game_hp(),12,WHITE);
    text(157,131,"ARMOR",12,AQUA);number(216,131,game_armor(),12,WHITE);
    text(260,131,"AMMO",12,AQUA);number(316,131,game_ammo(),12,WHITE);
    text(40,165,"F10   Load slot 0 after saving in game",12,0xd5dcf6);
    text(24,218,"Barrel Bowl",16,WHITE);text(24,249,"Best score this boot",12,0xc4c7e2);
    number(293,224,best,26,0xffc479);text(360,232,"/ 300",12,WHITE);
}
static void systemView(void){
    roundrect(0,0,506,368,16,0xf6f7fe);rect(0,0,506,22,0xf6f7fe);
    text(22,20,"Emperor",25,INK);text(22,59,"Doom Sports OS    /    x86-64    /    256 MiB target",13,GREY);
    roundrect(18,90,470,84,11,NIGHT);
    text(34,108,"RGBA16    /    64 bits per pixel",18,WHITE);
    text(34,143,native_display()?"1024 x 768    /    DS64 output 64 bpp    /    AC97":"1024 x 768    /    VGA output 32 bpp    /    AC97",12,AQUA);
    text(22,196,"POLICY CALLS",11,GREY);number(22,219,calls,19,INK);
    text(213,196,"PRESENTS",11,GREY);number(213,219,paint_count,19,INK);
    text(368,196,"DOOM TICS",11,GREY);number(368,219,game_tic(),19,INK);
    text(22,275,"F8  Zoom     F11  Minimize     F12  Close",14,INK);
    text(22,314,"F9  New run     F10  Load slot 0     F6  Audio",13,GREY);
}
static void draw_window(int i){
    Box b=placement(i);int x=b.x,y=b.y,w=b.w,h=b.h;
    int full=i==2&&panel.mode[i]==3;
    desktop();
    if(full){rect(0,0,W,H,0);sprite(32,24,960,720,game_pixels);return;}
    if(panel.mode[i]==3) tint(0,31,W,650,0x0b0922,26500);
    for(int j=4;j>0;j--)glass(x-j*3,y-j+3,w+j*6,h+42+j*4,18,0x0d0818,4700);
    roundrect(x,y,w,h+38,16,0xe6e6f0);
    rect(x,y+25,w,13,0xe6e6f0);
    circle(x+20,y+19,6,0xff5e56);circle(x+40,y+19,6,0xffbc30);circle(x+60,y+19,6,0x2ac843);
    center(x+w/2,y+13,name[i],13,panel.focus==i?INK:GREY);
    text(x+w-34,y+13,panel.mode[i]==3?"-":"+",14,GREY);
    viewport(x,y+38,w,h);
    if(i==1)home();
    if(i==2)sprite(0,0,w,h,game_pixels);
    if(i==3)bowl_draw();
    if(i==4)locker();
    if(i==5)systemView();
    desktop();
}
static const char*items[3][5]={{"Clubhouse     F1","DOOM             F2","Barrel Bowl   F3","Locker            F4","System          F5"},
    {"New DOOM run","Load slot 0","Toggle sound","Minimize","Close window"},
    {"Zoom / restore","Landscape","System info","Clubhouse","Locker"}};
static int menuX[]={0,8,173,248};
static void shell(void){
    tint(0,0,W,31,0x131228,51900);
    mark(20,15,10,0xff976e);
    text(38,9,"Doom Sports",14,WHITE);
    text(179,9,"Game",13,WHITE);text(251,9,"View",13,WHITE);
    if(menu)glass(menuX[menu],2,menu==1?151:62,27,6,WHITE,9400);
    text(746,10,"EMPEROR",11,0xd1c9f8);
    text(837,10,panel.muted?"Muted":(audio_ready()?"Sound":"Silent"),11,WHITE);
    unsigned sec=(pc_ms()-clock0)/1000;
    char time[6]={(sec/600)%10+'0',(sec/60)%10+'0',':',(sec/10)%6+'0',sec%10+'0',0};
    text(948,9,time,13,WHITE);
    for(int j=0;j<3;j++)rect(913+5*j,19-3*j,3,3+3*j,WHITE);
    glass(349,682,326,74,22,0xe8edff,17000);
    glass(350,683,324,72,21,0x241935,35500);
    for(int i=1;i<=5;i++){
        int x=364+(i-1)*62;
        if(hot==i){
            roundrect(x-29,646,106,26,10,0x201d34);
            center(x+24,653,name[i],12,WHITE);
        }
        emblem(i,x,692-(hot==i?4:0));
        if(panel.mode[i])circle(x+24,747,2,panel.run[i]?WHITE:0x9999ae);
    }
    if(menu){
        int x=menuX[menu];
        glass(x-2,32,200,179,14,NIGHT,11200);
        roundrect(x,32,194,174,11,0xf5f4fa);
        for(int k=0;k<5;k++){
            int a=inside(x,38+32*k,194,32);
            if(a)roundrect(x+5,38+32*k,184,32,6,0x3c6ed2);
            text(x+16,48+32*k,items[menu-1][k],13,a?WHITE:INK);
        }
    }
}
static void cursor(void){
    for(int j=0;j<17;j++){
        int r=j*3/4;
        rect(mx,my+j,r+1,1,0x101124);
        if(j>2&&j<14&&r>2)rect(mx+1,my+j,r-2,1,WHITE);
    }
    for(int j=0;j<8;j++){rect(mx+4+j/2,my+13+j,5,1,INK);rect(mx+5+j/2,my+13+j,3,1,WHITE);}
}
// Publish the native surface with an even sequence after writes.
volatile unsigned long long display_serial __attribute__((aligned(64)));
static void publish(void){__atomic_add_fetch(&display_serial,1,__ATOMIC_SEQ_CST);}
static void redraw(void){
    publish();
    desktop();background();
    for(int z=4;z>=0;z--)for(int i=1;i<=5;i++)
        if(panel.visible[i]&&panel.z[i]==z)draw_window(i);
    if(panel.focus!=2||panel.mode[2]!=3){
        shell();cursor();
    }
    flush(0,0,W,H);
    dirty=0;paint_count++;publish();
}
static void tickpaint(int id){
    publish();
    Box b=placement(id);
    if(id==2&&panel.mode[2]==3)b.y-=38;
    viewport(b.x,b.y+38,b.w,b.h);
    if(id==2)sprite(0,0,b.w,b.h,game_pixels);else bowl_draw();
    if(!(id==2&&panel.mode[id]==3)){ox=0;oy=0;cursor();}
    desktop();flush(b.x,b.y+38,b.w,b.h);paint_count++;publish();
}
void input_mouse(int dx,int dy,int bt){
    int prior=buttons;buttons=bt;
    int fresh=(bt&1)&&!(prior&1);
    int up=!(bt&1)&&(prior&1);
    int id=panel.focus;
    int full=id==2&&panel.mode[id]==3;
    mx=clamp(mx+dx,0,W-1);my=clamp(my+dy,0,H-1);
    if(up){
        if(rollHeld){bowl_mouse(-1,-1,0);rollHeld=0;}
        if(owners[157]){game_key(157,0);owners[157]=0;}
        drag=0;
    }
    if(full){
        if(fresh){game_key(157,1);owners[157]=2;}
        return;
    }
    hot=-1;dirty=1;
    if(drag&&(bt&1)){
        win[drag].x=clamp(mx-grabx,0,W-win[drag].w);
        win[drag].y=clamp(my-graby,32,676-win[drag].h-38);
        return;
    }
    if(my<31){
        if(fresh){
            if(mx>=813&&mx<937){act(5,0);return;}
            int pick=mx<169?1:mx<243?2:mx<312?3:0;
            menu=pick==menu?0:pick;
        }
        return;
    }
    if(menu){
        if(fresh){
            int old=menu;menu=0;
            if(inside(menuX[old],38,194,160)){
                int row=(my-38)/32;
                if(old==1)act(1,row+1);
                if(old==2){if(row==2)act(5,0);else shortcut((int[]){5,6,0,3,2}[row]);}
                if(old==3){if(!row)shortcut(4);else if(row==1)act(6,0);else act(1,(int[]){0,0,5,1,4}[row]);}
            }
        }
        return;
    }
    for(int i=1;i<=5;i++)if(inside(358+(i-1)*62,685,60,66)){
        hot=i;if(fresh)act(1,i);return;
    }
    for(int z=0;z<5;z++)for(int i=1;i<=5;i++){
        if(!panel.visible[i]||panel.z[i]!=z)continue;
        Box b=placement(i);
        if(!inside(b.x,b.y,b.w,b.h+38))continue;
        int x=mx-b.x,y=my-b.y;
        if(y<38){
            if(!fresh)return;
            if(y>=8&&y<=30&&x>=10&&x<70){act(2+(x-10)/20,i);return;}
            if(x>b.w-42){act(4,i);return;}
            act(1,i);
            if(panel.mode[i]!=3){drag=i;grabx=x;graby=y;}
            return;
        }
        if(fresh&&id!=i){act(1,i);return;}
        y-=38;
        if(i==3&&id==i){
            bowl_mouse(x,y,bt);if(fresh)rollHeld=1;
        }
        if(!fresh)return;
        if(i==1){
            if(y>=89&&y<339){if(x>=24&&x<329)act(1,2);if(x>=345&&x<650)act(1,3);}
            if(y>=360){if(x<141)act(1,4);else if(x<325)act(1,5);else if(x>=400)act(6,0);}
        }
        if(i==2){game_key(157,1);owners[157]=2;}
        if(i==4&&y>80&&y<196)shortcut(6);
        return;
    }
}
void kmain(void){
    pc_init();os_print("DOSP boot64\n");
    detect_display();init_policy();desktop();graphics_test();wallpaper(0);
    original=wad_size()==4196020;
    audio_init();audio_game(0);game_init();
    if(game_status==1){
        game_warp();
        for(int i=0;i<28;i++)game_tick();
    }
    os_print("engine ");logn(game_status);pc_putc('\n');
    chime(0);redraw();audio_poll();clock0=then=refreshed=pc_ms();
    os_print("DESKTOP READY\n");status();
    for(;;){
        pc_poll();audio_poll();
        unsigned now=pc_ms(),dt=now-then;then=now;
        if(dt>120)dt=120;
        unsigned id=panel.focus,render=0;
        if(!menu){
            if(id==3)bowling_ms+=dt;
            credit+=dt*35;
            unsigned due=credit/1000;
            if(due>3)due=3;
            unsigned n=emperor_step(QUOTA,id,due)&7;
            if(credit>=1000)credit%=1000;
            if(n&&id==2){
                for(unsigned i=0;i<n;i++){game_tick();audio_poll();}
                if(game_status!=1)act(2,2);
                render=1;
            }
            if(n&&id==3){
                bowl_tick(bowling_ms);int score=bowl_score();
                if(score>best)best=score;
                render=1;
            }
        }
        if(now-refreshed>=1000){refreshed=now;dirty=1;status();}
        if(dirty)redraw();else if(render)tickpaint(id);
        frames+=render;
        audio_poll();pc_idle();
    }
}
