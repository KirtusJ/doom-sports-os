/*
 * Barrel Bowl — Phobos Club, original 720 x 450 desktop application.
 * Keyboard (set 1) and local mouse input. No allocator or guest runtime.
 * The scorekeeper has no dependency on the animation or pinfall rule.
 */
#include "../desk/kernel.h"
extern void rect(int,int,int,int,unsigned);
extern void line(int,int,int,int,unsigned);
extern void circle(int,int,int,unsigned);
extern void roundrect(int,int,int,int,int,unsigned);
extern void text(int,int,const char *,int,unsigned);
extern int width(const char *,int);
extern void chime(int);

enum { AIM, CHARGE, FLIGHT, IMPACT, COMPLETE };
enum { MISS, HIT, STRIKE, SPARE, GUTTER };
typedef struct {
    int n[10], ball[10][3], total[10], frame, rack;
    int score,lane;
} Card;
static Card card;
static int phase, aim, slide, power, down, mouse, last_mouse_x, ctrl, alt;
static int ready, rack, hit_mask, result, last_throw;
static unsigned now, begin;
static const int px[10]={0,-20,20,-40,0,40,-60,-20,20,60};
static const int row[10]={0,1,1,2,2,2,3,3,3,3};
static int abs_i(int a){return a<0?-a:a;}
static int limit(int a,int lo,int hi){return a<lo?lo:(a>hi?hi:a);}

static void clear_card(Card *c){
    for(int f=0;f<10;f++){
        c->total[f]=-1;
        c->n[f]=0;
        for(int i=0;i<3;i++) c->ball[f][i]=0;
    }
    c->score=c->frame=c->lane=0;
    c->rack=10;
}
/* Sum earned pinfall now; postpone a frame's cumulative number until every
 * bonus is available. The tenth consumes its own fill balls exactly once. */
static void tally(Card *c){
    // 10 frames x 3 credited rolls x two bounded halves.
    U stream[60];unsigned end=0;
    int series[21],n=0,sum=0,k=0;
    for(int f=0;f<10;f++)
        for(int i=0;i<c->n[f];i++) series[n++]=c->ball[f][i];
    for(int f=0;f<10;f++){
        const int* a=c->ball[f];
        int count=c->n[f];
        if(!count) break;
        int need=emperor_step(CREDITS,0,a[0]+a[1])&7;
        for(int j=0;j<need&&k+j<n;j++){
            U p=series[k+j];
            stream[end++]=p/2;stream[end++]=p-p/2;
        }
        sum=emperor_fold(PINFALL,0,stream,end);
        if(k+need<=n) c->total[f]=sum;
        k+=count;
    }
    c->score=sum;
}
/* Returns 1 if a fresh rack is due, 0 for a leave and -1 for an invalid roll. */
static int roll(Card *c,int pins){
    int f=c->frame;
    if(f>=10||pins<0||pins>c->rack) return -1;
    unsigned v=emperor_step(TENPIN,c->lane,16*c->rack+pins);
    if((v&7)==7)return -1;
    int i=c->n[f]++;
    c->ball[f][i]=pins;
    c->rack-=pins;
    c->lane=v&7;
    if(c->lane==0||c->lane==6){
        c->frame++;
        if(c->frame==9)c->lane=2;
    }
    int reset=v>>3;
    if(reset) c->rack=10;
    tally(c);
    return reset;
}
static char mark(int f,int i){
    int p=card.ball[f][i];
    if(i && card.ball[f][i-1]!=10 && card.ball[f][i-1]+p==10 &&
       (i==1||card.ball[f][0]==10)) return '/';
    return p==10?'X':(p?(char)('0'+p):'-');
}
static void reset(void){
    clear_card(&card);
    phase=AIM; power=26; aim=slide=down=mouse=ctrl=alt=0; rack=1023; hit_mask=0;
    ready=1; begin=now; last_mouse_x=-1;
}
static void init(void){if(!ready) reset();}
static int charge(unsigned elapsed){
    return 26+(850-abs_i((int)(elapsed%1700)-850))*74/850;
}
static void release(int strength){
    power=strength;phase=FLIGHT;begin=now;chime(2);
}
static void press(void){
    init();
    if(phase==COMPLETE){reset();return;}
    if(phase==AIM){phase=CHARGE; begin=now; return;}
    if(phase!=CHARGE)return;
    release(charge(now-begin));
}
static int remaining;
static void impact(void){
    int hit=0;
    int gutter=abs_i(aim)>81;
    int force=12+(power-26)*46/74;
    for(int i=0;i<10;i++){
        if(!(rack&(1<<i))||gutter)continue;
        /* Direct barrel contact and widening impact fan. A golden delivery
         * at the central mark clears the rack. Far leaves need an aimed spare. */
        int d=abs_i(px[i]-aim);
        if((power>=88 && abs_i(aim)<=8)||d<=force-(3-row[i])*2||d<=13) hit|=1<<i;
    }
    hit_mask=hit;
    last_throw=0;
    for(int j=0;j<10;j++) last_throw+=(hit>>j)&1;
    int cleared=(hit==rack);
    result=cleared?(last_throw==10?STRIKE:SPARE):(gutter?GUTTER:(hit?HIT:MISS));
    remaining=roll(&card,last_throw)?1023:(rack&~hit_mask);
    phase=IMPACT;begin=now;
    if(hit) chime(cleared?4:3);
}
static unsigned flight_ms(void){return 500u+3u*(100-power);}
void bowl_tick(unsigned ms){
    init();now=ms;
    unsigned age=now-begin;
    if(phase==CHARGE) power=charge(age);
    if(phase==FLIGHT && age>=flight_ms()) impact();
    else if(phase==IMPACT && age>=850){
        rack=remaining;hit_mask=0;power=26;aim=slide=0;
        phase=card.frame>=10?COMPLETE:AIM;begin=now;
    }
}
void bowl_key(int key,int held){
    init();
    if(key==56||key==184){alt=held;return;}
    if(key==29||key==157){
        if(held&&!ctrl&&(phase==AIM||phase==CHARGE)) release(90);
        ctrl=held;return;
    }
    if(key==57||key==28||key==156){
        if(held&&!down) press();
        down=held;
        return;
    }
    if(!held)return;
    if(key==19){reset();return;}
    if(phase!=AIM&&phase!=CHARGE)return;
    int dir=(key==32||key==205||key==77)-(key==30||key==203||key==75);
    if(alt){
        int next=limit(slide+dir*8,-80,80);
        aim=limit(aim+next-slide,-96,96);
        slide=next;
    }else aim=limit(aim+dir*8,-96,96);
}
void bowl_mouse(int x,int y,int buttons){
    init();
    if((phase==AIM||phase==CHARGE)&&x>=0&&x<720&&y>=123&&y<308&&x!=last_mouse_x){
        int half=88+(limit(y,152,306)-152)*11/10;
        aim=slide=limit((x-360)*86/half,-96,96);
    }
    last_mouse_x=x;
    if((buttons&1)&&!mouse&&x>=0&&x<720&&y>=0&&y<450) press();
    mouse=buttons&1;
}
int bowl_score(void){init();return card.score;}

#define SKY 0x0b1024
#define INK 0x11162b
#define WHITE 0xfff8dd
#define FOG 0x9babc6
#define GOLD 0xffcb50
#define MINT 0x61f6c8
#define ROSE 0xff6e60
static unsigned mix(unsigned a,unsigned b,int n,int d){
    unsigned v=0;
    for(int i=0;i<24;i+=8){
        int x=(a>>i)&255,y=(b>>i)&255;
        v|=(unsigned)(x+(y-x)*n/d)<<i;
    }
    return v;
}
static void middle(int x,int y,const char*s,int h,unsigned c){
    text(x-width(s,h)/2,y,s,h,c);
}
static void number(int x,int y,int n,int size,unsigned color){
    char s[6];s[5]=0;
    int i=5;
    do{s[--i]='0'+n%10;n/=10;}while(n&&i>0);
    middle(x,y,s+i,size,color);
}
static void rocket(int x,int y){
    line(x-11,y+4,x+5,y-2,0xffbd73);
    line(x-4,y+2,x+5,y-1,0xffffce);
    circle(x+6,y-2,1,WHITE);
}
static void sky(void){
    /* Ochre horizon, two ridges, distant refinery and orbiting planet. */
    for(int y=0;y<154;y++)
        rect(0,y,720,1,y<76?mix(0x131632,0x513368,y,76):mix(0x513368,0xfc7460,y-76,78));
    for(int i=0;i<140;i++){
        int x=(i*157+107)%718,y=(i*i*17+i*33+1)%101;
        rect(x,y,1+i%2,1,i%5==0?0xffddaf:0x7a6da1);
    }
    circle(545,91,40,0xc68193);
    circle(545,92,39,0xffc884);
    circle(550,98,36,0xf38b65);
    circle(558,104,31,0xcb5a61);
    circle(559,96,9,0xaf475c);circle(539,113,5,0xaf475c);
    circle(573,81,3,0xbf505d);circle(562,110,4,0xab4656);
    for(int i=0;i<3;i++){
        line(489,111+i,601,72+i,i==0?0xffe09e:0xff9363);
        line(492,108+i,512,101+i,0xfe9969);
    }
    rocket(278,63);rocket(196,78);
    for(int i=0;i<720;i++){
        int d=abs_i(i-360);
        int y=138-abs_i(i%87-44)/3-abs_i((i+40)%131-65)/4-d/28;
        rect(i,y,1,153-y,0x87405b);
        int z=142-abs_i((i+75)%148-74)/5-d/11;
        rect(i,z,1,154-z,0x4d325b);
    }
    for(int j=0;j<2;j++){
        int x=j?611:37;
        for(int k=0;k<5;k++){
            int yt=129-((3+17*k+j*13)%27);
            rect(x+k*16,yt,12,154-yt,0x2b2748);
            rect(x+k*16+5,yt-9,3,9,0x2b2748);
            rect(x+k*16+5,yt-10,3,2,ROSE);
            rect(x+k*16+2,yt+4,4,2,0xf4a968);
        }
    }
    rect(0,143,720,12,0x25203e);
    rect(0,143,720,2,0xfe8c68);
    for(int x=0;x<720;x+=21)rect(x,148,14,2,x%2?GOLD:0xe64e4b);
}
static void arena(void){
    sky();
    for(int y=154;y<308;y++){
        int t=y-154,w=88+11*t/10, side=w/7, hue=t<80?0x834254:0x412e56;
        rect(0,y,720,1,0x171d38);
        int x=360-w;
        for(int m=0;m<2;m++){
            int a=m?360+w:x-side;
            rect(a,y,side,1,0x242342);
            rect(m?a+side:a-6,y,6,1,hue);
            rect(m?a+side-1:a-2,y,3,1,0xff835c);
            int beam=360+(m?1:-1)*(w+side+14+t);
            if(beam>=0&&beam<=715)rect(beam,y,5,1,0x75436b);
        }
        unsigned base=t<76?mix(0xffb572,0xe57954,t,76):mix(0xe57954,0x873c54,t-76,78);
        rect(x,y,w*2,1,base);
        for(int j=-5;j<=5;j++){
            int dx=360+w*j/6;
            if(j%2)rect(dx,y,w/6,1,mix(base,0x5b284f,1,8));
            rect(dx,y,1,1,mix(base,0x722545,1,4));
        }
        rect(360-w-1,y,3,1,0xffd690);
        rect(360+w-2,y,3,1,0xffd690);
    }
    for(int k=-2;k<=2;k++){
        int x=360+k*44,y=225+abs_i(k)*4;
        for(int j=0;j<6;j++)rect(x-j,y+j,j*2+1,1,0x833950);
    }
    for(int t=0;t<14;t++){
        int y=188+t*8,x=360+(aim*(13-t)+slide*t)*(120+t*9)/(86*13);
        if(phase==AIM||phase==CHARGE){
            rect(x-1,y,3,4,aim<-81||aim>81?ROSE:0xfff3b0);
        }
    }
}
static void pin(int x,int y,int r,int toss){
    if(!toss){
        roundrect(x-r-2,y-2,2*r+6,5,2,0x743651);
    }
    /* Two red bands and a warm rim on the right edge. */
    roundrect(x-r,y-r*2,r*2,r*2,r-1,0x692d4a);
    rect(x-r/2,y-3*r,r,15,0x692d4a);
    circle(x,y-r*3,r-2,0x692d4a);
    roundrect(x-r+1,y-r*2+1,r*2-2,r*2-2,r-2,0xf0cbbb);
    rect(x-r/2+1,y-3*r+1,r-2,14,WHITE);
    circle(x,y-3*r,r-3,WHITE);
    roundrect(x-r+2,y-r*2+1,r+1,r*2-3,3,WHITE);
    rect(x-r/2,y-r*3+3,r,2,0xe44639);
    rect(x-r/2,y-r*3+6,r,2,0xd73642);
}
static void barrel(int x,int y,int s){
    /* A wheeled radioactive barrel athlete in brass crown and goggles.
       Each rectangle is in a 40 by 46 drawing grid. */
#define BOX(a,b,w,h,c) do{rect(x+((a)-20)*s/40,y+((b)-46)*s/40,((w)*s+39)/40,((h)*s+39)/40,c);}while(0)
    BOX(7,38,10,7,INK); BOX(24,38,10,7,INK);
    BOX(4,42,11,4,0xf7b14d); BOX(26,42,11,4,0xf7b14d);
    BOX(3,13,34,26,INK);BOX(6,10,28,32,INK);BOX(5,12,30,27,0x126660);
    BOX(7,12,21,27,0x21ae91);BOX(9,12,10,25,0x5be6ae);BOX(8,11,22,3,0xc2ce71);
    BOX(3,15,34,4,0x111e36);BOX(4,15,30,2,0x506574);
    BOX(3,34,34,4,0x151f38);BOX(4,34,30,2,0x526978);
    BOX(27,19,3,14,0x197368);
    BOX(6,20,28,9,INK);BOX(8,21,10,5,WHITE);BOX(22,21,10,5,WHITE);
    BOX(14,22,3,5,INK);BOX(23,22,3,5,INK);
    BOX(16,30,8,2,INK);BOX(22,29,3,2,INK);
    BOX(9,5,22,6,INK);BOX(10,6,20,4,GOLD);
    BOX(9,2,4,6,GOLD);BOX(18,0,4,7,GOLD);BOX(27,2,4,6,GOLD);
    BOX(19,6,3,3,ROSE);BOX(10,6,4,2,WHITE);
    BOX(0,26,5,8,INK);BOX(35,26,5,8,INK);
    BOX(0,26,4,5,WHITE);BOX(36,26,4,5,WHITE);
#undef BOX
}
static void action(void){
    unsigned age=now-begin;
    int t=(phase==IMPACT)?limit((int)age,0,700):0;
    for(int i=9;i>=0;i--){
        if(!(rack&(1<<i)))continue;
        int x=360+px[i], y=188-10*row[i];
        if(hit_mask&(1<<i)){
            if(t>360) continue;
            x+=((i%2)?1:-1)*t*(i+3)/35;
            y-=t*(360-t)*(i%3+2)/2300;
        }
        pin(x,y,9-row[i],t&&((hit_mask>>i)&1));
    }
    if(phase==AIM||phase==CHARGE||phase==FLIGHT){
        int a=phase==FLIGHT?limit((int)age*1000/(int)flight_ms(),0,1000):0;
        int y=299-110*a/1000,x=360+(aim*a+slide*(1000-a))*(236-110*a/1000)/(86*1000);
        int size=47-26*a/1000;
        roundrect(x-size/2-3,y-2,size+7,6,3,0x732e54);
        if(phase==CHARGE) y-=power/25;
        if(phase==FLIGHT)y-=a*(1000-a)/40000;
        barrel(x,y,size);
    }
    if(phase==IMPACT){
        if(result==STRIKE||result==SPARE){
            for(int k=0;k<34;k++){
                int x=360+t*(k*31%163-81)/260;
                int y=177+t*(t-550+k%5*28)/640;
                if(y>=52&&y<304)rect(x,y,k%5+2,5,k%2?MINT:GOLD);
            }
        }
        const char*msg=result==STRIKE?"STRIKE!":result==SPARE?"SPARE!":
            result==GUTTER?"GUTTER":result==MISS?"MISS":"PINS DOWN";
        roundrect(260,211,200,47,12,INK);
        if(result==HIT){
            number(292,220,last_throw,22,MINT);
            middle(379,222,msg,18,WHITE);
        }else middle(360,218,msg,25,result==STRIKE?GOLD:WHITE);
    }
    if(phase==COMPLETE){
        roundrect(195,164,330,120,15,INK);
        middle(360,175,card.score==300?"PERFECT GAME":"FINAL SCORE",18,GOLD);
        number(360,201,card.score,34,WHITE);
        middle(360,250,"SPACE   Play again",15,MINT);
    }
}
static void card_draw(void){
    rect(0,308,720,142,SKY);
    for(int f=0;f<10;f++){
        int x=15+69*f;int on=f==card.frame;
        roundrect(x,318,65,68,6,on?0x234455:0x1d2742);
        if(on)roundrect(x+13,318,39,3,1,MINT);
        number(x+32,322,f+1,11,on?MINT:FOG);
        line(x+7,359,x+57,359,on?0x37655f:0x323b58);
        int cells=f<9?2:3;
        for(int j=0;j<cells;j++){
            int a=x+(cells==2?21:13)+j*(cells==2?22:19);
            if(j<card.n[f]){
                char str[2]={mark(f,j),0};
                middle(a,338,str,14,str[0]=='X'?GOLD:WHITE);
            }else if(on&&j==card.n[f])rect(a-4,352,8,2,MINT);
        }
        if(card.total[f]>=0)number(x+32,362,card.total[f],15,on?MINT:WHITE);
    }
    /* The final 12 percent of the meter is the hot zone. */
    text(15,399,"POWER",12,FOG);
    number(89,396,power,15,phase==CHARGE?GOLD:WHITE);
    roundrect(15,424,183,9,3,0x2c3856);
    roundrect(15,424,power*183/100,9,3,power>=88?GOLD:MINT);
    rect(175,420,2,17,WHITE);rect(176,420,20,2,GOLD);
    if(phase==CHARGE)text(230,400,"SPACE   Launch in gold",17,GOLD);
    else if(phase==FLIGHT)text(230,400,"Barrel inbound",17,WHITE);
    else if(phase==IMPACT)text(230,400,"Rack report",17,WHITE);
    else if(phase==COMPLETE)text(230,400,"SPACE   New game",17,GOLD);
    else text(230,400,"SPACE   Start swing",17,MINT);
    text(230,425,"A / D   Aim     Alt + arrows   Slide",12,FOG);
    text(484,413,"Ctrl   Quick roll",13,FOG);
    text(620,413,"R   Restart",13,FOG);
}
void bowl_draw(void){
    init();arena();action();card_draw();
    text(18,10,"BARREL BOWL",25,WHITE);
    text(19,43,"PHOBOS LANES   /   01",12,GOLD);
    roundrect(283,14,154,33,14,SKY);
    text(299,23,"FRAME",11,FOG);
    number(359,20,card.frame<10?card.frame+1:10,16,WHITE);
    text(378,23,"BALL",11,FOG);
    number(418,20,card.frame<10?card.n[card.frame]+1:card.n[9],16,MINT);
    text(586,21,"SCORE",13,FOG);
    number(672,11,card.score,26,GOLD);
}
