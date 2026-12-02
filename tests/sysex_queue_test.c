/* BB-BOB USB-to-foreground queue: order, capacity and bounded drop policy. */
#include <assert.h>
#include <stdint.h>
#include "bb_sysex_queue.h"

static bb_sysex_queue q;
static void send(uint8_t a,uint8_t b){bb_sx_q_begin(&q);bb_sx_q_byte(&q,a);bb_sx_q_byte(&q,b);bb_sx_q_end(&q);}

int main(void)
{
    const uint8_t *frame;uint32_t length;
    send(1,2);send(3,4);
    assert(q.completed==2&&q.write-q.read==2);
    bb_sx_q_begin(&q);bb_sx_q_byte(&q,9);bb_sx_q_end(&q);
    assert(q.drops==1&&q.completed==2);
    assert(bb_sx_q_get(&q,&frame,&length)&&length==2&&frame[0]==1&&frame[1]==2);
    /* The producer may fill the other slot while the first is being read. */
    bb_sx_q_done(&q);
    send(5,6);
    assert(bb_sx_q_get(&q,&frame,&length)&&length==2&&frame[0]==3&&frame[1]==4);
    bb_sx_q_done(&q);
    assert(bb_sx_q_get(&q,&frame,&length)&&length==2&&frame[0]==5&&frame[1]==6);
    bb_sx_q_done(&q);
    assert(!bb_sx_q_get(&q,&frame,&length));
    bb_sx_q_begin(&q);
    for(uint32_t i=0;i<BB_SX_FRAME_BYTES;i++)bb_sx_q_byte(&q,(uint8_t)(i&127u));
    bb_sx_q_end(&q);
    assert(bb_sx_q_get(&q,&frame,&length)&&length==BB_SX_FRAME_BYTES&&frame[639]==127u);
    bb_sx_q_done(&q);
    bb_sx_q_begin(&q);
    for(uint32_t i=0;i<=BB_SX_FRAME_BYTES;i++)bb_sx_q_byte(&q,7);
    bb_sx_q_end(&q);
    assert(q.overlong==1&&q.drops==2&&!bb_sx_q_get(&q,&frame,&length));
    send(8,9);bb_sx_q_reset(&q);
    assert(bb_sx_q_get(&q,&frame,&length)&&frame[0]==8);
    bb_sx_q_done(&q);
    send(10,11);
    assert(bb_sx_q_get(&q,&frame,&length)&&frame[0]==10);
    bb_sx_q_done(&q);
    return 0;
}
