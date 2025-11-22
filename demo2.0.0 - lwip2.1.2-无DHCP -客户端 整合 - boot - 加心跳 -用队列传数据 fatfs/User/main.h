
#ifndef __MAIN_H__
#define __MAIN_H__

#include <stdio.h>
#include <stdlib.h>
#include <string.h>


#include "stm32f4xx.h"
#include "stm32f4xx_conf.h"

#include "lvgl_ccram_mem.h"

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"

//#include "Command.h"

#include "bsp_usart.h"
#include <bsp_key.h>
#include "bsp_led.h"
#include "phy.h"
#include <Taskcreat.h>
#include <bsp_spi.h>
#include <bsp_fsmc.h>
#include "bsp_esp8266.h"
#include "bsp_rs485.h"
#include <bsp_rtc.h>
#include "bsp_zigbee.h"
#include "bsp_i2c_ee.h"

#include "netif/etharp.h"
#include "lwip/dhcp.h"
#include "lwip/mem.h"
#include "lwip/memp.h"
#include "lwip/init.h"
#include "netif/ethernetif.h"
#include "lwip/tcpip.h"
#include "lwip/pbuf.h"
#include "lwip/udp.h"
#include "lwip/tcp.h"

#include <ff.h>
#include "flash_port.h"


#include "AppTaskTcpServer.h"
#include "AppTaskTcpClient.h"

#include <bsp_iap.h>
#include <Application_esp8266.h>
#include "rs485_manager.h"
#include "AppTask.h"
#include "FatFs_manager.h"
#include <MQTT_huaweiyun.h>
#include <App_lvgl.h>
#include "lv_port_disp.h"
typedef struct{
#if defined(__LWIPOPTS_H__)
	struct netif netif;
	uint8_t dhcp_sta;
#endif
}device_t;

extern device_t dev;
#define DEBUG_USART 1
#define FW_VERSION   0x12000100ul
#define GET_BIT(data,n)  (uint32_t)(((data) >> n *4 ) & 0xF)

typedef struct{
	uint8_t major;
	uint8_t	minor; 
	uint8_t	patch;
}Version;

void LAN8720_Link_Poll_Task(void *pvParameters);
#endif

