/* SPDX-License-Identifier: GPL-3.0-only */
#include "voice_bank.h"
#include "voice_bank_data.h"
static int status;
static const uint8_t *entry_at[SW_VB_ENTRIES];
static const uint32_t entry_bytes[SW_VB_ENTRIES]={14400u,3200u,4800u,4800u};

static uint32_t word(const uint8_t *p) {
 return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;
}
static uint32_t crc(const uint8_t *p,uint32_t n,void (*watchdog)(void)) {
 uint32_t value=~0u;
 for(uint32_t i=0;i<n;i++) {
  value^=p[i];
  for(uint32_t bit=0;bit<8;bit++)value=(value>>1)^(0xedb88320u&(0u-(value&1u)));
  if(watchdog&&!(i&1023u))watchdog();
 }
 return ~value;
}
int sw_voice_bank_status(void) {return status;}
const uint8_t *sw_voice_bank_entry(uint32_t which) {return status==SW_VB_READY&&which<SW_VB_ENTRIES?entry_at[which]:0;}
int sw_voice_bank_boot(const void *image,uint32_t bytes,void (*watchdog)(void)) {
 const uint8_t *p=(const uint8_t *)image;
 for(uint32_t i=0;i<SW_VB_ENTRIES;i++)entry_at[i]=0;
 status=SW_VB_MISSING;
 if(!p)return status;
 if(bytes!=SW_VB_SLOT_BYTES)return status=SW_VB_SIZE;
 if(word(p)!=0x42564242u||word(p+4)!=1u||word(p+8)!=SW_VB_HEADER_BYTES+SW_VB_PCM_BYTES||
    word(p+12)!=SW_VB_PAYLOAD_CRC||word(p+16)!=SW_VB_ENTRIES||word(p+20)!=SW_VB_PCM_BYTES)return status=SW_VB_FORMAT;
 /* The header fingerprint pins IDs, offsets, lengths, per-entry CRCs and
  * zeroed reserved bytes; lengths, rates and roots stay compiled constants. */
 if(crc(p,SW_VB_HEADER_BYTES,watchdog)!=SW_VB_HEADER_CRC)return status=SW_VB_HEADER;
 if(crc(p+SW_VB_HEADER_BYTES,SW_VB_PCM_BYTES,watchdog)!=SW_VB_PAYLOAD_CRC)return status=SW_VB_CONTENT;
 for(uint32_t i=0,at=SW_VB_HEADER_BYTES;i<SW_VB_ENTRIES;i++) {
  if(word(p+32+i*16)!=i+1u||word(p+36+i*16)!=at||word(p+40+i*16)!=entry_bytes[i])return status=SW_VB_FORMAT;
  entry_at[i]=p+at;at+=entry_bytes[i];
 }
 return status=SW_VB_READY;
}
