/* SPDX-License-Identifier: GPL-3.0-only; real C display output, not concept screenshots. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define main sw_host_cli_main
#include "../src/host.c"
#undef main
static uint8_t voice[163840],oldart[81920],bad[163840];
static uint16_t doorway_without_band[57600];
static void load(const char *path,void *p,size_t n){FILE*f=fopen(path,"rb");assert(f);assert(fread(p,1,n,f)==n&&fgetc(f)==EOF);fclose(f);}
static uint32_t hash(int x,int y,int w,int h){uint32_t v=2166136261u;for(int j=y;j<y+h;j++)for(int i=x;i<x+w;i++)v=(v^screen[j*240+i])*16777619u;return v;}
static void capture(const char *dir,const char *name,int frame){char path[512];snprintf(path,sizeof path,"%s/%s-%02d.ppm",dir,name,frame);FILE*f=fopen(path,"wb");assert(f);fprintf(f,"P6\n240 240\n255\n");for(unsigned i=0;i<57600;i++){unsigned v=screen[i];fputc((v>>11&31)*255/31,f);fputc((v>>5&63)*255/63,f);fputc((v&31)*255/31,f);}fclose(f);}
static void draw(void){memset(screen,0,sizeof screen);sw_showbill_draw(&showbill,&host,rectangle,0);}
int main(int argc,char **argv){assert(argc==4);load(argv[1],voice,sizeof voice);load(argv[2],oldart,sizeof oldart);
 assert(!sw_art2_open(0,0,0));assert(!sw_art2_open(voice,sizeof voice-1,0));
 for(unsigned where=0;where<4;where++){memcpy(bad,voice,sizeof voice);bad[SW_ART2_OFFSET+(unsigned[]){0,16,40,10000}[where]]^=1;assert(!sw_art2_open(bad,sizeof bad,0)&&!sw_art2_ready());}
 assert(sw_host_show_bank(voice,sizeof voice));assert(sw_host_art_bank(oldart,sizeof oldart));sw_host_reset(301026);sw_host_panel_enable(1);sw_command(&host,SW_PLAY,1);showbill.pref=SB_PREF_WATCH;showbill.entry_seen=1;showbill.entry_ms=0;showbill.wipe_ms=0;showbill.shot=0;host.bar=9;
 uint32_t poses[4];for(unsigned i=0;i<4;i++){memset(screen,0,sizeof screen);assert(sw_art2_blit(30+i,rectangle,0,60,140,1));poses[i]=hash(60,140,72,96);capture(argv[3],"feet",i);for(unsigned j=0;j<i;j++)assert(poses[j]!=poses[i]);}
 /* Sample actual audio-driven playing poses rather than changing only the
  * dancers' test clock. Hold a wide shot so the strums remain visible. */
 float pcm[1103*2];unsigned half=0;uint32_t guitar_seen=0,tiny_seen=0;
 for(unsigned i=0;i<12;i++){
  for(unsigned step=0;step<12;step++){sw_host_render(pcm,(half++&1u)?1103:1102);sw_host_visual_advance(25);}
  showbill.shot=0;showbill.entry_ms=0;showbill.wipe_ms=0;showbill.crew_start_ms=showbill.ms-2000;
  guitar_seen|=1u<<showbill.pose[SB_ELDON];tiny_seen|=1u<<showbill.pose[SB_TINY];
  draw();capture(argv[3],"hall",i);
 }
 assert((guitar_seen&(guitar_seen-1))&&(tiny_seen&(tiny_seen-1)));
 showbill.shot=1;showbill.shot_ms=0;for(unsigned i=0;i<4;i++){showbill.ms=450*i;draw();capture(argv[3],"bob",i);}
 showbill.shot=2;showbill.who=SB_LEON;for(unsigned i=0;i<4;i++){host.rendered_frames=i*(SW_RATE/6);draw();capture(argv[3],"leon",i);}
 showbill.shot=0;showbill.who=0;host.bar=4;showbill.shot_ms=0;showbill.crew_start_ms=0;uint32_t absent=0;
 for(unsigned i=0;i<8;i++){showbill.ms=i*250;draw();if(!i)absent=hash(0,60,120,180);else if(i==4)assert(absent!=hash(0,60,120,180));capture(argv[3],"crew-enter",i);}
 host.bar=9;host.modern=1;for(unsigned i=0;i<6;i++){host.bar=9+i/4;showbill.ms=2000+i*300;host.tick=1+(i%4)*2;draw();capture(argv[3],"studio",i);}host.modern=0;
 for(unsigned i=0;i<4;i++){
  showbill.entry_ms=1600-i*400;uint32_t players=host.players;host.players=0;draw();
  memcpy(doorway_without_band,screen,sizeof screen);host.players=players;draw();
  unsigned changed=0;for(unsigned y=0;y<240;y++)for(unsigned x=0;x<240;x++)if(screen[y*240+x]!=doorway_without_band[y*240+x]){
   assert(x>=72&&x<168&&y>=86&&y<133);changed++;
  }
  if(i==3)assert(changed>100);capture(argv[3],"door",i);
 }showbill.entry_ms=0;
 sw_command(&host,SW_PLAY,0);showbill.curtain_ms=600;draw();capture(argv[3],"curtain",0);showbill.curtain_ms=100;draw();capture(argv[3],"curtain",1);
 assert(!sw_art2_open(bad,sizeof bad,0));assert(!sw_art2_blit(1,rectangle,0,0,0,1));
 puts("R41 native-art checks passed: doorway band stays inside the opening; actual guitar/mandolin attacks animate; damaged banks refused; registered dancers, crew, Bob/Leon, Then/Now and curtain captured.");return 0;
}
