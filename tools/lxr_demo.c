/* a listening demo: six short grooves, one engine each in front; written as float stereo at 44140 Hz */
#include "Parameters.h"
#include "hx_engine.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
static HxState *s; static FILE *f;
static const int WAVE[6]={1,2,3,4,6,7};
#define P(p,v) hx_param(s,(p),(v))
static void engine(int slot,int e){ hx_set_engine(s,slot,e); }
static void kit(void){ s=hx_new(); hx_wavetables(s,1); for(int v=0;v<6;v++){ hx_velocity_target(s,v,PAR_VOL1+v); P(PAR_VELO_MOD_AMT_1+v,0); hx_lfo_target(s,v,0); P(PAR_AMOUNT_LFO1+v,0); P(PAR_FILTER_FREQ_1+v,127); P(PAR_RESO_1+v,0); P(PAR_FILTER_TYPE_1+v,0); P(PAR_VOICE_DECIMATION1+v,127);} }
static void kick(int coarse,int dec,int pdec,int pamt,int drive){ P(PAR_OSC_WAVE_DRUM1,0);P(PAR_COARSE1,coarse);P(PAR_FINE1,63);P(PAR_VELOA1,0);P(PAR_VELOD1,dec);P(PAR_VOL_SLOPE1,64);P(PAR_MOD_EG1,pdec);P(PAR_MODAMNT1,pamt);P(PAR_PITCH_SLOPE1,64);P(PAR_FMAMNT1,0);P(PAR_DRIVE1,drive);P(PAR_VOL1,84);P(PAR_PAN1,63);P(PAR_TRANS1_WAVE,1);P(PAR_TRANS1_VOL,20);P(PAR_TRANS1_FREQ,40);}
static void snare(int coarse,int noise,int dec,int rep,int cut){ P(PAR_OSC_WAVE_SNARE,1);P(PAR_COARSE4,coarse);P(PAR_MIX1,noise);P(PAR_NOISE_FREQ1,110);P(PAR_VELOA4,rep?18:0);P(PAR_VELOD4,dec);P(PAR_REPEAT4,rep);P(PAR_FILTER_TYPE_4,2);P(PAR_FILTER_FREQ_4,cut);P(PAR_RESO_4,20);P(PAR_VOL4,122);P(PAR_PAN4,63);}
static void hats(int coarse,int cl,int op){ P(PAR_WAVE1_HH,3);P(PAR_COARSE6,coarse);P(PAR_WAVE2_HH,3);P(PAR_WAVE3_HH,3);P(PAR_MOD_OSC_F1,72);P(PAR_MOD_OSC_F2,96);P(PAR_MOD_OSC_GAIN1,90);P(PAR_MOD_OSC_GAIN2,70);P(PAR_VELOA6,0);P(PAR_VELOD6_CLOSED,cl);P(PAR_VELOD6_OPEN,op);P(PAR_FILTER_TYPE_6,1);P(PAR_FILTER_FREQ_6,96);P(PAR_VOL6,104);P(PAR_PAN6,74);P(PAR_TRANS6_VOL,0);}
static void modal(int slot,int coarse,int damp,int str,int bri,int pos,int hard){ engine(slot,4); P(PAR_COARSE1+2*slot,coarse); int v[7]={0,damp,str,bri,pos,hard,2}; for(int r=0;r<7;r++) P(hx_role_param(slot,r),v[r]); int d[]={PAR_VELOD1,PAR_VELOD2,PAR_VELOD3,PAR_VELOD4,PAR_VELOD5}; int a[]={PAR_VELOA1,PAR_VELOA2,PAR_VELOA3,PAR_VELOA4,PAR_VELOA5}; P(a[slot],0); P(d[slot],70); P(PAR_VOL1+slot,120); P(slot<3?PAR_PAN1+slot:PAR_PAN4+slot-3,slot%2?44:82);
  P(PAR_FILTER_FREQ_1+slot,118);}
/* rows: K T U S C h o ; chars 1-9 velocity; notes for the modal tracks in n[] */
static void play(double bpm,int bars,const char*row[7],const int*note1,const int*note2,double swing){
  double step=60./bpm/4*44140.; long total=(long)(bars*16*step)+44140; float l[64],r[64]; hx_bpm(s,(float)bpm);
  int k=0; for(long t=0;t<total;t+=64){ for(;;){ long at=(long)(k*step+((k&1)?swing*step:0)); if(k>=bars*16||at>=t+64) break;
      for(int v=0;v<7;v++) if(row[v]){ int n=(int)strlen(row[v]); char c=row[v][k%n]; if(c>='1'&&c<='9'){ int note=63; if(v==1&&note1)note=note1[k%16]; if(v==2&&note2)note=note2[k%16]; hx_hit(s,v,(c-'0')*14,note,(int)(at-t)); } } k++; }
    hx_render(s,l,r,0); double g=0.62; for(int i=0;i<64;i++){ float x[2]={(float)tanh(l[i]*g),(float)tanh(r[i]*g)}; double fd=total-(t+i); if(fd<22000){x[0]*=fd/22000;x[1]*=fd/22000;} fwrite(x,4,2,f);} }
  hx_free(s); }
int main(int c,char**v){ f=fopen(v[1],"wb");
 {kit(); kick(35,74,44,58,46); snare(58,100,58,4,72); hats(70,34,62); const char*r[7]={"9...9...9...9...",0,0,"....9.......9...",0,"5.7.5.7.5.7.5.75","..8...8...8...8."}; play(126,4,r,0,0,0);}
 {kit(); kick(34,86,40,64,92); snare(60,96,50,3,78); hats(78,26,58); modal(1,40,72,70,64,30,80); P(PAR_AUDIO_OUT2,6);P(PAR_AUDIO_OUT4,6);P(PAR_FX_TYPE,4);P(PAR_FX_DRY_WET,38);P(PAR_FX_P1,72);P(PAR_FX_P2,64);P(PAR_FX_P3,60);P(PAR_FX_P4,60); static const int n[16]={63,63,63,66,63,63,70,63,63,63,61,63,63,68,63,63}; const char*r[7]={"9...9...9...9...","...6..8..5...7..",0,"....8.......8..3",0,"4757475747574757",0}; play(134,4,r,n,0,0);}
 {kit(); kick(33,96,34,44,60); snare(54,88,66,0,60); hats(84,24,54); modal(1,52,96,18,88,40,60); modal(2,52,104,92,80,60,50); P(PAR_FX_TYPE,4);P(PAR_AUDIO_OUT2,6);P(PAR_AUDIO_OUT3,6);P(PAR_FX_DRY_WET,42);P(PAR_FX_P1,84);P(PAR_FX_P2,70);P(PAR_FX_P3,50);P(PAR_FX_P4,66);
  static const int a[16]={63,63,66,63,70,63,73,63,75,63,70,63,66,63,61,63},b[16]={51,51,51,51,51,51,51,51,54,54,54,54,54,54,49,49}; const char*r[7]={"9......5..9.....","7..6..7.8..6..7.","8.......7.....6.","....9.......9...",0,"4.6.4.644.6.4.6.",0}; play(92,4,r,a,b,0.18);}
 {kit(); kick(37,60,38,72,70); P(PAR_VOICE_DECIMATION_ALL,96); snare(66,92,44,0,70); hats(90,22,50); const char*r[7]={"9.....9...9.....",0,0,"....9..4.4..9...",0,"6.4.6.4.6.4.6.4.",0}; play(168,6,r,0,0,0.05);}
 fclose(f); return 0; }
