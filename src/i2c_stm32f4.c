/*
 * i2c_stm32f4.c
 *
 *  Created on: Feb 11, 2026
 *      Author: CANAVAR
 */
#include "i2c_stm32f4.h"


uint32_t RCC_GetPCLK1Value(void)
{
	uint32_t pclk1, SystemClk;
	uint8_t clksrc, temp, ahbp, apb1p;

	// AHB ve APB1 Prescaler degerleri (tablodan cekilmistir)
	uint16_t AHB_PreScaler[9] = {2,4,8,16,32,64,128,256,512};
	uint8_t APB1_PreScaler[4] = {2,4,8,16};

	// 1. Sistem clock kaynagi bul (HSI, HSE, PLL)
	clksrc = ((RCC->CFGR >> 2) & 0x3);

	if(clksrc == 0)
	{
		SystemClk = 16000000;
	}
	else if(clksrc == 1)
	{
		SystemClk = 8000000;
	}
	else if(clksrc == 2)
	{
		SystemClk = 168000000;
	}

	// 2. AHB Prescaler degerini bul
	temp = ((RCC->CFGR >> 4) & 0xF);
	if(temp < 8)
	{
		ahbp = 1;
	}
	else
	{
		ahbp = AHB_PreScaler[temp - 8];
	}

	// 3. APB1 Prescaler degerini bul
	temp = ((RCC->CFGR >> 10) & 0x7);

	if(temp < 4)
	{
		apb1p = 1;
	}
	else
	{
		apb1p = APB1_PreScaler[temp - 4];
	}

	// 4. sonuc PCLK1 = (SystemClk / AHB_Pre) / APB1_Pre

	pclk1 = (SystemClk / ahbp) / apb1p;
	return pclk1;
}

void I2C_PeriClockControl(I2C_TypeDef *pI2Cx, uint8_t EnorDi)
{
	if(EnorDi == ENABLE)
	{
		if(pI2Cx == I2C1)
		{
			I2C1_PCLK_EN();
		}
		else if(pI2Cx == I2C2)
		{
			I2C2_PCLK_EN();
		}
		else if(pI2Cx == I2C3)
		{
			I2C3_PCLK_EN();
		}
	}
	else
	{
		if(pI2Cx == I2C1)
		{
			I2C1_PCLK_DI();
		}
		else if(pI2Cx == I2C2)
		{
			I2C2_PCLK_DI();
		}
		else if(pI2Cx == I2C3)
		{
			I2C3_PCLK_DI();
		}
	}
}

void I2C_Init_Fonk(I2C_Handle_t *pI2CHandle)
{
	uint32_t tempreg = 0;

	//clock sinyali acilir
	I2C_PeriClockControl(pI2CHandle->pI2Cx, ENABLE);

	// ack kontrolu
	// ack istenirse cr1 registerinin 10. biti 1 olur

	// I2C kapali PE=0 iken
	pI2CHandle->pI2Cx->CR1 &= ~(1 << 0);
	tempreg = 0;

	if(pI2CHandle->I2C_Config.I2C_ACKControl == I2C_ACK_ENABLE)
	{
		tempreg |= (1 << 10);
	}
	pI2CHandle->pI2Cx->CR1 = tempreg;

	// freq alanini ayarla cr2
	// I2C modulu dogru zamanlama yapmak icin kendisine gelen frekansı bilmelidir
	// Bu bilgi CR2 registerinin ilk 6 bitine yazılır
	uint32_t pclk1 = RCC_GetPCLK1Value();	// frekansı ogren

	tempreg = 0;
	tempreg |= (pclk1 / 1000000U) & 0x3F;

	pI2CHandle->pI2Cx->CR2 = (tempreg & 0x3F);

	// cihazin kendi adresini ayarla

	tempreg = 0;

	// cihaz adresi 7-bit mi
	// referanca manuelde 14. bit her zaman 1 tutulmalı mı

	tempreg |= (1 << 14);
	// 7 bit adresi sola 1 kaydir
	tempreg |= (pI2CHandle->I2C_Config.I2C_DeviceAddress << 1);

	pI2CHandle->pI2Cx->OAR1 = tempreg;

	// clock hizini ayarla ccr registeri

	uint16_t ccr_value = 0;
	tempreg = 0;

	if(pI2CHandle->I2C_Config.I2C_SCLSpeed <= I2C_SCL_SPEED_SM)
	{
		// standart mod 100kHz'e kadar
		// formul: Thigh = CCR * TPCLK1
		// SCL frekansi = PCLK1 / (2 * CCR)
		// Buradan CCR'iyi cekersek: CCR = PCLK1 / (2 * SCLSpeed)

		ccr_value = (pclk1 / (2 * pI2CHandle->I2C_Config.I2C_SCLSpeed));

		tempreg |= (ccr_value & 0xFF);	// ilk 12 bit CCR degeri
	}
	else
	{
		// fast mod 400 kHz
		// fast mod icin duty cycle ayarlariz
		tempreg |= (1 << 15);
		tempreg |= (pI2CHandle->I2C_Config.I2C_FMDutyCycle << 14);
	}
	pI2CHandle->pI2Cx->CCR = tempreg;

	// trise ayari
	// i2c specification kisminda standart mod icin max rise time 1000ns dir
	// formul: trise = (freq(MHz) * 1us) + 1

	if(pI2CHandle->I2C_Config.I2C_SCLSpeed <= I2C_SCL_SPEED_SM)
	{
		// standart mod
		tempreg = (pclk1 / 1000000U) + 1;
	}
	else
	{
		// fast mod (max rise time 300ns)
		tempreg = ((pclk1 * 300) / 1000000000U) + 1;
	}
	pI2CHandle->pI2Cx->TRISE = (tempreg & 0x3F);

	pI2CHandle->pI2Cx->CR1 |= (1 << 0);
}

void I2C_MasterSendData(I2C_Handle_t *pI2CHandle, uint8_t *pTxBuffer, uint32_t Len, uint8_t SlaveAddr, uint8_t Sr)
{
	// Start bitini baslat
	pI2CHandle->pI2Cx->CR1 |= (1<<8);

	// Start bitini bekle
	while(! (pI2CHandle->pI2Cx->SR1 & (1 << 0)) );

	// adres gonderme
	SlaveAddr = SlaveAddr << 1;
	SlaveAddr &= ~(1);

	// adresi data registera yazınca donanim otomatik yollar
	pI2CHandle->pI2Cx->DR = SlaveAddr;

	// adres gonderildiginde slave ack gelmesini bekle
	while( ! (pI2CHandle->pI2Cx->SR1 & (1 << 1)) );

	// addr bayragini temizle
	// referance manuelde addr bitini temizlemek için önce SR1 sonra SR2 yi oku der

	uint32_t dummyRead = pI2CHandle->pI2Cx->SR1;
	dummyRead = pI2CHandle->pI2Cx->SR2;
	(void)dummyRead; // derleyici kullanilmayan degisken hatasi vermemsi icin

	// veri gonderme
	while(Len > 0)
	{
		// TXE bayragini bekle
		while( ! (pI2CHandle->pI2Cx->SR1 & (1 << 7)));
		pI2CHandle->pI2Cx->DR = *pTxBuffer;
		pTxBuffer++;
		Len--;

	}

	// veriler bittikten sonra stop kismina gecmeliyiz
	// BTF = 1 olmali (byte transfer finished)
	while( ! (pI2CHandle->pI2Cx->SR1 & (1 << 7)));
	while( ! (pI2CHandle->pI2Cx->SR1 & (1 << 2)));

	if(Sr == I2C_DISABLE_SR)
	{
		pI2CHandle->pI2Cx->CR1 |= (1 << 9);
	}




}

void I2C_MasterReceiveData(I2C_Handle_t *pI2CHandle, uint8_t *pRxBuffer, uint32_t Len, uint8_t SlaveAddr, uint8_t Sr)
{
	// 1. adim start condition olustur
	pI2CHandle->pI2Cx->CR1 |= (1 << 8);
	while( ! (pI2CHandle->pI2Cx->SR1 & (1 << 0)) );

	// adresi gonder (slaveaddr + read biti)
	// okuma olacagindan dolayi 0. biti 1 yapacagiz
	SlaveAddr = (SlaveAddr << 1);
	SlaveAddr |= (1 << 0);
	pI2CHandle->pI2Cx->DR = SlaveAddr;

	// addr bayraginin set olmasini bekle
	while( ! (pI2CHandle->pI2Cx->SR1 & (1 << 1)) );

	if(Len == 1)
	{
		// addr bayragini temizlemeden once ack bitini kapa
		pI2CHandle->pI2Cx->CR1 &= ~(1 << 10);

		// addr bayragini temizle
		uint32_t dummyRead = pI2CHandle->pI2Cx->SR1;
		dummyRead = pI2CHandle->pI2Cx->SR2;
		(void)dummyRead;

		// addr temizlendikten hemen sonra stop condition olustur
		if(Sr == I2C_DISABLE_SR)
		{
			pI2CHandle->pI2Cx->CR1 |= (1 << 9);
		}

		// verinin gelmesini bekle
		while( ! (pI2CHandle->pI2Cx->SR1 & (1 << 6)));

		// veriyi oku buffera yaz
		*pRxBuffer = pI2CHandle->pI2Cx->DR;

	}

	// eger birden fazla byte okunacaksa
	if(Len > 1)
	{
		// addr bayragini temizle
		uint32_t dummyRead = pI2CHandle->pI2Cx->SR1;
		dummyRead = pI2CHandle->pI2Cx->SR2;
		(void)dummyRead;

		// verileri tek tek oku
		for(uint32_t i = Len; i > 0; i--)
		{
			// verinin gelmesini bekle
			while( ! (pI2CHandle->pI2Cx->SR1 & (1 << 6)) );

			// eger son 2 byte kaldiysa
			if(i == 2)
			{
				// sonradan bir onceki byte alirken ack kapanir
				// bu sayede son byte geldiginde donanim otomatik nack vursun
				pI2CHandle->pI2Cx->CR1 &= ~(1 << 10);

				// ve stop condition olusur
				if(Sr == I2C_DISABLE_SR)
				{
					pI2CHandle->pI2Cx->CR1 |= (1 << 9);
				}


			}

			// veriyi dr registerinden oku
			*pRxBuffer = pI2CHandle->pI2Cx->DR;
			pRxBuffer++;

		}
	}

	// simdi ise islem bittikten sonra ack aciksa eski ayarina dondur

	if(pI2CHandle->I2C_Config.I2C_ACKControl == I2C_ACK_ENABLE)
	{
		pI2CHandle->pI2Cx->CR1 |= (1 << 10);
	}
}

void I2C_DeInit_Fonk(I2C_Handle_t *pI2CHandle)
{
	if(pI2CHandle->pI2Cx == I2C1)
	{
		RCC->APB1RSTR |= (1 << 21);
		RCC->APB1RSTR &= ~(1 << 22);
	}
	else if(pI2CHandle->pI2Cx == I2C2)
	{
		RCC->APB1RSTR |= (1 << 22);
		RCC->APB1RSTR &= ~(1 << 22);
	}
	else if(pI2CHandle->pI2Cx == I2C3)
	{
		RCC->APB1RSTR |= (1 << 23);
		RCC->APB1RSTR &= ~(1 << 23);
	}
}























