#ifndef MQTT_HUAWEI_H
#define MQTT_HUAWEI_H

#include <stm32f4xx.h>
#include "rs485_manager.h"
#include "FreeRTOS.h"
#include "task.h"
#include <Application_esp8266.h>
#include "cJSON.h"
#include <bsp_usart.h>
void MQTT(void);

// »ù´¡µ÷ÊÔºê
#define DEBUG_MQTT

#ifdef DEBUG_MQTT
    #define MQTT_PRINT(fmt, args...) printf("[MQTTDEBUG] " fmt, ##args)
#else
    #define DBG_PRINT(fmt, args...) 
#endif

#define SERVICE_ID "server"

int parse_mqtt_json(const char* mqtt_message);
#endif

