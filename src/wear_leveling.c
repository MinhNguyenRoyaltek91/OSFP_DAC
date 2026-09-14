#include "module_common_def.h"
#include "wear_leveling.h"
#include "flash_operations.h"
#include "power_cycle_counter.h"
#include "OSFP_DAC_main.h"
#include "cmis.h"


static uint16_t current_page = WL_PAGE_A;
static uint8_t current_slot = 0;
static uint16_t current_sequence = 0;

uint16_t wl_slot_addr(uint16_t page, uint8_t slot) {
    return (uint16_t)(page + ((uint16_t)slot * WL_SLOT_SIZE));
}

static uint16_t wl_other_page(uint16_t page) {
    if (page == WL_PAGE_A) {
        return WL_PAGE_B;
    }
    return WL_PAGE_A;
}

static void wl_erase_page(uint16_t page) {
    flash_erase_page(page);
}

uint16_t wl_calc_header_checksum(uint16_t magic, uint16_t sequence, uint16_t reserved) {
    return (uint16_t)(magic + sequence + reserved);
}

static uint8_t wl_header_is_complete(wl_header_t *header) {
    if (header->magic != WL_MAGIC) {
        return 0;
    }
    // First-time slot: checksum is 0, no verify yet.
    if (header->checksum == 0) {
        return 1;
    }
    // After update: header must match magic+sequence+reserved.
    if (header->checksum != wl_calc_header_checksum(header->magic, header->sequence, header->reserved)) {
        return 0;
    }
    return 1;
}

static uint8_t wl_header_is_erased(wl_header_t *header) {
    return (uint8_t)(header->magic == 0xFFFFu &&
                     header->sequence == 0xFFFFu &&
                     header->checksum == 0xFFFFu &&
                     header->reserved == 0xFFFFu);
}

// Complete = usable origin. Empty = can program. Incomplete = skip.
static uint8_t wl_check_slot(uint16_t page, uint8_t slot) {
    wl_header_t header;

    flash_read_block(wl_slot_addr(page, slot) + WL_DATA_SIZE,
                     (uint8_t *)&header, sizeof(wl_header_t));

    if (wl_header_is_complete(&header)) {
        return WL_SLOT_COMPLETE;
    }
    if (wl_header_is_erased(&header)) {
        return WL_SLOT_EMPTY;
    }
    return WL_SLOT_INCOMPLETE;
}

// Scan the 3 slots of one page. Returns the highest valid sequence.
// *slot_out = 0/1/2 of that newest COMPLETE slot, or WL_SLOT_NONE if none.
static uint16_t wl_scan_page_slots(uint16_t page, uint8_t *slot_out) {
    uint8_t s;
    uint16_t max_sequence = 0;
    uint8_t best_slot = WL_SLOT_NONE;
    wl_header_t header;

    for (s = 0; s < WL_SLOTS_PER_PAGE; s++) {
        flash_read_block(wl_slot_addr(page, s) + WL_DATA_SIZE,
                         (uint8_t *)&header, sizeof(wl_header_t));

        if (wl_header_is_complete(&header) && header.sequence > max_sequence) {
            max_sequence = header.sequence;
            best_slot = s;
        }
    }

    *slot_out = best_slot;
    return max_sequence;
}

// Newest page = the page whose best slot has the higher sequence.
uint16_t wl_find_active_page(void) {
    uint8_t slot_a;
    uint8_t slot_b;
    uint16_t seq_a;
    uint16_t seq_b;

    seq_a = wl_scan_page_slots(WL_PAGE_A, &slot_a);
    seq_b = wl_scan_page_slots(WL_PAGE_B, &slot_b);

    if (seq_b > seq_a) {
        return WL_PAGE_B;
    }
    return WL_PAGE_A;
}

// Newest slot on this page only (does not look at the other page).
uint8_t wl_find_active_slot(uint16_t page) {
    uint8_t slot;
    (void)wl_scan_page_slots(page, &slot);
    return slot;
}

uint16_t wl_active_addr(void) {
    uint16_t page = wl_find_active_page();
    uint8_t slot = wl_find_active_slot(page);

    if (slot >= WL_SLOTS_PER_PAGE) {
        slot = 0;
    }
    return wl_slot_addr(page, slot);
}

void wl_init(void) {
    current_page = wl_find_active_page();
    current_sequence = wl_scan_page_slots(current_page, &current_slot);
    if (current_slot >= WL_SLOTS_PER_PAGE) {
        current_slot = 0;
        current_sequence = 0;
    }
}

// Last complete slot is the origin. Skip incomplete slots (cannot rewrite
// without erasing the whole 2048-byte page). Write the first empty slot
// after the origin, or erase the other page and use slot 0.
static void wl_choose_next_slot(uint16_t *page_out, uint8_t *slot_out) {
    uint16_t origin_page;
    uint8_t origin_slot;
    uint8_t s;
    uint8_t st;

    origin_page = wl_find_active_page();
    current_sequence = wl_scan_page_slots(origin_page, &origin_slot);
    current_page = origin_page;

    if (origin_slot >= WL_SLOTS_PER_PAGE) {
        current_slot = 0;
        current_sequence = 0;
        *page_out = WL_PAGE_A;
        *slot_out = 0;
        if (wl_check_slot(WL_PAGE_A, 0) != WL_SLOT_EMPTY) {
            wl_erase_page(WL_PAGE_A);
        }
        return;
    }

    current_slot = origin_slot;
    for (s = (uint8_t)(origin_slot + 1u); s < WL_SLOTS_PER_PAGE; s++) {
        st = wl_check_slot(origin_page, s);
        if (st == WL_SLOT_EMPTY) {
            *page_out = origin_page;
            *slot_out = s;
            return;
        }
        // Incomplete torn slot: skip it.
    }

    *page_out = wl_other_page(origin_page);
    *slot_out = 0;
    wl_erase_page(*page_out);
}

void wl_write_data(uint8_t *uxdata, uint16_t len) {
    uint16_t next_page;
    uint8_t next_slot;
    uint16_t next_addr;
    wl_header_t header;
    uint8_t *ptr = (uint8_t *)&header;
    uint8_t u8checksum = 0;

    wl_choose_next_slot(&next_page, &next_slot);
    next_addr = wl_slot_addr(next_page, next_slot);

    header.magic = WL_MAGIC;
    header.sequence = ++current_sequence;
    header.reserved = WL_LAYOUT_VER;
    if (header.sequence == 1) {
        header.checksum = 0;
    } else {
        header.checksum = wl_calc_header_checksum(header.magic, header.sequence, header.reserved);
    }

    u8checksum = cmis_page_checksum(&cmis_page_buffer[CMIS_OFFSET_PAGE_00H_START], CMIS_CHECKSUM_RANGE);
    cmis_page_buffer[CMIS_PAGE_00H_CHECK_CODE_BASE] = u8checksum;

    // Slot is programmed into an already-erased page. No per-slot erase.
    flash_write_block(next_addr, cmis_page_buffer, CMIS_PAGE_SIZE);
    flash_write_block((uint16_t)(next_addr + CMIS_PAGE_SIZE),
                      (uint8_t *)&cmis_page_buffer[CMIS_PAGE_SIZE], CMIS_PAGE_SIZE);
    flash_write_block((next_addr + WL_DATA_SIZE + WL_HEADER_SIZE), uxdata, len);
    // Header last: magic+checksum only land if the CMIS image wrote.
    flash_write_block((next_addr + WL_DATA_SIZE), ptr, sizeof(wl_header_t));

    current_page = next_page;
    current_slot = next_slot;
    bFirstPowerUp = false;
}

void wl_read_data(uint8_t *uxdata, uint16_t len) {
    flash_read_block(wl_slot_addr(current_page, current_slot) + WL_DATA_SIZE + WL_HEADER_SIZE,
                     uxdata, len);
}

void wl_erase_all_slots(void) {
    wl_erase_page(WL_PAGE_A);
    wl_erase_page(WL_PAGE_B);
}
