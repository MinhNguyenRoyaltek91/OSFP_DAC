#ifndef WEAR_LEVELING_H
#define WEAR_LEVELING_H

#include <SI_EFM8BB50_Register_Enums.h>

// Wear leveling configuration
#define WL_NUM_PAGES        3

// Page addresses
#define WL_PAGE_A           0x1000  // Page 2
#define WL_PAGE_B           0x1800  // Page 3
#define WL_PAGE_C           0x2000  // Page 4
#define FLASH_UPPER_LIMIT    0x2800
#define FLASH_LOWER_LIMIT    WL_PAGE_A-1

// Data structure
#define WL_DATA_SIZE        280     // CMIS + power cycle + metadata
#define WL_MAGIC            0x5AA5
#define WL_HEADER_SIZE      8

typedef struct {
    uint16_t magic;
    uint16_t sequence;
    uint16_t checksum;
    uint16_t reserved;
} wl_header_t;

// Function prototypes
void wl_init(void);
uint16_t wl_find_active_page(void);
void wl_write_data(uint8_t *uxdata, uint16_t len, bool bFlashUpdateWrite);
void wl_read_data(uint8_t *uxdata, uint16_t len);

#endif
