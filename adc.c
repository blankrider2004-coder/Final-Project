
#include "adc.h"


void adc_init(void) {
	// -- GPIO SETUP --
    SYSCTL_RCGCGPIO_R |= 0x2;
    SYSCTL_RCGCADC_R |= 0x2;
    GPIO_PORTB_AFSEL_R |= 0x10;
    GPIO_PORTB_DEN_R &= ~0x10;
    GPIO_PORTB_DIR_R &= ~0x10;
    GPIO_PORTB_AMSEL_R |= 0x10;
    GPIO_PORTB_ADCCTL_R &= 0x00;

	// -- ADC SETUP --
    ADC1_ACTSS_R &= ~0x1;
    ADC1_EMUX_R &= ~0xF;
    ADC1_SSMUX0_R |= 0xA;
    ADC1_SSMUX0_R &= ~0x5;
    ADC1_SSCTL0_R |= 0x6;
    ADC1_SAC_R |= 0x4;
    ADC1_SAC_R &= ~0x3;
    ADC1_ACTSS_R |= 0x1;
}
// Uses interupts to read from the ADC and clears interupt on completion.
int adc_read(void) {
    ADC1_PSSI_R |= 0x1;
    while(!(ADC1_RIS_R & 0x1));
    int data = ADC1_SSFIFO0_R;
    ADC1_ISC_R |= 0x1;
    return data;
}



