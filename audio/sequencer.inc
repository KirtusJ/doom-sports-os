// The house band. Read-only SMF 0/1 and MUS scores, 10 ms note quantization.
// This is an original small instrument bank, not General MIDI patch emulation.
enum { TRACKS=48, POLY=12 };
typedef struct {
    const u8 *p,*end;
    u32 due;
    int running;
} Track;
static struct {
    const u8 *raw;
    unsigned length, count, tempo, ppq;
    u64 phase;
    int mus,loop;
    Track track[TRACKS];
    int level[16], pan[16], patch[16], attack[16];
} song;
typedef struct {
    u32 phase,step,random,age;
    int channel,number,patch,strength,release,drum,pan;
} Key;
static Key keys[POLY];
static const u32 first_octave[12]={
  731558,775059,821146,869974,921705,976513,
  1034579,1096099,1161276,1230329,1303488,1380998
};
static void start_key(int channel,int number,int volume) {
    unsigned best=0;
    for (unsigned i=0;i<POLY;++i) {
        if (!keys[i].strength){best=i;break;}
        if (keys[i].age>keys[best].age) best=i;
    }
    Key *k=&keys[best];
    int drum=channel==(song.mus?15:9);
    int freq=drum ? 34+(number%15) : number;
    *k=(Key){.channel=channel,.number=number,
            .patch=song.patch[channel],
            .pan=song.pan[channel]-64,
            .strength=volume*song.level[channel]/20,
            .step=first_octave[freq%12]<<(freq/12),.drum=drum,
            .random=230042u+number};
}
static void stop_key(int channel,int number) {
    for (unsigned i=0;i<POLY;++i) {
        Key *k=&keys[i];
        if (k->strength && k->channel==channel && (number<0 || number==k->number))
            k->release=1;
    }
}
static void midi_command(int op,int ch,int a,int b) {
    switch(op) {
    case 9: if (b) {start_key(ch,a,b);break;}
            /* fall through */
    case 8: stop_key(ch,a); break;
    case 11:
        if (a==7) song.level[ch]=b;
        if (a==10) song.pan[ch]=b;
        if (a==120 || a==123) stop_key(ch,-1);
        break;
    case 12: song.patch[ch]=a;break;
    }
}

static unsigned big16(const u8 *p) {return p[0]*256u+p[1];}
static unsigned big32(const u8 *p) {return big16(p)*65536u+big16(p+2);}
static int vlq(Track *tr) {
    int x=0;
    for(int k=0;k<4 && tr->p<tr->end;++k) {
        int b=*tr->p++;
        x=128*x+(b&127);
        if (!(b&128)) return x;
    }
    return -1;
}
static int midi(Track *tr) {
    if (tr->p>=tr->end) return 0;
    if (*tr->p&128)tr->running=*tr->p++;
    if (tr->running<128) return 0;
    int op=tr->running>>4, ch=tr->running&15;
    if (op==15) {
        int tag=-1;
        if (ch==15 && tr->p<tr->end) tag=*tr->p++;
        else if (ch!=0 && ch!=7) return 0;
        int size=vlq(tr);
        if (size<0 || size>tr->end-tr->p || tag==47) return 0;
        if (tag==81 && size==3) {
            unsigned tempo=big16(tr->p)*256u+tr->p[2];
            song.tempo=clamp((int)tempo,10000,16777215);
        }
        tr->p+=size;
        tr->running=0;
    }else {
        int a,b=0;
        if (tr->p==tr->end || (a=*tr->p++)>=128) return 0;
        if (op!=12 && op!=13 && (tr->p==tr->end || (b=*tr->p++)>=128)) return 0;
        midi_command(op,ch,a,b);
    }
    int wait=vlq(tr);
    if (wait<0) return 0;
    tr->due=(unsigned)wait;
    return 1;
}
static int mus(Track *tr) {
    if (tr->end-tr->p<2) return 0;
    int type=*tr->p++,chan=type&15;
    int a=*tr->p++;
    switch((type>>4)&7) {
    case 0:stop_key(chan,a&127);break;
    case 1:
        if (a&128) {
            if (tr->p==tr->end) return 0;
            song.attack[chan]=*tr->p++&127;
        }
        midi_command(9,chan,a&127,song.attack[chan]);
        break;
    case 2:break;
    case 3:if (a==10 || a==11)stop_key(chan,-1);break;
    case 4:{
        if (tr->p==tr->end)return 0;
        int b=*tr->p++&127;
        if (a==0)song.patch[chan]=b;
        if (a==3)song.level[chan]=b;
        if (a==4)song.pan[chan]=b;
        break;
    }
    default:return 0;
    }
    int wait=(type&128)?vlq(tr):0;
    if (wait<0)return 0;
    tr->due=(unsigned)wait;
    return 1;
}
static int restart(void) {
    const u8 *data=song.raw;
    unsigned n=song.length;
    if (!data || n<14) return 0;
    for (int i=0;i<16;++i) {
        song.level[i]=100;
        song.patch[i]=0;
        song.attack[i]=100;
        song.pan[i]=64;
    }
    for (int i=0;i<POLY;++i) keys[i].strength=0;
    song.phase=0;
    song.mus=big32(data)==0x4d55531a;
    if (song.mus) {
        u32 len=word(data+4),off=word(data+6);
        if (off>n || len>n-off || !len) return 0;
        song.count=1;
        song.ppq=140;
        song.tempo=1000000;
        song.track[0]=(Track){.p=data+off,.end=data+off+len};
        return 1;
    }
    if (big32(data)!=0x4d546864 || big32(data+4)!=6 || big16(data+8)>1) return 0;
    song.count=big16(data+10);
    song.ppq=big16(data+12);
    song.tempo=500000;
    if (!song.ppq || song.ppq>=32768 || !song.count || song.count>TRACKS) return 0;
    unsigned at=14;
    for (unsigned j=0;j<song.count;++j) {
        if (n-at<8 || big32(data+at)!=0x4d54726b) return 0;
        unsigned len=big32(data+at+4);at+=8;
        if (len>n-at) return 0;
        Track *t=&song.track[j];
        *t=(Track){.p=data+at,.end=data+at+len};
        int wait=vlq(t);
        if (wait<0) return 0;
        t->due=(unsigned)wait;
        at+=len;
    }
    return 1;
}
void os_music(const u8 *p,unsigned n,int loop) {
    song.raw=p;song.length=n;song.loop=loop;
    if (!restart()) {song.raw=0;song.count=0;return;}
    logline(song.mus?"AC97 score MUS\n":"AC97 score MIDI\n");
}
static void clock_music(void) {
    // Budget per block bounds work on damaged streams, including zero deltas.
    int budget=1024;
    for (;;) {
        unsigned delta=0xffffffffu;
        for (unsigned i=0;i<song.count;++i) {
            Track *tr=&song.track[i];
            if (!tr->p) continue;
            while (!tr->due) {
                if (--budget==0) {song.raw=0;return;}
                if (!(song.mus?mus(tr):midi(tr))) {tr->p=0;break;}
            }
            if (tr->p && tr->due<delta)delta=tr->due;
        }
        if (delta==0xffffffffu) {
            if (!song.loop || !restart()) song.raw=0;
            return;
        }
        if ((u64)delta*song.tempo>song.phase) break;
        song.phase-=(u64)delta*song.tempo;
        for (unsigned i=0;i<song.count;++i)
            if (song.track[i].p) song.track[i].due-=delta;
    }
    song.phase+=10000u*song.ppq;
}
static int sineish(u32 t) {
    int q=(int)((t>>16)&32767);
    int v=(q*(32768-q))>>14;
    return (t&0x80000000u)?-v:v;
}
static void synth(void) {
    if (!game_active || !song.raw) return;
    clock_music();
    if (!song.raw)return;
    for (unsigned i=0;i<POLY;++i) {
        Key *k=&keys[i];
        if (!k->strength) continue;
        int family=k->patch>>3;
        int gain=k->strength;
        int end=k->release?0:gain;
        if (k->drum && k->age>=4800)end=0;
        if (family<4 && k->age>9600) {gain/=2;end/=2;}
        for (int j=0;j<FRAMES;++j) {
            int s=sineish(k->phase);
            if (k->drum) {
                k->random=k->random*1664525u+1013904223u;
                int noise=(int)(k->random>>17)-16384;
                s=(k->number<=36?s:noise)*(5280-(int)k->age-j)/5280;
            } else if (family==3 || family==4 || family==7) {
                s+=sineish(k->phase*3u)/3;
            } else if (family!=5) {
                s+=sineish(k->phase*2u)/4;
            }
            int amp=gain+(end-gain)*j/FRAMES;
            if (!k->age && j<120)amp=amp*j/120;
            int x=s*amp/16384;
            mix[2*j]+=x*(128-k->pan)/128;
            mix[2*j+1]+=x*(128+k->pan)/128;
            k->phase+=k->step;
        }
        k->age+=FRAMES;
        if (!end || k->age>RATE*30) k->strength=0;
    }
}
