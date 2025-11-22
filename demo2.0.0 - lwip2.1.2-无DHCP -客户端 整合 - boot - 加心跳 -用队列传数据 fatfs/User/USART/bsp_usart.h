#ifndef _BSP_USART_H
#define _BSP_USART_H

#include <stm32f4xx.h>
#include <stdio.h>
#include <bsp_led.h>

#include "Command.h"

#include <stdbool.h>

#define QueueUsartUpdatafile_LEN 10

#define RECV_USART_DEBUG 0

void Usart_Init(void);
QueueHandle_t GetxQueue_Usart_Updata(void);
void send_byte(uint8_t ch);
void send_String(uint8_t* sfr);
void send_buf(uint8_t *buf,uint16_t len);
void UsartX_send_byte(USART_TypeDef* USARTx,uint8_t ch);
void UsartX_send_String(USART_TypeDef* USARTx,unsigned char* sfr);
void UsartX_send_buffer(USART_TypeDef* USARTx,uint8_t *buf,uint16_t len);
void Usart1_showdata(void);
void Usart3_showdata(void);
static void NVIC_Configuration(void);
void UsartProcess(void);
void rcv_ascii(const uint8_t *data, size_t len);
void print_hex(const unsigned char *data, int length);
#define RECV_MAX_NUM 4096

#endif
