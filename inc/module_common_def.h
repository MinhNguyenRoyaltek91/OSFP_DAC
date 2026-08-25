//-----------------------------------------------------------------------------
// Heard file: module_common_def.h
//-----------------------------------------------------------------------------
// Copyright 2014 Silicon Laboratories, Inc.
// http://developer.silabs.com/legal/version/v11/Silicon_Labs_Software_License_Agreement.txt
//
// Header for common use:
#include "string.h"

#ifndef MODULE_COMMON_DEF_H_
#define MODULE_COMMON_DEF_H_

// specific function enable
//#define VOLTAGE_TEMP_MONITOR_ENABLE
#define WATCH_DOG_ENABLE
#define M_RSTn_PIN_ENABLE

// MCU register
// RSTSRC can't use bit operation
#define RESET_SOURCE_CHECK      0xFC  // check reset source except reset pin and power-on/supply monitor reset flag
#define RESET_SOURCE_SOFTWARE   0x10

// general use
#define BIT_ENABLE              true
#define BIT_DISABLE             false
#define MODULE_READ_ONLY        0
#define MODULE_READ_WRITE       1
#define MODULE_READ_WRITE_ALL   2
#define DATA_IS_READY           BIT_ENABLE
#define DATA_NOT_READY          BIT_DISABLE

// flat memory module
#define CMIS_TOTAL_PAGE_NUM     2     // one lower and upper page
#define CMIS_PAGE_SIZE          128
#define ALL_PAGES_SIZE          CMIS_PAGE_SIZE * CMIS_TOTAL_PAGE_NUM

// macro
#define FORCE_MCU_RESET()       (RSTSRC |= (RESET_SOURCE_SOFTWARE))
#define WATCH_DOG_RELOAD_ENABLE()       (WDTCN = 0xA5)

#endif
