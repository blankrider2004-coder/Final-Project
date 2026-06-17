#include <stdint.h>
#include <stdbool.h>
#include <inc/tm4c123gh6pm.h>
#include "driverlib/interrupt.h"


void servo_init(void);
int servo_move(float degrees);
void servo_calibrate(void);
