#include "AppTask.h"

//TCP解包任务
static StackType_t g_pucStackofProcessFirmwareDataTask[APP_CFG_TASK_TCP_ProcessFirmwareData_STK_SIZE];// 静态分配的栈，就是一个buffer
static StaticTask_t g_TCBofProcessFirmwareDataTask;// 静态分配的任务结构体的指针，用它来操作这个任务
static TaskHandle_t xProcessFirmwareDataTaskHandle;// 静态分配的句柄
//串口解包任务
static StackType_t g_pucStackofProcessUsartDataTask[APP_CFG_TASK_USART_ProcessFirmwareData_STK_SIZE];// 静态分配的栈，就是一个buffer
static StaticTask_t g_TCBofProcessUsartDataTask;// 静态分配的任务结构体的指针，用它来操作这个任务
static TaskHandle_t xProcessUsartDataTaskHandle;// 静态分配的句柄
//RS485解包任务
static StackType_t g_pucStackofRS485DataTask[APP_CFG_TASK_RS485_STK_SIZE];// 静态分配的栈，就是一个buffer
static StaticTask_t g_TCBofRS485DataTask;// 静态分配的任务结构体的指针，用它来操作这个任务
static TaskHandle_t xRS485DataTaskHandle;// 静态分配的句柄
//ZIGBEE解包任务
static StackType_t g_pucStackofZIGBEETask[APP_CFG_TASK_ZIGBEE_STK_SIZE];// 静态分配的栈，就是一个buffer
static StaticTask_t g_TCBofZIGBEETask;// 静态分配的任务结构体的指针，用它来操作这个任务
static TaskHandle_t xZIGBEETaskHandle;// 静态分配的句柄
//通讯队列集
static TaskHandle_t xMsgProcessTaskHandle;// 静态分配的句柄
//static StackType_t g_pucStackofvJumpTask[JUMP_STACK_SIZE];// 静态分配的栈，就是一个buffer
//static StaticTask_t g_TCBofvJumpTask;// 静态分配的任务结构体的指针，用它来操作这个任务
static TaskHandle_t xProcessvJumpTaskHandle;// 静态分配的句柄
//网络线缆拔出检测
static TaskHandle_t xLWIP_Link_PollTaskHandle;// 静态分配的句柄

//ESP8266任务
static StackType_t g_pucStackofESP8266Task[APP_CFG_TASK_ESP8266_STK_SIZE];// 静态分配的栈，就是一个buffer
static StaticTask_t g_TCBofESP8266Task;// 静态分配的任务结构体的指针，用它来操作这个任务
static TaskHandle_t xESP8266TaskHandle;// 静态分配的句柄
//环境消息处理函数任务
static StackType_t g_pucStackofENV_MESSAGETask[APP_CFG_TASK_ENV_MESSAGE_STK_SIZE];// 静态分配的栈，就是一个buffer
static StaticTask_t g_TCBofENV_MESSAGETask;// 静态分配的任务结构体的指针，用它来操作这个任务
static TaskHandle_t xENV_MESSAGETaskHandle;// 静态分配的句柄

//SD存储任务
static StackType_t g_pucStackofSD_datasaveTask[APP_CFG_TASK_SD_datasave_STK_SIZE];// 静态分配的栈，就是一个buffer
static StaticTask_t g_TCBofSD_datasaveTask;// 静态分配的任务结构体的指针，用它来操作这个任务
static TaskHandle_t xSD_datasaveTaskHandle;// 静态分配的句柄

//MQTT任务
static StackType_t g_pucStackofMQTTTask[APP_CFG_TASK_MQTT_STK_SIZE];// 静态分配的栈，就是一个buffer
static StaticTask_t g_TCBofMQTTTask;// 静态分配的任务结构体的指针，用它来操作这个任务
static TaskHandle_t xMQTTTaskHandle;// 静态分配的句柄

//LVGL任务
static StackType_t g_pucStackofLVGLTask[APP_CFG_TASK_LVGL_STK_SIZE];// 静态分配的栈，就是一个buffer
static StaticTask_t g_TCBofLVGLTask;// 静态分配的任务结构体的指针，用它来操作这个任务
static TaskHandle_t xLVGLTaskHandle;// 静态分配的句柄
void UsartProcess(void);

void InitAppTaskStart(void)
{
	xProcessFirmwareDataTaskHandle = 	xTaskCreateStatic((TaskFunction_t)ProcessCommand,
																		(const char*)  "ProcessFirmwareData",
																		APP_CFG_TASK_TCP_ProcessFirmwareData_STK_SIZE,
																		NULL,
																		LWIP_ProcessFirmwareData_TASK_PRIO,
																		g_pucStackofProcessFirmwareDataTask,
																		&g_TCBofProcessFirmwareDataTask);	
	if(NULL != xProcessFirmwareDataTaskHandle)/* 创建成功 */
		printf("thread ProcessFirmwareData creat success!\n");
	else
		printf("thread ProcessFirmwareData creat fail\n");
	
	xProcessUsartDataTaskHandle = 	xTaskCreateStatic((TaskFunction_t)UsartProcess,
																	(const char*)  "UsartProcessData",
																	APP_CFG_TASK_USART_ProcessFirmwareData_STK_SIZE,
																	NULL,
																	USART_ProcessFirmwareData_TASK_PRIO,
																	g_pucStackofProcessUsartDataTask,
																	&g_TCBofProcessUsartDataTask);	
	if(NULL != xProcessUsartDataTaskHandle)/* 创建成功 */
		printf("thread ProcessFirmwareData creat success!\n");
	else
		printf("thread ProcessFirmwareData creat fail\n");
	
	xRS485DataTaskHandle = 	xTaskCreateStatic((TaskFunction_t)RS485_Process,
																	(const char*)  "RS485Data",
																	APP_CFG_TASK_RS485_STK_SIZE,
																	NULL,
																	RS485_Data_TASK_PRIO,
																	g_pucStackofRS485DataTask,
																	&g_TCBofRS485DataTask);	
	if(NULL != xRS485DataTaskHandle)/* 创建成功 */
		printf("thread RS485 creat success!\n");
	else
		printf("thread RS485 fail\n");
	
	xZIGBEETaskHandle = 	xTaskCreateStatic((TaskFunction_t)Zigee_USER_IDLE,
																	(const char*)  "ZIGBEE",
																	APP_CFG_TASK_RS485_STK_SIZE,
																	NULL,
																	ZIGBEE_TASK_PRIO,
																	g_pucStackofZIGBEETask,
																	&g_TCBofZIGBEETask);	
	if(NULL != xZIGBEETaskHandle)/* 创建成功 */
		printf("thread ZIGBEE creat success!\n");
	else
		printf("thread ZIGBEE fail\n");
	
	xESP8266TaskHandle = 	xTaskCreateStatic((TaskFunction_t)ESP8266_App,
																	(const char*)  "ESP8266_show",
																	APP_CFG_TASK_ESP8266_STK_SIZE,
																	NULL,
																	ESP8266_TASK_PRIO,
																	g_pucStackofESP8266Task,
																	&g_TCBofESP8266Task);	
	if(NULL != xESP8266TaskHandle)/* 创建成功 */
		printf("thread Wifi creat success!\n");
	else
		printf("thread Wifi creat fail\n");
	
	BaseType_t Msg_Input = xTaskCreate((TaskFunction_t)Set_Msg_Input,
																			(const char*)  "Msg_Input",
																			MsgInput_STACK_SIZE,
																			NULL,
																			MsgInputTASK_PRIO,
																			xMsgProcessTaskHandle
																		);	
	if(pdPASS != Msg_Input)/* 创建成功 */
		printf("Msg_Input creat fail!\n");
	else
		printf("Msg_Input creat success\n");
	
	BaseType_t Link_Poll = xTaskCreate((TaskFunction_t)LAN8720_Link_Poll_Task,
																			(const char*)  "Link_Poll",
																			MsgInput_STACK_SIZE,
																			NULL,
																			MsgInputTASK_PRIO,
																			&xLWIP_Link_PollTaskHandle
																		);	
	if(pdPASS != Link_Poll)/* 创建成功 */
		printf("Link_Poll_test creat fail!\n");
	else
		printf("Link_Poll_test creat success\n");
	
	BaseType_t Jumpres = xTaskCreate((TaskFunction_t)vJumpTask,
																		(const char*)  "vJumpTask",
																		JUMP_STACK_SIZE,
																		NULL,
																		JUMP_TASK_PRIO,
																		&xProcessvJumpTaskHandle
																		);	
	if(pdPASS != Jumpres)/* 创建成功 */
		printf("vJumpTask creat fail!\n");
	else
		printf("vJumpTask creat success\n");
	
	xENV_MESSAGETaskHandle = 	xTaskCreateStatic((TaskFunction_t)RS485_MANAGER,
																	(const char*)  "RS485ProcessData",
																	APP_CFG_TASK_ENV_MESSAGE_STK_SIZE,
																	NULL,
																	ENV_MESSAGE_TASK_PRIO,
																	g_pucStackofENV_MESSAGETask,
																	&g_TCBofENV_MESSAGETask);	
	if(NULL != xENV_MESSAGETaskHandle)/* 创建成功 */
		printf("env_message creat success!\n");
	else
		printf("env_message creat fail\n");
	
	//环境消息处理函数任务

	xSD_datasaveTaskHandle = 	xTaskCreateStatic((TaskFunction_t)SD_history,
																							(const char*)  "SD",
																							APP_CFG_TASK_SD_datasave_STK_SIZE,
																							NULL,
																							SD_datasave_TASK_PRIO,
																							g_pucStackofSD_datasaveTask,
																							&g_TCBofSD_datasaveTask);	
	if(NULL != xSD_datasaveTaskHandle)/* 创建成功 */
		printf("SD creat success!\n");
	else
		printf("SD creat fail\n");
	
	xMQTTTaskHandle = 	xTaskCreateStatic((TaskFunction_t)MQTT,
																							(const char*)  "MQTT",
																							APP_CFG_TASK_MQTT_STK_SIZE,
																							NULL,
																							MQTT_TASK_PRIO,
																							g_pucStackofMQTTTask,
																							&g_TCBofMQTTTask);	
	if(NULL != xMQTTTaskHandle)/* 创建成功 */
		printf("MQTT creat success!\n");
	else
		printf("MQTT creat fail\n");
	
	xLVGLTaskHandle = 	xTaskCreateStatic((TaskFunction_t)lvgl_timer_task,
																							(const char*)  "LVGL",
																							APP_CFG_TASK_LVGL_STK_SIZE,
																							NULL,
																							LVGL_TASK_PRIO,
																							g_pucStackofLVGLTask,
																							&g_TCBofLVGLTask);	
	if(NULL != xLVGLTaskHandle)/* 创建成功 */
		printf("LVGL creat success!\n");
	else
		printf("LVGL creat fail\n");
}

// 远程控制处理函数
void vHandleRemoteControl(void)
{
    if(xProcessvJumpTaskHandle != NULL)
    {
        // 发送通知给跳转任务
			SafePrint("delete");
				xTaskNotifyGive( xProcessvJumpTaskHandle );
//        xProcessvJumpTaskHandle = NULL; // 清除句柄
    }
		else SafePrint("delete fail");
}

TaskHandle_t MQTT_uart_handle_Init(void)
{
	return xMQTTTaskHandle;
}

