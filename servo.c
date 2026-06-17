#include "servo.h"
#include "lcd.h"
#include "button.h"
#include <math.h>
void servo_init(void) {
    // Enable clock for Port B and Timer 3
    SYSCTL_RCGCGPIO_R |= 0x2;
    SYSCTL_RCGCTIMER_R |= 0x02;
    GPIO_PORTB_DEN_R |= 0x20; // Enable digital functions for PB5
    GPIO_PORTB_DIR_R |= 0x20; // Setting PB5 to output
    GPIO_PORTB_AFSEL_R |= 0x20; // Enable PB5 alternate function
    GPIO_PORTB_PCTL_R |= 0x700000; // Setting PB5 digital function to T1CCP1

    TIMER1_CTL_R &= ~0x100; // Disable Timer 3B before configuration
    TIMER1_CFG_R = 0x04; // 16-bit timer mode
    TIMER1_TBMR_R = 0xA; // PWM Periodic mode, Count-down
    TIMER1_TBILR_R = 0xE200; // Load full 16 bits
    TIMER1_TBPR_R = 0x4; // Use 8-bit prescaler for 24-bit range


    TIMER1_CTL_R |= 0x100; // Enable Timer 3B
    servo_move(90);
}

int servo_move(float degrees) {
//  //cyBOT 14 calibration values
//  int maxCount = 311466;
//  int minCount = 283022;
//    //cyBOT 04 calibration values
//    int maxCount = 311782;
//    int minCount = 285076;
//    //cyBOT 11 calibration values
//    int maxCount = 311466;
//    int minCount = 283022;
//    //cyBOT 26 calibration values
//    int maxCount = 310991;
//    int minCount = 282705;
//    //cyBOT 10 calibration values
//    int maxCount = 311148;
//    int minCount = 282705;
    //cyBOT 1 calibration values
    int maxCount = 313202;
    int minCount = 285075;
    int match = (maxCount) + ((-1 * ((maxCount - minCount) / 180.0)) * degrees); //Uses the fact that the count value is linear to servo position in degrees.
    TIMER1_TBMATCHR_R = match & 0xFFFF;
    TIMER1_TBPMR_R = (match >> 16);
    timer_waitMillis(30);
    return 0;
}

// Use this to find the maxCount and minCount values.
void servo_calibrate(void) {
    lcd_init();
    button_init();
    timer_init();
    int servoPos = 90; //Keeps track of the current servo position
    servo_move(servoPos); //Moves the servo to 90 degrees.
    int clockwise = 1;
    int currButton;
    int prevButton = 0;
    while (1) {
        currButton = button_getButton();
        if (clockwise) { //Counterclockwise MODE

            if (currButton == 1) {
                servoPos += 1;
                servo_move(servoPos);
            }
            else if (currButton == 2) {
                servoPos += 5;
                servo_move(servoPos);
            }
            else if ((currButton == 3) && (prevButton != 3)) {
                clockwise = 0;
            }
            else if (currButton == 4) {
                servoPos = 0;
                servo_move(servoPos);
            }
            unsigned int highCount = TIMER1_TBPMR_R << 16;
            lcd_printf("Current: %d,\nCounterclockwise\n%d degrees", highCount + TIMER1_TBMATCHR_R, servoPos); //prints the current match value and direction of servo travel

        }
        else { //COUNTERCLOCKWISE MODE
            if (currButton == 1) {
                servoPos -= 1;
                servo_move(servoPos);
            }
            else if (currButton == 2) {
                servoPos -= 5;
                servo_move(servoPos);
            }
            else if ((currButton == 3) && (prevButton != 3)) {
                clockwise = 1;
            }
            else if (currButton == 4) {
                servoPos = 180;
                servo_move(servoPos);
            }
            unsigned int highCount = TIMER1_TBPMR_R << 16;
            lcd_printf("Current: %d,\nClockwise\n%d degrees", highCount + TIMER1_TBMATCHR_R, servoPos); //prints the current match value and direction of servo travel
        }
        prevButton = currButton;

    }
}
