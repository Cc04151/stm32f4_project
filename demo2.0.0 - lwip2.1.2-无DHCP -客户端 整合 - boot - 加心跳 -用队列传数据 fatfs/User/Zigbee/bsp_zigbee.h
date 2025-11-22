#ifndef BSP_ZIGBEE_H
#define BSP_ZIGBEE_H

#include "stm32f4xx.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "bsp_crc.h"
#include <bsp_usart.h>
#include "Command.h"

/*GPIO定义 USART6	PC6 TX  (MIC\摄像头)
									PG9 RX  (FSMC)
*/
#define ZIGBEE_USART_GPIOTX_CLK 		RCC_AHB1Periph_GPIOC
#define ZIGBEE_USART_GPIORX_CLK 		RCC_AHB1Periph_GPIOG
#define ZIGBEE_TX_Port 						GPIOC
#define ZIGBEE_TX_Pin 						GPIO_Pin_6
#define ZIGBEE_RX_Port 						GPIOG
#define ZIGBEE_RX_Pin 						GPIO_Pin_9

/* USART6 时钟定义 */
#define ZIGBEE_CLK              RCC_APB2Periph_USART6
#define ZIGBEE_IRQn             USART6_IRQn
#define ZIGBEE_IRQHandler       USART6_IRQHandler

#define ZIGBEE_USART USART6

#define ZIGBEE_SEND_ENABLE  1  // 1开启调试，0关闭调试
#if ZIGBEE_SEND_ENABLE
    #define ZIGBEE_SEND(buf, len)  UsartX_send_buffer(USART6, buf, len)
#else
    #define ZIGBEE_SEND(buf, len)  // 空宏，不执行任何操作
#endif

#define DEBUG_ZIGBEE
#ifdef DEBUG_ZIGBEE
    #define ZIGBEE_PRINT(fmt, args...) printf("[ZIGBEEDEBUG] " fmt, ##args)
#else
    #define DBG_PRINT(fmt, args...) 
#endif

void Zigbee_Init(void);
void Zigee_USER_IDLE(void);
#define ZIGBEE_RECV_MAX_NUM 256

uint8_t zigbee_PANID_Write(uint16_t panid) ;
uint16_t zigbee_PANID_Read(void);
uint8_t  zigbee_ShortAddr_Write(uint16_t shortAddr) ;
uint16_t zigbee_ShortAddr_Read(void) ;
uint8_t  zigbee_TAshortAddr_write(uint16_t TAshortAddr) ;
uint16_t zigbee_TAshortAddr_read(void) ;
uint8_t  zigbee_TAport_write(uint8_t TAport) ;
uint8_t  zigbee_TAport_read(void) ;
uint8_t zigbee_Channel_write(uint8_t Channel) ;
uint8_t zigbee_Channel_read(void) ;

void ZIGBEE_Send_Set_PANID(uint16_t panid);
void ZIGBEE_Send_Set_TAshortAddr(uint16_t TAshortAddr);
void ZIGBEE_Send_Set_TAport(uint8_t TAport);
void ZIGBEE_Send_Set_Channel(uint8_t* channel_list,uint8_t channel_num);
void ZIGBEE_Send_Set_NodeType(uint8_t node_type);

void ZIGBEE_Send_Query_Status(void);
void ZIGBEE_Send_Start_Join(void);
void ZIGBEE_Send_Reset_Module(void);
void ZIGBEE_Send_Enter_Passthrough(void);
#endif
