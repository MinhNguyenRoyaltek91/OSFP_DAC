//-----------------------------------------------------------------------------
// pcc.h -- Power Cycle Counter, slot-rotation wear leveling
//-----------------------------------------------------------------------------
// Dedicated wear-leveling page for power cycle accounting.
// Writes one 4-byte slot per boot without erasing, and only erases once
// every 128 boots -- effective endurance ~128 x 10k = 1.28M boots.
//
// Slot format (4 bytes): [val_lo][val_hi][~val_lo][~val_hi]
//   empty slot = FF FF FF FF
//   valid slot requires (val XOR inv) == 0xFFFF
//-----------------------------------------------------------------------------
#ifndef PCC_H_
#define PCC_H_

#include <SI_EFM8BB50_Register_Enums.h>

// Dedicated wear-leveling page: page-aligned, does not overlap WL_PAGE_A/B/C
// (0x1000-0x2800, see wear_leveling.h) or the code region (well under 0x1000).
// Device flash is 0x3800 bytes total (EFM8BB50F16G-A-QFN12), so 0x2800-0x2A00
// leaves 0x2A00-0x37FF (5.5KB) free headroom above this page.
#ifndef PCC_PAGE_ADDR
#define PCC_PAGE_ADDR   0x2800u
#endif

#define PCC_PAGE_SIZE   512u
#define PCC_SLOT_SIZE   4u
#define PCC_NUM_SLOTS   (PCC_PAGE_SIZE / PCC_SLOT_SIZE)   // 128

// Boot-time: if not already at the max value, increments by 1 and writes
// the new value to the next free slot (erasing the page first if the
// previous scan found it full). Returns the updated count.
uint16_t pcc_update_on_boot(void);

// Current count without incrementing (re-scans the page).
uint16_t pcc_get(void);

// Host-forced override: writes `value` to the next free slot unconditionally
// (no monotonic/max-value check). Erases the page first if full, same as
// pcc_update_on_boot(). Returns value.
uint16_t pcc_set(uint16_t value);

#endif // PCC_H_
