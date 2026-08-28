#ifndef WEAR_LEVELING_SAFER_H
#define WEAR_LEVELING_SAFER_H

#include <SI_EFM8BB50_Register_Enums.h>
#include "wear_leveling.h"

/* CMIS uses 2 pages (A/B). Counter uses 3 pages in power_cycle_counter.h.
 * Call sites use wl_safer_*. Do not link wear_leveling.c in the same build.
 */

#define WL_SAFER_SLOTS_PER_PAGE  1
#define WL_SAFER_SLOT_SIZE       0x280
#define WL_SAFER_CMIS_SIZE       256
#define WL_SAFER_PC_SIZE         8
#define WL_SAFER_PAD_TO_HDR      (WL_DATA_SIZE - WL_SAFER_CMIS_SIZE)
#define WL_SAFER_TAIL_SIZE       (WL_SAFER_SLOT_SIZE - WL_DATA_SIZE - WL_HEADER_SIZE - WL_SAFER_PC_SIZE)

/* One flash slot. Address of slot = page + (slot_index * WL_SAFER_SLOT_SIZE).
 * Page A slot 0 starts at 0x1000 (4096). Currently only slot 0 is used.
 *
 *   cmis.lower_page[]   +0
 *   cmis.upper_page[]   +128
 *   pad_to_header[]     +256   (keeps header at +280, same as V09)
 *   header              +280
 *   unused_legacy_pc[]  +288   (old V09 counter; live counter is on PC pages)
 *   unused_tail[]       +296
 */
typedef struct {
    uint8_t lower_page[128];   /* I2C 0x00-0x7F */
    uint8_t upper_page[128];   /* I2C 0x80-0xFF */
} wl_safer_cmis_t;

typedef struct {
    wl_safer_cmis_t cmis;
    uint8_t         pad_to_header[WL_SAFER_PAD_TO_HDR];
    wl_header_t     header;
    uint8_t         unused_legacy_pc[WL_SAFER_PC_SIZE];
    uint8_t         unused_tail[WL_SAFER_TAIL_SIZE];
} wl_safer_slot_t;

#define WL_SAFER_HDR_OFF         WL_DATA_SIZE
#define WL_SAFER_DATA_OFF        (WL_DATA_SIZE + WL_HEADER_SIZE)

void wl_safer_init(void);
uint16_t wl_safer_find_active_page(void);
uint16_t wl_safer_find_active_addr(void);  /* slot start; use this to load CMIS */
void wl_safer_write_data(bool bFlashUpdateWrite);
void wl_safer_read_data(uint8_t *uxdata, uint16_t len);

#endif
