/* SPDX-License-Identifier: GPL-3.0-only */
#include "art2.h"
#include "art2_contract.h"
static const uint8_t *bank;
static uint32_t count,extent;
static uint32_t u16(const uint8_t *p){return p[0]|(uint32_t)p[1]<<8;}
static uint32_t u32(const uint8_t *p){return u16(p)|u16(p+2)<<16;}
static uint32_t crc(const uint8_t *p,uint32_t n,void (*poll)(void)){
 uint32_t v=~0u;for(uint32_t i=0;i<n;i++){v^=p[i];for(uint32_t k=0;k<8;k++)v=(v>>1)^(0xedb88320u&(0u-(v&1u)));if(poll&&!(i&1023u))poll();}return ~v;
}
/* Open validates ascending IDs. Binary lookup bounds flash header reads to
   five per sprite, including each overlay and its base. */
static const uint8_t *find(uint32_t id){
 uint32_t lo=0,hi=count;
 while(lo<hi){uint32_t mid=lo+(hi-lo)/2;const uint8_t *q=bank+32+mid*32;uint32_t found=u16(q);
  if(found==id)return q;if(found<id)lo=mid+1;else hi=mid;}
 return 0;
}
int sw_art2_ready(void){return bank!=0;}
int sw_art2_open(const void *voice,uint32_t bytes,void (*poll)(void)){
 bank=0;count=extent=0;if(!voice||bytes!=163840u)return 0;
 const uint8_t *p=(const uint8_t *)voice+SW_ART2_OFFSET;
 static const uint8_t magic[8]={'B','B','A','N','I','M','1',0};for(uint32_t i=0;i<8;i++)if(p[i]!=magic[i])return 0;
 uint32_t n=u32(p+12),size=u32(p+16);if(u32(p+8)!=1||n!=26||size<32+n*32||size>SW_ART2_LIMIT||u32(p+24))return 0;
 if(crc(p,28,0)!=u32(p+28)||u32(p+20)!=SW_ART2_BODY_CRC||crc(p+32,size-32,poll)!=SW_ART2_BODY_CRC)return 0;
 for(uint32_t i=0;i<n;i++){
  const uint8_t *q=p+32+i*32;uint32_t id=u16(q),w=u16(q+2),h=u16(q+4),x=u16(q+6),y=u16(q+8),pal=u32(q+12),rows=u32(q+16),runs=u32(q+20),len=u32(q+24),base=u16(q+28),floor=32+n*32;
  if(!w||!h||w>240||h>240||x+w>240||y+h>240||u16(q+10)||u16(q+30))return 0;
  if(pal<floor||pal>size-64||rows<floor||rows>size-2*(h+1)||runs<floor||runs>size||len>size-runs||pal&1||rows&1||runs&1||!len||len>65535)return 0;
  if(u16(p+pal)||u16(p+rows)||u16(p+rows+2*h)!=len)return 0;
  for(uint32_t k=0;k<i;k++)if(u16(p+32+k*32)==id)return 0;
  if(base){int found=0;if(base!=10&&base!=20)return 0;for(uint32_t k=0;k<i;k++){const uint8_t *b=p+32+k*32;if(u16(b)==base&&!u16(b+28))found=1;}if(!found)return 0;}
  for(uint32_t yy=0;yy<h;yy++){uint32_t at=u16(p+rows+2*yy),end=u16(p+rows+2*yy+2),col=0;if(at>end||end>len)return 0;while(at<end){col+=(p[runs+at++]>>5)+1u;if(col>w)return 0;}if(col!=w)return 0;}
 }
 /* Exact required IDs prevent a CRC-valid unrelated art set being accepted. */
 static const uint8_t ids[26]={1,2,3,4,10,11,12,13,20,21,22,23,30,31,32,33,40,41,42,50,51,52,60,61,62,63};
 for(uint32_t i=0;i<n;i++)if(u16(p+32+i*32)!=ids[i])return 0;
 bank=p;count=n;extent=size;return 1;
}
static void paint(const uint8_t *q,sw_rectangle r,void *c,int x,int y,int scale){
 uint32_t w=u16(q+2),h=u16(q+4),rows=u32(q+16),runs=u32(q+20),pal=u32(q+12);(void)w;
 x+=(int)u16(q+6)*scale;y+=(int)u16(q+8)*scale;
 for(uint32_t yy=0;yy<h;yy++){
  int dy=y+(int)yy*scale;if(dy>=240||dy+scale<=0)continue;
  uint32_t at=u16(bank+rows+yy*2),end=u16(bank+rows+yy*2+2),col=0;
  while(at<end){uint8_t token=bank[runs+at++];uint32_t index=token&31u,stop=col+(token>>5)+1u;while(at<end&&(bank[runs+at]&31u)==index)stop+=(bank[runs+at++]>>5)+1u;
   if(index){int dx=x+(int)col*scale,ww=(int)(stop-col)*scale,hh=scale,py=dy;if(dx<0){ww+=dx;dx=0;}if(py<0){hh+=py;py=0;}if(dx+ww>240)ww=240-dx;if(py+hh>240)hh=240-py;if(ww>0&&hh>0)r(dx,py,ww,hh,(uint16_t)u16(bank+pal+2*index),c);}col=stop;
  }
 }
}
int sw_art2_blit(uint32_t id,sw_rectangle r,void *c,int x,int y,int scale){
 if(!bank||!r||scale<1||scale>3||x< -720||x>240||y< -720||y>240)return 0;
 const uint8_t *q=find(id);if(!q)return 0;uint32_t base=u16(q+28);if(base){const uint8_t *b=find(base);if(!b)return 0;paint(b,r,c,x,y,scale);}paint(q,r,c,x,y,scale);return 1;
}
