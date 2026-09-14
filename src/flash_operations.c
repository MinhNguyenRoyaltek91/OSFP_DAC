#include "flash_operations.h"

void flash_erase_page(uint16_t addr) {
    uint8_t EA_save = IE_EA;
    IE_EA = 0;  // Disable interrupts
    
    FLKEY = 0xA5;
    FLKEY = 0xF1;
    PSCTL = 0x03;  // PSWE=1, PSEE=1
    
    // Dummy write to trigger erase
    *((uint8_t xdata *)addr) = 0xFF;
    
    PSCTL = 0x00;  // Clear PSWE and PSEE
    IE_EA = EA_save;  // Restore interrupts
}

void flash_write_byte(uint16_t addr, uint8_t uxdata) {
    uint8_t EA_save = IE_EA;
    IE_EA = 0;  // Disable interrupts

    FLKEY = 0xA5;
    FLKEY = 0xF1;
    PSCTL = 0x01;  // PSWE=1

    *((uint8_t xdata *)addr) = uxdata;

    PSCTL = 0x00;  // Clear PSWE
    IE_EA = EA_save;  // Restore interrupts
}

uint8_t flash_read_byte(uint16_t addr) {
    return *((uint8_t code *)addr);
}

// Caution: len must less 255 !!!!!!!!
void flash_write_block(uint16_t addr, uint8_t *uxdata, uint8_t len) {
    uint8_t i;
    for (i = 0; i < len; i++) {
        flash_write_byte(addr + i, uxdata[i]);
    }
}

void flash_write_code_block(uint16_t addr, uint8_t code *uxdata, uint8_t len) {
    uint8_t i;
    for (i = 0; i < len; i++) {
        flash_write_byte(addr + i, uxdata[i]);
    }
}

void flash_read_block(uint16_t addr, uint8_t *uxdata, uint8_t len) {
    uint8_t i;
    for (i = 0; i < len; i++) {
        uxdata[i] = flash_read_byte(addr + i);
    }
}
