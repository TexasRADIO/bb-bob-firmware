/* SPDX-License-Identifier: GPL-3.0-only
 * BB-BOB foreground SysEx handoff. One producer (USB receive) and one
 * consumer (editor / base / updater foreground) own distinct queue indices.
 */
#ifndef BB_SYSEX_QUEUE_H
#define BB_SYSEX_QUEUE_H
#include <stdint.h>

#define BB_SX_FRAME_BYTES 640u
#define BB_SX_FRAME_SLOTS 2u
#ifndef RING_PUBLISH
#define RING_PUBLISH() __asm__ volatile("" ::: "memory")
#endif

typedef struct {
    uint8_t frames[BB_SX_FRAME_SLOTS][BB_SX_FRAME_BYTES];
    uint16_t lengths[BB_SX_FRAME_SLOTS];
    volatile uint32_t read, write, completed, drops, overlong;
    uint16_t used;
    uint8_t collecting;
} bb_sysex_queue;

static inline void bb_sx_q_begin(bb_sysex_queue *q)
{
    q->used = 0;
    q->collecting = q->write - q->read < BB_SX_FRAME_SLOTS;
    if (!q->collecting) q->drops++;
}

static inline void bb_sx_q_byte(bb_sysex_queue *q, uint8_t byte)
{
    if (!q->collecting) return;
    if (q->used < BB_SX_FRAME_BYTES)
        q->frames[q->write % BB_SX_FRAME_SLOTS][q->used++] = byte;
    else {
        q->collecting = 0;
        q->overlong++;
        q->drops++;
    }
}

static inline void bb_sx_q_end(bb_sysex_queue *q)
{
    if (q->collecting && q->used) {
        q->lengths[q->write % BB_SX_FRAME_SLOTS] = q->used;
        RING_PUBLISH();
        q->write++;
        q->completed++;
    }
    q->collecting = 0;
}

static inline void bb_sx_q_abort(bb_sysex_queue *q)
{
    q->collecting = 0;
    q->used = 0;
}

static inline int bb_sx_q_get(bb_sysex_queue *q, const uint8_t **frame, uint32_t *length)
{
    if (q->read == q->write) return 0;
    RING_PUBLISH();
    *frame = q->frames[q->read % BB_SX_FRAME_SLOTS];
    *length = q->lengths[q->read % BB_SX_FRAME_SLOTS];
    return 1;
}

static inline void bb_sx_q_done(bb_sysex_queue *q)
{
    RING_PUBLISH();
    q->read++;
}

static inline void bb_sx_q_reset(bb_sysex_queue *q)
{
    /* A USB bus reset can interrupt the foreground while it holds a frame
     * pointer. Preserve completed slots as the pinned single-slot driver did;
     * only discard an unfinished receive so the ISR cannot overwrite a reader. */
    bb_sx_q_abort(q);
}
#endif
