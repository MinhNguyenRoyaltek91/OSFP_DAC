#include "module_common_def.h"
#include "wear_leveling_safer.h"
#include "flash_operations.h"
#include "power_cycle_counter.h"
#include "cmis.h"

/*
 * Safer wear-leveling:
 *   Same A/B/C rotate as wear_leveling.c (one record at page start).
 *   Header is programmed LAST. Accept V09 records (checksum 0).
 *   Multi-slot append is disabled until flash erase-size is proven.
 *   Flash record layout is wl_safer_slot_t in wear_leveling_safer.h.
 */

/* Fail compile if slot struct is not exactly 640 bytes. */
typedef char wl_safer_slot_size_check[(sizeof(wl_safer_slot_t) == WL_SAFER_SLOT_SIZE) ? 1 : -1];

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
    case WL_PAGE_B: return WL_PAGE_A;
    default:        return WL_PAGE_A;
  }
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
  /* Same rule as V09: magic + sequence choose the page.
   * checksum 0 = old firmware; nonzero must match if we want to reject
   * a torn safer write — still accept 0 so power-on can load SN. */
  if (hdr->checksum == 0) {
    return 1;
  }
  if (hdr->checksum != wl_safer_record_checksum(slot_addr, hdr->sequence)) {
    return 0;
  }
  return 1;
}

static void wl_safer_program_record(uint16_t dest, wl_header_t *hdr)
{
  uint8_t u8checksum;

  u8checksum = cmis_page_checksum(&cmis_page_buffer[CMIS_OFFSET_PAGE_00H_START],
                                  CMIS_CHECKSUM_RANGE);
  cmis_page_buffer[CMIS_PAGE_00H_CHECK_CODE_BASE] = u8checksum;
  flash_write_block(dest, cmis_page_buffer, CMIS_PAGE_SIZE);
  flash_write_block((uint16_t)(dest + CMIS_PAGE_SIZE),
                    (uint8_t *)&cmis_page_buffer[CMIS_PAGE_SIZE],
                    CMIS_PAGE_SIZE);

  /* Header LAST (commit). Counter lives on PC_FLASH_PAGE_A/B, not here. */
  hdr->checksum = wl_safer_record_checksum(dest, hdr->sequence);
  flash_write_block((uint16_t)(dest + WL_SAFER_HDR_OFF),
                    (uint8_t *)hdr, sizeof(wl_header_t));
}

uint16_t wl_safer_find_active_addr(void)
{
  uint16_t pages[WL_NUM_PAGES] = {WL_PAGE_A, WL_PAGE_B};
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

void wl_safer_write_data(bool bFlashUpdateWrite)
{
  uint16_t dest_page;
  uint8_t dest_slot;
  uint16_t dest;
  wl_header_t header;

  /* Power-cycle count is stored on dedicated PC pages, not with CMIS. */
  if (bFlashUpdateWrite != FLASH_UPDATE_WRITE) {
    return;
  }

  header.magic = WL_MAGIC;
  header.sequence = ++current_sequence;
  header.checksum = 0;
  header.reserved = 0;

  dest_page = wl_safer_get_next_page(current_active_page);
  dest_slot = 0;
  dest = wl_safer_slot_addr(dest_page, dest_slot);
  flash_erase_page(dest_page);
  wl_safer_program_record(dest, &header);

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
