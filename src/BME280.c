/*
 * BME280.c
 *
 *  Created on: Feb 20, 2026
 *      Author: CANAVAR
 */

#include "BME280.h"


uint8_t BME280_Read8(I2C_Handle_t *pI2CHandle, uint8_t RegAddr)
{
    uint8_t rx_data = 0;


    I2C_MasterSendData(pI2CHandle, &RegAddr, 1, BME280_I2C_ADDR, I2C_ENABLE_SR);

    I2C_MasterReceiveData(pI2CHandle, &rx_data, 1, BME280_I2C_ADDR, I2C_DISABLE_SR);

    return rx_data;
}

void BME280_ReadBuffer(I2C_Handle_t *pI2CHandle, uint8_t RegAddr, uint8_t *pBuffer, uint32_t Len)
{
    I2C_MasterSendData(pI2CHandle, &RegAddr, 1, BME280_I2C_ADDR, I2C_ENABLE_SR);

    I2C_MasterReceiveData(pI2CHandle, pBuffer, Len, BME280_I2C_ADDR, I2C_DISABLE_SR);

}

void BME280_ReadCoefficients(I2C_Handle_t *pI2CHandle, BME280_CalibData_t *pCalib)
{
    uint8_t calib_data[24]; // 0x88 ile 0x9F arasi toplam 24byte  sicallik basinc

    BME280_ReadBuffer(pI2CHandle, 0x88, calib_data, 24);

    // bme280 litte-endian calisir.

    // sicaklik parametreleri
    pCalib->dig_T1 = (calib_data[1] << 8) | calib_data[0];
    pCalib->dig_T2 = (calib_data[3] << 8) | calib_data[2];
    pCalib->dig_T3 = (calib_data[5] << 8) | calib_data[4];

    // basinc parametreleri
    pCalib->dig_P1 = (calib_data[7] << 8) | calib_data[6];
    pCalib->dig_P2 = (calib_data[9] << 8) | calib_data[8];
    pCalib->dig_P3 = (calib_data[11] << 8) | calib_data[10];
    pCalib->dig_P4 = (calib_data[13] << 8) | calib_data[12];
    pCalib->dig_P5 = (calib_data[15] << 8) | calib_data[14];
    pCalib->dig_P6 = (calib_data[17] << 8) | calib_data[16];
    pCalib->dig_P7 = (calib_data[19] << 8) | calib_data[18];
    pCalib->dig_P8 = (calib_data[21] << 8) | calib_data[20];
    pCalib->dig_P9 = (calib_data[23] << 8) | calib_data[22];

}

void BME280_Write8(I2C_Handle_t *pI2CHandle, uint8_t RegAddr, uint8_t Value)
{
    uint8_t tx_data[2];
    tx_data[0] = RegAddr;
    tx_data[1] = Value;

    // 2 byte pes pese gonder islem bitince stop uret
    I2C_MasterSendData(pI2CHandle, tx_data, 2, BME280_I2C_ADDR, I2C_DISABLE_SR);

}
// iki formulu birbirine baglayan global sicaklik degiskeni
int64_t t_fine;

// sicaklik hesaplama
int32_t BME280_compensate_T_int32(int32_t adc_T, BME280_CalibData_t *calib)
{
    int64_t var1, var2, T;
    var1 = ((((adc_T>>3) - ((int32_t)calib->dig_T1<<1))) * ((int32_t)calib->dig_T2)) >> 11;
    var2 = (((((adc_T>>4) - ((int32_t)calib->dig_T1)) * ((adc_T>>4) - ((int32_t)calib->dig_T1))) >> 12) * ((int32_t)calib->dig_T3)) >> 14;
    t_fine = var1 + var2;
    T = (t_fine * 5 + 128) >> 8;
    return T;
}

// basinc hesaplama

uint32_t BME280_compensate_P_int64(int32_t adc_P, BME280_CalibData_t *calib)
{
    int64_t var1, var2, p;

    var1 = ((int64_t)t_fine) - 128000;
    var2 = var1 * var1 * (int64_t)calib->dig_P6;
    var2 = var2 + ((var1 * (int64_t)calib->dig_P5) << 17);
    var2 = var2 + (((int64_t)calib->dig_P4) << 35);
    var1 = (((var1 * var1 * (int64_t)calib->dig_P3) >> 8) + ((var1 * (int64_t)calib->dig_P2) << 12));
    var1 = (((((int64_t)1) << 47) + var1) * (int64_t)calib->dig_P1) >> 33;
    if (var1 == 0) { return 0; } // 0'a bölünmeyi engelle

    p = 1048576 - adc_P;
    p = (((p << 31) - var2) * 3125) / var1;
    var1 = (((int64_t)calib->dig_P9) * (p >> 13) * (p >> 13)) >> 25;
    var2 = (((int64_t)calib->dig_P8) * p) >> 19;
    p = ((p + var1 + var2) >> 8) + (((int64_t)calib->dig_P7) << 4);
    return (uint32_t)p; // Q24.8 (Pa * 256)
}


void BME280_Init(I2C_Handle_t *pI2CHandle)
{
    // ctrl_meas register 0xF4
    // 001 osrs_t | 001 osrs_p | 11 mode = 0x27

    // sensoru ayarlamadan once uyku moduna almaliyiz
    BME280_Write8(pI2CHandle, 0xF4, 0x00);
    for(uint32_t i = 0; i < 50000; i++);

    // config registeri 0xF5 - IIR filtresini acar
    // t_sb standby zamani 0.5ms (000)
    // filter IIR katsayi = 16 (100)
    // spi3w_en = 0
    // socununda 0x10 olur
    BME280_Write8(pI2CHandle, 0xF5, 0x10);

    // 3. adim ctrl_meas register 0xF4 oversampling ve calisma modu
    /*
     * osrs_t = 2x (010)
     * osrs_p = x16 (101)
     * mode = normal mode (11)
     * sonuc = 010 101 11 = 0x57
     */

    BME280_Write8(pI2CHandle, 0xF4, 0x57);

    //hassas olcum icin bekle
    for(uint32_t i = 0; i<150000; i++);

}


void BME280_Read_Temp_Press(I2C_Handle_t *pI2CHandle, BME280_CalibData_t *calib, float *temp_out, float *press_out)
{
    uint8_t raw_data[6];
    int32_t adc_P, adc_T;
    int32_t temp_gercek;
    uint32_t press_q24_8;

    // 0xF7'den 6 byte oku (P[19:0], T[19:0])
    BME280_ReadBuffer(pI2CHandle, 0xF7, raw_data, 6);

    adc_P = (((uint32_t)raw_data[0]) << 12) | (((uint32_t)raw_data[1]) << 4) | (((uint32_t)raw_data[2]) >> 4);
    adc_T = (((uint32_t)raw_data[3]) << 12) | (((uint32_t)raw_data[4]) << 4) | (((uint32_t)raw_data[5]) >> 4);

    // Önce sıcaklık (t_fine güncellenir)
    temp_gercek = BME280_compensate_T_int32(adc_T, calib);
    *temp_out   = (float)temp_gercek / 100.0f;

    // Sonra basınç: int64 kompanzasyonu + Q24.8 -> Pa
    press_q24_8 = BME280_compensate_P_int64(adc_P, calib);
    *press_out  = ((float)press_q24_8) / 256.0f;  // Pa
}

