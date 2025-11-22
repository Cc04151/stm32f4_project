#ifndef RS485_MANAGER_H
#define RS485_MANAGER_H

#include <stm32f4xx.h>
#include "bsp_rs485.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "bsp_crc.h"

typedef struct
{
	int	temp;		// 当前接受到数据帧的帧长
	int	humidity;		// 当前接受到的数据
}environmental_data;

typedef struct
{
	double temp;					//存储的整数值
	double humidity; //小数位数
}Environmental_data_DOUBLE;

#define QueueEnvdate_LEN 10
#define MQTT_TASK_LEN 10
void RS485_MANAGER(void);
BaseType_t MessageBus_QueueInig(void);
BaseType_t MessageBus_ReceiveSensorData(Environmental_data_DOUBLE* env,TickType_t timeout);
BaseType_t MQTT_ReceiveSensorData(Environmental_data_DOUBLE* env,TickType_t timeout);
#endif

