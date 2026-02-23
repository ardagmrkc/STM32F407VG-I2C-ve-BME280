/*
 * i2c_stm32f4.h
 *
 *  Created on: Feb 11, 2026
 *      Author: CANAVAR
 */

#ifndef I2C_STM32F4_H_
#define I2C_STM32F4_H_

#include "stm32f4xx.h"


typedef struct
{
	uint32_t I2C_SCLSpeed;			// saat hizi
	uint16_t	 I2C_DeviceAddress;	// kendi cihaz adresimiz
	uint8_t  I2C_ACKControl;		// ACK biti gönderilecek mi
	uint16_t I2C_FMDutyCycle;		// Fast Mode icin Duty Cycle ayari
} I2C_Config_t;

typedef struct
{
	I2C_TypeDef 		*pI2Cx;		// temel register adresi
	I2C_Config_t	I2C_Config;		// ustteki ayar yapisini icine alir
}I2C_Handle_t;


#define I2C_SCL_SPEED_SM	100000	// Standart Mode: 100 kbit/s
#define I2C_SCL_SPEED_FM2K	200000	// Fast Mode: 200 kbit/s
#define I2C_SCL_SPEED_FM4K	400000	// Fast Mode: 400 kbit/s


/*ACK KONTROL*/
#define I2C_ACK_ENABLE		1
#define I2C_ACK_DISABLE		0

/*Fast mod icin clock sinyalinin doluluk orani*/

#define I2C_FM_DUTY_2		0	// Tlow/Thigh = 2
#define I2C_FM_DUTY_16_9	1	// Tlow/Thigh = 16/9


/*
 * Clock hatlari
 */
#define I2C1_PCLK_EN()   (RCC->APB1ENR |= (1 << 21))
#define I2C2_PCLK_EN()   (RCC->APB1ENR |= (1 << 22))
#define I2C3_PCLK_EN()   (RCC->APB1ENR |= (1 << 23))

/*
 * Clock hattini pasif yapma
 */
#define I2C1_PCLK_DI()   (RCC->APB1ENR &= ~(1 << 21))
#define I2C2_PCLK_DI()   (RCC->APB1ENR &= ~(1 << 22))
#define I2C3_PCLK_DI()   (RCC->APB1ENR &= ~(1 << 23))

#define I2C_DISABLE_SR		0
#define I2C_ENABLE_SR		1

/*
 * I2C Peripheral Clock Setup
 */
void I2C_PeriClockControl(I2C_TypeDef *pI2Cx, uint8_t EnorDi);

/*
 * Init and De-Init
 */

void I2C_DeInit_Fonk(I2C_Handle_t *pI2CHandle);
void I2C_Init_Fonk(I2C_Handle_t *pI2CHandle);

void I2C_MasterSendData(I2C_Handle_t *pI2CHandle, uint8_t *pTxBuffer, uint32_t Len, uint8_t SlaveAddr, uint8_t Sr);
void I2C_MasterReceiveData(I2C_Handle_t *pI2CHandle, uint8_t *pRxBuffer, uint32_t Len, uint8_t SlaveAddr, uint8_t Sr);

#endif /* I2C_STM32F4_H_ */














