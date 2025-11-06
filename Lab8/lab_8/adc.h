#ifndef ADC_H
#define ADC_H

#include <stdint.h>

void     adc_init(void);          // ADC0 SS3 on PB4 (AIN10), processor trigger, 16x HW avg
uint16_t adc_read(void);          // one 12-bit sample (0..4095)
uint16_t adc_read_avg16(void);    // 16-sample software average
uint16_t adc_read_avg(uint8_t n); // N-sample average (N>0)

#endif
