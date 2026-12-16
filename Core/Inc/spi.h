#ifndef SPI_H
#define SPI_H

#include <stdint.h>

/* Register-level SPI1 master driver for STM32F401
 * PA4 = CS (GPIO output), PA5 = SCK, PA6 = MISO, PA7 = MOSI (AF5)
 * Mode 0 (CPOL=0, CPHA=0), 8-bit, MSB first, software NSS, fPCLK2/16 */

#define CS_LOW   (GPIOA->ODR &= ~(1 << 4))
#define CS_HIGH  (GPIOA->ODR |=  (1 << 4))

void    SPI_INIT(void);
uint8_t SPI_Transfer(uint8_t data);   /* send one byte, return the byte received */
void    SPI_Transmit(uint8_t data);
void    SPI_Receive(uint8_t *data);

#endif
