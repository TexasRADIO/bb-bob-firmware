/* SPDX-License-Identifier: GPL-3.0-only
 * R38 show/voice bank host test.
 *   voice-bank-test BANK            : bank checks (good, size, header, content, truncated, wrong version)
 *   voice-bank-test BANK OUT.f32    : also renders 60 s of every tune start through the voice-bank boot path
 * Build twice (with and without -DSW_WITH_VOICE_BANK -DSW_TARGET_PERIOD_CACHE) and compare the .f32
 * renders: the period instruments must come out bit-identical. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "swing.h"
#ifdef SW_WITH_VOICE_BANK
#include "voice_bank.h"
#endif
static uint8_t *load(const char *path,long *n){FILE*f=fopen(path,"rb");if(!f){perror(path);exit(2);}fseek(f,0,SEEK_END);*n=ftell(f);rewind(f);uint8_t*b=malloc(*n);if(fread(b,1,*n,f)!=(size_t)*n)exit(2);fclose(f);return b;}
static int check(const char *what,int ok){printf("%-58s %s\n",what,ok?"ok":"FAIL");return ok?0:1;}
int main(int argc,char **argv){
 if(argc<2){printf("usage: voice-bank-test BANK [OUT.f32]\n");return 2;}
 long n;uint8_t *bank=load(argv[1],&n);int bad=0;
#ifdef SW_WITH_VOICE_BANK
 uint8_t *copy=malloc(n);
 memcpy(copy,bank,n);bad+=check("wrong size refused",sw_voice_bank_boot(copy,(uint32_t)n-4096,0)==SW_VB_SIZE&&!sw_voice_bank_entry(0));
 copy[4]=2;bad+=check("wrong version refused",sw_voice_bank_boot(copy,(uint32_t)n,0)==SW_VB_FORMAT);
 memcpy(copy,bank,n);copy[40]^=1;bad+=check("altered directory refused (header fingerprint)",sw_voice_bank_boot(copy,(uint32_t)n,0)==SW_VB_HEADER);
 memcpy(copy,bank,n);copy[512+20000]^=1;bad+=check("one flipped sample byte refused",sw_voice_bank_boot(copy,(uint32_t)n,0)==SW_VB_CONTENT&&!sw_voice_bank_entry(3));
 memset(copy,0xFF,n);bad+=check("erased slot refused",sw_voice_bank_boot(copy,(uint32_t)n,0)==SW_VB_FORMAT);
 bad+=check("missing slot refused",sw_voice_bank_boot(0,(uint32_t)n,0)==SW_VB_MISSING);
 bad+=check("good bank accepted",sw_voice_bank_boot(bank,(uint32_t)n,0)==SW_VB_READY&&sw_voice_bank_entry(0)==bank+512);
 bad+=check("entries are contiguous after the 512-byte header",sw_voice_bank_entry(1)==bank+512+14400&&sw_voice_bank_entry(2)==bank+512+17600&&sw_voice_bank_entry(3)==bank+512+22400);
 {/* A damaged bank must leave the period instruments silent (zeroed cache), never stale or garbage. */
  static sw_engine a,b;static float x[2*256],y[2*256];double diff=0;int finite=1;
  sw_period_timbres_boot(0);sw_init(&a,301026u);sw_command(&a,SW_MASTER,60);sw_command(&a,SW_PLAY,1);
  float *good=malloc(sizeof(float)*2*256*1700);
  for(int k=0;k<1700;k++){sw_render(&a,x,256);memcpy(good+k*512,x,sizeof x);}
  memcpy(copy,bank,n);copy[600]^=1;sw_voice_bank_boot(copy,(uint32_t)n,0);sw_period_timbres_boot(0);
  sw_init(&b,301026u);sw_command(&b,SW_MASTER,60);sw_command(&b,SW_PLAY,1);
  for(int k=0;k<1700;k++){sw_render(&b,y,256);for(int i=0;i<512;i++){float d=y[i]-good[k*512+i];diff+=d*d;if(y[i]!=y[i])finite=0;}}
  bad+=check("damaged bank: render differs (period instruments in use)",diff>1e-3);
  bad+=check("damaged bank: render stays finite",finite);
  sw_voice_bank_boot(bank,(uint32_t)n,0);free(good);
 }
 free(copy);
#endif
 sw_period_timbres_boot(0);
 if(argc>2){
  static sw_engine e;static float buf[2*256];FILE*f=fopen(argv[2],"wb");
  for(int tune=0;tune<3;tune++){
   sw_init(&e,301026u+tune);sw_command(&e,SW_MASTER,60);sw_command(&e,SW_PLAY,1);
   for(int k=0;k<44100*20/256;k++){sw_render(&e,buf,256);fwrite(buf,4,512,f);}
  }
  fclose(f);printf("rendered 3 x 20 s to %s\n",argv[2]);
 }
 if(bad)printf("voice bank test FAILED (%d)\n",bad);else printf("voice bank test passed\n");
 return bad?1:0;
}
