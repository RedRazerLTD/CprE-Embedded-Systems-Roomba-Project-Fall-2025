#include <stdint.h>
#include "inc/tm4c123gh6pm.h"
#include "adc.h"

/*
 * CyBot IR analog is on PB4 -> AIN10.
 * We use ADC0, Sample Sequencer 3 (SS3), processor trigger, polled mode.
 */

void adc_init(void)
{
    // --- Clocks (datasheet RCGC*): GPIOB bit1 = 0x02, ADC0 bit0 = 0x01
    SYSCTL_RCGCGPIO_R |= 0x02;   // enable clock for Port B
    SYSCTL_RCGCADC_R  |= 0x01;   // enable clock for ADC0
    (void)SYSCTL_RCGCGPIO_R;     // brief delay to start clocks

    // --- PB4 as analog input (bit4 = 0x10)
    GPIO_PORTB_DIR_R   &= ~0x10; // input
    GPIO_PORTB_AFSEL_R |=  0x10; // alternate function (to ADC)
    GPIO_PORTB_DEN_R   &= ~0x10; // disable digital
    GPIO_PORTB_AMSEL_R |=  0x10; // enable analog

    // --- ADC0 SS3 configuration
    ADC0_ACTSS_R  &= ~0x08;      // disable SS3 during config (bit3)
    ADC0_EMUX_R   &= ~0xF000;    // SS3 trigger = 0 (processor) [bits 15:12]
    ADC0_SSMUX3_R  =  0x0A;      // AIN10 (0xA)
    ADC0_SSCTL3_R  =  0x06;      // IE0 (0x02) | END0 (0x04)
    ADC0_SAC_R     =  0x04;      // 16x hardware averaging
    ADC0_ACTSS_R  |=  0x08;      // re-enable SS3
}

uint16_t adc_read(void)
{
    ADC0_PSSI_R |= 0x08;                     // start SS3 (bit3)
    while ((ADC0_RIS_R & 0x08) == 0) { }     // wait for completion
    {
        uint16_t sample = (uint16_t)(ADC0_SSFIFO3_R & 0x0FFF); // 12-bit
        ADC0_ISC_R = 0x08;                   // clear completion flag
        return sample;
    }
}

uint16_t adc_read_avg16(void)
{
    uint32_t sum = 0;
    int i;                                   // C89: declare before loop
    for (i = 0; i < 16; i++) {
        sum += adc_read();
    }
    return (uint16_t)(sum / 16U);
}

uint16_t adc_read_avg(uint8_t n)
{
    if (n == 0) return 0;
    uint32_t sum = 0;
    uint8_t i;                                // C89: declare before loop
    for (i = 0; i < n; i++) {
        sum += adc_read();
    }
    return (uint16_t)(sum / (uint32_t)n);
}
