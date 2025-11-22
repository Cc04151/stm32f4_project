
/*
 * @Author: MC Wang @ GDUT
 * @Date: 2023-12-24 21:50:08
 * @LastEditTime: 2024-11-25 18:49:26
 * @Description:
 * @FilePath: \lwIP\User\Apps\AppTaskTcpServer.h
 *
 */
#ifndef __APP_TASK_TCP_CILENT_H__
#define __APP_TASK_TCP_CILENT_H__

#include "stm32f4xx.h"
#include "stm32f4xx_conf.h"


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
#include "lwip/sockets.h"
#include <stdarg.h>

#include "FreeRTOS.h"
#include "task.h"
#include "Command.h"


#define Server_PORT 8088
#define IP_ADDR        "192.168.1.10"

#define TCP_CLIENT_RX_BUFSIZE 1536

#define APP_CFG_TASK_TCP_CLIENT_PRIO 4u

#define APP_CFG_TASK_TCP_CLIENT_STK_SIZE 512u

#define Heartbeat_TASK_PRIO	5
#define Heartbeat_STACK_SIZE 256

// 启动任务控制块
extern StaticTask_t g_TCBofAppTaskTcpClientTCB;
// 启动任务堆栈
extern StackType_t g_pucStackofAppTaskTcpClientStk[APP_CFG_TASK_TCP_CLIENT_STK_SIZE];

void AppTaskTcpCilent(void *p_arg);


#define Get_Command_Size 1036
#define Rec_DATA_Size 4096

#define QueueTCPUpdatafile_LEN 10

// 心跳管理器结构
// 自定义心跳包帧结构示例
typedef struct {
    uint16_t frame_header;     // 帧头标识
    uint16_t message_type;     // 消息类型(如:0x01=心跳请求,0x02=心跳响应)
    uint16_t checksum;         // 校验和
} heartbeat_frame_t;

#define PROTOCOL_HEADER 0x5AA5
#define HEARTBEAT_REQUEST 0x0001

typedef struct {
    int sockfd;
		TickType_t last_send_time;     // 上次发送时间
    TickType_t last_active;
    TickType_t timeout_ticks;
    uint8_t retry_count;
    TaskHandle_t task_handle;
} lwip_conn_t;

#define HEARTBEAT_INTERVAL_MS 400000 // 4000秒
#define HEARTBEAT_TIMEOUT_MS  1200000    // 12000秒
#define MAX_RETRY 3

#define NONblocking 1

QueueHandle_t GetxQueue_Tcp_Updata(void);
void send_heart_beat(lwip_conn_t* conn);
void ProcessCommand(void);  
void update_activity(void);
void close_socket_test(void);
//void ProcessData_SemaphoreTake(void);
//extern SemaphoreHandle_t xPrintfMutex = NULL;  // 全局变量
#endif // !__APP_TASK_TCP_SERVER_RECV_H__
