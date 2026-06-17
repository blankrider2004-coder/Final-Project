/*
 * adc.h
 *
 *  Created on: Oct 21, 2025
 *      Author: jamesmd
 */

#ifndef ADC_H_
#define ADC_H_

#include <stdint.h>
#include <stdbool.h>
#include <inc/tm4c123gh6pm.h>
#include "driverlib/interrupt.h"

// Initializes the ADC
void adc_init(void);

// Reads from the ADC using an interrupt
int adc_read(void);



#endif /* ADC_H_ */
