/* SPDX-License-Identifier: GPL-3.0-only */
#include "keep_store.h"
enum {HEAD=12,RECORD=24,BODY=HEAD+SW_KS_KEEPS*RECORD,VERSION=1};

static uint32_t get16(const uint8_t *p) {return (uint32_t)p[0]|(uint32_t)p[1]<<8;}
static uint32_t get32(const uint8_t *p) {return get16(p)|get16(p+2)<<16;}
static void put16(uint8_t *p,uint32_t v) {p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);}
static void put32(uint8_t *p,uint32_t v) {put16(p,v);put16(p+2,v>>16);}
static uint32_t crc(const uint8_t *p,uint32_t n) {
 uint32_t v=~0u;
 while(n--) {v^=*p++;for(uint32_t bit=0;bit<8;bit++)v=(v>>1)^(0xedb88320u&(0u-(v&1u)));}
 return ~v;
}
static int good(const uint8_t *p) {
 return p[0]=='B'&&p[1]=='B'&&p[2]=='K'&&p[3]=='P'&&get16(p+4)==VERSION&&get16(p+6)==BODY&&get32(p+BODY)==crc(p,BODY);
}
static int blank(const uint8_t *p) {for(uint32_t i=0;i<SW_KS_PAGE;i++)if(p[i]!=0xff)return 0;return 1;}
/* The newest good record's page, -1 for none, or SW_KS_READ-1 on a read error. */
static int newest(const sw_keep_flash *f,uint8_t *page,uint32_t *count) {
 int best=-1;
 for(uint32_t i=0;i<SW_KS_PAGES;i++) {
  if(f->read(SW_KS_OFFSET+i*SW_KS_PAGE,page))return SW_KS_READ-1;
  if(!good(page))continue;
  uint32_t n=get32(page+8);
  if(best<0||(int32_t)(n-*count)>0) {best=(int)i;*count=n;}
 }
 return best;
}
static void pack(uint8_t *p,const sw_keep *k) {
 for(uint32_t i=0;i<RECORD;i++)p[i]=0;
 if(!k->valid)return;
 put32(p,k->seed);put16(p+4,k->bpm);
 p[6]=1;p[7]=k->classic_id;p[8]=k->key;p[9]=k->form;p[10]=k->players;p[11]=k->swing;p[12]=k->modern;p[13]=k->hiphop;
 p[14]=k->air;p[15]=k->glow;p[16]=k->swell;p[17]=k->fiddle;p[18]=k->texture;p[19]=k->auto_bob;p[20]=k->source_solos;
}
/* A Keep the engine could not recall comes back empty, never half-set. */
static void unpack(sw_keep *k,const uint8_t *p) {
 static const sw_keep empty;
 *k=empty;
 uint32_t bpm=get16(p+4),ok=p[6]==1&&bpm>=80&&bpm<=220&&p[8]<12&&p[9]<3&&p[11]>=50&&p[11]<=68;
 for(uint32_t i=12;i<=18;i++)ok=ok&&p[i]<=100;
 if(!ok||(p[7]&&!sw_classic_available(p[7]-1u)))return;
 k->seed=get32(p);k->bpm=(uint16_t)bpm;
 k->valid=1;k->classic_id=p[7];k->key=p[8];k->form=p[9];k->players=p[10];k->swing=p[11];k->modern=p[12];k->hiphop=p[13];
 k->air=p[14];k->glow=p[15];k->swell=p[16];k->fiddle=p[17];k->texture=p[18];k->auto_bob=p[19]!=0;k->source_solos=p[20]!=0;
}
int sw_keep_store_load(const sw_keep_flash *f,sw_keep *keeps,uint8_t *page) {
 uint32_t count=0;int at=newest(f,page,&count);
 if(at<0||f->read(SW_KS_OFFSET+(uint32_t)at*SW_KS_PAGE,page)||!good(page))return 0;
 for(uint32_t i=0;i<SW_KS_KEEPS;i++)unpack(&keeps[i],page+HEAD+i*RECORD);
 return 1;
}
int sw_keep_store_save(const sw_keep_flash *f,const sw_keep *keeps,uint8_t *page) {
 uint32_t count=0,next=0;int at=newest(f,page,&count);
 if(at<-1)return SW_KS_READ;
 if(at>=0)next=((uint32_t)at+1u)%SW_KS_PAGES;
 /* Skip pages a cut save left behind. Entering a sector erases it; the newest
    record is then in another sector. */
 while(next%(SW_KS_SECTOR/SW_KS_PAGE)) {
  if(f->read(SW_KS_OFFSET+next*SW_KS_PAGE,page))return SW_KS_READ;
  if(blank(page))break;
  next=(next+1u)%SW_KS_PAGES;
 }
 uint32_t offset=SW_KS_OFFSET+next*SW_KS_PAGE;
 if(!(next%(SW_KS_SECTOR/SW_KS_PAGE))) {
  uint32_t used=0;
  for(uint32_t i=0;i<SW_KS_SECTOR/SW_KS_PAGE&&!used;i++) {
   if(f->read(offset+i*SW_KS_PAGE,page))return SW_KS_READ;
   used=!blank(page);
  }
  if(used&&f->erase(offset))return SW_KS_ERASE;
 }
 for(uint32_t i=0;i<SW_KS_PAGE;i++)page[i]=0xff;
 page[0]='B';page[1]='B';page[2]='K';page[3]='P';put16(page+4,VERSION);put16(page+6,BODY);put32(page+8,count+1u);
 for(uint32_t i=0;i<SW_KS_KEEPS;i++)pack(page+HEAD+i*RECORD,&keeps[i]);
 uint32_t sum=crc(page,BODY);put32(page+BODY,sum);
 if(f->program(offset,page))return SW_KS_PROGRAM;
 if(f->read(offset,page)||!good(page)||get32(page+BODY)!=sum||get32(page+8)!=count+1u)return SW_KS_VERIFY;
 return SW_KS_OK;
}
