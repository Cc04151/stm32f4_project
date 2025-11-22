#ifndef _BSP_SPI_H_
#define _BSP_SPI_H_

#include <stm32f4xx.h>
#define START_FlASH_SPI   GPIO_ResetBits(GPIOG, GPIO_Pin_6)
#define FINISH_FlASH_SPI  GPIO_SetBits(GPIOG, GPIO_Pin_6)
#define SPI_TIME_OUT 0x00001000
#define DUMMy 0xFF
void spi_Init(void);
uint8_t SPI_Read_ID(void);
void SPI_Write_Enable(void);
void SPI_Wait_Write_Enable(void);
void SPI_ERASE_SECTOR(uint32_t addr);
void SPI_Read_BUFFER(uint32_t addr,uint8_t *rec_data,uint32_t data_SIZE);
void SPI_PAGE_PROGRAM(uint32_t addr,uint8_t *byte,uint16_t data_SIZE);
void SPI_ANYWRITE_PAGES(uint32_t addr,uint8_t *byte,uint32_t data_SIZE);
#endif
