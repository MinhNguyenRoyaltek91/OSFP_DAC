#include "cmis.h"
#include "cmis_factory_data.h"
#include "power_cycle_counter.h"
#include "voltage_monitor.h"
#include "flash_operations.h"
#include "wear_leveling_safer.h"
#include "OSFP_DAC_main.h"


// CMIS SRAM map (host I2C reads/writes this buffer)
xdata uint8_t cmis_page_buffer[ALL_PAGES_SIZE] _at_(0x00);  // 128*2 bytes shared
uint8_t PwdWriteBuf[MODULE_PWD_SIZE] = {0};

extern power_cycle_data_t pcdata;

// shared by cmis.c (flash verify) and wear_leveling_safer.c (vendor info update)
uint8_t cmis_page_checksum(uint8_t *uxdata, uint16_t len)
{
    uint8_t checksum = 0;
    uint16_t i;

    if (uxdata == NULL || len == 0) {
        return 0;  // Return default checksum for invalid input
    }

    for (i = 0; i < len; i++) {
        checksum += uxdata[i];
    }
    return checksum;
}

static void flash_page_data_valid_check(void)
{
  uint8_t count_ff_times = 0;
  uint16_t i;
  bool bflashEmpty = BIT_ENABLE;    // flash empty
  uint16_t u16SlotAddr = wl_safer_find_active_addr();

  for (i=0; i<ALL_PAGES_SIZE; i+=FLASH_EMPTY_CHECK_STEP)
  {
    if (flash_read_byte((u16SlotAddr+i)) == 0xFF)
    {
      count_ff_times++;
    }
  }

  if (count_ff_times < EMPTY_COUNT_THRESHOLD)
  {
    bflashEmpty = BIT_DISABLE;
  }

  if (bflashEmpty)
  {
      flash_write_block(u16SlotAddr, (uint8_t *)_lp0_eeprom_init_data, CMIS_PAGE_SIZE);
      flash_write_block((u16SlotAddr+CMIS_PAGE_SIZE), (uint8_t *)_p0_eeprom_init_data, CMIS_PAGE_SIZE);
  }
  else
  {
      bFirstPowerUp = false;
  }
}

void cmis_load_page(uint8_t page)
{
    uint16_t u16SlotAddr = wl_safer_find_active_addr();

    if (page == LOWER_PAGE_ID)
    {
      flash_read_block(u16SlotAddr, (uint8_t *) &cmis_page_buffer, CMIS_PAGE_SIZE);
    }
    else if ((page == UPPER_PAGE_ID))
    {
      flash_read_block(u16SlotAddr+CMIS_PAGE_SIZE,
                       (uint8_t *) &cmis_page_buffer[CMIS_PAGE_SIZE],
                       CMIS_PAGE_SIZE);

      cmis_page_buffer[CMIS_OFFSET_PAGE_00H_INSERTION_COUNTER_HW] = (pcdata.count>>8);
      cmis_page_buffer[CMIS_OFFSET_PAGE_00H_INSERTION_COUNTER_HW+1] = (pcdata.count&0x00FF);
    }
    else
    {
      memset(&cmis_page_buffer[CMIS_PAGE_SIZE], 0, CMIS_PAGE_SIZE);
    }
}

void cmis_init(void)
{
    // Check flash empty
    flash_page_data_valid_check();

    // Load lower page initially
    cmis_load_page(UPPER_PAGE_ID);
    cmis_load_page(LOWER_PAGE_ID);
}

uint8_t cmis_password_check(void)
{
//  TODO: Password changes mechanism
//  password entry area will be referenced
  const uint8_t module_pwd[] = {0xAA, 0x55, 0xA5, 0x5A};      // module password
  const uint8_t supervisor_pwd[] = {0x50, 0x44, 0x45, 0x4E};  // enable all pages read/write
  uint8_t erase_page_pwd[] = {0xDB, 0xB2, 0xB1, 0xB0};        // force erase all flash pages

  if(memcmp(supervisor_pwd, PwdWriteBuf, MODULE_PWD_SIZE) == 0x0) // module pwd is correct
  {
    memset((uint8_t *)PwdWriteBuf, 0, sizeof(PwdWriteBuf));
    return MODULE_READ_WRITE_ALL;
  }
  else if(memcmp(module_pwd, PwdWriteBuf, MODULE_PWD_SIZE) == 0x0) // module pwd is correct
  {
    memset((uint8_t *)PwdWriteBuf, 0, sizeof(PwdWriteBuf));
    return MODULE_READ_WRITE;
  }
  else if(memcmp(erase_page_pwd, PwdWriteBuf, MODULE_PWD_SIZE) == 0x0) // module pwd is correct
  {
    flash_erase_page(WL_PAGE_A);
    flash_erase_page(WL_PAGE_B);
    flash_erase_page(PC_FLASH_PAGE_A);
    flash_erase_page(PC_FLASH_PAGE_B);
    flash_erase_page(PC_FLASH_PAGE_C);
    return MODULE_READ_ONLY;
  }
  else
  {
    return MODULE_READ_ONLY;
  }
}
