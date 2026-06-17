/*
 * gyro.h
 *
 *  Created on: Nov 17, 2025
 *      Author: osvoyek
 */

#ifndef GYRO_H_
#define GYRO_H_

#include <stdint.h>
#include <inc/tm4c123gh6pm.h>

void gyro_init(void);

void I2C1_Write(uint8_t addr, uint8_t reg, uint8_t data);

uint8_t I2C1_Read(uint8_t addr, uint8_t reg);

float getHeading(void);

bool turnedRight(float startHeading, float degrees);

bool turnedLeft(float startHeading, float degrees);

float angleDifference(float current, float start);

#endif /* GYRO_H_ */
