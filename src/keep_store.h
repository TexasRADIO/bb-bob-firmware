/* SPDX-License-Identifier: GPL-3.0-only
 * Keeps that survive power-off. Pure logic: the caller supplies the flash.
 *
 * WHERE: [0xD8000, 0xDC000), the last four sectors of BB-BOB's own show/voice
 * slot. The bank ends at 0xD7FEA and its checks cover only the bytes it uses,
 * so nothing reads this space. No other data in the FM-1 family is touched: a
 * unit running BB-BOB already gave this slot to it. Installing any package
 * rewrites the slot, so a reinstall starts with empty Keeps.
 *
 * HOW: a journal of 64 one-page records. Each save programs the next blank page
 * with all eight Keeps, a count and a CRC; the newest good record wins. A sector
 * is erased only when the journal enters it, and by then it holds the oldest
 * records, so a save cut at any point leaves the previous record readable. */
#ifndef SW_KEEP_STORE_H
#define SW_KEEP_STORE_H
#include "panel.h"
#define SW_KS_OFFSET 0xD8000u
#define SW_KS_SECTOR 4096u
#define SW_KS_PAGE 256u
#define SW_KS_PAGES 64u
#define SW_KS_BYTES (SW_KS_PAGES*SW_KS_PAGE)
#define SW_KS_KEEPS 8u
typedef struct {
 /* 0 = done. `page` is SW_KS_PAGE bytes in RAM; offsets are flash offsets. */
 int (*read)(uint32_t offset,uint8_t *page);
 int (*erase)(uint32_t sector);
 int (*program)(uint32_t offset,const uint8_t *page);
} sw_keep_flash;
enum {SW_KS_OK=0,SW_KS_READ=-1,SW_KS_ERASE=-2,SW_KS_PROGRAM=-3,SW_KS_VERIFY=-4};
/* Reads the newest good record into keeps[8] and the one before it into
 * before[8], which is all empty when there is no earlier one (before may be 0).
 * Returns 1 when a record was found and 0 when there is none. SW_KS_READ means
 * the flash could not be read: the Keeps may still be there, so the caller must
 * not save over them. keeps and before change only when 1 is returned.
 * `page` is 256 bytes of work space. */
int sw_keep_store_load(const sw_keep_flash *f,sw_keep *keeps,sw_keep *before,uint8_t *page);
/* Writes all eight Keeps as the newest record and reads it back. */
int sw_keep_store_save(const sw_keep_flash *f,const sw_keep *keeps,uint8_t *page);
#endif
