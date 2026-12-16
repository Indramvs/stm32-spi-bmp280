#ifndef BMP280_H
#define BMP280_H

#include <stdint.h>

#define BMP280_CHIP_ID  0x58

void    BMP280_Init(void);                  /* check chip ID, start normal mode */
uint8_t BMP280_ReadID(void);
void    BMP280_ReadCalibration(void);       /* read dig_T1..dig_T3 once after init */
int32_t BMP280_ReadRawTemp(void);           /* 20-bit raw temperature */
int32_t BMP280_CompensateTemp(int32_t raw_temp);   /* degC * 100, e.g. 2508 = 25.08 C */

#endif
