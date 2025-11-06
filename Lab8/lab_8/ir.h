#ifndef IR_H
#define IR_H

#include <stdint.h>

/* Provide your calibration pairs via these two arrays:
   - adc_vals: RAW ADC values, DESCENDING (closest -> farthest)
   - cm_vals : distances in cm, ASCENDING  (closest -> farthest)
   Example order: 10,15,20,...,50 cm  and RAW like 2500,2100,...,90
*/
void ir_set_calibration(const uint16_t *adc_vals,
                        const uint16_t *cm_vals,
                        int n);

/* Convert a RAW ADC sample to distance in cm using LUT + linear interpolation */
uint16_t ir_distance_cm(uint16_t adc_raw);

#endif

