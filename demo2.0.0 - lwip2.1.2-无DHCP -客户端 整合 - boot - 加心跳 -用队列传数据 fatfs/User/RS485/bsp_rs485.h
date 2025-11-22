#ifndef BSP_RS485_H
#define BSP_RS485_H

#include "stm32f4xx.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "bsp_crc.h"
#include <bsp_usart.h>

//GPIO定义· 使用Usart2 PA2和PA3
#define RS485_USART_GPIO_CLK 		RCC_AHB1Periph_GPIOA
#define RS485_TX_Port 					GPIOA
#define RS485_TX_Pin 						GPIO_Pin_2
#define RS485_RX_Port 					GPIOA
#define RS485_RX_Pin 						GPIO_Pin_3
//通讯方向选择引脚PC0
#define RS485_DIR_GPIO_CLK			
#define RS485_DIR_GPIO_Prot			GPIOC
#define RS485_DIR_GPIO_Pin			GPIO_Pin_0
/* USART2 时钟定义 */
#define USART2_CLK              RCC_APB1Periph_USART2
#define USART2_IRQn             USART2_IRQn
#define USART2_IRQHandler       USART2_IRQHandler

typedef struct
{
	uint16_t	temp;		// 当前接受到数据帧的帧长
	uint16_t	humidity;		// 当前接受到的数据
}RS485_environmental_data;
void RS485_Init(void);
uint16_t hal_get_RS485_Hum(void);
uint16_t hal_get_RS485_Temp(void);
void RS485_Process(void);
void RS485_Process(void);
BaseType_t MessageBus_SensorData_handle(void);
void RS485_TEMP_HUM_GET(void);
#define RS485_RECV_MAX_NUM 128
#endif
