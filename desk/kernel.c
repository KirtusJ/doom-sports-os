/* The fixed binding transports wire values. Every policy is an Emperor call.
   The host supplies event targets, action codes and elapsed-time budgets. */
#include "kernel.h"
typedef Word Fn(const U*,unsigned,U,const U*);
extern const struct Program {Fn *entry;const U *rows;} functions[];
Kernel panel;
unsigned calls;
// State + 8 * number of emitted events. Bounded internal slices only.
unsigned emperor_fold(enum Op op,int seed,const U *data,unsigned n){
    ++calls;
    const struct Program *p=&functions[op];
    Word v=p->entry(data,n,seed,p->rows);
    return (unsigned)(v>>32)|((unsigned)v<<3);
}
unsigned emperor_step(enum Op op,int seed,int byte){
    const U slice=(U)byte;
    return emperor_fold(op,seed,&slice,1);
}
#define Q(o,s,x) (emperor_step(o,s,x)&7)
#define E(o,s,x) (emperor_step(o,s,x)>>3)
static U pick(U b,U x,U y){
    unsigned a=Q(PASS,x,b), d=Q(BLOCK,y,b);
    return Q(UNION,a,d);
}
void event(int action,int target){
    Kernel n=panel;
    U rank=7,leader=0;
    U up=Q(PASS,E(MAY_RAISE,0,action),target);
    for(int i=1;i<=5;i++){
        U a=Q(PASS,action,E(SAME,i,target));
        n.mode[i]=Q(WINDOW,panel.mode[i],a);
        n.visible[i]=E(SHOWN,n.mode[i],0);
        n.z[i]=pick(up,Q(RAISE,panel.z[i],panel.z[target]),panel.z[i]);
        rank=Q(FRONT,rank,Q(VISIBLE_RANK,n.z[i],n.visible[i]));
    }
    for(int i=1;i<=5;i++){
        U match=E(SAME,rank,n.z[i]);
        leader=Q(UNION,leader,Q(PASS,i,match));
    }
    n.focus=leader;
    for(int i=1;i<=5;i++)n.run[i]=E(RUN,i,leader);
    n.muted=Q(SWITCH,n.muted,E(MUTE_KEY,0,action));
    n.wall=Q(MODE,n.wall,action);
    n.music=E(CHANNEL,leader,n.muted);
    panel=n;
}
void init_policy(void){
    panel=(Kernel){0};
    for(int i=1;i<=5;i++)panel.z[i]=i-1;
    event(1,1);
}
