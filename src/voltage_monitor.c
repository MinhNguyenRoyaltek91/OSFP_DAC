#include "voltage_monitor.h"


#ifdef VOLTAGE_TEMP_MONITOR_ENABLE
static uint8_t vcc_alarm_flags = 0;

uint16_t voltage_monitor_read(void) {
    uint16_t timeout = ADC_TIMEOUT_COUNT;

    SFRPAGE = 0x00;
    
    // Start conversion
    ADC0CN0_ADBUSY = 1;
    
    // Wait for conversion complete
    while (ADC0CN0_ADBUSY) {
        if (--timeout == 0) {
            return (0);  // 超時
        }
    }
    
    return ((ADC0H << 8)+ADC0L);
}

void voltage_monitor_check_alarms(void) {
    uint16_t vcc_reading = voltage_monitor_read();
    
    // Check for ADC read error
    if (vcc_reading == 0) {
        return;  // Skip alarm checking on ADC error
    }
    
    // Check high alarm, if true => set alarm flag but do nothing
    if (vcc_reading > VCC_5P5_THRESHOLD) {
        vcc_alarm_flags |= VCC_HIGH_ALARM_FLAG;
    } else {
        vcc_alarm_flags &= ~VCC_HIGH_ALARM_FLAG;
    }
}

uint8_t voltage_monitor_get_flags(void) {
    return vcc_alarm_flags;
}
#endif
