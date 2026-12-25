/* SPDX-License-Identifier: GPL-3.0-only
 * The audio half size is a scheduling choice, not a sound: every song renders the
 * same samples in 128-frame and 256-frame halves. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "swing.h"
enum {SECONDS=10,FRAMES=SECONDS*44100/256*256};
static sw_engine e;
static float reference[FRAMES*2];
static void start(uint32_t slot,int now,int funk) {
 sw_init(&e,301026u);sw_command(&e,SW_CLASSIC_MODE,1);sw_command(&e,SW_CLASSIC_SELECT,(int)slot);
 assert(sw_prepare_classic(&e,slot));e.classic_request=0;
 sw_command(&e,SW_MODERN,now);sw_command(&e,SW_HIPHOP,funk);sw_command(&e,SW_PLAY,0);
}
int main(void) {
 static const int style[4][2]={{0,0},{50,0},{100,0},{100,100}};
 static float half[512];uint32_t runs=0;double energy=0;
 /* One whole run after the other: the spoken-call decoder keeps its filter outside the engine. */
 for(uint32_t slot=0;slot<sw_classic_slots();slot++)for(uint32_t s=0;s<4&&sw_classic_available(slot);s++,runs++) {
  start(slot,style[s][0],style[s][1]);
  for(uint32_t f=0;f<FRAMES;f+=128)sw_render(&e,reference+f*2,128);
  start(slot,style[s][0],style[s][1]);
  for(uint32_t f=0;f<FRAMES;f+=256) {
   sw_render(&e,half,256);assert(!memcmp(reference+f*2,half,sizeof half));energy+=half[0]*half[0];
  }
 }
 assert(runs==200&&energy>0);
 printf("Half-size check passed: %u runs of %u s identical at 128 and 256 frames\n",runs,SECONDS);
}
