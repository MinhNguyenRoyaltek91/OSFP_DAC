#ifndef POWER_CYCLE_COUNTER_H
#define POWER_CYCLE_COUNTER_H

#include <SI_EFM8BB50_Register_Enums.h>

#define POWER_CYCLE_WRITE               false
#define FLASH_UPDATE_WRITE              true

/* Three 512-byte pages for the insertion counter (writes every plug).
 * Empty slot = 0xFFFFFFFF. 0xFFFF is a normal count.
 * Trust n only if before is n-1 (or first) and after is empty or n+1.
 * Full page -> erase NEXT, keep current as backup (A->B->C->A).
 */
#define PC_FLASH_NUM_PAGES              3
#define PC_FLASH_PAGE_A                 0x2000
#define PC_FLASH_PAGE_B                 0x2800
#define PC_FLASH_PAGE_C                 0x3000
#define PC_FLASH_PAGE_SIZE              512
#define PC_FLASH_RECORD_SIZE            4
#define PC_FLASH_RECORDS_PER_PAGE       (PC_FLASH_PAGE_SIZE / PC_FLASH_RECORD_SIZE)
#define PC_FLASH_BLANK                  0xFFFFFFFFUL
#define PC_FLASH_COUNT_MAX              0xFFFFFFFEUL
#define PC_SLOT_NONE                    0xFFFF

typedef struct {
    uint32_t count;
} power_cycle_data_t;

void power_cycle_init(void);
void power_cycle_increment(bool bFlashUpdateWrite);
void power_cycle_set_count(uint16_t u16count);

#endif
