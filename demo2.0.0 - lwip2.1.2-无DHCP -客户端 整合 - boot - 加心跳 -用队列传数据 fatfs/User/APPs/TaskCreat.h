#ifndef _TASK_CREAT_H_
#define _TASK_CREAT_H_
#include <stdio.h>
#include <stdarg.h>

#include "stm32f4xx.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include <bsp_usart.h>

#include <ff.h>
#define Print_TASK_PRIO	8

// 定义消息队列长度和消息结构
#define PRINT_QUEUE_LENGTH 40
#define MAX_PRINT_LENGTH 128

typedef struct {
    char message[MAX_PRINT_LENGTH];
} PrintMessage_t;

void InitPrintSystem(void);
void SafePrint(const char *format, ...);
uint32_t swap_endian_32(uint32_t value);

#endif

