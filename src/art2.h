/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef SW_ART2_H
#define SW_ART2_H
#include "display.h"
#define SW_ART2_OFFSET 27712u
#define SW_ART2_LIMIT 136128u
/* Immutable R39 scene layers in the unused tail of the R38 show/voice slot.
 * No allocation or writes; failure detaches every pointer. */
int sw_art2_open(const void *voice,uint32_t bytes,void (*poll)(void));
int sw_art2_ready(void);
int sw_art2_blit(uint32_t id,sw_rectangle r,void *c,int x,int y,int scale);
#endif
