#ifndef INC_COMMAND_H_
#define INC_COMMAND_H_

#include "stm32f4xx.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include <string.h>
#include <Taskcreat.h>

#include <bsp_iap.h>
#include <ff.h>

typedef struct {
	uint8_t* buffer;          // 缓冲区指针
	uint16_t size;            // 缓冲区总大小
	uint16_t writeIndex;      // 当前写入位置
	uint16_t readIndex;       // 当前读取位置
	QueueHandle_t xQueue; 		// 每个硬件自己的队列
	SemaphoreHandle_t sem;    // 关联的信号量
} CommandBuffer_t;


typedef struct
{
	uint8_t status;
	uint8_t	type;				// 当前接受到数据帧的帧长
	uint32_t	mac_h;		// 当前接受到的数据
	uint32_t	mac_l;		// 当前接受到的数据
	uint8_t Channel;		// 当前接受到的数据
	uint16_t PANID;			// 当前接受到的数据
	uint16_t s_ADDR;			// 当前接受到的数据
}ZigBee_Config;

// Zigbee调试宏定义
#define ZIGBEE_DEBUG_ENABLE  1  // 1开启调试，0关闭调试

#if ZIGBEE_DEBUG_ENABLE
    #define ZIGBEE_DEBUG(buf, len)  do { \
        printf("zigbee data: "); \
        for(int i = 0; i < (len); i++) { \
            printf("%02X ", ((unsigned char*)(buf))[i]); \
        } \
        printf("\n"); \
    } while(0)
#else
    #define ZIGBEE_SEND(buf, len)  // 空宏，不执行任何操作
#endif


typedef struct {
	uint8_t* data_addr;
	uint32_t data_len;
}TCP_Packet;

uint16_t Command_GetLength(CommandBuffer_t* cmdBuf);
void CommandBuffer_Init(CommandBuffer_t* cmdBuf, uint8_t* buf, uint16_t size,QueueHandle_t xQueue, SemaphoreHandle_t sem);
uint16_t Command_Write(CommandBuffer_t* cmdBuf,uint8_t *data, uint16_t length);
uint16_t Command_GetCommand(CommandBuffer_t* cmdBuf,uint8_t *command);

void ProcessData_SemaphoreTake(SemaphoreHandle_t sem);
void ProcessFirmwareData(CommandBuffer_t* TcbcmdBuf);
void Process_ZigbeeData(CommandBuffer_t* TcbcmdBuf,ZigBee_Config* zigbee_struct);
#endif /* INC_COMMAND_H_ */
