/* SPDX-License-Identifier: GPL-3.0-only
 * Keeps in flash, against a simulated NOR chip: an erase sets a sector to FF, a
 * program can only clear bits, and either can be cut part-way at any byte. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "keep_store.h"
#include "voice_bank.h"

enum {SLOT=0xB4000,SLOT_END=0xDC000};
static uint8_t chip[SLOT_END-SLOT],before[sizeof chip],page[SW_KS_PAGE];
static int cut=-1,dead,failing;      /* cut: bytes changed until power is lost */
static int flaky,garble;             /* flaky: every read fails this many times; garble: every record's first read has a wrong byte */
static uint32_t last_offset=~0u;static int seen;
static unsigned erases,programs;
static uint8_t *at(uint32_t offset,uint32_t n) {
 assert(offset>=SW_KS_OFFSET&&offset+n<=SW_KS_OFFSET+SW_KS_BYTES);
 return chip+offset-SLOT;
}
static int spend(void) {if(cut<0)return 0;if(!cut){dead=1;return 1;}cut--;return 0;}
static int f_read(uint32_t offset,uint8_t *out) {
 if(dead)return -1;
 if(offset!=last_offset) {last_offset=offset;seen=0;}
 seen++;
 if(seen<=flaky)return -1;
 memcpy(out,at(offset,SW_KS_PAGE),SW_KS_PAGE);if(garble&&seen==1)out[40]^=4;
 return 0;
}
static int f_erase(uint32_t sector) {
 uint8_t *p=at(sector,SW_KS_SECTOR);assert(!(sector%SW_KS_SECTOR));if(dead||failing)return -1;
 erases++;
 for(uint32_t i=0;i<SW_KS_SECTOR;i++) {if(spend())return -1;p[i]=0xff;}
 return 0;
}
static int f_program(uint32_t offset,const uint8_t *in) {
 uint8_t *p=at(offset,SW_KS_PAGE);assert(!(offset%SW_KS_PAGE));if(dead||failing)return -1;
 programs++;
 for(uint32_t i=0;i<SW_KS_PAGE;i++) {if(spend())return -1;p[i]&=in[i];}
 return 0;
}
static const sw_keep_flash flash={f_read,f_erase,f_program};

static void fill(sw_keep *k,uint32_t n) {
 memset(k,0,8*sizeof *k);
 for(uint32_t i=0;i<8;i++) {
  if((n+i)%5==0)continue;             /* some slots stay empty */
  k[i]=(sw_keep){.seed=0x89abcdefu+n*977u+i,.bpm=(uint16_t)(80+(n*7+i)%141),.valid=1,.classic_id=(uint8_t)((n+i)%3?0:1+(n+i)%50),
   .key=(uint8_t)((n+i)%12),.form=(uint8_t)((n+i)%3),.players=(uint8_t)(n*31+i),.swing=(uint8_t)(50+(n+i)%19),
   .modern=(uint8_t)((n+i)%101),.hiphop=(uint8_t)((n*3+i)%101),.air=(uint8_t)((n*5+i)%101),.glow=(uint8_t)((n*7+i)%101),
   .swell=(uint8_t)((n*11+i)%101),.fiddle=(uint8_t)((n*13+i)%101),.texture=(uint8_t)((n*17+i)%101),
   .auto_bob=(uint8_t)((n+i)&1),.source_solos=(uint8_t)((n+i)>>1&1)};
  if(k[i].classic_id&&!sw_classic_available(k[i].classic_id-1u))k[i].classic_id=0;
 }
}
static int same(const sw_keep *a,const sw_keep *b) {return !memcmp(a,b,8*sizeof *a);}

static void rotation(void) {
 sw_keep want[8],got[8];
 memset(chip,0xff,sizeof chip);memset(got,0,sizeof got);
 assert(!sw_keep_store_load(&flash,got,0,page));
 for(uint32_t n=0;n<SW_KS_PAGES*3+5;n++) {
  fill(want,n);assert(sw_keep_store_save(&flash,want,page)==SW_KS_OK);
  memset(got,0x55,sizeof got);assert(sw_keep_store_load(&flash,got,0,page)==1&&same(want,got));
 }
 /* 197 saves; a blank first pass, then one erase per 16 saves */
 assert(programs==SW_KS_PAGES*3+5&&erases==9);
}
/* Cut the power after every single changed byte of saves that do and do not erase. */
static void power_cuts(void) {
 sw_keep old[8],new[8],got[8];static uint8_t start[sizeof chip];unsigned tried=0,kept_old=0;
 for(uint32_t saves=64;saves<=81;saves++) {
  memset(chip,0xff,sizeof chip);
  for(uint32_t n=0;n<saves;n++) {fill(old,n);assert(!sw_keep_store_save(&flash,old,page));}
  fill(new,1000);memcpy(start,chip,sizeof chip);
  int limit=saves%16?(int)SW_KS_PAGE:(int)(SW_KS_SECTOR+SW_KS_PAGE);
  for(int c=0;c<limit;c+=(c<4000?7:1)) {
   memcpy(chip,start,sizeof chip);cut=c;dead=0;
   int rc=sw_keep_store_save(&flash,new,page);assert(rc!=SW_KS_OK);
   cut=-1;dead=0;tried++;           /* power returns */
   assert(sw_keep_store_load(&flash,got,0,page)==1);
   assert(same(got,old)||same(got,new));kept_old+=same(got,old);
   assert(sw_keep_store_save(&flash,new,page)==SW_KS_OK);
   assert(sw_keep_store_load(&flash,got,0,page)==1&&same(got,new));
  }
 }
 assert(kept_old>tried/2);
 printf("Power cuts: %u tried, no Keep lost\n",tried);
}
static void damage(void) {
 sw_keep a[8],b[8],got[8];
 /* unrelated bytes in the space: ignored, then reclaimed */
 for(uint32_t i=0;i<SW_KS_BYTES;i++)chip[SW_KS_OFFSET-SLOT+i]=(uint8_t)(i*29u+7u);
 memset(got,0,sizeof got);memset(b,0,sizeof b);assert(!sw_keep_store_load(&flash,got,0,page)&&same(got,b));
 fill(a,3);assert(!sw_keep_store_save(&flash,a,page));fill(b,4);assert(!sw_keep_store_save(&flash,b,page));
 /* any damaged byte in the newest record brings back the one before */
 uint8_t *p=chip+SW_KS_OFFSET-SLOT+SW_KS_PAGE;
 for(uint32_t i=0;i<12u+8u*24u+4u;i++) {p[i]^=0x10;assert(sw_keep_store_load(&flash,got,0,page)==1&&same(got,a));p[i]^=0x10;}
 assert(sw_keep_store_load(&flash,got,0,page)==1&&same(got,b));
 /* a chip that refuses to write reports it and changes nothing */
 failing=1;assert(sw_keep_store_save(&flash,a,page)<0);failing=0;
 assert(sw_keep_store_load(&flash,got,0,page)==1&&same(got,b));
 /* unreadable is not empty: the caller is told, and nothing it holds changes */
 dead=1;assert(sw_keep_store_save(&flash,a,page)==SW_KS_READ&&sw_keep_store_load(&flash,got,0,page)==SW_KS_READ&&same(got,b));dead=0;
 last_offset=~0u;flaky=3;assert(sw_keep_store_load(&flash,got,0,page)==SW_KS_READ&&same(got,b));
 /* a read that works on a later try is as good as one that worked at once */
 for(flaky=1;flaky<3;flaky++) {last_offset=~0u;memset(got,0,sizeof got);assert(sw_keep_store_load(&flash,got,0,page)==1&&same(got,b));}
 flaky=0;last_offset=~0u;garble=1;memset(got,0,sizeof got);assert(sw_keep_store_load(&flash,got,0,page)==1&&same(got,b));garble=0;
}
/* The record before the newest comes back with it, across every wrap of the journal. */
static void previous(void) {
 sw_keep a[8],b[8],got[8],before[8],none[8];memset(none,0,sizeof none);
 memset(chip,0xff,sizeof chip);fill(b,0);assert(!sw_keep_store_save(&flash,b,page));
 memset(before,0x55,sizeof before);assert(sw_keep_store_load(&flash,got,before,page)==1&&same(got,b)&&same(before,none));
 for(uint32_t n=1;n<SW_KS_PAGES*2+9;n++) {
  memcpy(a,b,sizeof a);fill(b,n);assert(!sw_keep_store_save(&flash,b,page));
  assert(sw_keep_store_load(&flash,got,before,page)==1&&same(got,b)&&same(before,a));
 }
}
/* A well-formed record holding values the engine cannot play: only those slots are dropped. */
static void ranges(void) {
 sw_keep k[8],got[8];
 fill(k,1);for(uint32_t i=0;i<8;i++) {k[i]=k[0];k[i].valid=1;k[i].classic_id=0;}
 k[1].bpm=79;k[2].bpm=221;k[3].key=12;k[4].form=3;k[5].swing=69;k[6].texture=101;k[7].classic_id=255;
 memset(chip,0xff,sizeof chip);assert(!sw_keep_store_save(&flash,k,page));
 assert(sw_keep_store_load(&flash,got,0,page)==1&&got[0].valid);
 for(uint32_t i=1;i<8;i++)assert(!got[i].valid);
}
/* Real panel and engine: KEEP while playing waits, stop goes quiet, power off, recall. */
static sw_engine band;
static void silence(void) {
 static float pcm[256];uint32_t active=1,blocks=0;
 for(;active&&blocks<48000/128*8;blocks++) {
  sw_render(&band,pcm,128);active=sw_call_active(&band);
  for(uint32_t i=0;i<SW_VOICES;i++)active|=band.voice[i].active;
 }
 assert(!active);printf("Stopped band is silent after %u ms\n",blocks*128u/48u);
}
static void panel(void) {
 static sw_panel p,q;sw_keep empty={0};
 memset(chip,0xff,sizeof chip);sw_init(&band,301026u);sw_panel_init(&p);
 p.page=SWP_KEEPS;
 sw_panel_button(&band,&p,SWP_SAVE);assert(p.keeps[0].valid&&!p.keeps_dirty&&!strcmp(p.notice,"KEPT UNTIL POWER OFF"));
 p.keeps[0]=empty;p.keep_store=1;
 sw_command(&band,SW_PLAY,0);static float pcm[256];for(int i=0;i<400;i++)sw_render(&band,pcm,128);
 assert(band.playing);
 sw_panel_button(&band,&p,SWP_SAVE);assert(p.keeps[0].valid&&p.keeps_dirty&&!strcmp(p.notice,"KEPT - SAVES WHEN YOU STOP"));
 sw_command(&band,SW_PLAY,0);assert(!band.playing);silence();
 sw_panel_keeps_saved(&p,sw_keep_store_save(&flash,p.keeps,page)==SW_KS_OK);
 assert(!p.keeps_dirty&&!strcmp(p.notice,"KEEPS SAVED"));
 sw_panel_init(&q);assert(sw_keep_store_load(&flash,q.keeps,q.keeps_before,page)==1&&same(p.keeps,q.keeps));
 /* undo the last Keep, before and after a power-off, and take the undo back */
 sw_keep first[8],second[8];memcpy(first,p.keeps,sizeof first);
 sw_command(&band,SW_TEMPO,97);sw_panel_button(&band,&p,SWP_SAVE);memcpy(second,p.keeps,sizeof second);assert(!same(first,second));
 assert(sw_keep_store_save(&flash,p.keeps,page)==SW_KS_OK);p.keeps_dirty=0;
 uint32_t seed=p.seed;sw_panel_button(&band,&p,SWP_REC);
 assert(same(p.keeps,first)&&p.keeps_dirty&&p.seed==seed&&p.page==SWP_KEEPS&&!strcmp(p.notice,"LAST KEEP UNDONE"));
 sw_panel_button(&band,&p,SWP_REC);assert(same(p.keeps,second)&&!strcmp(p.notice,"LAST KEEP IS BACK"));
 sw_panel_init(&q);q.keep_store=1;assert(sw_keep_store_load(&flash,q.keeps,q.keeps_before,page)==1);q.keeps_undo=1;q.page=SWP_KEEPS;
 assert(same(q.keeps,second));sw_panel_button(&band,&q,SWP_REC);assert(same(q.keeps,first));
 assert(sw_keep_store_save(&flash,q.keeps,page)==SW_KS_OK&&sw_keep_store_load(&flash,q.keeps,q.keeps_before,page)==1&&same(q.keeps,first)&&same(q.keeps_before,second));
 sw_panel_init(&q);q.page=SWP_KEEPS;sw_panel_button(&band,&q,SWP_REC);assert(!strcmp(q.notice,"NOTHING TO UNDO")&&q.seed==p.seed);
 q.page=SWP_HOME;sw_panel_button(&band,&q,SWP_REC);assert(q.seed!=p.seed);   /* a new tune everywhere else */
 p.keeps_dirty=1;sw_panel_keeps_saved(&p,0);assert(!p.keeps_dirty&&strlen(p.notice)<=36&&!strncmp(p.notice,"NOT SAVED",9));
}
/* The journal shares the show/voice slot: the shipped bank must end before it and
   still pass the unit's own boot check with Keeps stored behind it. */
static void bank(const char *path) {
 memset(chip,0xff,sizeof chip);
 FILE *f=fopen(path,"rb");assert(f);size_t n=fread(chip,1,sizeof chip,f);assert(feof(f)||n==sizeof chip);fclose(f);
 assert(n&&SW_KS_OFFSET+SW_KS_BYTES==SLOT_END);
 for(uint32_t i=SW_KS_OFFSET-SLOT;i<sizeof chip;i++)assert(chip[i]==0xff);   /* shipped blank: empty Keeps */
 assert(SLOT==SW_VB_FLASH_OFFSET&&sizeof chip==SW_VB_SLOT_BYTES);
 memcpy(before,chip,sizeof chip);
 sw_keep k[8];for(uint32_t i=0;i<70;i++) {fill(k,i);assert(!sw_keep_store_save(&flash,k,page));}
 assert(!memcmp(before,chip,SW_KS_OFFSET-SLOT));
 sw_voice_bank_boot(chip,sizeof chip,0);assert(sw_voice_bank_status()==SW_VB_READY);
}
int main(int argc,char **argv) {
 assert(argc==2);
 rotation();power_cuts();damage();previous();ranges();panel();bank(argv[1]);
 puts("Keeps in flash: save, 197-save rotation, power cuts, damage, failed reads, undo, ranges, panel and bank passed");
}
