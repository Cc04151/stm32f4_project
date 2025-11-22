#ifndef _APP_TASK_H
#define _APP_TASK_H

#include "main.h"


#define LWIP_ProcessFirmwareData_TASK_PRIO	4
#define APP_CFG_TASK_TCP_ProcessFirmwareData_STK_SIZE 512

#define USART_ProcessFirmwareData_TASK_PRIO	5
#define APP_CFG_TASK_USART_ProcessFirmwareData_STK_SIZE 256

#define APP_CFG_TASK_ZIGBEE_STK_SIZE 256 
#define ZIGBEE_TASK_PRIO	5

#define RS485_Data_TASK_PRIO	5
#define APP_CFG_TASK_RS485_STK_SIZE 256

#define MsgInputTASK_PRIO	4
#define MsgInput_STACK_SIZE 256

#define Link_PollTASK_PRIO	7
#define Link_Poll_STACK_SIZE 128

#define JUMP_TASK_PRIO	4
#define JUMP_STACK_SIZE 256

#define ESP8266_TASK_PRIO 4
#define APP_CFG_TASK_ESP8266_STK_SIZE 768

#define ENV_MESSAGE_TASK_PRIO 4
#define APP_CFG_TASK_ENV_MESSAGE_STK_SIZE 512

#define SD_datasave_TASK_PRIO 5
#define APP_CFG_TASK_SD_datasave_STK_SIZE 512

#define MQTT_TASK_PRIO 5
#define APP_CFG_TASK_MQTT_STK_SIZE 256

#define LVGL_TASK_PRIO 5
#define APP_CFG_TASK_LVGL_STK_SIZE 1024

void InitAppTaskStart(void);
void vHandleRemoteControl(void);
TaskHandle_t MQTT_uart_handle_Init(void);
#endif
