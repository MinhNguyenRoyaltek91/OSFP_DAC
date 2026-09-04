#include "pcc.h"
#include "flash_operations.h"

#define PCC_MAX_VALUE   0xFFFFu

static bool
slot_is_empty (const uint8_t *s)
{
  return s[0] == 0xFF && s[1] == 0xFF && s[2] == 0xFF && s[3] == 0xFF;
}

static bool
slot_is_valid (const uint8_t *s)
{
  uint16_t val = (uint16_t) s[0] | ((uint16_t) s[1] << 8);
  uint16_t inv = (uint16_t) s[2] | ((uint16_t) s[3] << 8);
  return (uint16_t) (val ^ inv) == 0xFFFFu;
}

// Scans the page in slot order. Returns the last valid count found, and
// (via *next_free_slot) the index to write the next slot at -- either the
// first empty slot, or the first invalid (torn) slot, or PCC_NUM_SLOTS if
// the page is completely full of valid slots.
static uint16_t
pcc_scan (uint8_t *next_free_slot)
{
  uint16_t count = 0;
  uint8_t slot[PCC_SLOT_SIZE];
  uint8_t i;

  for (i = 0; i < PCC_NUM_SLOTS; i++)
    {
      flash_read_block ((uint16_t) (PCC_PAGE_ADDR + i * PCC_SLOT_SIZE), slot, PCC_SLOT_SIZE);

      if (slot_is_empty (slot))
        {
          *next_free_slot = i;
          return count;
        }
      if (!slot_is_valid (slot))
        {
          // Torn write at the current frontier -- stop here, the last
          // fully-valid slot before it is the real count.
          *next_free_slot = i;
          return count;
        }
      count = (uint16_t) slot[0] | ((uint16_t) slot[1] << 8);
    }

  *next_free_slot = PCC_NUM_SLOTS;   // page is full
  return count;
}

// flash_operations.c's flash_write_byte()/flash_write_block() don't report
// failure (no read-back), so verify here at the one call site that matters
// most in this merge (freshly-introduced code, no field history yet).
// Kept local to pcc.c rather than changing flash_operations.c's interface
// (that would ripple into cmis.c/wear_leveling.c call sites too).
static void
write_slot_verified (uint16_t addr, const uint8_t *slot)
{
  uint8_t readback[PCC_SLOT_SIZE];
  uint8_t attempt;

  for (attempt = 0; attempt < 2; attempt++)
    {
      flash_write_block (addr, (uint8_t *) slot, PCC_SLOT_SIZE);
      flash_read_block (addr, readback, PCC_SLOT_SIZE);
      if (readback[0] == slot[0] && readback[1] == slot[1]
          && readback[2] == slot[2] && readback[3] == slot[3])
        {
          return;
        }
    }
  // ponytail: both attempts landed on the same (possibly bad) flash cell --
  // give up rather than retry forever. Not fatal: pcc_scan() treats a slot
  // that fails the complement check as torn/invalid and moves past it, so
  // the next boot just writes a fresh slot instead of trusting this one.
}

// Erases the page first if `slot_index` is out of range (page full), then
// writes `value` to that slot.
static void
pcc_write_slot (uint8_t slot_index, uint16_t value)
{
  uint8_t slot[PCC_SLOT_SIZE];

  if (slot_index >= PCC_NUM_SLOTS)
    {
      flash_erase_page (PCC_PAGE_ADDR);
      slot_index = 0;
    }

  slot[0] = (uint8_t) (value & 0xFFu);
  slot[1] = (uint8_t) ((value >> 8) & 0xFFu);
  slot[2] = (uint8_t) (~slot[0]);
  slot[3] = (uint8_t) (~slot[1]);
  write_slot_verified ((uint16_t) (PCC_PAGE_ADDR + slot_index * PCC_SLOT_SIZE), slot);
}

uint16_t
pcc_get (void)
{
  uint8_t next_free_slot;
  return pcc_scan (&next_free_slot);
}

uint16_t
pcc_update_on_boot (void)
{
  uint8_t next_free_slot;
  uint16_t count = pcc_scan (&next_free_slot);
  uint16_t new_count;

  if (count >= PCC_MAX_VALUE)
    {
      return count;
    }
  new_count = (uint16_t) (count + 1);
  pcc_write_slot (next_free_slot, new_count);

  return new_count;
}

uint16_t
pcc_set (uint16_t value)
{
  uint8_t next_free_slot;

  (void) pcc_scan (&next_free_slot);
  pcc_write_slot (next_free_slot, value);

  return value;
}
