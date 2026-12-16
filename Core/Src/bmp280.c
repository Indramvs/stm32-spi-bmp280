#include "stm32f4xx.h"
#include "spi.h"
#include "bmp280.h"

static uint16_t dig_T1;
static int16_t  dig_T2;
static int16_t  dig_T3;
static int32_t  t_fine;

static void BMP280_Write(uint8_t reg_addr, uint8_t data){
    CS_LOW;                        // select slave
    SPI_Transmit(reg_addr & 0x7F); // send address with write bit
    SPI_Transmit(data);            // send data byte
    CS_HIGH;                       // deselect slave
}

static void BMP280_Read(uint8_t reg_addr, uint8_t *data){
    CS_LOW;                        // select slave
    SPI_Transmit(reg_addr | 0x80); // send address with read bit
    SPI_Receive(data);             // read data byte
    CS_HIGH;                       // deselect slave
}

uint8_t BMP280_ReadID(void){
    uint8_t id;
    BMP280_Read(0xD0, &id);
    return id;
}

void BMP280_Init(void){
    if(BMP280_ReadID() == BMP280_CHIP_ID){
        BMP280_Write(0xF4, 0x27);  // ctrl_meas: temp x1, press x1, normal mode
    }
}

int32_t BMP280_ReadRawTemp(void){
    uint8_t msb, lsb, xlsb;
    // read 0xFA into msb
    BMP280_Read(0xFA, &msb);
    // read 0xFB into lsb
    BMP280_Read(0xFB, &lsb);
    // read 0xFC into xlsb
    BMP280_Read(0xFC, &xlsb);
    int32_t raw_temp = ((int32_t)msb << 12) | ((int32_t)lsb << 4) | (xlsb >> 4);
    return raw_temp;
}

void BMP280_ReadCalibration(void){
    uint8_t msb, lsb;

    // dig_T1
    BMP280_Read(0x88, &lsb);
    BMP280_Read(0x89, &msb);
    dig_T1 = ((uint16_t)msb << 8) | lsb;

    // dig_T2
    BMP280_Read(0x8A, &lsb);
    BMP280_Read(0x8B, &msb);
    dig_T2 = ((int16_t)msb << 8) | lsb;

    // dig_T3
    BMP280_Read(0x8C, &lsb);
    BMP280_Read(0x8D, &msb);
    dig_T3 = ((int16_t)msb << 8) | lsb;
}

int32_t BMP280_CompensateTemp(int32_t raw_temp){
    int32_t var1, var2, T;

    var1 = ((((raw_temp >> 3) - ((int32_t)dig_T1 << 1)))
            * ((int32_t)dig_T2)) >> 11;

    var2 = (((((raw_temp >> 4) - ((int32_t)dig_T1))
            * ((raw_temp >> 4) - ((int32_t)dig_T1))) >> 12)
            * ((int32_t)dig_T3)) >> 14;

    t_fine = var1 + var2;
    T = (t_fine * 5 + 128) >> 8;
    return T;  // temperature in °C * 100
}
