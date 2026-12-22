/* Narrow x86-64 runtime for the embedded DoomGeneric code. GPL-2.0-or-later.
 * Implements only the libc cases consumed by this build. No system calls. */
#include <stdio.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "bridge.h"
extern void port_exit(int status);
void exit(int status){port_exit(status);__builtin_unreachable();}
int * __errno_location(void){static int n;return &n;}
int mkdir(const char*p,unsigned mode){return 0;}
int abs(int x){return x<0?-x:x;}
double fabs(double x){return x<0?-x:x;}
void *memset(void*d,int v,size_t n){unsigned char *p=d;while(n--)*p++=v;return d;}
void *memcpy(void*d,const void*s,size_t n){
    void *base=d;
    __asm__ volatile("rep movsb":"+D"(d),"+S"(s),"+c"(n)::"memory");
    return base;
}
size_t strlen(const char*s){const char*p=s;while(*p)p++;return p-s;}
char *strncpy(char*d,const char*s,size_t n){char *b=d;while(n--)*d++=*s?*s++:0;return b;}
char *strchr(const char*s,int v){for(;;s++){if(*s==v)return(char*)s;if(!*s)return NULL;}}
char *strrchr(const char*s,int v){const char*p=NULL;do{if(*s==v)p=s;}while(*s++);return(char*)p;}
int toupper(int c){return c>='a'&&c<='z'?c-32:c;}
const int **__ctype_toupper_loc(void) {
    static int buf[384]; static const int *p;
    if(!p){for(int i=-128;i<256;i++)buf[i+128]=toupper(i);p=buf+128;}
    return &p;
}
int strncmp(const char*a,const char*b,size_t n){
    while(n--){int d=(unsigned char)*a-(unsigned char)*b;if(d||!*a)return d;a++;b++;}return 0;
}
int strncasecmp(const char*a,const char*b,size_t n){
    while(n--){int d=toupper((unsigned char)*a)-toupper((unsigned char)*b);if(d||!*a)return d;a++;b++;}return 0;
}
int strcmp(const char*a,const char*b){return strncmp(a,b,SIZE_MAX);}
int strcasecmp(const char*a,const char*b){return strncasecmp(a,b,SIZE_MAX);}
char *strstr(const char*a,const char*b){
    size_t n=strlen(b);while(*a){if(!strncmp(a,b,n))return(char*)a;a++;}return n?NULL:(char*)a;
}
static int number(const char*s,unsigned radix,int *ok){
    while(*s==' '||*s=='\t')s++;
    int neg=(*s=='-');if(neg||*s=='+')s++;
    unsigned v=0;*ok=0;
    for(;*s;s++){unsigned c=toupper(*s);if(c>='A'&&c<='F')c=c-'A'+10;else if(c>='0'&&c<='9')c-='0';else break;
        if(c>=radix)break;*ok=1;v=v*radix+c;}
    return neg?-v:v;
}
int atoi(const char*s){int ok;return number(s,10,&ok);}
double atof(const char*s){return atoi(s);}
int sscanf(const char*s,const char*f,...){
    while(*f==' ')f++;while(*s==' ')s++;
    while(*f&&*f!='%'){if(*s++!=*f++)return 0;}
    if(!*f++)return 0;
    int ok,n=number(s,*f=='x'?16:*f=='o'?8:10,&ok);
    if(ok){va_list ap;va_start(ap,f);*va_arg(ap,int*)=n;va_end(ap);}
    return ok;
}
/* Boundary tags with adjacent free-block coalescing. */
typedef struct Block {size_t n; int taken;struct Block*next,*prev;} Block;
static unsigned char heap[24*1024*1024] __attribute__((aligned(16)));
static Block*head;
void *malloc(size_t n){
    if(n>sizeof heap)return NULL;
    if(!head){head=(Block*)heap;head->n=sizeof heap-sizeof(Block);}
    n=n?(n+15)&~(size_t)15:16;
    for(Block*b=head;b;b=b->next)if(!b->taken && b->n>=n){
        if(b->n>=n+sizeof(Block)+16){
            Block *r=(Block*)((char*)(b+1)+n);
            *r=(Block){b->n-n-sizeof(Block),0,b->next,b};
            if(b->next)b->next->prev=r;
            b->next=r;b->n=n;
        }
        b->taken=1;return b+1;
    }
    return NULL;
}
static void merge(Block*b){
    Block*r=b->next;
    if(r&&!r->taken){b->n+=sizeof(Block)+r->n;b->next=r->next;if(b->next)b->next->prev=b;}
}
void free(void*p){if(!p)return;Block*b=(Block*)p-1;b->taken=0;merge(b);if(b->prev&&!b->prev->taken)merge(b->prev);}
void *calloc(size_t n,size_t s){if(s&&n>SIZE_MAX/s)return NULL;void*p=malloc(n*s);return p?memset(p,0,n*s):NULL;}
void *realloc(void*p,size_t n){if(!p)return malloc(n);Block*b=(Block*)p-1;if(b->n>=n)return p;
    void*r=malloc(n);if(r){memcpy(r,p,b->n);free(p);}return r;}
char *strdup(const char*s){size_t n=strlen(s)+1;char*d=malloc(n);return d?memcpy(d,s,n):NULL;}
/* Local formats used for lump names, save names and diagnostic lines. */
int vsnprintf(char*d,size_t cap,const char*f,va_list ap){
    size_t pos=0;
#define PUTC(v) do{char z=(v);if(pos+1<cap)d[pos]=z;pos++;}while(0)
    while(*f){
        if(*f!='%'){PUTC(*f++);continue;}
        f++;int left=*f=='-';if(left)f++;
        int zero=*f=='0',width=0,prec=-1,l=0;
        while(*f>='0'&&*f<='9')width=width*10+*f++-'0';
        if(*f=='.'){f++;prec=0;while(*f>='0'&&*f<='9')prec=prec*10+*f++-'0';}
        while(*f=='l'||*f=='z'){l=1;f++;}
        char mode=*f;if(!mode)break;f++;
        char tmp[40],*p=tmp+sizeof tmp;int n=0;const char *s;
        if(mode=='s'){
            s=va_arg(ap,const char*);if(!s)s="(null)";
            n=strlen(s);if(prec>=0&&prec<n)n=prec;
        }else if(mode=='c'){*--p=va_arg(ap,int);n=1;s=p;}
        else if(mode=='%'){*--p='%';n=1;s=p;}
        else if(mode=='f'){(void)va_arg(ap,double);s="0";n=1;}
        else {
            int neg=0;unsigned long v;
            if(mode=='d'||mode=='i'){long x=l?va_arg(ap,long):va_arg(ap,int);neg=x<0;v=neg?0UL-x:x;}
            else if(mode=='p')v=(uintptr_t)va_arg(ap,void*);
            else v=l?va_arg(ap,unsigned long):va_arg(ap,unsigned);
            int base=(mode=='x'||mode=='X'||mode=='p')?16:10;
            do{*--p=(mode=='X'?"0123456789ABCDEF":"0123456789abcdef")[v%base];v/=base;n++;}while(v);
            while(n<prec&&p>tmp+1){*--p='0';n++;}
            if(neg){*--p='-';n++;}
            s=p;
        }
        if(!left)while(width>n){PUTC(zero?'0':' ');width--;}
        for(int i=0;i<n;i++)PUTC(s[i]);
        if(left)while(width>n){PUTC(' ');width--;}
    }
    if(cap)d[pos<cap?pos:cap-1]=0;
    return pos;
#undef PUTC
}
int snprintf(char*d,size_t c,const char*f,...){va_list a;va_start(a,f);int n=vsnprintf(d,c,f,a);va_end(a);return n;}
FILE *stderr=(FILE*)1,*stdout=(FILE*)2;
int putchar(int x){os_putc(x);return x;}
int puts(const char*s){int n=0;while(*s){putchar(*s++);n++;}putchar('\n');return n+1;}
int vfprintf(FILE*h,const char*f,va_list a){
    char buf[512];int n=vsnprintf(buf,sizeof buf,f,a);
    if(h==stdout||h==stderr)for(char*p=buf;*p;p++)os_putc(*p);
    else fwrite(buf,1,strlen(buf),h);
    return n;
}
int fprintf(FILE*h,const char*f,...){va_list a;va_start(a,f);int n=vfprintf(h,f,a);va_end(a);return n;}
int printf(const char*f,...){va_list a;va_start(a,f);int n=vfprintf(stdout,f,a);va_end(a);return n;}
int fflush(FILE*h){return 0;}
/* One read-only IWAD and up to eleven volatile auxiliary files. */
typedef struct {char name[96];unsigned char*data;size_t size,cap;} File;
typedef struct {File*f;size_t pos;int wr;} Handle;
static File files[12];
static Handle handles[16];
void ram_start(const char*name){
    strncpy(files[0].name,name,95);files[0].data=(void*)doom_wad_start;
    files[0].size=wad_size();
}
FILE *fopen(const char*path,const char*mode){
    int wr=*mode=='w';File*f=NULL,*empty=NULL;
    if(!*path||strlen(path)>95)return NULL;
    for(int i=0;i<12;i++){
        if(!strcmp(path,files[i].name)){f=files+i;break;}
        if(!empty&&!files[i].name[0])empty=files+i;
    }
    if(!f&&wr)f=empty;
    if(!f||(wr&&f==files))return NULL;
    for(int i=0;i<16;i++)if(!handles[i].f){
        if(wr){strncpy(f->name,path,95);f->size=0;}
        handles[i]=(Handle){f,0,wr};return (FILE*)(handles+i);
    }
    return NULL;
}
int fclose(FILE*h){((Handle*)h)->f=NULL;return 0;}
long ftell(FILE*h){return ((Handle*)h)->pos;}
int fseek(FILE*h,long offset,int base){
    Handle*b=(Handle*)h;
    long pos=offset+(base==SEEK_CUR?b->pos:base==SEEK_END?b->f->size:0);
    if(pos<0||(size_t)pos>b->f->size)return -1;
    b->pos=pos;return 0;
}
size_t fread(void*p,size_t size,size_t count,FILE*h){
    Handle*b=(Handle*)h; File*f=b->f;if(!size)return 0;
    size_t limit=(f->size-b->pos)/size;if(count>limit)count=limit;
    if(count)memcpy(p,f->data+b->pos,size*count);b->pos+=size*count;return count;
}
size_t fwrite(const void*p,size_t size,size_t count,FILE*h){
    Handle*b=(Handle*)h;File*f=b->f;
    if(!size||!b->wr||count>(1048576-b->pos)/size)return 0;
    size_t n=b->pos+count*size;
    if(f->cap<n){size_t next=f->cap?f->cap:4096;while(next<n)next*=2;
        void*r=realloc(f->data,next);if(!r)return 0;f->data=r;f->cap=next;}
    if(count)memcpy(f->data+b->pos,p,count*size);b->pos=n;if(n>f->size)f->size=n;
    return count;
}
int remove(const char*name){for(int i=1;i<12;i++)if(!strcmp(name,files[i].name)){
    free(files[i].data);files[i]=(File){0};return 0;
}return -1;}
int rename(const char*a,const char*b){for(int i=1;i<12;i++)if(!strcmp(a,files[i].name)){
    strncpy(files[i].name,b,95);return 0;
}return -1;}
