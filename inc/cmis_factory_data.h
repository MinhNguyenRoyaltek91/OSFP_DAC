#ifndef CMIS_FACTORY_DATA_H
#define CMIS_FACTORY_DATA_H

#include <SI_EFM8BB50_Register_Enums.h>
#include "module_common_def.h"

/* Factory templates in code flash (not A/B wear-level pages). */
extern code uint8_t fw_ver[];
extern code uint8_t _lp0_eeprom_init_data[CMIS_PAGE_SIZE];
extern code uint8_t _p0_eeprom_init_data[CMIS_PAGE_SIZE];

#endif
