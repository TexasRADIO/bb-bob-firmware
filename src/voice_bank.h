/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef SW_VOICE_BANK_H
#define SW_VOICE_BANK_H
#include <stdint.h>
/* R38 show/voice bank: the immutable slot [0xB4000, 0xDC000), written only by
 * the release loader (never by the app's bank console). Version 1 carries the
 * four period instruments; sw_period_timbres_boot copies them into the pool
 * cache it already uses, so audio never reads this slot. */
#define SW_VB_FLASH_OFFSET 0xB4000u
#define SW_VB_SLOT_BYTES 163840u
#define SW_VB_HEADER_BYTES 512u
#define SW_VB_PCM_BYTES 27200u
enum {SW_VB_MISSING=0,SW_VB_READY=1,SW_VB_SIZE=-1,SW_VB_FORMAT=-2,SW_VB_HEADER=-3,SW_VB_CONTENT=-4};
enum {SW_VB_ARCHTOP=0,SW_VB_KICK=1,SW_VB_SNARE=2,SW_VB_HAT=3,SW_VB_ENTRIES=4};
/* Startup only, before any engine renders. Validates in place (no copy, no
 * writes). A failed check publishes no pointers; the period cache stays silent
 * and the boot status reports the banks as needing a reinstall. */
int sw_voice_bank_boot(const void *image,uint32_t bytes,void (*watchdog)(void));
int sw_voice_bank_status(void);
/* Valid only after a READY boot; 0 otherwise. */
const uint8_t *sw_voice_bank_entry(uint32_t which);
#endif
