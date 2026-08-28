#include "power_cycle_counter.h"
#include "flash_operations.h"
#include "wear_leveling_safer.h"
#include "OSFP_DAC_main.h"
#include "module_common_def.h"
#include "cmis.h"

static uint32_t power_cycle_count = 0;
power_cycle_data_t pcdata;

static uint16_t pc_active_page = PC_FLASH_PAGE_A;
static uint16_t pc_next_slot = 0;
static uint8_t  pc_found = 0;

static uint16_t pc_next_page(uint16_t page)
{
  switch (page) {
    case PC_FLASH_PAGE_A: return PC_FLASH_PAGE_B;
    case PC_FLASH_PAGE_B: return PC_FLASH_PAGE_C;
    default:              return PC_FLASH_PAGE_A;
  }
}

static uint16_t pc_slot_addr(uint16_t page, uint16_t slot)
{
  return (uint16_t)(page + (slot * PC_FLASH_RECORD_SIZE));
}

static uint32_t pc_read_count(uint16_t addr)
{
  uint32_t v;

  flash_read_block(addr, (uint8_t *)&v, 4);
  return v;
}

static uint16_t pc_find_blank(uint16_t page, uint16_t start)
{
  uint16_t s;

  for (s = start; s < PC_FLASH_RECORDS_PER_PAGE; s++) {
    if (pc_read_count(pc_slot_addr(page, s)) == PC_FLASH_BLANK) {
      return s;
    }
  }
  return PC_SLOT_NONE;
}

/* before: first used slot, or this == before+1
 * after:  empty (this is latest) or this+1 (chain continues)
 */
static uint8_t pc_before_ok(uint32_t before, uint32_t now)
{
  if (now == PC_FLASH_BLANK) {
    return 0;
  }
  if (before == PC_FLASH_BLANK) {
    return 1;
  }
  return (now == (before + 1UL));
}

static uint8_t pc_after_ok(uint32_t now, uint32_t after)
{
  if (after == PC_FLASH_BLANK) {
    return 1;
  }
  return (after == (now + 1UL));
}

/* Walk  n, n+1, n+2...  Stop at erased FFFFFFFF or a break. */
static uint32_t pc_scan_page(uint16_t page, uint16_t *next_slot)
{
  uint16_t s;
  uint32_t now;
  uint32_t after;
  uint32_t before = PC_FLASH_BLANK;
  uint32_t last = PC_FLASH_BLANK;

  *next_slot = 0;

  for (s = 0; s < PC_FLASH_RECORDS_PER_PAGE; s++) {
    now = pc_read_count(pc_slot_addr(page, s));
    if (s + 1 < PC_FLASH_RECORDS_PER_PAGE) {
      after = pc_read_count(pc_slot_addr(page, (uint16_t)(s + 1)));
    } else {
      after = PC_FLASH_BLANK;
    }

    if (now == PC_FLASH_BLANK) {
      *next_slot = s;
      break;
    }

    if (!pc_before_ok(before, now)) {
      *next_slot = PC_SLOT_NONE;
      break;
    }

    if (!pc_after_ok(now, after)) {
      if (before != PC_FLASH_BLANK) {
        last = now;
      }
      *next_slot = PC_SLOT_NONE;
      break;
    }

    last = now;
    before = now;
    if (s == (PC_FLASH_RECORDS_PER_PAGE - 1)) {
      *next_slot = PC_SLOT_NONE;
    }
  }

  return last;
}

static void pc_flash_find_active(void)
{
  uint16_t pages[PC_FLASH_NUM_PAGES];
  uint16_t next_slot;
  uint32_t last;
  uint32_t best = PC_FLASH_BLANK;
  uint8_t i;

  pages[0] = PC_FLASH_PAGE_A;
  pages[1] = PC_FLASH_PAGE_B;
  pages[2] = PC_FLASH_PAGE_C;
  pc_found = 0;
  pc_active_page = PC_FLASH_PAGE_A;
  pc_next_slot = 0;

  for (i = 0; i < PC_FLASH_NUM_PAGES; i++) {
    last = pc_scan_page(pages[i], &next_slot);
    if (last == PC_FLASH_BLANK) {
      continue;
    }
    if (!pc_found || (last > best)) {
      best = last;
      pc_active_page = pages[i];
      pc_next_slot = next_slot;
      pcdata.count = last;
      pc_found = 1;
    }
  }
}

static void pc_flash_write(void)
{
  uint16_t dest_page;
  uint16_t dest_slot;
  uint16_t dest;
  uint8_t attempt;

  if (power_cycle_count > PC_FLASH_COUNT_MAX) {
    power_cycle_count = PC_FLASH_COUNT_MAX;
  }
  pcdata.count = power_cycle_count;

  for (attempt = 0; attempt < 2; attempt++) {
    if (!pc_found) {
      flash_erase_page(PC_FLASH_PAGE_A);
      dest_page = PC_FLASH_PAGE_A;
      dest_slot = 0;
    } else if (pc_next_slot != PC_SLOT_NONE) {
      dest_page = pc_active_page;
      dest_slot = pc_next_slot;
    } else {
      dest_page = pc_next_page(pc_active_page);
      dest_slot = 0;
      flash_erase_page(dest_page);
    }

    dest = pc_slot_addr(dest_page, dest_slot);
    flash_write_block(dest, (uint8_t *)&pcdata.count, 4);

    if (pc_read_count(dest) == pcdata.count) {
      pc_active_page = dest_page;
      pc_found = 1;
      pc_next_slot = pc_find_blank(dest_page, (uint16_t)(dest_slot + 1));
      return;
    }

    pc_found = 1;
    pc_active_page = dest_page;
    pc_next_slot = pc_find_blank(dest_page, (uint16_t)(dest_slot + 1));
  }
}

void power_cycle_init(void)
{
  uint16_t old[4];

  wl_safer_init();
  pc_flash_find_active();

  if (pc_found) {
    power_cycle_count = pcdata.count;
  } else {
    wl_safer_read_data((uint8_t *)old, 8);
    if (old[0] == 0xB4D2) {
      power_cycle_count = old[1];
    } else {
      power_cycle_count = 0;
    }
  }

  bFirstPowerUp = false;

  IE_EA = BIT_DISABLE;
  power_cycle_increment(POWER_CYCLE_WRITE);
  IE_EA = BIT_ENABLE;
}

void power_cycle_set_count(uint16_t u16count)
{
  power_cycle_count = u16count;
}

void power_cycle_increment(bool bFlashUpdateWrite)
{
  if (bFlashUpdateWrite == POWER_CYCLE_WRITE)
  {
#ifndef M_RSTn_PIN_ENABLE
    if (!(RSTSRC & RESET_SOURCE_CHECK))
#endif
    {
      if (power_cycle_count < PC_FLASH_COUNT_MAX) {
        power_cycle_count++;
      }
    }
  }

  pc_flash_write();

  if (bFlashUpdateWrite == FLASH_UPDATE_WRITE)
  {
    cmis_page_buffer[CMIS_OFFSET_LOWER_PAGE_SELECT_BYTE] = 0;
    wl_safer_write_data(bFlashUpdateWrite);
  }

  /* CMIS bytes 253-254 are 16-bit; 0xFFFF here is a real count, not empty. */
  cmis_page_buffer[CMIS_OFFSET_PAGE_00H_INSERTION_COUNTER_HW] =
      (uint8_t)(pcdata.count >> 8);
  cmis_page_buffer[CMIS_OFFSET_PAGE_00H_INSERTION_COUNTER_HW + 1] =
      (uint8_t)(pcdata.count & 0x00FF);
}
