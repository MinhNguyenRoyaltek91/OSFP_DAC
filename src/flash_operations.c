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

void flash_read_block(uint16_t addr, uint8_t *uxdata, uint8_t len) {
    uint8_t i;
    for (i = 0; i < len; i++) {
        uxdata[i] = flash_read_byte(addr + i);
    }
}

//-----------------------------------------------------------------------------
// FLASH_Copy
//-----------------------------------------------------------------------------
//
// Return Value : None
// Parameters   :
//   1) FLADDR dest - pointer to destination bytes in Flash
//                   valid range is 0x0000 to 0xFBFF for 64K Flash devices
//                   valid range is 0x0000 to 0x7FFF for 32K Flash devices
//                   valid range is 0x0000 to 0x3FFF for 16K Flash devices
//   2) FLADDR src - address of source bytes in Flash
//                   valid range is 0x0000 to 0xFBFF for 64K Flash devices
//                   valid range is 0x0000 to 0x7FFF for 32K Flash devices
//                   valid range is 0x0000 to 0x3FFF for 16K Flash devices
//   3) uint16_t numbytes - the number of bytes to copy
//                              valid range is range of integer
//
// This routine copies <numbytes> from <src> to the linear FLASH address
// <dest>.  The destination bytes must be erased to 0xFF before writing.
// <src>/<dest> + <numbytes> must be less than 0xFBFF/0x7FFF/0x3FFF.
//
//-----------------------------------------------------------------------------
void flash_copy(uint16_t dest, uint16_t src, uint16_t numbytes)
{
  uint16_t i;

   for (i = 0; i < numbytes; i++) {
       flash_write_byte((dest+i), flash_read_byte(src+i));
   }
}
