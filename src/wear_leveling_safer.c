#include "module_common_def.h"
#include "wear_leveling_safer.h"
#include "flash_operations.h"
#include "power_cycle_counter.h"
#include "OSFP_DAC_main.h"
#include "cmis.h"

/*
 * Safer wear-leveling (idea):
 *
 *   Page A/B/C = 2048 bytes each (hardware erase unit).
 *   Each page holds 3 slots of 640 bytes.
 *
 *   Save 1: write slot0  (erase only if that page is not empty)
 *   Save 2: write slot1  NO erase (still 0xFF)
 *   Save 3: write slot2  NO erase
 *   Save 4: page full -> write slot0 on NEXT page (erase that spare
 *           only if needed). Old full page is still valid backup.
 *           Old page is erased later, when we need it as a spare again.
 *
 *   Header is programmed LAST so a power cut mid-slot is ignored.
 */

static uint16_t current_active_page = WL_PAGE_A;
static uint8_t  current_slot = 0xFF;   /* 0xFF = no valid record yet */
static uint16_t current_sequence = 0;

static uint16_t wl_safer_slot_addr(uint16_t page, uint8_t slot)
{
  return (uint16_t)(page + ((uint16_t)slot * WL_SAFER_SLOT_SIZE));
}

static uint16_t wl_safer_get_next_page(uint16_t current_page)
{
  switch (current_page) {
    case WL_PAGE_A: return WL_PAGE_B;
    case WL_PAGE_B: return WL_PAGE_C;
    case WL_PAGE_C: return WL_PAGE_A;
    default:        return WL_PAGE_A;
  }
}

static bool wl_safer_slot_empty(uint16_t slot_addr)
{
  uint16_t magic;

  magic = ((uint16_t)flash_read_byte(slot_addr + WL_SAFER_HDR_OFF) << 8)
        + flash_read_byte(slot_addr + WL_SAFER_HDR_OFF + 1);
  return (magic == WL_HEADER_EMPTY);
}

static uint16_t wl_safer_record_checksum(uint16_t slot_addr, uint16_t sequence)
{
  uint16_t i;
  uint8_t sum = 0;

  for (i = 0; i < ALL_PAGES_SIZE; i++) {
    sum += flash_read_byte(slot_addr + i);
  }
  return (uint16_t)sum ^ sequence ^ WL_MAGIC;
}

static bool wl_safer_slot_valid(uint16_t slot_addr, wl_header_t *hdr)
{
  flash_read_block(slot_addr + WL_SAFER_HDR_OFF, (uint8_t *)hdr, sizeof(wl_header_t));
  if (hdr->magic != WL_MAGIC) {
    return 0;
  }
  if (hdr->checksum != wl_safer_record_checksum(slot_addr, hdr->sequence)) {
    return 0;
  }
  return 1;
}

static void wl_safer_program_record(uint16_t dest, uint16_t src_slot,
                                    uint8_t *uxdata, uint8_t len,
                                    bool bFlashUpdateWrite, wl_header_t *hdr)
{
  uint8_t u8checksum;

  if (bFlashUpdateWrite == POWER_CYCLE_WRITE) {
    flash_copy(dest, src_slot, ALL_PAGES_SIZE);
  } else {
    u8checksum = cmis_page_checksum(&cmis_page_buffer[CMIS_OFFSET_PAGE_00H_START],
                                    CMIS_CHECKSUM_RANGE);
    cmis_page_buffer[CMIS_PAGE_00H_CHECK_CODE_BASE] = u8checksum;
    flash_write_block(dest, cmis_page_buffer, CMIS_PAGE_SIZE);
    flash_write_block((uint16_t)(dest + CMIS_PAGE_SIZE),
                      (uint8_t *)&cmis_page_buffer[CMIS_PAGE_SIZE],
                      CMIS_PAGE_SIZE);
  }

  /* Counter first, header LAST (commit). */
  flash_write_block((uint16_t)(dest + WL_SAFER_DATA_OFF), uxdata, len);
  hdr->checksum = wl_safer_record_checksum(dest, hdr->sequence);
  flash_write_block((uint16_t)(dest + WL_SAFER_HDR_OFF),
                    (uint8_t *)hdr, sizeof(wl_header_t));
}

uint16_t wl_safer_find_active_addr(void)
{
  uint16_t pages[WL_NUM_PAGES] = {WL_PAGE_A, WL_PAGE_B, WL_PAGE_C};
  uint16_t max_sequence = 0;
  uint16_t active_page = WL_PAGE_A;
  uint16_t active_addr = WL_PAGE_A;
  uint8_t active_slot = 0xFF;
  uint8_t p;
  uint8_t s;
  wl_header_t header;
  uint16_t addr;

  for (p = 0; p < WL_NUM_PAGES; p++) {
    for (s = 0; s < WL_SAFER_SLOTS_PER_PAGE; s++) {
      addr = wl_safer_slot_addr(pages[p], s);
      if (!wl_safer_slot_valid(addr, &header)) {
        continue;
      }
      if (header.sequence > max_sequence) {
        max_sequence = header.sequence;
        active_page = pages[p];
        active_slot = s;
        active_addr = addr;
      }
    }
  }

  current_sequence = max_sequence;
  current_active_page = active_page;
  current_slot = active_slot;
  return active_addr;
}

uint16_t wl_safer_find_active_page(void)
{
  (void)wl_safer_find_active_addr();
  return current_active_page;
}

void wl_safer_init(void)
{
  (void)wl_safer_find_active_addr();
}

void wl_safer_write_data(uint8_t *uxdata, uint16_t len, bool bFlashUpdateWrite)
{
  uint16_t dest_page;
  uint8_t dest_slot;
  uint16_t dest;
  uint16_t src_slot;
  wl_header_t header;

  if (len > 255) {
    len = 255;
  }

  src_slot = (current_slot == 0xFF) ? current_active_page
                                    : wl_safer_slot_addr(current_active_page, current_slot);

  header.magic = WL_MAGIC;
  header.sequence = ++current_sequence;
  header.checksum = 0;
  header.reserved = 0;

  if (bFirstPowerUp) {
    /* Factory CMIS already programmed at page A slot 0. Only commit header. */
    bFirstPowerUp = false;
    dest_page = WL_PAGE_A;
    dest_slot = 0;
    dest = wl_safer_slot_addr(dest_page, dest_slot);
    flash_write_block((uint16_t)(dest + WL_SAFER_DATA_OFF), uxdata, (uint8_t)len);
    header.checksum = wl_safer_record_checksum(dest, header.sequence);
    flash_write_block((uint16_t)(dest + WL_SAFER_HDR_OFF),
                      (uint8_t *)&header, sizeof(wl_header_t));
    current_active_page = dest_page;
    current_slot = dest_slot;
    return;
  }

  if ((current_slot != 0xFF) &&
      (current_slot + 1) < WL_SAFER_SLOTS_PER_PAGE) {
    /* Same page, next slot, still 0xFF -> no erase. */
    dest_page = current_active_page;
    dest_slot = current_slot + 1;
    dest = wl_safer_slot_addr(dest_page, dest_slot);
    wl_safer_program_record(dest, src_slot, uxdata, (uint8_t)len,
                            bFlashUpdateWrite, &header);
  } else {
    /* Page full (or first real save): other page first, then old page stays
     * as backup. Erase the spare only if it is not already empty. */
    dest_page = wl_safer_get_next_page(current_active_page);
    dest_slot = 0;
    dest = wl_safer_slot_addr(dest_page, dest_slot);

    if (!wl_safer_slot_empty(dest)) {
      flash_erase_page(dest_page);
    }

    wl_safer_program_record(dest, src_slot, uxdata, (uint8_t)len,
                            bFlashUpdateWrite, &header);
  }

  current_active_page = dest_page;
  current_slot = dest_slot;
}

void wl_safer_read_data(uint8_t *uxdata, uint16_t len)
{
  uint16_t addr;

  if (current_slot == 0xFF) {
    addr = current_active_page + WL_SAFER_DATA_OFF;
  } else {
    addr = wl_safer_slot_addr(current_active_page, current_slot) + WL_SAFER_DATA_OFF;
  }
  if (len > 255) {
    len = 255;
  }
  flash_read_block(addr, uxdata, (uint8_t)len);
}
