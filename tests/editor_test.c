/* Host contract for the BB-BOB shared-editor foreground adapter. */
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "swing.h"
#include "panel.h"

static sw_engine band;
static sw_panel panel;
static uint8_t incoming[128];
static uint32_t incoming_length,pending;
static uint8_t sent[4][180];
static uint32_t sent_length[4],sent_count;
static uint32_t last_cue=SWP_CUE_COUNT,cue_count;
static int fail_send;

static uint32_t critical_begin(void){return 0;}
static void critical_end(uint32_t start){(void)start;}
static int ota_frame_get(const uint8_t **p,uint32_t *n){if(!pending)return 0;*p=incoming;*n=incoming_length;return 1;}
static void ota_frame_done(void){pending=0;}
/* Real usb.c returns zero on success and -1 on timeout. */
static int ota_wire_send(const uint8_t *p,uint32_t n){assert(!pending);if(fail_send)return -1;assert(sent_count<4&&n<=sizeof sent[0]);memcpy(sent[sent_count],p,n);sent_length[sent_count++]=n;return 0;}
void sw_panel_cue(sw_engine *e,sw_panel *p,uint32_t cue){(void)e;(void)p;last_cue=cue;cue_count++;}
uint32_t sw_classic_slots(void){return 63;}
uint32_t sw_classic_available(uint32_t index){return index<63;}
uint32_t sw_classic_ready_count(void){return 63;}
void sw_command(sw_engine *e,uint32_t command,int32_t value){
 switch(command){
 case SW_PLAY:e->playing=!e->playing;break;case SW_TEMPO:e->bpm=(uint16_t)value;break;
 case SW_SWING:e->swing=(uint16_t)value;break;case SW_KEY:e->key_next=(uint8_t)value;break;
 case SW_FORM:e->form_next=(uint8_t)value;break;case SW_PLAYER:e->players^=(uint8_t)(1u<<value);break;
 case SW_MODERN:e->modern_target=value*.01f;break;case SW_HIPHOP:e->hiphop_target=value*.01f;break;
 case SW_AIR:e->air=value*.01f;break;case SW_GLOW:e->glow=value*.01f;break;
 case SW_SWELL:e->swell=value*.01f;break;case SW_FIDDLE_COLOUR:e->fiddle_colour=(uint8_t)value;break;
 case SW_TEXTURE:e->texture=(uint8_t)value;break;case SW_AUTO_CALL:e->auto_calls=(uint8_t)value;break;
 case SW_SOURCE_SOLOS:e->source_solos=(uint8_t)value;break;case SW_CUE:e->spoken=(uint8_t)value;break;
 case SW_CLASSIC_SELECT:e->classic_choice=(uint8_t)value;e->classic_request=1;break;default:break;
 }
}

#include "../src/editor.inc"

static void receive(uint8_t type,uint16_t seq,const uint8_t *payload,uint32_t length){
 static const uint8_t prefix[]={0,0x22,0x24,0x35,0x05};
 sent_count=0;
 memcpy(incoming,prefix,sizeof prefix);incoming[5]=type;incoming[6]=(uint8_t)(seq>>7);incoming[7]=(uint8_t)(seq&127u);
 memcpy(incoming+8,payload,length);incoming_length=8+length;pending=1;sent_count=0;bob_editor_service();
}
static void transaction(uint8_t scope,uint8_t target,uint16_t field,uint16_t value){
 uint8_t begin[]={(uint8_t)((editor.revision>>21)&127u),(uint8_t)((editor.revision>>14)&127u),
                  (uint8_t)((editor.revision>>7)&127u),(uint8_t)(editor.revision&127u),scope,0,9};
 uint8_t set[]={scope,target,(uint8_t)(field>>7),(uint8_t)(field&127u),(uint8_t)(value>>7),(uint8_t)(value&127u)};
 const uint8_t commit[]={0,9};
 receive(BB_ED_MSG_TX_BEGIN,3,begin,sizeof begin);assert(sent_count==1&&sent[0][6]==BB_ED_MSG_ACK);
 receive(BB_ED_MSG_SET,4,set,sizeof set);assert(sent_count==1&&sent[0][6]==BB_ED_MSG_APPLIED);
 receive(BB_ED_MSG_TX_COMMIT,5,commit,sizeof commit);assert(sent_count==1&&sent[0][6]==BB_ED_MSG_ACK);
}
int main(void){
 memset(&band,0,sizeof band);memset(&panel,0,sizeof panel);band.bpm=168;band.swing=59;band.players=0x3f;
 band.air=.24f;band.glow=.5f;band.swell=.28f;band.texture=70;band.auto_calls=band.source_solos=band.spoken=1;
 bob_editor_init();
 {const uint8_t hello[]={0};receive(BB_ED_MSG_HELLO,1,hello,sizeof hello);assert(sent_count==1&&sent[0][6]==BB_ED_MSG_HELLO_REPLY&&sent[0][10]==BB_ED_PRODUCT_BB_BOB);assert((((uint32_t)sent[0][11]<<7)|sent[0][12])==SW_BOB_REVISION);}
 receive(BB_ED_MSG_SNAPSHOT_BEGIN,2,0,0);assert(sent_count==2&&sent[0][6]==BB_ED_MSG_SNAPSHOT_CHUNK&&sent[1][6]==BB_ED_MSG_SNAPSHOT_END);
 transaction(7,0,ED_BPM,1230);assert(band.bpm==123);
 transaction(0x21,6,ED_PLAYER_BASE+6,1);assert((band.players&(1u<<6))!=0);
 receive(BB_ED_MSG_PLAY,6,0,0);assert(band.playing==1);receive(BB_ED_MSG_PLAY,7,0,0);assert(band.playing==1);
 for(uint8_t cue=0;cue<SWP_CUE_COUNT;cue++){receive(BB_ED_MSG_CUE,(uint16_t)(8+cue),&cue,1);assert(sent_count==1&&sent[0][6]==BB_ED_MSG_ACK&&sent[0][9]==BB_ED_RESULT_QUEUED);assert(last_cue==cue&&cue_count==(uint32_t)cue+1u);}
 {const uint8_t bad[]={SWP_CUE_COUNT};receive(BB_ED_MSG_CUE,20,bad,1);assert(sent[0][6]==BB_ED_MSG_REJECT&&cue_count==SWP_CUE_COUNT);}
 receive(BB_ED_MSG_CUE,21,0,0);assert(sent[0][6]==BB_ED_MSG_REJECT&&cue_count==SWP_CUE_COUNT);
 editor.tx_open=1;{const uint8_t cue[]={SWP_CUE_FILL};receive(BB_ED_MSG_CUE,22,cue,1);assert(sent[0][6]==BB_ED_MSG_REJECT&&cue_count==SWP_CUE_COUNT);}editor.tx_open=0;
 editor.connected=0;{const uint8_t cue[]={SWP_CUE_FILL};receive(BB_ED_MSG_CUE,23,cue,1);assert(sent[0][6]==BB_ED_MSG_REJECT&&cue_count==SWP_CUE_COUNT);}editor.connected=1;
 fail_send=1;receive(BB_ED_MSG_PING,24,0,0);assert(sent_count==0&&editor.reply_len==0);fail_send=0;
 {const uint8_t short_editor[]={0,0x22,0x24,0x35,0x05,BB_ED_MSG_PING,0};
  memcpy(incoming,short_editor,sizeof short_editor);incoming_length=sizeof short_editor;pending=1;
  sent_count=0;bob_editor_service();assert(pending==0&&sent_count==0);
  receive(BB_ED_MSG_PING,25,0,0);assert(pending==0&&sent_count==1&&sent[0][6]==BB_ED_MSG_PONG);}
 {const uint32_t revision=editor.revision;
  const uint8_t long_begin[]={0,0,0,0,0x22,0,55,0};
  receive(BB_ED_MSG_TX_BEGIN,26,long_begin,sizeof long_begin);
  assert(sent_count==1&&sent[0][6]==BB_ED_MSG_REJECT&&!editor.tx_open);
  const uint8_t begin[]={0,0,0,0,0x22,0,55};
  receive(BB_ED_MSG_TX_BEGIN,27,begin,sizeof begin);
  assert(sent_count==1&&sent[0][6]==BB_ED_MSG_ACK&&editor.tx_open);
  const uint8_t long_set[]={0x22,0,0x44,0x26,0,100,0};
  receive(BB_ED_MSG_SET,28,long_set,sizeof long_set);
  assert(sent_count==1&&sent[0][6]==BB_ED_MSG_REJECT&&!editor.staged_valid);
  receive(BB_ED_MSG_SET,29,long_set,sizeof long_set-1u);
  assert(sent_count==1&&sent[0][6]==BB_ED_MSG_APPLIED&&editor.staged_valid);
  const uint8_t long_commit[]={0,55,0};
  receive(BB_ED_MSG_TX_COMMIT,30,long_commit,sizeof long_commit);
  assert(sent_count==1&&sent[0][6]==BB_ED_MSG_REJECT&&editor.tx_open&&editor.revision==revision);
  receive(BB_ED_MSG_TX_ABORT,31,0,0);assert(!editor.tx_open&&editor.revision==revision);
  const uint8_t extra[]={0};const uint8_t playing=band.playing;
  receive(BB_ED_MSG_PLAY,32,extra,sizeof extra);
  assert(sent_count==1&&sent[0][6]==BB_ED_MSG_REJECT&&band.playing==playing);}
 { /* COMMIT may apply even when its ACK is lost. Retrying the exact frame
      must replay that ACK without applying the action twice. */
  const uint32_t revision=editor.revision;
  const uint8_t begin[]={0,0,0,0,7,0,77};
  const uint8_t set[]={7,0,(uint8_t)(ED_SWING>>7),(uint8_t)(ED_SWING&127u),0,58};
  const uint8_t commit[]={0,77};
  fail_send=1;receive(BB_ED_MSG_TX_BEGIN,40,begin,sizeof begin);fail_send=0;
  assert(sent_count==0&&editor.tx_open);
  receive(BB_ED_MSG_TX_BEGIN,40,begin,sizeof begin);
  assert(sent_count==1&&sent[0][6]==BB_ED_MSG_ACK&&editor.tx_open);
  fail_send=1;receive(BB_ED_MSG_SET,41,set,sizeof set);fail_send=0;
  assert(sent_count==0&&editor.staged_valid);
  receive(BB_ED_MSG_SET,41,set,sizeof set);
  assert(sent_count==1&&sent[0][6]==BB_ED_MSG_APPLIED&&editor.staged_valid);
  fail_send=1;receive(BB_ED_MSG_TX_COMMIT,42,commit,sizeof commit);fail_send=0;
  assert(sent_count==0&&editor.revision==revision+1u&&!editor.tx_open&&band.swing==58);
  receive(BB_ED_MSG_SETTLE,43,0,0);assert(sent_count==1&&sent[0][6]==BB_ED_MSG_SETTLE_REPLY);
  receive(BB_ED_MSG_TX_COMMIT,42,commit,sizeof commit);
  assert(sent_count==1&&sent[0][6]==BB_ED_MSG_ACK&&sent[0][9]==BB_ED_RESULT_QUEUED);
  assert(editor.revision==revision+1u&&band.swing==58);
  receive(BB_ED_MSG_HELLO,44,(const uint8_t[]){0},1);
  assert(!editor.replay_valid&&sent_count==1&&sent[0][6]==BB_ED_MSG_HELLO_REPLY);
 }
 {const uint8_t foreign[]={0x7d,0x42,0x42,1};memcpy(incoming,foreign,sizeof foreign);incoming_length=sizeof foreign;pending=1;bob_editor_service();assert(pending==1);}
 return 0;
}
