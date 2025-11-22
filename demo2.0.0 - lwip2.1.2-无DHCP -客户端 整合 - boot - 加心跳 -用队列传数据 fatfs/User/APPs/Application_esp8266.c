#include <Application_esp8266.h>
//static StaticSemaphore_t xESP8266SemBuffer;
SemaphoreHandle_t xSemMQTThandle =NULL;
void ESP8266_App(void)
{
	ESP8266_WORK_Status_t ESP_status =ESP8266_START;
	// 在任务开始时创建信号量
	xSemMQTThandle = xSemaphoreCreateCounting(1, 0);
	esp8266_restart();
	vTaskDelay(7000); //等待硬件初始化完成
	while(1)
	{ 
//		Usart1_showdata();
//		Usart3_showdata();
//		vTaskDelay(2000);
		switch(ESP_status)
		{
			case ESP8266_START:
				esp8266_restart();
				ESP8266_AT_AT();
				vTaskDelay(1000);
				ESP8266_AT_ATE0();
				ESP_status = WIFI_MODE;
				break;
			case WIFI_MODE:
				if(ESP8266_NET_MODE_CHOOSE(STA) == ESP8266_OK){
					DBGESP8266_PRINT("WIFI MODE SET OK\r\n");
					ESP_status = WIFI_CONNECT;
				}
				else
					ESP_status = ESP8266_START;
				break;
				//连接WIFI
			case WIFI_CONNECT:
					if(ESP8266_JOIN_AP(User_ESP8266_SSID,User_ESP8266_POSSWORD) == ESP8266_OK){
						DBGESP8266_PRINT("WIFI CONNNECT\r\n");
						ESP_status = MQTT_CLIENT;//成功跳转到MQTT客户端设置
						vTaskDelay(2000);
					}
					else
						ESP_status = WIFI_MODE;
						vTaskDelay(2000);
				break;
				//查看WIFI连接状态
			case WIFI_STATUS:
					if(ESP8266_WIFI_STATUS() == ESP8266_OK){
						DBGESP8266_PRINT("WIFI DISCONNNECT\r\n");
						ESP_status = MQTT_CLIENT;
					}
					else
						ESP_status = WIFI_CONNECT;
				break;
					//查看MQTT连接状态
			case MQTT_STATUS:
					if(ESP8266_MQTTSTAUS() == ESP8266_OK){
						DBGESP8266_PRINT("MQTT STATUS\r\n");
						ESP_status = MQTT_CLIENT;
					}
					else
						ESP_status = WIFI_CONNECT;
				break;
					//MQTT客户端设置
			case MQTT_CLIENT:
//					ESP8266_MQTTSTAUS();
//					vTaskDelay(1000);
					if(ESP8266_MQTTUSERCFG(User_ESP8266_client_id,User_ESP8266_user_name,User_ESP8266_password) == ESP8266_OK){
						DBGESP8266_PRINT("MQTT CLIENT SET\r\n");
						ESP_status = MQTT_CONN;
					}
					else
						ESP_status = MQTT_STATUS;
				break;
			//MQTT连接
			case MQTT_CONN:
					if(ESP8266_MQTTCONN(User_ESP8266_host_name) == ESP8266_OK){
						DBGESP8266_PRINT("MQTT CONNECT\r\n");
						ESP_status = MQTT_SUB;
					}
					else
						ESP_status = MQTT_CONN;
				break;
			case MQTT_SUB:
					if(ESP8266_MQTTSUB(User_ESP8266_MQTT_SUBTOPIC) == ESP8266_OK){
						DBGESP8266_PRINT("MQTT SUB SUCCESS\r\n");
						ESP_status = ESP8266_KEEPALIVE;
						xSemaphoreGive(xSemMQTThandle);
					}
						else
					ESP_status = ESP8266_START;
			default:
				
				break;
		}
		vTaskDelay(1000);
	}
}

void Get_ChinaTime(void)
{
	
}
//MQTT任务初始化成功信号量接口
void g_TakeSem_MQTThandle(void)
{
    if(xSemMQTThandle != NULL) {
        xSemaphoreTake(xSemMQTThandle, portMAX_DELAY);
    } else {
        DBGESP8266_PRINT("信号量未初始化!\r\n");
        // 等待信号量被创建
        while(xSemMQTThandle == NULL) {
            vTaskDelay(100);
        }
        xSemaphoreTake(xSemMQTThandle, portMAX_DELAY);
    }
}
