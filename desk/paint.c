#include "gui.h"
// Surface and backdrop are both RGBA16. Blend in 16-bit code space.
// The legacy display adapter is the only mandatory 8-bit/channel boundary.
Pixel surface[H][W] __attribute__((aligned(4096)));
static Pixel mountains[H][W] __attribute__((aligned(4096)));
static int left,top,right,bottom;
int ox,oy;
static inline int hi(int a,int b){return a>b?a:b;}
static inline int lo(int a,int b){return a<b?a:b;}
static inline int absval(int x){return x<0?-x:x;}
static inline Pixel expand(Color c){return (Pixel){((c>>16)&255)*257,((c>>8)&255)*257,(c&255)*257,65535};}
static inline unsigned mix(unsigned a,unsigned b,unsigned t){
    return (a*(65535-t)+b*t+32767u)/65535;
}
static inline Pixel over(Pixel a,Pixel b,unsigned t){
    return (Pixel){mix(a.r,b.r,t),mix(a.g,b.g,t),mix(a.b,b.b,t),65535};
}
static inline void dot(int x,int y,Pixel p){
    if(x>=left && y>=top && x<right && y<bottom)surface[y][x]=p;
}
void viewport(int x,int y,int w,int h){
    ox=x;oy=y;left=hi(x,0);top=hi(y,0);right=lo(x+w,W);bottom=lo(y+h,H);
}
void flush(int x,int y,int w,int h){
    int x2=lo(W,x+w),y2=lo(H,y+h); x=hi(0,x); y=hi(0,y);
    publish64(x,y,x2,y2);
    unsigned *dst=pc_vram();if(!dst)return;
    for(int j=y;j<y2;j++){
        unsigned *d=dst+j*W+x;
        for(int i=x;i<x2;i++){
            Pixel v=surface[j][i];
            *d++=((unsigned)(v.r&0xff00)<<8)|(v.g&0xff00)|(v.b>>8);
        }
    }
}
void rect(int x,int y,int w,int h,Color c){
    x+=ox;y+=oy;
    int l=hi(left,x),r=lo(x+w,right),b=lo(y+h,bottom);
    Pixel v=expand(c);
    for(int j=hi(top,y);j<b;j++) for(int i=l;i<r;i++)surface[j][i]=v;
}
void glass(int x,int y,int w,int h,int rad,Color c,int alpha){
    if(w<=0||h<=0)return;
    x+=ox;y+=oy;
    Pixel v=expand(c);
    rad=lo(lo(h/2,w/2),rad);
    for(int j=hi(top,y);j<lo(bottom,y+h);j++){
        int dy=hi(0,rad-lo(j-y,y+h-1-j)),pad=0;
        if(dy)while((rad-pad)*(rad-pad)+dy*dy>rad*rad)pad++;
        int l=hi(left,x+pad),r=lo(x+w-pad,right);
        if(alpha==65535){for(int i=l;i<r;i++)surface[j][i]=v;}
        else for(int i=l;i<r;i++)surface[j][i]=over(surface[j][i],v,(unsigned)alpha);
    }
}
void tint(int x,int y,int w,int h,Color c,int alpha){glass(x,y,w,h,0,c,alpha);}
void roundrect(int x,int y,int w,int h,int r,Color c){glass(x,y,w,h,r,c,65535);}
void circle(int x,int y,int r,Color c){roundrect(x-r,y-r,r*2+1,r*2+1,r,c);}
void line(int x,int y,int X,int Y,Color c){
    int a=absval(X-x),b=-absval(Y-y),dx=x<X?1:-1,dy=y<Y?1:-1,err=a+b;
    Pixel v=expand(c);
    for(;;){
        dot(x+ox,y+oy,v);
        if(x==X&&y==Y)break;
        int e=err*2;
        if(e>=b){err+=b;x+=dx;}
        if(e<=a){err+=a;y+=dy;}
    }
}
typedef struct{unsigned offset;U adv,w,h; signed char dy;} Glyph;
extern const U font_data[];
static const Glyph *glyph(int sz,unsigned n){
    if(n<32||n>126)n='?';
    return ((const Glyph*)font_data)+96*lo(36,hi(9,sz))+n-32;
}
int width(const char*s,int size){int w=0;while(*s)w+=glyph(size,*s++)->adv;return w;}
void text(int x,int y,const char*s,int sz,Color c){
    Pixel ink=expand(c);
    x+=ox;y+=oy;
    while(*s){
        const Glyph*g=glyph(sz,*s++);const U*src=font_data+g->offset;
        for(int j=0;j<g->h;j++){
            int yy=j+y+g->dy;
            for(int i=0;i<g->w;i++){
                unsigned a=*src++;int xx=x+i;
                if(!a||xx<left||xx>=right||yy<top||yy>=bottom)continue;
                Pixel*p=&surface[yy][xx];*p=a==255?ink:over(*p,ink,a*257);
            }
        }x+=g->adv;
    }
}
void center(int x,int y,const char*s,int size,Color c){text(x-width(s,size)/2,y,s,size,c);}
void number(int x,int y,int n,int size,Color c){
    char s[14];int i=13;s[i]=0;unsigned v=n<0?-(unsigned)n:(unsigned)n;
    do{s[--i]='0'+v%10;v/=10;}while(v);
    if(n<0)s[--i]='-';
    text(x,y,s+i,size,c);
}
void sprite(int x,int y,int w,int h,const unsigned*p){
    x+=ox;y+=oy;
    int u=hi(left,x),end=lo(right,x+w);
    if(u>=end)return;
    for(int j=hi(top,y);j<lo(bottom,y+h);j++){
        const Color*row=p+320*((j-y)*200/h);
        if(w==640 && u==x && end==x+w){
            for(int i=0;i<320;i++)surface[j][x+i*2]=surface[j][x+i*2+1]=expand(row[i]);
        }else if(w==960&&u==x&&end==x+w){
            for(int i=0;i<320;i++)surface[j][x+i*3]=surface[j][x+i*3+1]=surface[j][x+i*3+2]=expand(row[i]);
        }else{
            for(int i=u;i<end;i++)surface[j][i]=expand(row[(i-x)*320/w]);
        }
    }
}
static unsigned rng(unsigned x){
    x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;return x^(x>>16);
}
static int wave(int x){
    int a=(x&1023)-512;
    return a*(512-absval(a))/128;
}
static int cliff(int k,int x){
    int h=490+49*k+(wave(x*1+229*k+201)*81)/512;
    for(int i=5;i<=145;i=i*2+3)
        h+=wave(x*i+721*k)/(i+3);
    return h;
}
void wallpaper(int theme){
    static const Color dawn[][9]={
        {0x1a1449,0x98478b,0xff7856,0xffcf82,0xff5925,0xffb649,0xb63d58,0x611e52,0x231636},
        {0x061638,0x164775,0x27c4c6,0xbef2d9,0x60e1d2,0xffebab,0x137497,0x22386b,0x111c3c},
        {0x240f36,0x593299,0xfe699c,0xffc5de,0xf95793,0xffcf6e,0x9e347e,0x452473,0x161139}
    };
    const Color*p=dawn[theme];
    for(int x=0;x<W;x++){
        int edge[4];for(int i=0;i<4;i++)edge[i]=cliff(i,x);
        for(int y=0;y<H;y++){
            int t=lo(590,y+absval(x-746)/8);
            Pixel v=over(expand(p[t/200]),expand(p[t/200+1]),(t%200)*329);
            int dx=x-812,dy=y-268,d=dx*dx+dy*dy;
            if(d<100000)v=over(v,expand(p[4]),(100000-d)/4);
            if(d<174*174){
                v=over(expand(p[5]),expand(p[4]),(dy+174)*188);
                if(dy>24&&((dy+5)%14<dy/19))v=over(v,expand(p[1]),(dy-20)*350);
            }else if(y<342 && (rng(1024*y+x)&511)==0)
                v=over(v,expand(0xfff5e3),45000-105*y);
            for(int k=0;k<4;k++)if(y>=edge[k]){
                int delta=y-edge[k];
                v=over(expand(p[6+lo(2,k)]),expand(k==3?0x090f23:p[8]),lo(65535,delta*390+10000*k));
                if(delta<3)v=over(v,expand(p[3]),(3-delta)*2900);
            }
            mountains[y][x]=v;
        }
    }
}
void background(void){
    void *d=surface;const void *s=mountains;unsigned long n=W*H;
    __asm__ volatile("rep movsq":"+D"(d),"+S"(s),"+c"(n)::"memory");
}
void graphics_test(void){
    Pixel a=over((Pixel){0,0,0,65535},expand(0xffffff),16640);
    Pixel b=over((Pixel){0,0,0,65535},expand(0xffffff),16641);
    os_print("RGBA16 sub-byte ");logn(a.r);pc_putc(' ');logn(b.r);pc_putc('\n');
}
