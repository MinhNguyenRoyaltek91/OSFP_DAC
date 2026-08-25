#ifndef WEAR_LEVELING_SAFER_H
#define WEAR_LEVELING_SAFER_H

#include <SI_EFM8BB50_Register_Enums.h>
#include "wear_leveling.h"

/* Same 3 flash pages as wear_leveling.c (each erase is still 2048 bytes).
 * Extra idea: 3 records per page. Append into 0xFF space with no erase.
 * When the page is full, write the other page first, then that full page
 * may be erased later when it is reused as the spare.
 *
 * This module is NOT linked in V09. Keep using wear_leveling.c until you
 * switch the Keil project and call sites to wl_safer_*.
 */

#define WL_SAFER_SLOTS_PER_PAGE  3
#define WL_SAFER_SLOT_SIZE       0x280  /* 640 bytes; 3*640 = 1920, 128 unused */

/* Same inner layout as the original page: CMIS at +0, header at +280, counter at +288 */
#define WL_SAFER_HDR_OFF         WL_DATA_SIZE
#define WL_SAFER_DATA_OFF        (WL_DATA_SIZE + WL_HEADER_SIZE)

void wl_safer_init(void);
uint16_t wl_safer_find_active_page(void);
uint16_t wl_safer_find_active_addr(void);  /* slot start; use this to load CMIS */
void wl_safer_write_data(uint8_t *uxdata, uint16_t len, bool bFlashUpdateWrite);
void wl_safer_read_data(uint8_t *uxdata, uint16_t len);

#endif
