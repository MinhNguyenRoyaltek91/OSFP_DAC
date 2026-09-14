#ifndef FLASH_OPERATIONS_H
#define FLASH_OPERATIONS_H

#include <SI_EFM8BB50_Register_Enums.h>

#define FLASH_PAGE_SIZE  0x800u  // EFM8BB50 hardware erase unit (2048 bytes)

void flash_erase_page(uint16_t addr);
void flash_write_byte(uint16_t addr, uint8_t byte_data);
uint8_t flash_read_byte(uint16_t addr);
void flash_write_block(uint16_t addr, uint8_t *byte_data, uint8_t len);
void flash_write_code_block(uint16_t addr, uint8_t code *byte_data, uint8_t len);
void flash_read_block(uint16_t addr, uint8_t *byte_data, uint8_t len);

#endif
