
/*
 * @Author: MC Wang @ GDUT
 * @Date: 2023-12-24 21:49:56
 * @LastEditTime: 2024-11-25 18:49:08
 * @Description:
 * @FilePath: \lwIP\User\Apps\AppTaskTcpServer.c
 *
 */

#include "AppTaskTcpClient.h"


uint16_t calc_crc16(unsigned char *puchMsg, uint16_t usDataLen);
int parse_protocol_packet(uint8_t *buffer,uint16_t len);
// 启动任务控制块
StaticTask_t g_TCBofAppTaskTcpClientTCB;
// 启动任务堆栈
StackType_t g_pucStackofAppTaskTcpClientStk[APP_CFG_TASK_TCP_CLIENT_STK_SIZE];
//解包任务信号量
SemaphoreHandle_t g_xSemProcessFirmwareData;
//数据传输队列
static QueueHandle_t xQueue_TCP_Updatafile;

static TaskHandle_t xHeartbeatTaskHandle;// 静态分配的句柄
volatile BaseType_t xHeartbeatTaskExitFlag = pdFALSE; // 任务退出标志

#define TCPCLIENT_DEBUG(fmt, ...) printf(fmt, ##__VA_ARGS__)

void init_heartbeat(int sockfd);

uint8_t TcpClientBuffer[TCP_CLIENT_RX_BUFSIZE];
__attribute__((section(".ccmram"))) uint8_t ring_buffer[Rec_DATA_Size];
CommandBuffer_t TcbcmdBuf;
lwip_conn_t conn;
//uint8_t command[Get_Command_Size];
//int commandLength = 0;


void AppTaskTcpCilent(void *p_arg)
{

	int g_client_socket = -1;
	int read_len;                   // 读的数据长度
	struct sockaddr_in server_addr; // 服务器结构体
	int int_flag;
	int ret;                        // 连接状态
	//信号量初始化
	g_xSemProcessFirmwareData = xSemaphoreCreateCounting(1, 1);
	if (g_xSemProcessFirmwareData == NULL) {
			printf("Semaphore creation failed!\n");
	}
	//队列初始化
	xQueue_TCP_Updatafile = xQueueCreate(QueueTCPUpdatafile_LEN , sizeof(TCP_Packet));
	//缓冲区初始化
	CommandBuffer_Init(&TcbcmdBuf,ring_buffer, Rec_DATA_Size,xQueue_TCP_Updatafile, g_xSemProcessFirmwareData);
	while(1)
	{
		// 创建socket
		g_client_socket = socket(AF_INET, SOCK_STREAM, 0); // IPV4 socker连接 默认协议
		if(g_client_socket < 0)
		{
			TCPCLIENT_DEBUG("Failed to create socket\n");
			vTaskDelay(10);
			continue;
//		break;
		}    
		int opt = 1;
		setsockopt(g_client_socket,SOL_SOCKET, SO_KEEPALIVE, &opt, sizeof(int));
		struct linger ling;
		int flags = fcntl(g_client_socket, F_GETFL, 0);        //获取文件的flags值。
		if (flags != -1) { // 检查fcntl是否成功
		fcntl(g_client_socket, F_SETFL, flags | O_NONBLOCK);
		} else {
				TCPCLIENT_DEBUG("fcntl F_GETFL failed, errno=%d\n", errno);
				// 处理错误，可以选择关闭socket重试，或者继续尝试连接（后者更宽容）
				lwip_close(g_client_socket);
				vTaskDelay(1000);
				continue;
		}
//		// 3. 设置TCP_NODELAY (禁用Nagle算法)
//    int_flag = 1;
//    ret = lwip_setsockopt(g_client_socket, IPPROTO_TCP, TCP_NODELAY, &int_flag, sizeof(int_flag));
//		
//    // 1. 设置SO_LINGER (立即中止)
//    ling.l_onoff = 1;
//    ling.l_linger = 0;
//    ret = lwip_setsockopt(g_client_socket, SOL_SOCKET, SO_LINGER, &ling, sizeof(ling));
		
		server_addr.sin_family = AF_INET;
		server_addr.sin_port = htons(Server_PORT);
		server_addr.sin_addr.s_addr = inet_addr(IP_ADDR); // 服务端本机IPV4
		memset(&(server_addr.sin_zero), 0, sizeof(server_addr.sin_zero));
		// 连接到服务器
		ret = connect(g_client_socket, (struct sockaddr *)&server_addr, sizeof(server_addr)); // 文件描述符 ip地址和端口号 大小
#if !NONblocking
		if(ret == -1 )
		{
			TCPCLIENT_DEBUG("Failed to connect to server\n");
			closesocket(g_client_socket);
			g_client_socket=-1;
			vTaskDelay(1000);
			continue;
		}
#else
		fd_set writefds;
		struct timeval timeout;

		// 设置等待超时时间
		timeout.tv_sec = 5; // 例如5秒
		timeout.tv_usec = 0;

		FD_ZERO(&writefds);
		FD_SET(g_client_socket, &writefds); // 监视socket是否可写

		// 也可以监视异常集合，有些系统通过异常集合报告连接错误
		fd_set readfds, exceptfds;
		FD_ZERO(&exceptfds);
		FD_SET(g_client_socket, &exceptfds);

		// 等待连接完成
		ret = lwip_select(g_client_socket + 1, NULL, &writefds, &exceptfds, &timeout);
		if (ret < 0) {
				// select 自身出错
				perror("select");
				lwip_close(g_client_socket);
				TCPCLIENT_DEBUG("recv error: %d\n", errno);
				continue;
		} else if (ret == 0) {
				// 超时，连接未在指定时间内完成
				printf("Connection timeout\n");
				lwip_close(g_client_socket);
				g_client_socket = -1;
				TCPCLIENT_DEBUG("recv error: %d\n", errno);
				continue;
		} else {
				// select 返回 >0，表示有事件发生
				if (FD_ISSET(g_client_socket, &exceptfds)) {
						// 连接发生错误
						printf("Connection failed (exceptfds)\n");
						lwip_close(g_client_socket);
						vTaskDelay(5000);
						continue;
				}
				
				if (FD_ISSET(g_client_socket, &writefds)) {
						// Socket可写，连接可能已成功，需要进一步检查
						int error = 0;
						socklen_t len = sizeof(error);
						
						// 获取socket的错误状态
						if (lwip_getsockopt(g_client_socket, SOL_SOCKET, SO_ERROR, &error, &len) < 0) {
								perror("getsockopt");
								lwip_close(g_client_socket);
								continue;
						}
						
						if (error != 0) {
								// 连接失败
								printf("Connection failed: %s\n", strerror(error));
								lwip_close(g_client_socket);
								continue;
						} else {
								// 连接成功！
								printf("Connection established successfully!\n");
						}
				}
		}
#endif
//		else
//		{
		TCPCLIENT_DEBUG("TCP connect to server successful");
		//心跳包发送任务
		init_heartbeat(g_client_socket);
//		}		
		while (1)
		{
//				read_len = recv(g_client_socket, TcpClientBuffer, TCP_CLIENT_RX_BUFSIZE,0); // 等待服务器发送数据.每次接收1024kb
#if NONblocking
			      FD_ZERO(&readfds);
            FD_ZERO(&exceptfds);
            FD_SET(g_client_socket, &readfds);
            FD_SET(g_client_socket, &exceptfds);

            // 设置较短超时（如100ms），保证响应性
            timeout.tv_sec = 1;
            timeout.tv_usec = 0; // 100ms

            ret = select(g_client_socket + 1, &readfds, NULL, &exceptfds, &timeout);
            
            if (ret < 0) {
                TCPCLIENT_DEBUG("Select error: %d\n", errno);
                break; // 跳出内层循环，重新连接
            }
            // 检查连接异常
            if (FD_ISSET(g_client_socket, &exceptfds)) {
                TCPCLIENT_DEBUG("Connection exception detected\n");
                break;
            }
            // 检查是否有数据可读
            if (FD_ISSET(g_client_socket, &readfds)) {
                read_len = recv(g_client_socket, TcpClientBuffer, TCP_CLIENT_RX_BUFSIZE, 0);
                
                if (read_len > 0) {
                    // 成功收到数据
                    update_activity();
                    
                    // 将接收到的数据写入到缓冲区
                    Command_Write(&TcbcmdBuf, TcpClientBuffer, read_len);
                    #if DEBUG_USART
                     if (xSemaphoreGive(g_xSemProcessFirmwareData) == pdTRUE) {
                        SafePrint("[Write] Sem given. Count=%d\n", uxSemaphoreGetCount(g_xSemProcessFirmwareData));
                    } else {
                        SafePrint("[Write] Sem give failed!\n");
                    }		                   
										#else
										xSemaphoreGive(g_xSemProcessFirmwareData);
                    #endif
                    #if DEBUG_USART
										// 打印栈使用情况
                    UBaseType_t uxHighWaterMark = uxTaskGetStackHighWaterMark(NULL);
                    SafePrint("[TASK3] StackHighWaterMark: %u, used: %d%%", uxHighWaterMark, 100 - (uxHighWaterMark * 100 / APP_CFG_TASK_TCP_CLIENT_STK_SIZE));                    
                    #endif
                } else if (read_len == 0) {
                    // 对端优雅关闭连接
                    TCPCLIENT_DEBUG("Connection closed by peer\n");
                    break;
                } else {
                    // 处理recv错误
                    if (errno == EAGAIN || errno == EWOULDBLOCK) {
                        // 非阻塞返回，没有数据，不是错误，继续循环
//												if(Command_GetLength(&TcbcmdBuf)>=12)//有数据
//												{
//													if (xSemaphoreGive(g_xSemProcessFirmwareData) == pdTRUE) {
//													SafePrint("[Write] Sem given. Count=%d\n", uxSemaphoreGetCount(g_xSemProcessFirmwareData));
//													} else {
//															SafePrint("[Write] Sem give failed!\n");
//													}
//												}
                        continue;
                    } else {
                        // 其他真实错误
                        TCPCLIENT_DEBUG("recv error: %d\n", errno);
                        break;
                    }
                }
            }     
         // end while(1) 内层循环
#else
				if (read_len <= 0)
				{
//					if(Command_GetLength(&TcbcmdBuf)>=12)//有数据
//					{
//						if (xSemaphoreGive(g_xSemProcessFirmwareData) == pdTRUE) {
//						SafePrint("[Write] Sem given. Count=%d\n", uxSemaphoreGetCount(g_xSemProcessFirmwareData));
//						} else {
//								SafePrint("[Write] Sem give failed!\n");
//						}
//					}
					TCPCLIENT_DEBUG("Connection lost! recv() returned %d, errno=%d\n", read_len, errno);
					break;
				}
				update_activity();
				UBaseType_t uxHighWaterMark;
				uxHighWaterMark = uxTaskGetStackHighWaterMark( NULL );
				SafePrint("[TASK3] task name: %s \n StackHighWaterMark : %u  used : %d%%","AppTaskTcpCilent",uxHighWaterMark,100-(uxHighWaterMark *100 /APP_CFG_TASK_TCP_CLIENT_STK_SIZE));
				//将接收到的数据写入到缓冲区
				Command_Write(&TcbcmdBuf,TcpClientBuffer,read_len);
				if (xSemaphoreGive(g_xSemProcessFirmwareData) == pdTRUE) {
				SafePrint("[Write] Sem given. Count=%d\n", uxSemaphoreGetCount(g_xSemProcessFirmwareData));
				} else {
						SafePrint("[Write] Sem give failed!\n");
				}
				
//				parse_protocol_packet(TcpClientBuffer,read_len);
//				write(g_client_socket, TcpClientBuffer, read_len); // 再写回服务器
#endif //阻塞式socket
		}
		if(g_client_socket !=0){
			  TCPCLIENT_DEBUG("Closing socket and cleaning up\n");
        closesocket(g_client_socket);
        g_client_socket = -1;
				vTaskDelay(1000); // 等待一段时间后重连
		}
	}
}

QueueHandle_t GetxQueue_Tcp_Updata(void)
{
	return xQueue_TCP_Updatafile;
}

void ProcessCommand(void)
{
	while(1)
	{
		xSemaphoreTake(g_xSemProcessFirmwareData, portMAX_DELAY);
		ProcessFirmwareData(&TcbcmdBuf);
//		#if DEBUG_USART
		UBaseType_t uxHighWaterMark;
		uxHighWaterMark = uxTaskGetStackHighWaterMark( NULL );
		SafePrint("[TASK3] task name: %s \n StackHighWaterMark : %u  used : %d%%","ProcessFirmwareData",uxHighWaterMark,100-(uxHighWaterMark *100 /APP_CFG_TASK_TCP_ProcessFirmwareData_STK_SIZE));    
//    #endif
	}
}

void init_heartbeat(int sockfd)
{
	conn.sockfd = sockfd;
	conn.last_send_time = xTaskGetTickCount();
	conn.last_active =xTaskGetTickCount();
	conn.retry_count = 0;
	if(xHeartbeatTaskExitFlag == pdTRUE)
	{
		xHeartbeatTaskHandle = NULL;    // 清理句柄
    xHeartbeatTaskExitFlag = pdFALSE; // 重置标志
	}
	
	if(xHeartbeatTaskHandle == NULL)
	{
		BaseType_t Heartbeat = xTaskCreate((TaskFunction_t)send_heart_beat,
																			(const char*)  "send_heart_beat",
																			Heartbeat_STACK_SIZE,
																			(void*)&conn,
																			Heartbeat_TASK_PRIO,
																			&xHeartbeatTaskHandle
																			);	
		if(pdPASS != Heartbeat)/* 创建成功 */
			printf("Heartbeat creat fail!\n");
		else
			printf("Heartbeat creat success\n");
	}
}

// 发送心跳请求
void send_heartbeat_request(lwip_conn_t* manager) {
    heartbeat_frame_t frame;
    
    // 构造心跳帧
    frame.frame_header = PROTOCOL_HEADER;
    frame.message_type = HEARTBEAT_REQUEST;
    frame.checksum = calc_crc16((unsigned char*)&frame, sizeof(frame) - 2);
    
    // 发送数据
    if(send(conn.sockfd, &frame, sizeof(frame), TCP_WRITE_FLAG_COPY)>0){
//			SafePrint("free heart \r\n");
			// 打印结构体内容（十六进制格式）
			SafePrint("Sent frame data (hex):\r\n");
			for (size_t i = 0; i < sizeof(frame); i++) {
					SafePrint("%02X ", ((uint8_t*)&frame)[i]);
					if ((i + 1) % 16 == 0) SafePrint("\r\n");
			}
			SafePrint("\r\n");
				manager->last_send_time = sys_now();
        manager->retry_count = 0;
    }
		else{
			SafePrint("heart retry\r\n");
			manager->last_send_time = sys_now();
			manager->retry_count++;
		}
}
														
void send_heart_beat(lwip_conn_t* conn)
{
	while(1)
	{
		TickType_t now = xTaskGetTickCount();
		TickType_t elapsed_semd = now - conn->last_send_time;
		TickType_t elapsed_active = now - conn->last_active;
		//发送心跳包
		if(elapsed_semd>=HEARTBEAT_INTERVAL_MS)
		{
			//发送心跳包,重试判断 发送失败超过三次断开连接
			if(conn->retry_count<MAX_RETRY)
			{
				send_heartbeat_request(conn);
			}
			else{
				SafePrint("heart retry_count timeout");
				close(conn->sockfd);
				break;
			}
		}
		//检查是否接收超时
		if(elapsed_active>=HEARTBEAT_TIMEOUT_MS)
		{
			SafePrint("free heart timeout");
			shutdown(conn->sockfd, SHUT_RDWR);
			closesocket(conn->sockfd);
			xHeartbeatTaskExitFlag = pdTRUE;
			vTaskDelete(NULL);
		}
		vTaskDelay(5000);
	}
}

void update_activity(void) {
    conn.last_active = xTaskGetTickCount();
} 

void close_socket_test(void) {
  closesocket(conn.sockfd);
} 
//void ProcessData_SemaphoreTake(void)
//{
//	//解析命令完成、释放信号量去获取命令
//	if (xSemaphoreGive(g_xSemProcessFirmwareData) == pdTRUE) {
//	SafePrint("[Write] Sem given. Count=%d\n", uxSemaphoreGetCount(g_xSemProcessFirmwareData));
//	} else {
//			SafePrint("[Write] Sem give failed!\n");
//	}
//}
