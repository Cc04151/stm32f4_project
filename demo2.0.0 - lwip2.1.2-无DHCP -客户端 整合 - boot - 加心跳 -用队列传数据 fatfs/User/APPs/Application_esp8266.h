#ifndef APP_ESP8266_H
#define APP_ESP8266_H

#include "bsp_esp8266.h"
#include <bsp_usart.h>

// »ù´¡µ÷ÊÔºê
#define DEBUG_ESP8266

#ifdef DEBUG_ESP8266
    #define DBGESP8266_PRINT(fmt, args...) printf("[8266DEBUG] " fmt, ##args)
#else
    #define DBG_PRINT(fmt, args...) 
#endif

#define User_ESP8266_SSID 				 "ChinaNet-x3RS"
#define User_ESP8266_POSSWORD 		 "f6725yu7"
#define User_ESP8266_client_id		 "68e89ceaef46cd424ce2a924_stm32f4_1_0_0_2025101005"

#define User_ESP8266_host_name		 "9c9b762fa0.st1.iotda-device.cn-north-4.myhuaweicloud.com"
#define User_ESP8266_user_name		 "68e89ceaef46cd424ce2a924_stm32f4_1"
#define User_ESP8266_password			 "1a9c557402ca0222d9a0afe4bdd345079737844a3eb9c77276db6a8ec03f7a36"
#define User_ESP8266_MQTT_PORT			1883
#define User_ESP8266_MQTT_PUBTOPIC "$oc/devices/68e89ceaef46cd424ce2a924_stm32f4_1/sys/properties/report"
#define User_ESP8266_MQTT_SUBTOPIC "$oc/devices/68e89ceaef46cd424ce2a924_stm32f4_1/sys/messages/down"
					
typedef enum 
{
	ESP8266_START = 0,
	WIFI_MODE,
	WIFI_CONNECT,
	WIFI_STATUS,
	MQTT_STATUS,
	MQTT_CLIENT,
	MQTT_CONN,
	MQTT_SUB,
	ESP8266_KEEPALIVE,
}ESP8266_WORK_Status_t;

void ESP8266_App(void);
void g_TakeSem_MQTThandle(void);
#endif
