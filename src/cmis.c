#include "cmis.h"
#include "power_cycle_counter.h"
#include "voltage_monitor.h"
#include "flash_operations.h"
#include "wear_leveling.h"
#include "OSFP_DAC_main.h"

// Factory pages + watermark live in cmis_eeprom_data.c

// CMIS Memory Pages - shared buffer for lower and upper pages
xdata uint8_t cmis_page_buffer[ALL_PAGES_SIZE] _at_(0x00);  // 128*2 bytes shared
uint8_t PwdWriteBuf[MODULE_PWD_SIZE] = {0};

// shared by cmis.c (flash verify) and wear_leveling.c (vendor info update)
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
  bool bWLHeaderEmpty = BIT_ENABLE; // wear-leveling header doesn't exist
  uint16_t u16PageAddr = wl_active_addr();
  uint16_t u16WL_Magic = 0;


  // first check empty (all check address content are 0xFF => empty)
  // u16PageAddr is the newest slot on the active page (A or B, 3 slots each)
  for (i=0; i<ALL_PAGES_SIZE; i+=FLASH_EMPTY_CHECK_STEP)
  {
    if (flash_read_byte((u16PageAddr+i)) == 0xFF)
    {
      count_ff_times++;
    }
  }

//  i = (ALL_PAGES_SIZE / FLASH_EMPTY_CHECK_STEP);

  if (count_ff_times < EMPTY_COUNT_THRESHOLD)
  {
    // flash area is not empty
    bflashEmpty = BIT_DISABLE;
  }

  // New firmware layout, or garbage/all-zero flash (checksum of zeros is 0,
  // so it must not be treated as valid CMIS). Reload factory into page A.
  if (!bflashEmpty)
  {
    wl_header_t old_hdr;
    flash_read_block((u16PageAddr + WL_DATA_SIZE), (uint8_t *)&old_hdr, sizeof(wl_header_t));
    if (old_hdr.magic != WL_MAGIC || old_hdr.reserved != WL_LAYOUT_VER)
    {
      wl_erase_all_slots();
      u16PageAddr = WL_PAGE_A;
      bflashEmpty = BIT_ENABLE;
    }
  }

  // second check wear-leveling header does exist or not
  u16WL_Magic = (flash_read_byte((u16PageAddr+WL_DATA_SIZE)) << 8) + (flash_read_byte((u16PageAddr+WL_DATA_SIZE+1)));
  if (bflashEmpty)
  {
    // flash data area is empty but has wear-leveling header
    // force reset to search valid page data again
    if (u16WL_Magic != WL_HEADER_EMPTY)
    {
      flash_erase_page(u16PageAddr);
      FORCE_MCU_RESET();
    }
  }
  else
  {
    // flash data area is not empty but wear-leveling header is empty (0xFFFF)
    if (u16WL_Magic == WL_HEADER_EMPTY)
    {
      flash_erase_page(u16PageAddr);
      FORCE_MCU_RESET();
    }

    // Is upper page check sum correct?
    count_ff_times = cmis_page_checksum((uint8_t code *) (u16PageAddr+CMIS_PAGE_SIZE), CMIS_CHECKSUM_RANGE);
    if (count_ff_times != *((uint8_t code *) (u16PageAddr+CMIS_PAGE_00H_CHECK_CODE_BASE)))
    {
      flash_erase_page(u16PageAddr);
      FORCE_MCU_RESET();
    }
  }

  if (bflashEmpty)  // means flash is empty then load default
  {
      wl_header_t header;
      header.magic = WL_MAGIC;
      header.sequence = 1;
      header.reserved = WL_LAYOUT_VER;
      header.checksum = 0;

      flash_write_code_block(u16PageAddr, _lp0_eeprom_init_data, CMIS_PAGE_SIZE);
      flash_write_code_block((u16PageAddr+CMIS_PAGE_SIZE), _p0_eeprom_init_data, CMIS_PAGE_SIZE);
      flash_write_block((u16PageAddr+WL_DATA_SIZE), (uint8_t *)&header, sizeof(wl_header_t));
  }
  else
  {
      bFirstPowerUp = false;
  }
}

void cmis_load_page(uint8_t page)
{
    if (page == LOWER_PAGE_ID)
    {
      flash_read_block(wl_active_addr(), (uint8_t *) &cmis_page_buffer, CMIS_PAGE_SIZE);


    }
    else if ((page == UPPER_PAGE_ID))
    {
      flash_read_block(wl_active_addr()+CMIS_PAGE_SIZE,
                       (uint8_t *) &cmis_page_buffer[CMIS_PAGE_SIZE],
                       CMIS_PAGE_SIZE);
      // INSERTION_COUNTER_HW mirror bytes loaded above are stale (last
      // wl_write_data snapshot); power_cycle_init() overwrites them with
      // the current PCC count right after cmis_init() runs.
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

    // Prime current_page/current_slot from wl_find_active_page() +
    // wl_find_active_slot() for host CMIS persists (wl_write_data).
    wl_init();
}

// Constant-time compare: does not return early on the first differing byte,
// so bytewise-correct-prefix guesses can't be timed out of this function.
static bool
pwd_equal (const uint8_t *a, const uint8_t *b, uint8_t len)
{
  uint8_t diff = 0;
  uint8_t i;
  for (i = 0; i < len; i++)
    {
      diff |= (uint8_t) (a[i] ^ b[i]);
    }
  return (diff == 0);
}

uint8_t cmis_password_check(void)
{
//  TODO: Password changes mechanism
//  password entry area will be referenced
  const uint8_t module_pwd[] = {0xAA, 0x55, 0xA5, 0x5A};      // module password
  const uint8_t supervisor_pwd[] = {0x50, 0x44, 0x45, 0x4E};  // enable all pages read/write
  const uint8_t erase_page_pwd[] = {0xDB, 0xB2, 0xB1, 0xB0};  // force erase all flash pages
  uint8_t result;

  // Evaluate all three candidates unconditionally (no early return) so the
  // three password purposes can't be distinguished by comparison timing.
  bool is_supervisor = pwd_equal (supervisor_pwd, PwdWriteBuf, MODULE_PWD_SIZE);
  bool is_module      = pwd_equal (module_pwd, PwdWriteBuf, MODULE_PWD_SIZE);
  bool is_erase        = pwd_equal (erase_page_pwd, PwdWriteBuf, MODULE_PWD_SIZE);

  if (is_supervisor)
    {
      result = MODULE_READ_WRITE_ALL;
    }
  else if (is_module)
    {
      result = MODULE_READ_WRITE;
    }
  else if (is_erase)
    {
      wl_erase_all_slots();

      // Erasing flash alone doesn't change what host reads back: SMB_STDB
      // (Interrupts.c) always serves reads from cmis_page_buffer in RAM,
      // never from flash directly. Without this, the RAM mirror keeps
      // showing the last value written before the erase. Reset it to the
      // same defaults flash_page_data_valid_check() would restore on next
      // boot from a blank page.
      memcpy ((uint8_t *) cmis_page_buffer, (uint8_t code *) _lp0_eeprom_init_data, CMIS_PAGE_SIZE);
      memcpy ((uint8_t *) &cmis_page_buffer[CMIS_PAGE_SIZE], (uint8_t code *) _p0_eeprom_init_data, CMIS_PAGE_SIZE);

      power_cycle_set_count (0);
      result = MODULE_READ_ONLY;
    }
  else
    {
      result = MODULE_READ_ONLY;
    }

  // Consumed: clear the staging buffer on every path (previously only
  // cleared on the supervisor/module branches), so a rejected/erase
  // attempt doesn't leave stale password bytes sitting in RAM.
  memset ((uint8_t *) PwdWriteBuf, 0, sizeof(PwdWriteBuf));

  return result;
}

static bool s_last_lpwn_pin_state = false;

void cmis_lpwn_init(void)
{
  M_LPWN_PIN = 1;  // set latch to 1 for Open-Drain input
  s_last_lpwn_pin_state = (M_LPWN_PIN != 0);

  if (s_last_lpwn_pin_state)
    {
      cmis_page_buffer[CMIS_OFFSET_PAGE_00H_LWPN_STATUS] |= LPWN_STATUS_CURRENT_BIT;
    }
  else
    {
      cmis_page_buffer[CMIS_OFFSET_PAGE_00H_LWPN_STATUS] &= ~LPWN_STATUS_CURRENT_BIT;
    }
}

void cmis_lpwn_process(void)
{
  bool curr_state = (M_LPWN_PIN != 0);

  if (curr_state != s_last_lpwn_pin_state)
    {
      s_last_lpwn_pin_state = curr_state;

      if (curr_state)
        {
          cmis_page_buffer[CMIS_OFFSET_PAGE_00H_LWPN_STATUS] |= LPWN_STATUS_CURRENT_BIT;
        }
      else
        {
          cmis_page_buffer[CMIS_OFFSET_PAGE_00H_LWPN_STATUS] &= ~LPWN_STATUS_CURRENT_BIT;
        }

      // State transition occurred -> set bit 4
      cmis_page_buffer[CMIS_OFFSET_PAGE_00H_LWPN_STATUS] |= LPWN_STATUS_TRANSITION_BIT;
    }
}

void cmis_lpwn_handle_write(uint8_t val)
{
  // CMIS: Write 1 to clear bit 4 (transition flag) and/or bit 0
  uint8_t curr = cmis_page_buffer[CMIS_OFFSET_PAGE_00H_LWPN_STATUS];
  curr &= ~(val & (LPWN_STATUS_TRANSITION_BIT | LPWN_STATUS_CURRENT_BIT));
  cmis_page_buffer[CMIS_OFFSET_PAGE_00H_LWPN_STATUS] = curr;
}
