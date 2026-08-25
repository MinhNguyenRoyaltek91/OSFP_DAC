#include "module_common_def.h"
#include "wear_leveling.h"
#include "flash_operations.h"
#include "power_cycle_counter.h"
#include "OSFP_DAC_main.h"
#include "cmis.h"


static uint16_t current_active_page = WL_PAGE_A;
static uint16_t current_sequence = 0;

static uint16_t wl_get_next_page(uint16_t current_page) {
    switch (current_page) {
        case WL_PAGE_A: return WL_PAGE_B;
        case WL_PAGE_B: return WL_PAGE_C;
        case WL_PAGE_C: return WL_PAGE_A;
        default: return WL_PAGE_A;
    }
}

uint16_t wl_find_active_page(void) {
    uint16_t pages[WL_NUM_PAGES] = {WL_PAGE_A, WL_PAGE_B, WL_PAGE_C};
    uint16_t max_sequence = 0;
    uint16_t active_page = WL_PAGE_A;
    uint8_t i;
    wl_header_t header;

    for (i = 0; i < WL_NUM_PAGES; i++) {
        // Read header
        flash_read_block(pages[i]+WL_DATA_SIZE, (uint8_t *)&header, sizeof(wl_header_t));


        // Check if valid and newer
        if (header.magic == WL_MAGIC && header.sequence > max_sequence)
        {
            max_sequence = header.sequence;
            active_page = pages[i];
        }
    }

    current_sequence = max_sequence;
    return active_page;
}

void wl_init(void) {
    current_active_page = wl_find_active_page();
}

void wl_write_data(uint8_t *uxdata, uint16_t len, bool bFlashUpdateWrite) {
    uint16_t next_page;
    wl_header_t header;
    uint8_t *ptr = (uint8_t *)&header;
    uint8_t u8checksum = 0;

    // Prepare header
    header.magic = WL_MAGIC;
    header.sequence = ++current_sequence;
    header.checksum = 0; // ponytail: read path never verifies it, only magic+sequence
    header.reserved = 0;

    if (!bFirstPowerUp)
    {
        next_page = wl_get_next_page(current_active_page);

        if (bFlashUpdateWrite == POWER_CYCLE_WRITE)
        {
            // Erase next page
            flash_erase_page(next_page);

            // Write lower and upper page data
            flash_copy(next_page, current_active_page, ALL_PAGES_SIZE);
        }
        else  // FLASH_UPDATE_WRITE
        {
            u8checksum = cmis_page_checksum(&cmis_page_buffer[CMIS_OFFSET_PAGE_00H_START], CMIS_CHECKSUM_RANGE);
            cmis_page_buffer[CMIS_PAGE_00H_CHECK_CODE_BASE] = u8checksum;

            // Erase next page
            flash_erase_page(next_page);
            // Program lower page
            flash_write_block(next_page, cmis_page_buffer, CMIS_PAGE_SIZE);
            // Program upper page
            flash_write_block((uint16_t)(next_page+CMIS_PAGE_SIZE), (uint8_t *)&cmis_page_buffer[CMIS_PAGE_SIZE], CMIS_PAGE_SIZE);
        }
    }
    else
    {
        bFirstPowerUp = false;
        next_page = WL_PAGE_A;
    }
    
    // Write header
    flash_write_block((next_page + WL_DATA_SIZE), ptr, sizeof(wl_header_t));
    
    // Write uxdata(hardware reset counter)
    flash_write_block((next_page + WL_DATA_SIZE + WL_HEADER_SIZE), uxdata, len);

    current_active_page = next_page;
}

void wl_read_data(uint8_t *uxdata, uint16_t len) {
    // Read uxdata(hardware reset counter) from active page
    flash_read_block(current_active_page + WL_DATA_SIZE + WL_HEADER_SIZE, uxdata, len);
}

