/*
 * Gyro.c
 *
 *  Created on: Nov 17, 2025
 *      Author: osvoyek
 */

#include <math.h>
#include <inc/tm4c123gh6pm.h>
#include "lcd.h"

#define BNO055_ADDR 0x29
#define BNO055_OPR_MODE 0x3D
#define BNO055_PWR_MODE 0x3E
#define BNO055_SYS_TRIGGER 0x3F



void I2C1_Write(uint8_t addr, uint8_t reg, uint8_t data)
{
    // Send register address first
    I2C1_MSA_R = (addr << 1); // Write mode
    I2C1_MDR_R = reg;
    I2C1_MCS_R = 0x03;        // START + RUN
    while(I2C1_MCS_R & 0x01); // wait
    if(I2C1_MCS_R & 0x02) return; // error

    // Send data
    I2C1_MDR_R = data;
    I2C1_MCS_R = 0x05;        // RUN + STOP
    while(I2C1_MCS_R & 0x01);
    if(I2C1_MCS_R & 0x02) return; // error
}

uint8_t I2C1_Read(uint8_t addr, uint8_t reg)
{
    // Step 1: write register address
    I2C1_MSA_R = (addr << 1); // Write mode
    I2C1_MDR_R = reg;
    I2C1_MCS_R = 0x03;        // START + RUN
    while(I2C1_MCS_R & 0x01);
    if(I2C1_MCS_R & 0x02) return 0xFF;

    // Step 2: read register
    I2C1_MSA_R = (addr << 1) | 1; // Read mode
    I2C1_MCS_R = 0x07;        // START + RUN + STOP
    while(I2C1_MCS_R & 0x01);
    if(I2C1_MCS_R & 0x02) return 0xFF;

    return I2C1_MDR_R;
}

void gyro_init(){

    SYSCTL_RCGCI2C_R |= 0b0010;
    SYSCTL_RCGCGPIO_R |= 0x01; //B are normal I/O, A are I2C I/O

    GPIO_PORTA_AFSEL_R |= 0xC0;    // PB2, PB3 alt function
    GPIO_PORTA_DEN_R   |= 0xC0;    // digital enable
    GPIO_PORTA_ODR_R   |= 0x80;    // PB3 (SDA) open drain
    GPIO_PORTA_PUR_R   |= 0xC0;    // ENABLE INTERNAL PULL-UPS
    GPIO_PORTA_PCTL_R &= ~0xFF000000;
    GPIO_PORTA_PCTL_R |=  0x33000000; // set alternate function ports

    I2C1_MCR_R = 0x10;              // Master mode
    I2C1_MTPR_R = 0x07;  //16Mhz clock speed possible 39

    I2C1_Write(BNO055_ADDR, BNO055_SYS_TRIGGER, 0x20);
        timer_waitMillis(700);

    // 2. Back to page 0
    I2C1_Write(BNO055_ADDR, 0x07, 0x00);
    timer_waitMillis(10);

    // 3. Enter CONFIGMODE
    I2C1_Write(BNO055_ADDR, BNO055_OPR_MODE, 0x00);
    timer_waitMillis(25);

    // 4. Normal power mode
    I2C1_Write(BNO055_ADDR, BNO055_PWR_MODE, 0x00);
    timer_waitMillis(10);

    // 5. Use internal clock
    I2C1_Write(BNO055_ADDR, BNO055_SYS_TRIGGER, 0x00);
    timer_waitMillis(10);

    // 6. Switch to NDOF
    I2C1_Write(BNO055_ADDR, BNO055_OPR_MODE, 0x0C);
    timer_waitMillis(700);

    uint8_t chip_id = I2C1_Read(0x29, 0x00);
    printf("CHIP ID = %02X\n", chip_id);
    printf("PAGE=%02X\n", I2C1_Read(BNO055_ADDR, 0x07));
    printf("MODE=%02X\n", I2C1_Read(BNO055_ADDR, 0x3D));
    printf("CALIB=%02X\n", I2C1_Read(BNO055_ADDR, 0x39));
    printf("HEADING=%02X %02X\n",
            I2C1_Read(BNO055_ADDR, 0x1A),
            I2C1_Read(BNO055_ADDR, 0x1B));
}

float getHeading(void){
    uint8_t lsb = I2C1_Read(BNO055_ADDR, 0x1A);
    uint8_t msb = I2C1_Read(BNO055_ADDR, 0x1B);

    uint16_t raw = (msb << 8) | lsb;

    return raw / 16.0;   // convert to degrees
}

float angleDifference(float current, float start){
    float diff = current - start;

    if(diff > 180.0f){
        diff -= 360.0f;
    }
    else if(diff < -180.0){
        diff += 360.0f;
    }

    return diff;   // range: -180 to +180
}

bool turnedRight(float startHeading, float degrees){
    float current = getHeading();
    float diff = angleDifference(current, startHeading);
    return diff >= degrees;
}

bool turnedLeft(float startHeading, float degrees){
    float current = getHeading();
    float diff = angleDifference(current, startHeading);
    return diff <= -degrees;
}
