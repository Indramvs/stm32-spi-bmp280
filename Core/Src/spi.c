#include "stm32f4xx.h"
#include "spi.h"

void SPI_INIT(void){
    RCC->AHB1ENR |= (1 << 0);   // enable GPIOA clock
    RCC->APB2ENR |= (1 << 12);  // enable SPI1 clock

    // GPIO MODER - clear then set
    GPIOA->MODER &= ~(0x3 << (4*2));
    GPIOA->MODER &= ~(0x3 << (5*2));
    GPIOA->MODER &= ~(0x3 << (6*2));
    GPIOA->MODER &= ~(0x3 << (7*2));

    GPIOA->MODER |= (0x1 << (4*2));  // PA4 output (CS)
    GPIOA->MODER |= (0x2 << (5*2));  // PA5 AF (SCK)
    GPIOA->MODER |= (0x2 << (6*2));  // PA6 AF (MISO)
    GPIOA->MODER |= (0x2 << (7*2));  // PA7 AF (MOSI)

    // AFR - clear then set AF5
    GPIOA->AFR[0] &= ~(0xF << (5*4));
    GPIOA->AFR[0] &= ~(0xF << (6*4));
    GPIOA->AFR[0] &= ~(0xF << (7*4));

    GPIOA->AFR[0] |= (0x5 << (5*4));
    GPIOA->AFR[0] |= (0x5 << (6*4));
    GPIOA->AFR[0] |= (0x5 << (7*4));

    // CS HIGH by default
    GPIOA->ODR |= (1 << 4);

    // SPI1 CR1 config
    SPI1->CR1 = 0x00;  // clear first
    SPI1->CR1 |= (1 << 2)   // MSTR
              |  (3 << 3)   // BR = /16
              |  (1 << 8)   // SSI
              |  (1 << 9);  // SSM

    SPI1->CR1 |= (1 << 6);  // SPE - enable last
}

/* SPI is full duplex: every byte sent clocks one byte in.
 * Always read DR so RXNE is cleared and the next byte can't overrun. */
uint8_t SPI_Transfer(uint8_t data){
	while(!(SPI1->SR & (1 << 1)));  // wait until TXE = 1
	SPI1->DR = data;
	while(!(SPI1->SR & (1 << 0)));  // wait until RXNE = 1
	return (uint8_t)SPI1->DR;
}

void SPI_Transmit(uint8_t data){
	(void)SPI_Transfer(data);
}

void SPI_Receive(uint8_t *data){
	*data = SPI_Transfer(0xFF);     // dummy byte to clock the slave's data out
}
