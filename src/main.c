#include "stm32f4xx.h"
#include "stm32f4_discovery.h"
#include "i2c_stm32f4.h"
#include "BME280.h"

void I2C1_GPIOInits(void);


BME280_CalibData_t BME280_Kalibrasyon;
uint32_t degerim;

float sicaklik = 0.0f;
float basinc = 0.0f;
float irtifa_metre = 0.0f;
float irtifa_cm = 0.0f;

int main(void)
{

	uint8_t bme280_id = 0;

	I2C1_GPIOInits();

	I2C_Handle_t I2C1Handle;
	I2C1Handle.pI2Cx = I2C1;
	I2C1Handle.I2C_Config.I2C_ACKControl = I2C_ACK_ENABLE;
	I2C1Handle.I2C_Config.I2C_DeviceAddress = 0x61;
	I2C1Handle.I2C_Config.I2C_SCLSpeed = I2C_SCL_SPEED_SM;

	I2C_Init_Fonk(&I2C1Handle);

	bme280_id = BME280_Read8(&I2C1Handle, 0xD0);

	if(bme280_id == 0x60)
	{
		BME280_ReadCoefficients(&I2C1Handle, &BME280_Kalibrasyon);
		BME280_Init(&I2C1Handle);

	}

	float P0 = 101325.0f;
	float irtifa0_cm;
	BME280_Read_Temp_Press(&I2C1Handle, &BME280_Kalibrasyon, &sicaklik, &basinc);
	irtifa_metre = 44330.0f * (1.0f - pow((basinc / P0), 0.1903f));
	irtifa0_cm = irtifa_metre * 100.0f; // Metreyi CM'ye çevir

  while (1)
  {
	  // 1. Sıcaklık ve Basıncı Oku
	  	BME280_Read_Temp_Press(&I2C1Handle, &BME280_Kalibrasyon, &sicaklik, &basinc);

	  	// 2. Eğer basınç saçma bir değer değilse İrtifa hesapla
	  	if(basinc > 10000.0f && basinc < 120000.0f) // Mantıklı basınç sınırları
	  	{
	  		// Formül: h = 44330 * (1 - (P / P0)^(1/5.255))
	  		irtifa_metre = 44330.0f * (1.0f - pow((basinc / P0), 0.1903f));
	  		irtifa_cm = (irtifa_metre * 100.0f)-irtifa0_cm; // Metreyi CM'ye çevir
	  	}

	  	// İsteğe bağlı bekleme
	  	for(uint32_t i=0; i<500000; i++);
  }
}










void I2C1_GPIOInits(void)
{
	/*
	 * PB6 : SCL
	 * PB7 : SDA
	 * */
	RCC->AHB1ENR |= (1 << 1);
	GPIOB->MODER |= (0xA << 12);
	GPIOB->OTYPER |= (1 << 6);
	GPIOB->OTYPER |= (1 << 7);
	GPIOB->OSPEEDR |= (0xF << 12);
	GPIOB->PUPDR &= ~(0xF << 12);
	GPIOB->PUPDR |= (0x5 << 12);
	GPIOB->AFR[0] &= ~(0xFF << 24);
	GPIOB->AFR[0] |= (0x44 << 24);
}


void EVAL_AUDIO_TransferComplete_CallBack(uint32_t pBuffer, uint32_t Size){
  /* TODO, implement your code here */
  return;
}

uint16_t EVAL_AUDIO_GetSampleCallBack(void){
  /* TODO, implement your code here */
  return -1;
}
