#ifndef POWER_CYCLE_COUNTER_H
#define POWER_CYCLE_COUNTER_H

#include <SI_EFM8BB50_Register_Enums.h>

// bFlashUpdateWrite values for power_cycle_increment()/wl_write_data().
// PCC accounting moved to pcc.c (see power_cycle_counter.c);
// power_cycle_increment() now only handles the FLASH_UPDATE_WRITE
// (host CMIS write) persistence path.
#define POWER_CYCLE_WRITE               false
#define FLASH_UPDATE_WRITE              true

// Function prototypes
void power_cycle_init(void);
void power_cycle_increment(bool bFlashUpdateWrite);
void power_cycle_set_count(uint16_t u16count);

#endif
