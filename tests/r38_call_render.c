#include <stdio.h>
#include <stdlib.h>
#include "swing.h"
static float buf[2*256];
int main(int argc,char**argv){
 static sw_engine e; sw_init(&e,1); sw_call_tables_boot(0);
 int picks[8]={0,12,24,36,48,60,72,84};
 FILE*f=fopen(argv[1],"wb");
 for(int k=0;k<8;k++){
  e.master=e.master_target=.2f; e.cue_kind=(sw_call_index)picks[k]; e.cue_position=0;
  for(int n=0;n<44100*4/256;n++){sw_render(&e,buf,256);for(int i=0;i<256;i++)fwrite(&buf[2*i],4,1,f);}
 }
 fclose(f);return 0;}
