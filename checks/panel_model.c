/*
 * Host-only independent reference. Keep front-to-back lists and per-window
 * attributes. This test does not use the guest's rank operations or policy
 * interpreter to construct expected states. We inject valid states directly
 * to exercise orderings that are uncommon in operator traces.
 */
#include "kernel.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

typedef struct {
    unsigned char order[5];  /* most recent first, including hidden items */
    unsigned char open[6], hidden[6], big[6];
    unsigned char quiet, background;
} Desktop;

static void apply(Desktop *d,int a,int w) {
    if(a==5) d->quiet=!d->quiet;
    if(a==6) d->background=d->background==2 ? 0:d->background+1;
    if(!w) return;
    if(a==1||a==4) {
        int j=0;
        while(d->order[j]!=w) j++;
        memmove(d->order+1,d->order,(size_t)j);
        d->order[0]=w;
        if(a==4) d->big[w]=d->hidden[w] || !d->big[w];
        d->hidden[w]=0;
        d->open[w]=1;
    } else if(a==2) {
        d->open[w]=d->hidden[w]=d->big[w]=0;
    } else if(a==3 && d->open[w]) d->hidden[w]=1;
}

static Kernel expected(const Desktop *d) {
    Kernel k={0};
    k.muted=d->quiet; k.wall=d->background;
    for(int j=0;j<5;j++) {
        int w=d->order[j];
        k.z[w]=j;
        if(!d->open[w]) continue;
        if(d->hidden[w]) k.mode[w]=d->big[w]?4:1;
        else {
            k.mode[w]=d->big[w]?3:2;
            k.visible[w]=1;
            if(!k.focus) k.focus=w;
        }
    }
    if(k.focus) k.run[k.focus]=1;
    k.music=k.focus==2&&!d->quiet;
    return k;
}

static void verify(Desktop *d,int a,int w) {
    Kernel k=expected(d);
    if(!memcmp(&panel,&k,sizeof k)) return;
    fprintf(stderr,"action %d target %d: focus %d expected %d, mode %d expected %d\n",
            a,w,panel.focus,k.focus,panel.mode[w],k.mode[w]);
    for(unsigned i=0;i<sizeof k;i++)
        if(((U*)&k)[i]!=((U*)&panel)[i]) fprintf(stderr,"field byte %u got %d expected %d\n",
            i,((U*)&panel)[i],((U*)&k)[i]);
    exit(7);
}

static void drive(Desktop *d,int a,int w) {
    apply(d,a,w);
    event(a,w);
    verify(d,a,w);
}

static unsigned long visited,edges;
static void permute(Desktop d,int index) {
    if(index<5) {
        for(int i=index;i<5;i++) {
            Desktop sub=d;
            sub.order[index]=d.order[i]; sub.order[i]=d.order[index];
            permute(sub,index+1);
        }
        return;
    }
    for(int flags=0;flags<3125;flags++) {
        int bits=flags;
        for(int i=1;i<=5;i++,bits/=5) {
            int mode=bits%5;
            d.open[i]=mode>0;
            d.hidden[i]=mode==1||mode==4;
            d.big[i]=mode==3||mode==4;
        }
        /* Rotate the two settings through the product, not a full cross. */
        d.quiet=visited%2; d.background=visited%3;
        Kernel initial=expected(&d);
        for(int a=0;a<=6;a++) {
            int global=a==0||a>4;
            for(int w=global?0:1;w<=(global?0:5);w++) {
                Desktop next=d; panel=initial;
                drive(&next,a,w); edges++;
            }
        }
        visited++;
    }
}

static void check_step(enum Op op,int q,int x,unsigned want) {
    unsigned got=emperor_step(op,q,x);
    if(got!=want) {
        fprintf(stderr,"policy %d, seed %d, input %d: got %u expected %u\n",op,q,x,got,want);
        exit(8);
    }
}

static void check_io(void) {
    /* Guest scan bytes for F1..F12; F11/F12 follow a gap in Set 1. */
    const unsigned char keys[]={59,60,61,62,63,64,65,66,67,68,87,88};
    const unsigned char action[]={0,0,0,0,0,0,0,4,5,6,3,2};
    for(int q=0;q<=5;q++) for(int x=0;x<256;x++) {
        int f=0;
        for(int i=0;i<12;i++) if(keys[i]==x) f=i+1;
        check_step(SHORTCUT,q,x,f>7 ? 8:f);
        check_step(ACCELERATOR,q,x,f?action[f-1]:0);
        check_step(DISPATCH,q,x,q+((!f&&(q==2||q==3))?8:0));
        int capacity=q==2?3:(q==3?1:0);
        check_step(QUOTA,q,x,x<capacity?x:capacity);
        check_step(CHANNEL,q,x,q+(q==2&&!x?8:0));
    }
    puts("PASS shortcuts, accelerators, dispatch, quotas and audio, 6 focus states x 256 bytes each");
}

int main(int argc,char **argv) {
    (void)argv;
    Desktop start={.order={1,2,3,4,5}};
    init_policy();
    apply(&start,1,1);
    verify(&start,1,1);
    drive(&start,3,1); /* Same first command for the positive and negative images. */
    if(argc>1) return 0;
    check_io();
    uint32_t r=0xdec21031;
    for(int i=0;i<50000;i++) {
        r=r*1664525u+1013904223u;
        int a=(r>>24)%7, w=a>=1&&a<=4 ? 1+(int)((r>>12)%5):0;
        drive(&start,a,w);
    }
    puts("PASS 50000 seeded sequential commands after initial minimize");
    permute(start,0);
    if(visited!=375000||edges!=8625000) return 9;
    printf("PASS %lu z-order/mode snapshots x 23 action/target pairs = %lu transitions\n",visited,edges);
    puts("Mute and background vary by snapshot; not crossed exhaustively.");
    return 0;
}
