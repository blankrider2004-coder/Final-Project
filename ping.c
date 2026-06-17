#include "ping.h"
#include "timer.h"


void ping_init(void) {
    // Enable clock for Port B and Timer 3
    SYSCTL_RCGCGPIO_R |= 0x2;
    SYSCTL_RCGCTIMER_R |= 0x08;
    // GPIO PB3 Configuration
    // Initially configure as GPIO output for the trigger pulse
    GPIO_PORTB_AFSEL_R &= ~0x08; // Disable alternate function for PB3
    GPIO_PORTB_DEN_R |= 0x08; // Enable digital functions for PB3
    GPIO_PORTB_DIR_R |= 0x08; // Set PB3 as output

    // Timer 3B Configuration
    TIMER3_CTL_R &= ~0x100; // Disable Timer 3B before configuration
    TIMER3_CFG_R = 0x04; // 16-bit timer mode
    TIMER3_TBMR_R = 0x07; // Input Edge-Time mode, Count-down
    TIMER3_CTL_R |= 0xC00; // Capture both rising and falling edges
    TIMER3_TBILR_R = 0xFFFF; // Load full 16 bits
    TIMER3_TBPR_R = 0xFF; // Use 8-bit prescaler for 24-bit range
    TIMER3_ICR_R |= 0x400; // Clear Capture Mode Event Interrupt
    TIMER3_IMR_R |= 0x400; // Enable Capture Mode Event Interrupt

    NVIC_EN1_R |= 0x10; // Enable GPIO PortB Interrupts
    state = DONE;
    IntRegister(INT_TIMER3B, TIMER3B_Handler);
    IntMasterEnable();

    TIMER3_CTL_R |= 0x100; // Enable Timer 3B
}

void ping_read(void) {

    if (state != DONE) {
        return;
    }
    state = LOW;
    TIMER3_CTL_R &= ~0x100;
    GPIO_PORTB_AFSEL_R &= ~0x08; // Set PB3 to GPIO mode
    GPIO_PORTB_PCTL_R &= ~0x7000; // Reset PB3 Port Control
    GPIO_PORTB_DIR_R |= 0x8; // Set PB3 to output
    GPIO_PORTB_DATA_R |= 0x8; // Set high pulse
    timer_waitMicros(5);
    TIMER3_ICR_R = 0x400; //Clear Interrupt Register
    
    GPIO_PORTB_DATA_R &= ~0x8; // Set low

    GPIO_PORTB_DIR_R &= ~0x8; // Set PB3 to input
    GPIO_PORTB_AFSEL_R |= 0x08; // Enable Alternate Function
    GPIO_PORTB_PCTL_R |= 0x7000; // Set PB3 to use T3CCP1
    
    TIMER3_CTL_R |= 0x100;

//    unsigned int pulse;
//    if (falling_time > rising_time) {
//        // Timer overflow, timer is 24bit so subtract falling from 0xFFFFFF
//        pulse = (0xFFFFFF - falling_time) + rising_time;
//        overflows++;
//    } else {
//        pulse = rising_time - falling_time;
//    }
//    return pulse;
}

void TIMER3B_Handler() {
    if (state == LOW) {
        rising_time = TIMER3_TBR_R;
        state = HIGH;
    }
    else if (state == HIGH) {
        falling_time = TIMER3_TBR_R;
        state = DONE;
    }
    TIMER3_ICR_R |= 0x400;
}
