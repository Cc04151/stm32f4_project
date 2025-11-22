#include <Taskcreat.h>

static StackType_t g_pucStackofPrintTask[512];// 静态分配的栈，就是一个buffer
static StaticTask_t g_TCBofPrintTask;// 静态分配的任务结构体的指针，用它来操作这个任务
static TaskHandle_t xPrintTaskHandle;// 静态分配的句柄

// 创建消息队列句柄
QueueHandle_t xPrintQueue;
void print_task(void *pvParameters);

void InitPrintSystem(void)
{
	xPrintQueue = xQueueCreate(PRINT_QUEUE_LENGTH, sizeof(PrintMessage_t));
	xPrintTaskHandle = xTaskCreateStatic((TaskFunction_t)print_task,
																			(const char*)  "print_task",
																			512,
																			NULL,
																			Print_TASK_PRIO,
																			g_pucStackofPrintTask,
																			&g_TCBofPrintTask);
	if(NULL != xPrintTaskHandle)/* 创建成功 */
		printf("print thread creat success\n");
	else
		printf("print thread creat fail\n");
}

void print_task(void *pvParameters)
{
    PrintMessage_t rxMessage;
    
    for(;;)
    {
        // 从队列中获取消息
        if(xQueueReceive(xPrintQueue, &rxMessage, portMAX_DELAY) == pdPASS)
        {
            // 实际串口输出函数（根据你的硬件平台实现）
            send_String(rxMessage.message);
        }
    }
}

void SafePrint(const char *format, ...)
{
    PrintMessage_t txMessage;
    va_list args;
    
    va_start(args, format);
    vsnprintf(txMessage.message, MAX_PRINT_LENGTH, format, args);
    va_end(args);
    
    // 发送到打印队列，如果队列满则等待最多100ms
    xQueueSend(xPrintQueue, &txMessage, pdMS_TO_TICKS(100));
}

//小端转大端
uint32_t swap_endian_32(uint32_t value) {
    return ((value >> 24) & 0x000000FF) |  // 移动最高字节到最低位
           ((value >> 8)  & 0x0000FF00) |  // 移动次高字节到次低位
           ((value << 8)  & 0x00FF0000) |  // 移动次低字节到次高位
           ((value << 24) & 0xFF000000);   // 移动最低字节到最高位
}

