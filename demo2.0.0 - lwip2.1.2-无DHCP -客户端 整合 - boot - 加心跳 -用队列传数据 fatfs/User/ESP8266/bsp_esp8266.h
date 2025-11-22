#ifndef ESP_8266_H
#define ESP_8266_H

#include <string.h>
#include "stm32f4xx.h"
#include "FreeRTOS.h"
#include "task.h"
#include <bsp_usart.h>


#define ESP8266_USARTx GPIOB
#define ESP8266_USARTx_Pin GPIOB

void ESP8266_Init(void);

#define WIFI_Rx_BUFF_SIZE 512

typedef enum 
{
	ESP8266_OK = 0,
	ESP8266_ERROR,
	ESP8266_ITMEOUT_ERROR,
	ESp8266_NO_RESPONSE,
}ESP8266_Status_t;

typedef enum 
{
	STA = 0,
	AP,
	STA_AP,
}ENUM_NET_ModeTypede_enummode;

typedef struct 
{
	char rx_buf[WIFI_Rx_BUFF_SIZE];
	uint16_t lenth;
	uint8_t status;
}ESP8266_ResPonse_t;

void esp8266_restart(void);
ESP8266_Status_t ESP8266_SendCommand(const char* cmd ,const char* expect,uint32_t outtime);
unsigned int GetNTPtime(uint32_t outtime);
char* clear_idle(void);
void ESP8266_AT_AT(void);
void ESP8266_AT_RST(void);
void ESP8266_AT_ATE0(void);
ESP8266_Status_t ESP8266_NET_MODE_CHOOSE(ENUM_NET_ModeTypede_enummode mod);
ESP8266_Status_t ESP8266_JOIN_AP(char* pSSID,char* pPASSWORD);
ESP8266_Status_t ESP8266_MQTTUSERCFG(char* pclient_id,char* pusername,char* ppassword);
ESP8266_Status_t ESP8266_MQTTCONN(char* phost);
ESP8266_Status_t ESP8266_MQTTPUB(char* ptopic,char* str);
ESP8266_Status_t ESP8266_MQTTSUB(char* ptopic);

ESP8266_Status_t ESP8266_MQTTSTAUS(void);
ESP8266_Status_t ESP8266_WIFI_STATUS(void);
#endif

