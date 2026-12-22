#include "ops.h"
typedef unsigned char U;
typedef unsigned long long Word;
typedef struct {U mode[6],z[6],focus,muted,wall,visible[6],run[6],music;} Kernel;
extern Kernel panel;
extern unsigned calls;
unsigned emperor_fold(enum Op,int,const U*,unsigned);
unsigned emperor_step(enum Op,int,int);
void event(int action,int target);
void init_policy(void);
