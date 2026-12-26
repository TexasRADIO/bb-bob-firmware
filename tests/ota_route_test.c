/* A retired editor frame must not block the foreground updater. */
#include <assert.h>
#include <stdint.h>
#include <string.h>
#define FELUCCA_ID "FM-1_92361043"
#define OTA_POOL
#include "../src/bb_ota.inc"
#include "../src/bb_base.h"

static uint8_t incoming[80],reply[80];
static uint32_t incoming_len,reply_len,pending;
static int ota_wire_send(const uint8_t *p,uint32_t n){assert(!pending);assert(n<=sizeof reply);memcpy(reply,p,n);reply_len=n;return 0;}
static int ota_frame_get(const uint8_t **p,uint32_t *n){if(!pending)return 0;*p=incoming;*n=incoming_len;return 1;}
static void ota_frame_done(void){pending=0;}
static int ota_frame_reserved(const uint8_t *p,uint32_t n){return bb_sx_command(p,n)!=0;}
static uint32_t ota_now_ms(void){return 0;}
static void ota_idle(void){}
static int ota_erase(uint32_t off){(void)off;return -1;}
static int ota_prog(uint32_t off,const void *p,uint32_t n){(void)off;(void)p;(void)n;return -1;}
static int ota_fread(uint32_t off,void *p,uint32_t n){(void)off;(void)p;(void)n;return -1;}
static void ota_show(uint32_t step,int32_t code){(void)step;(void)code;}
static void ota_commit(const uint8_t *parm){(void)parm;assert(0);}

int main(void){
 static const uint8_t editor_frame[]={0,0x22,0x24,0x35,0x05,0x10,0,7,0};
 memcpy(incoming,editor_frame,sizeof editor_frame);incoming_len=sizeof editor_frame;pending=1;
 ota_service();assert(!pending&&reply_len==0);
 uint8_t raw[]={0,0x59,0x11,0,0,0,0xff};
 incoming_len=ota_pack7(raw,sizeof raw,incoming);pending=1;
 ota_service();assert(!pending&&reply_len>0&&reply[0]==0xf0&&reply[reply_len-1]==0xf7);
 /* A command that arrives between bb_service and here waits for the next pass. */
 static const uint8_t stop_frame[]={BB_SX_ID0,BB_SX_ID1,BB_SX_ID2,BB_CMD_STOP};
 memcpy(incoming,stop_frame,sizeof stop_frame);incoming_len=sizeof stop_frame;pending=1;reply_len=0;
 ota_service();assert(pending&&reply_len==0&&!memcmp(incoming,stop_frame,sizeof stop_frame));
 return 0;
}
