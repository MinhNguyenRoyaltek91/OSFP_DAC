#include "power_cycle_counter.h"
#include "flash_operations.h"
#include "wear_leveling.h"
#include "pcc.h"
#include "OSFP_DAC_main.h"
#include "module_common_def.h"
#include "cmis.h"

// Boot-time power-cycle accounting now lives entirely in pcc.c
// (independent 128-slot flash page, see pcc.h). This stops the every-boot
// full-page erase+copy that used to piggyback the counter onto the
// WL_PAGE_A/B, 3 slots each, CMIS-image rotation (see wear_leveling.c) -- that rotation
// now only runs when a host CMIS write is actually persisted
// (power_cycle_increment(FLASH_UPDATE_WRITE), called from OSFP_DAC_main.c).

void power_cycle_init(void) {
    uint16_t count;

#ifndef M_RSTn_PIN_ENABLE
    // Reset sources other than pin/power-on/supply-monitor (i.e. a
    // software/M_RSTn-triggered reset) are excluded from the count.
    if (!(RSTSRC & RESET_SOURCE_CHECK))
      {
        count = pcc_update_on_boot();
      }
    else
      {
        count = pcc_get();
      }
#else
    // M_RSTn_PIN_ENABLE is currently defined, so this exclusion is inactive:
    // every reset (including M_RSTn-triggered) counts as a power cycle.
    count = pcc_update_on_boot();
#endif

    cmis_page_buffer[CMIS_OFFSET_PAGE_00H_INSERTION_COUNTER_HW]     = (uint8_t) (count >> 8);
    cmis_page_buffer[CMIS_OFFSET_PAGE_00H_INSERTION_COUNTER_HW + 1] = (uint8_t) (count & 0xFFu);
}

void power_cycle_set_count(uint16_t u16count) {
    uint16_t count = pcc_set(u16count);

    cmis_page_buffer[CMIS_OFFSET_PAGE_00H_INSERTION_COUNTER_HW]     = (uint8_t) (count >> 8);
    cmis_page_buffer[CMIS_OFFSET_PAGE_00H_INSERTION_COUNTER_HW + 1] = (uint8_t) (count & 0xFFu);
}

void power_cycle_increment(bool bFlashUpdateWrite) {
    // Only the host-write persistence path remains here; PCC accounting
    // is handled by power_cycle_init() above.
    if (bFlashUpdateWrite == FLASH_UPDATE_WRITE)
      {
        cmis_page_buffer[CMIS_OFFSET_LOWER_PAGE_SELECT_BYTE] = 0; // clear page select before program
        wl_write_data(NULL, 0);
      }
}
