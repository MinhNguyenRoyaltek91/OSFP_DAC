#ifndef POWER_CYCLE_COUNTER_H
#define POWER_CYCLE_COUNTER_H

#include <SI_EFM8BB50_Register_Enums.h>

// Power cycle counter - now uses wear leveling
#define POWER_CYCLE_MAGIC               0xB4D2      // Magic number to verify valid data
#define POWER_CYCLE_WRITE               false
#define FLASH_UPDATE_WRITE              true

#define PC_CALCULATE_CHECKSUM(PC_DATA)  ((PC_DATA)->magic ^ \
                                         (uint16_t)((PC_DATA)->count))

// Structure for power cycle data
typedef struct {
    uint16_t magic;
    uint16_t count;
    uint16_t checksum;
    uint16_t reserved;
} power_cycle_data_t;

// Function prototypes
void power_cycle_init(void);
void power_cycle_increment(bool bFlashUpdateWrite);
void power_cycle_set_count(uint16_t u16count);

#endif
