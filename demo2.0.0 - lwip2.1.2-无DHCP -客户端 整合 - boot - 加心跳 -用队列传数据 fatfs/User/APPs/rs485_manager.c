#include "rs485_manager.h"

unsigned char code_read_temp_cmd[] = {0x01,0x03,0x00,0x00,0x00,0x02,0xC4,0x0B};
QueueHandle_t xQueue_RS485_envdate;
QueueHandle_t xQueue_MQTT_envdate;
Environmental_data_DOUBLE env_double;
void RS485_MANAGER(void)
{	
	environmental_data environmental;
	
	//发送读取命令
//	xQueue_RS485_envdate = xQueueCreate( QueueEnvdate_LEN, sizeof(env_double));
//	xQueueSendToBack(xQueue_RS485_envdate,&environmental,portMAX_DELAY);
//	RTC_TimeTypeDef RTC_TimeStruct; // 用于存储RTC的时间
//	RTC_DateTypeDef RTC_DateStruct; // 用于存储日期信息
	//SD卡消息队列创建
	xQueue_RS485_envdate = xQueueCreate( QueueEnvdate_LEN, sizeof(env_double));
	printf("485 queue creat\r\n");
	//MQTT任务队列创建
	xQueue_MQTT_envdate = xQueueCreate( MQTT_TASK_LEN, sizeof(env_double));
	//MQTT任务句柄获取
	TaskHandle_t xMQTTTaskHandle;
	xMQTTTaskHandle = MQTT_uart_handle_Init();
	while(1)
	{
		//RS485有数据上来
		MessageBus_SensorData_handle();
		environmental.temp= uint16ComplementToInt(hal_get_RS485_Temp());
		environmental.humidity = uint16ComplementToInt(hal_get_RS485_Hum());
		printf("[INT]:Temp: %d humidity :%d",environmental.temp,environmental.humidity);
		env_double.temp = toDouble(environmental.temp,1);
		env_double.humidity = toDouble(environmental.humidity,1);
		printf("[DOUBLE]:Temp: %.1f humidity :%.1f",env_double.temp,env_double.humidity);
		//环境数据写到SD卡任务队列
		xQueueSendToBack(xQueue_RS485_envdate,&env_double,portMAX_DELAY);
		//环境数据写到MQTT队列
		xQueueSendToBack(xQueue_MQTT_envdate,&env_double,portMAX_DELAY);		
		//任务通知 到 MQTT任务
		xTaskNotify( xMQTTTaskHandle, 0x02, eSetBits);
		printf("queue and group send ok \r\n");
//		RTC_GetTime(RTC_Format_BIN, &RTC_TimeStruct); // 获取当前的时间信息
//		RTC_GetDate(RTC_Format_BIN, &RTC_DateStruct); // 获取当前的日期信息
//		printf("Date:20%02d-%02d-%02d  Time:%02d:%02d:%02d\r\n",RTC_DateStruct.RTC_Year, RTC_DateStruct.RTC_Month, RTC_DateStruct.RTC_Date,RTC_TimeStruct.RTC_Hours, RTC_TimeStruct.RTC_Minutes, RTC_TimeStruct.RTC_Seconds);
//		vTaskDelay(2000);
		
	}
}

//BaseType_t MessageBus_QueueInig(void)
//{
//	xQueue_RS485_envdate = xQueueCreate( QueueEnvdate_LEN, sizeof(env_double));
//}

//RS485队列读取接口
BaseType_t MessageBus_ReceiveSensorData(Environmental_data_DOUBLE* env,TickType_t timeout)
{
	return xQueueReceive(xQueue_RS485_envdate,env,timeout);
}
//MQTT队列读取接口
BaseType_t MQTT_ReceiveSensorData(Environmental_data_DOUBLE* env,TickType_t timeout)
{
	return xQueueReceive(xQueue_MQTT_envdate,env,timeout);
}


/*



*/
