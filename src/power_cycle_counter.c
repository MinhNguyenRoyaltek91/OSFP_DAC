#include "power_cycle_counter.h"
#include "flash_operations.h"
#include "wear_leveling.h"
#include "OSFP_DAC_main.h"
#include "module_common_def.h"
#include "cmis.h"


static uint16_t power_cycle_count = 0;
power_cycle_data_t pcdata;

void power_cycle_init(void) {
    // Initialize wear leveling
    wl_init();
    
    // Read power cycle data using wear leveling
    wl_read_data((uint8_t *)&pcdata, sizeof(power_cycle_data_t));
    
    // Verify data integrity
    if (pcdata.magic == POWER_CYCLE_MAGIC &&
        pcdata.checksum == PC_CALCULATE_CHECKSUM(&pcdata)) {
        power_cycle_count = pcdata.count;
    } else {
        power_cycle_count = 0;
    }
    
    // Increment and save new count
    IE_EA = BIT_DISABLE;
    power_cycle_increment(POWER_CYCLE_WRITE);
    IE_EA = BIT_ENABLE;
}

void power_cycle_set_count(uint16_t u16count) {
    power_cycle_count = u16count;
}

void power_cycle_increment(bool bFlashUpdateWrite) {
    if (bFlashUpdateWrite == POWER_CYCLE_WRITE)
    {
#ifndef M_RSTn_PIN_ENABLE
      if (!(RSTSRC & RESET_SOURCE_CHECK))
#endif
        power_cycle_count++;
    }

    
    // Prepare data structure
    pcdata.magic = POWER_CYCLE_MAGIC;
    pcdata.count = power_cycle_count;
    pcdata.checksum = PC_CALCULATE_CHECKSUM(&pcdata);

    // Write pcdata using wear leveling (handles page rotation automatically)
    cmis_page_buffer[CMIS_OFFSET_LOWER_PAGE_SELECT_BYTE] = 0; // clear page select before program
    wl_write_data((uint8_t *)&pcdata, sizeof(power_cycle_data_t), bFlashUpdateWrite);

    cmis_page_buffer[CMIS_OFFSET_PAGE_00H_INSERTION_COUNTER_HW] = (pcdata.count>>8);
    cmis_page_buffer[CMIS_OFFSET_PAGE_00H_INSERTION_COUNTER_HW+1] = (pcdata.count&0x00FF);
}
