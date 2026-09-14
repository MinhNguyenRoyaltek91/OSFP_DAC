#ifndef WEAR_LEVELING_H
#define WEAR_LEVELING_H

#include <SI_EFM8BB50_Register_Enums.h>

// Two pages (A/B). Each MCU flash page is 2048 bytes and holds 3 slots.
// Fill slot 0, then 1, then 2. When the page is full, erase the other
// page (one flash_erase_page) and start again at slot 0.
#define WL_NUM_PAGES        2
#define WL_SLOTS_PER_PAGE   3
#define WL_SLOT_SIZE        0x200u  // 512-byte slot inside the 2048-byte MCU page
#define WL_PAGE_STRIDE      0x800u  // one EFM8BB50 flash page (2048 bytes)
#define WL_SLOT_NONE        0xFFu   // no valid slot on this page
#define WL_SLOT_EMPTY       0u      // erased, can program
#define WL_SLOT_COMPLETE    1u      // header checksum OK — keep as origin
#define WL_SLOT_INCOMPLETE  2u      // torn write — skip, do not reuse

// Page bases (aligned to 2048-byte erase pages).
// MCU page 2 (0x1000-0x17FF) is CODE: the image already contains
// fw_ver[] and factory CMIS tables there. Do not store slots at 0x1000.
#define WL_PAGE_A           0x1800  // MCU page 3: slots 0x1800, 0x1A00, 0x1C00
#define WL_PAGE_B           0x2000  // MCU page 4: slots 0x2000, 0x2200, 0x2400
#define FLASH_UPPER_LIMIT    0x2800
#define FLASH_LOWER_LIMIT    WL_PAGE_A-1

// Data layout inside one slot
#define WL_DATA_SIZE        280     // CMIS + power cycle + metadata
#define WL_MAGIC            0x5AA5
#define WL_HEADER_SIZE      8
#define WL_LAYOUT_VER       2u  // bump: slots moved off CODE page 0x1000

typedef struct {
    uint16_t magic;
    uint16_t sequence;
    uint16_t checksum;  // 0 on first write; after update = magic+sequence+reserved
    uint16_t reserved;  // WL_LAYOUT_VER; mismatch on boot reloads factory CMIS
} wl_header_t;

void wl_init(void);

// Active page: WL_PAGE_A or WL_PAGE_B (the page holding the newest sequence).
uint16_t wl_find_active_page(void);

// Active slot on that page: 0, 1, or 2. WL_SLOT_NONE if the page is empty.
uint8_t wl_find_active_slot(uint16_t page);

// Byte address of (page, slot).
uint16_t wl_slot_addr(uint16_t page, uint8_t slot);

// Byte address of the newest valid slot (empty flash -> page A slot 0).
uint16_t wl_active_addr(void);

void wl_write_data(uint8_t *uxdata, uint16_t len);
void wl_read_data(uint8_t *uxdata, uint16_t len);
void wl_erase_all_slots(void);

uint16_t wl_calc_header_checksum(uint16_t magic, uint16_t sequence, uint16_t reserved);

#endif
