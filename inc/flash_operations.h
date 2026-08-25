#ifndef FLASH_OPERATIONS_H
#define FLASH_OPERATIONS_H

#include <SI_EFM8BB50_Register_Enums.h>

// Function prototypes
void flash_erase_page(uint16_t addr);
void flash_write_byte(uint16_t addr, uint8_t uxdata);
uint8_t flash_read_byte(uint16_t addr);
void flash_write_block(uint16_t addr, uint8_t *uxdata, uint8_t len);
void flash_read_block(uint16_t addr, uint8_t *uxdata, uint8_t len);
void flash_copy(uint16_t dest, uint16_t src, uint16_t numbytes);

#endif
