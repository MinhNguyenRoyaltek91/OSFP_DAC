#ifndef VOLTAGE_MONITOR_H
#define VOLTAGE_MONITOR_H

#include <SI_EFM8BB50_Register_Enums.h>
#include "module_common_def.h"

// Voltage thresholds (in ADC counts for 5.5V reference)
// BB50 (12-bit ADC)
// (3.3K/(10K+3.3K)) * 5.5V(MCU) = 1.365
// => 1.365*4096(12-bit ADC) = 5589
// 5589 / (1.65(vref)/0.5(gain)) = 1693 = 0x069D
#define VCC_5P5_THRESHOLD   0x069D  // 5.5V
#define VCC_3P6_THRESHOLD   0x0454  // 3.6V

// Alarm flags
#define VCC_HIGH_ALARM_FLAG 0x01
#define VCC_LOW_ALARM_FLAG  0x02

// Voltage
#define VOLTAGE_DIVIDER_REF 1.365

// Time
#define ADC_TIMEOUT_COUNT 0xFFFF  // about 5~10 ms (sysclk = 24.5MHz)

// Function prototypes
#ifdef VOLTAGE_TEMP_MONITOR_ENABLE
uint16_t voltage_monitor_read(void);
void voltage_monitor_check_alarms(void);
uint8_t voltage_monitor_get_flags(void);
#endif

#endif
