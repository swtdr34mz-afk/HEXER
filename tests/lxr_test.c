/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 swtdr34mz (HEXER)
 * The engine alone: instances apart from each other, hits at their own sample, random kits finite, silence, CPU. */
#include "hx_engine.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
static float A[2][64*400],B[64*400];
static void run(HxState*s,HxState*other,float*out,int off){ for(int b=0;b<400;b++){ if(b==4)hx_hit(s,0,110,63,off); if(other){float x[64],y[64]; if(b%7==0){hx_hit(other,b%7,100,60,3);hx_param(other,8,b%128);} hx_render(other,x,y,0);} float r[64]; hx_render(s,out+64*b,r,0);} }
int main(){ HxState*a=hx_new(),*b=hx_new(),*c=hx_new(),*d=hx_new();
 run(a,0,A[0],0); run(b,c,A[1],0); double e=0; for(int i=0;i<64*400;i++) e=fmax(e,fabs(A[0][i]-A[1][i])); printf("instances independent: max diff %g\n",e);
 run(d,0,B,37); e=0; for(int i=0;i<64*400-37;i++) e=fmax(e,fabs(A[0][i]-B[i+37])); printf("hit at sample 37: max diff to shifted %g\n",e);
 /* every engine on every slot, random values: finite, and the silence flag comes */
 HxState*s=hx_new(); srand(3); float mx=0; int bad=0,never=0; 
 for(int k=0;k<1500;k++){ for(int v=0;v<6;v++) hx_set_engine(s,v,rand()%5); for(int p=0;p<hx_param_count();p++){int x=rand()%128; /*choices*/ 
   if((p>=1&&p<=7)||(p>=20&&p<=26)) x%=6; if(p>=191&&p<=196)x%=7; if(p>=155&&p<=160)x%=8; if(p>=173&&p<=184)x%=7; if(p>=203&&p<=208)x%=14; if(p>=215&&p<=220)x%=7; if(p==234)x%=5; if(p==235)x=0; if(p==236)x%=101; if(p==237)x%=4; hx_param(s,p,x);}
   for(int v=0;v<6;v++){hx_velocity_target(s,v,rand()%247);hx_lfo_target(s,v,rand()%249);} hx_dj(s,rand()%128,rand()%128);
   float l[64],r[64]; for(int b=0;b<60;b++){ if(b%6==0) for(int t=0;t<7;t++) hx_hit(s,t,rand()%128,rand()%128,rand()%64); hx_render(s,l,r,0); for(int i=0;i<64;i++){ if(!isfinite(l[i])||!isfinite(r[i]))bad++; else mx=fmaxf(mx,fabsf(l[i])); } } if(bad){printf("bad at kit %d\n",k);break;} }
 printf("random kits: bad %d, max %g\n",bad,mx);
 HxState*z=hx_new(); float l[64],r[64]; hx_hit(z,0,100,63,0); int n=0; while(!hx_silent(z)&&n<100000){hx_render(z,l,r,0);n++;} printf("silent after %.2f s\n",n*64/44140.);
 clock_t t0=clock(); for(int b=0;b<20000;b++){ if(b%80==0) for(int t=0;t<7;t++) hx_hit(z,t,100,63,0); hx_render(z,l,r,0);} printf("cpu, busy: %.2f %%\n",100.*(clock()-t0)/CLOCKS_PER_SEC/(20000*64/44140.)); }
