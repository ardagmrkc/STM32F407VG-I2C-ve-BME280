/*
 * BME280.h
 *
 *  Created on: Feb 20, 2026
 *      Author: CANAVAR
 */

#ifndef BME280_H_
#define BME280_H_
#include "i2c_stm32f4.h"


#define BME280_I2C_ADDR		0x77

typedef struct{
	uint16_t dig_T1;
	int16_t  dig_T2;
	int16_t  dig_T3;

	uint16_t dig_P1;
	int16_t  dig_P2;
	int16_t  dig_P3;
	int16_t  dig_P4;
	int16_t  dig_P5;
	int16_t  dig_P6;
	int16_t  dig_P7;
	int16_t  dig_P8;
	int16_t  dig_P9;
} BME280_CalibData_t;

void BME280_ReadBuffer(I2C_Handle_t *pI2CHandle, uint8_t RegAddr, uint8_t *pBuffer, uint32_t Len);
uint8_t BME280_Read8(I2C_Handle_t *pI2CHandle, uint8_t RegAddr);

void BME280_ReadCoefficients(I2C_Handle_t *pI2CHandle, BME280_CalibData_t *pCalib);

#endif /* BME280_H_ */
