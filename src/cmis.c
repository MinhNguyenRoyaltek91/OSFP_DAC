#include "cmis.h"
#include "power_cycle_counter.h"
#include "voltage_monitor.h"
#include "flash_operations.h"
#include "wear_leveling.h"
#include "OSFP_DAC_main.h"


// water mark
//                         A     B     C     o     .     L      t     d   space  V     1     2
code uint8_t fw_ver[] = {0x41, 0x42, 0x43, 0x6F, 0x2E, 0x4C, 0x74, 0x64, 0x20, 0x56, 0x31, 0x32};

code uint8_t  _lp0_eeprom_init_data[CMIS_PAGE_SIZE] =
{
  0x19, 0x50, 0x84, 0x07, 0x00, 0x00, 0x00, 0x00, //0x00 ~ 0x07//byte0:QSFP-DD:0x18;OSFP800:0x19, byte2:0x84(flatmem, I2C:fm+), byte3:0x07(flatmem, INTL not asserted)
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 ,0x00, //0x08 ~ 0x0F
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 ,0x00, //0x10 ~ 0x17
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 ,0x00, //0x18 ~ 0x1F
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 ,0x01, //0x20 ~ 0x27
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 ,0x00, //0x28 ~ 0x2F //0x27~28(byte39~40):0x01 0x00 (1.0)  //Module Active Firmware Version
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 ,0x00, //0x30 ~ 0x37
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 ,0x00, //0x38 ~ 0x3F
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 ,0x00, //0x40 ~ 0x47
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 ,0x00, //0x48 ~ 0x4F
  0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x49 ,0x01, //0x50 ~ 0x57 //byte0x55:0x03(passive copper cable) //byte0x56:0x49(800G CR8)  byte0x57:0x01(Copper Cable)
  0x88, 0x01, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, //0x58 ~ 0x5F //byte0x58:0x08(8+8) //byte0x59:0x01(1 lane) //byte0x5A:0xFF(end of app list)
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 ,0x00, //0x60 ~ 0x67
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 ,0x00, //0x69 ~ 0x6F
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00,  //0x70 ~ 0x75
  //0x50, 0x44, 0x45, 0x4E, //0x76~0x79 //sunnylin//Byte 118-121 "PDEN"ASCII
  0x00, 0x00, 0x00, 0x00, //0x76~0x79 //sunnylin//Byte 118-121 "0xAA,0x55,0xA5,0x5A"Hex
  0x00, 0x00, 0x00, 0x00, 0x00 ,0x00, //0x7A ~ 0x7F
};

code uint8_t  _p0_eeprom_init_data[CMIS_PAGE_SIZE] =
{
  0x19, //0x80//QSFP-DD:0x18;OSFP800:0x19
  0x41,0x4c,0x4c,0x20,0x42,0x45,0x53,0x54,            //0x81 ~ 0x88 //"ALL BEST" //Vendor Name
  0x20,0x20,0x20,0x20,0x20,0x20,0x20,0x20,            //0x89 ~ 0x90
  0x00,0x00,0x00,                                     //0x91-0x93 //Vendor OUI
  0x49,0x54,0x54,0x31,0x31,0x31,0x31,0x34,            //0x94 ~ 0x9B//"ITT111143001"//Part No.
  0x33,0x30,0x30,0x31,0x20,0x20,0x20,0x20,            //0x9C ~ 0xA3
  0x31,0x30,     //0xA4~0xA5//Vendor REV              //Vendor REV = 10
  0x32,0x36,0x4A,0x41,0x4E,0x30,0x30,0x30,            //0xA6 ~ 0xAD//"26JAN0001    "//Serial NO.
  0x31,0x20,0x20,0x20,0x20,0x20,0x20,0x20,            //0xAE ~ 0xB5
  0x32,0x36,0x30,0x31,0x30,0x31,0x20,0x20,            //0xB6 ~ 0xBD//"260101  "//Date Code
  0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,  //0xBE ~ 0xC7//CLEI Code// 0x20 = " "
  0x00,       //Byte 200(Power Class)
  0x01,       //Byte 201(Max Power Consumption, 0x01: 1*0.25W=0.25W)
  0x41,       //Byte 202(Cable Assembly Link Length: 0x41 = 1m)
  0x23,       //Byte 203(Media Connector Type, 0x23:No separable connector)
  0x00,0x00,0x00,0x00,0x00,0x00,0x00, //0xCC ~ 0xD2
  0x03,       //Byte 211(Cable Assembly Information, 0x03: aaaa eeee)
  0x0A,//0xE0 //Byte 212(Media Connector Type, 0x0A:Copper cable unequalized)
  0x00,0x00,0x00,   //0xD5 ~ 0xD7
  0x00,0x00,0x00,0x00,0x00,0x00,   //0xD8 ~ 0xDD//0xDD=221//sunnylin
  0x8C,       //Byte 222//Checksum
  0x00,
  0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,            //0xE0 ~ 0xE7
  0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,            //0xE8 ~ 0xEF
  0x00,0x00,0x00,0x00,0x00,0x00,0x00,                 //0xF0 ~ 0xF6
  0x00,   //0xF7 byte 247 //LPWn Status//bit 4 //read 1b state transition
                                     //bit 0 read and Write LPWn Status//write 1 clear
  0x00,   //0xF8 byte 248 IntL Control //bit 1-0 0xb: normal; 10b force M_INT to logic 0; 11b force M_INT to logic 1
  0x00,0x00,                                          //0xF9-0xFA byte 249-250  //S/W Insertion Counter
  0x00,0x00,                                          //0xFB-0xFC byte 251-252 //H/W Insertion Counter
  0x00,0x00,                                          //0xFD-0xFE byte 253-254 //0x69=105;//0x6E=110 degree//Cut off Temperature
  0x00,                                               //0xFF:Byte 255//Power Consumption 0x22=MAX
} ;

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
  uint16_t u16PageAddr = wl_find_active_page();
  uint16_t u16WL_Magic = 0;


  // first check empty (all check address content are 0xFF => empty)
  // u16PageAddr can only be WL_PAGE_A/B/C, +i stays below FLASH_UPPER_LIMIT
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
      header.checksum = 0;
      header.reserved = 0;

      flash_write_block(u16PageAddr, (uint8_t *)_lp0_eeprom_init_data, CMIS_PAGE_SIZE);
      flash_write_block((u16PageAddr+CMIS_PAGE_SIZE), (uint8_t *)_p0_eeprom_init_data, CMIS_PAGE_SIZE);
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
      flash_read_block(wl_find_active_page(), (uint8_t *) &cmis_page_buffer, CMIS_PAGE_SIZE);
    }
    else if ((page == UPPER_PAGE_ID))
    {
      flash_read_block(wl_find_active_page()+CMIS_PAGE_SIZE,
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

    // Prime current_active_page/current_sequence for the WL_PAGE_A/B/C
    // rotation used by host CMIS writes (wl_write_data via
    // power_cycle_increment(FLASH_UPDATE_WRITE)).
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
      flash_erase_page (WL_PAGE_A);
      flash_erase_page (WL_PAGE_B);
      flash_erase_page (WL_PAGE_C);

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
