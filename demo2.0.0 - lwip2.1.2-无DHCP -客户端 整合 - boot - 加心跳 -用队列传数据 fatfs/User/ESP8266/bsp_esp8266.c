#include "bsp_esp8266.h"
unsigned char NTP_data[48] = {
		0x1B, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};
unsigned char rxNTP_Buffer[48] ={0};
ESP8266_ResPonse_t esp8266_response; 
static void NVIC_Configuration(void)
{
  NVIC_InitTypeDef NVIC_InitStructure;
  /* 配置中断源：按键1 */
  NVIC_InitStructure.NVIC_IRQChannel = USART3_IRQn;
  /* 配置抢占优先级：1 */
  NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 8;
  /* 配置子优先级：1 */
  NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
  /* 使能中断通道 */
  NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
  NVIC_Init(&NVIC_InitStructure);
  
  /* 配置中断源：按键2，其他使用上面相关配置 */ 
}

/**
  * @brief  初始化ESP8266用到的GPIO引脚
  * @param  无
  * @retval 无
  */
static void ESP8266_GPIO_Config ( void )
{
	/*定义一个GPIO_InitTypeDef类型的结构体*/
	GPIO_InitTypeDef GPIO_InitStructure;


	/* 配置 CH_PD 引脚*/
	RCC_AHB1PeriphClockCmd ( RCC_AHB1Periph_GPIOE, ENABLE ); 
											   
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2;	

	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;  
   
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz; 

	GPIO_Init (GPIOE, &GPIO_InitStructure);	 

	
	/* 配置 RST 引脚*/
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOG, ENABLE ); 
											   
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_15;	

	GPIO_Init (GPIOG, &GPIO_InitStructure);	 
}

void esp8266_enable(void)
{
	GPIO_ResetBits(GPIOE,GPIO_Pin_2);
	GPIO_ResetBits(GPIOG,GPIO_Pin_15);
}

void bsp_esp8266_init()
{
	//PB11:RX  PB10:TX
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB,ENABLE);
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART3, ENABLE);
	//配置TX
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_10;
	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF;
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
	GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_UP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOB, &GPIO_InitStructure);
	//配置RX
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_11; 
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;
	GPIO_Init(GPIOB, &GPIO_InitStructure);
	
	GPIO_PinAFConfig(GPIOB, GPIO_PinSource10, GPIO_AF_USART3);
	GPIO_PinAFConfig(GPIOB, GPIO_PinSource11, GPIO_AF_USART3);
	
		//配置串口
	USART_InitTypeDef USART_InitStructure;

	USART_InitStructure.USART_BaudRate = 115200;
  USART_InitStructure.USART_WordLength = USART_WordLength_8b;
  USART_InitStructure.USART_StopBits = USART_StopBits_1;
  USART_InitStructure.USART_Parity = USART_Parity_No;
  USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
  USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
  USART_Init(USART3, &USART_InitStructure); 
	
	NVIC_Configuration();
	
	USART_ITConfig(USART3,USART_IT_RXNE, ENABLE);
	USART_ITConfig(USART3,USART_IT_IDLE, ENABLE);  //使能空闲中断
	
		//使能串口
	USART_Cmd(USART3, ENABLE);
}

void ESP8266_Init(void)
{
	ESP8266_GPIO_Config();
	bsp_esp8266_init();
	esp8266_enable();
}

void Esp8266_RxCallBack(uint8_t ch)
{
	static uint16_t index = 0;
	if(ch == '\n')
	{
		if(index>0  && esp8266_response.rx_buf[index-1] == '\r')
		{
			esp8266_response.status=1;
			esp8266_response.lenth=index;
			esp8266_response.rx_buf[index]='\0';
			index = 0;
		}
	}
	else if(index<WIFI_Rx_BUFF_SIZE-1 ){
		esp8266_response.rx_buf[index++]=ch;
	}
	else{
		index = 0;
	}
}

//void USART3_IRQHandler(void)
//{
//	uint16_t clear;
//	uint8_t tmp_rcv;
//	if(USART_GetITStatus(USART3, USART_IT_RXNE)!= RESET)
//	{
//		tmp_rcv = USART_ReceiveData(USART3);  //缓冲区接收数据
//		Esp8266_RxCallBack(tmp_rcv);
//		UsartX_send_byte(USART1,tmp_rcv);		
//		USART_ClearITPendingBit(USART3,USART_IT_RXNE);
//	}
////		//待改进，未使用环形缓冲区
////		Command_Write(&usart_ringbuffer,&tmp_rcv, 1);

////		rx_buf_3[rxd_index++] = tmp_rcv;  //缓冲区接收数据
////	//待改进，未使用环形缓冲区
////	if(rxd_index>=RECV_MAX_NUM)
////	rxd_index =0;
//	else if(USART_GetITStatus(USART3, USART_IT_IDLE)!= RESET)
//	{
//		//空闲中断释放信号量
////		xSemaphoreGiveFromISR(g_xSemFwUsartData,&HigherPriorityTaskWoken);
////		rxd_flag_uart3 = 1;
//		//数据包传输完成，复位IDLE标志位
//		clear = USART3->SR;
//		clear = USART3->DR;
//	}
//}

uint8_t rx_buf_3[RECV_MAX_NUM];    // 接收缓冲区
uint8_t rxd_flag_uart3 = 0;		//单个数据包接收完成标志位
uint16_t rx3d_index = 0;	//接收索引

void USART3_IRQHandler(void)
{
	uint16_t clear;
	uint8_t tmp_rcv;
	TaskHandle_t MQTT_handle;
	if(USART_GetITStatus(USART3, USART_IT_RXNE)!= RESET)
	{
		tmp_rcv = USART_ReceiveData(USART3);  //缓冲区接收数据
//		//待改进，未使用环形缓冲区
//		Command_Write(&usart_ringbuffer,&tmp_rcv, 1);
//		UsartX_send_byte(USART1,tmp_rcv);
		rx_buf_3[rx3d_index++] = tmp_rcv;  //缓冲区接收数据
		//待改进，未使用环形缓冲区
		if(rx3d_index>=RECV_MAX_NUM)
		rx3d_index =0;
		USART_ClearITPendingBit(USART3,USART_IT_RXNE);
	}
	else if(USART_GetITStatus(USART3, USART_IT_IDLE)!= RESET)
	{
		//空闲中断释放信号量
//		xSemaphoreGiveFromISR(g_xSemFwUsartData,&HigherPriorityTaskWoken);
		rxd_flag_uart3 = 1;

		//数据包传输完成，复位IDLE标志位
		clear = USART3->SR;
		clear = USART3->DR;
		MQTT_handle =  MQTT_uart_handle_Init();
		BaseType_t xHigherPriorityTaskWoken = pdFALSE;
		if(MQTT_handle!=NULL)
		{
			xTaskNotifyFromISR( MQTT_handle,0x01,eSetBits,&xHigherPriorityTaskWoken );
			portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
		}		
	}
}

//等待响应
//ESP8266_Status_t Esp8266_waitforResponse(uint32_t outtime)
//{
//	TickType_t current_time = xTaskGetTickCount();
//	while((xTaskGetTickCount() - current_time) < outtime)
//	{
//		if(esp8266_response.status)//是否有\r\n结尾的响应
//		{
//			printf("[recv]%s\r\n",esp8266_response.rx_buf);
//			esp8266_response.lenth=0;
//			esp8266_response.status=0;
//			return ESP8266_OK;
//		}
//		vTaskDelay(10);
//	}
//	return ESp8266_NO_RESPONSE;
//}

ESP8266_Status_t Esp8266_waitforResponse(const char* expect,uint32_t outtime)
{
	ESP8266_Status_t cmd_status = ESP8266_ERROR;
	TickType_t current_time = xTaskGetTickCount();
	while((xTaskGetTickCount() - current_time) < outtime)
	{
		if(rxd_flag_uart3 ==1)//一段字符串接收完成->判断是否有正确回应
		{
			rxd_flag_uart3 = 0;
			if(strstr((const char*)rx_buf_3,expect))
			{
				rx_buf_3[rx3d_index]='\0';
				printf("[ESP8266 RECV]%s\r\n",rx_buf_3);
				memset(rx_buf_3,0,rx3d_index);
				rx3d_index = 0;
				cmd_status = ESP8266_OK;  //识别到正确指令才返回OK
				break;
			}
			//接收到字符串未识别到正确指令
			rxd_flag_uart3 = 0;
			rx_buf_3[rx3d_index]='\0';
			printf("[NOT FOUND RECV]%s\r\n",rx_buf_3);
			memset(rx_buf_3,0,rx3d_index);
			rx3d_index = 0;
		}
	}
	vTaskDelay(1000);
	return cmd_status;
}

//检查是否有期待响应
uint8_t Esp8266_CheckCmd(const char*expect)
{
	if(strstr(esp8266_response.rx_buf,expect)!=NULL)
	{
		return 1;
	}
	return 0;
}

//void clear_idle(void)
//{
//	if(rxd_flag_uart3 ==1)//一段字符串接收完成->判断是否有正确回应
//	{
//		rxd_flag_uart3 = 0;
//		rx_buf_3[rx3d_index]='\0';
//		printf("[MQTT RECV]%s\r\n",rx_buf_3);
//		memset(rx_buf_3,0,rx3d_index);
//		rx3d_index = 0;
//	}
//}

char* clear_idle(void)
{
    if(rxd_flag_uart3 == 1)
    {
        rxd_flag_uart3 = 0;
        rx_buf_3[rx3d_index] = '\0';
        printf("[DRIVER] Received: %s\r\n", rx_buf_3);
        
        char* result = NULL;
        
        if(strstr((const char*)rx_buf_3, "+MQTTSUBRECV:") != NULL) {
            // 使用FreeRTOS的内存分配函数
            result = (char*)pvPortMalloc(strlen((const char*)rx_buf_3) + 1);
            if(result != NULL) {
                strcpy(result,(const char*)rx_buf_3);
            }
        }
        
        memset(rx_buf_3, 0, rx3d_index);
        rx3d_index = 0;
        
        return result;  // 调用者需要用vPortFree释放
    }
    return NULL;
}

/**
* @brief 计算两个数的和
* @param a 第一个整数
* @param b 第二个整数
* @param outtime 超时时间ms
* @return 两数之和
*/
ESP8266_Status_t ESP8266_SendCommand(const char* cmd ,const char* expect,uint32_t outtime)
{
	UsartX_send_String(USART3,(unsigned char*)cmd);
	
	ESP8266_Status_t status = Esp8266_waitforResponse(expect,outtime);
	if(status!= ESP8266_OK)
	{
		printf("Timeouf waiting for response");
		return status;
	}
	if(Esp8266_CheckCmd(cmd))
	{
		printf("Unexpect Response");
		return ESP8266_ERROR;
	}
	return ESP8266_OK;
}

void esp8266_restart(void)
{
	GPIO_ResetBits(GPIOG,GPIO_Pin_15);
	vTaskDelay(1000);
	GPIO_SetBits(GPIOG,GPIO_Pin_15);
}

void extract_ntp_data(char* ipd_data)
{
    char* colon_ptr = strchr(ipd_data, ':');
    if (colon_ptr == NULL) return;
    
    colon_ptr++; // 跳过冒号
    
    // 将ASCII字符转换为字节数据
    for (int i = 0; i < 48; i++) {
        rxNTP_Buffer[i] = (uint8_t)colon_ptr[i];
    }
    
//    // 解析NTP时间
//    parse_ntp_time(ntp_buffer);
}

unsigned int GetNTPtime(uint32_t outtime)
{
	UsartX_send_buffer(USART3,NTP_data,48);
	TickType_t current_time = xTaskGetTickCount();
	unsigned int unix_time = 0;
	while((xTaskGetTickCount() - current_time) < outtime)
	{
		if(rxd_flag_uart3 ==1)//是否有\r\n结尾的响应
		{
			rxd_flag_uart3 = 0;
			extract_ntp_data((char*)rx_buf_3);
			rxNTP_Buffer[rx3d_index]='\0';
			printf("NTP_data%s",rxNTP_Buffer);
			unix_time = (rxNTP_Buffer[40] << 24) | (rxNTP_Buffer[41] << 16) | (rxNTP_Buffer[42] << 8) | rxNTP_Buffer[43];
			memset(rx_buf_3,0,rx3d_index);
			rx3d_index = 0;	
			return unix_time;
		}
		vTaskDelay(20);
	}
	return unix_time;
}
/**
* @brief 发送AT指令
*/
void ESP8266_AT_AT(void)
{
	if(ESP8266_SendCommand("AT\r\n","OK",2000) == ESP8266_OK)
	{
		DBGESP8266_PRINT("AT OK\r\n");
	}
}
/**
* @brief 发送AT指令 关闭回显
*/
void ESP8266_AT_RST(void)
{
	if(ESP8266_SendCommand("AT+RST\r\n","OK",2000) == ESP8266_OK)
	{
		DBGESP8266_PRINT("AT RST\r\n");
	}
}
/**
* @brief 发送AT指令 关闭回显
*/
void ESP8266_AT_ATE0(void)
{
	if(ESP8266_SendCommand("ATE0\r\n","OK",2000) == ESP8266_OK)
	{
		DBGESP8266_PRINT("AT ATE0\r\n");
	}
}

/**
* @brief 设置ESP8266工作模式
* @param mod STA、AP、STA+xAP三个模式
* @return 设置成功返回ESP8266_OK 无响应或超时返回ESP8266_ERROR
*/
ESP8266_Status_t ESP8266_NET_MODE_CHOOSE(ENUM_NET_ModeTypede_enummode mod)
{
	switch(mod)
	{
		case STA:
		return ESP8266_SendCommand("AT+CWMODE=1\r\n","OK",2000);
		case AP:
			return ESP8266_SendCommand("AT+CWMODE=2\r\n","OK",2000);
		case STA_AP:
			return ESP8266_SendCommand("AT+CWMODE=3\r\n","OK",2000);
		default:
			return ESP8266_ERROR;
	}
}

/**
* @brief 	ESP8266模块连接WIFI
* @param 	SSID WIFI的SSID
* @param	PASSWORD WIFI密码
* @return  成功返回ESP8266_OK 失败返回ESP8266_ERROR
*/
ESP8266_Status_t ESP8266_WIFI_STATUS(void)
{
	char cCmd[120];
	sprintf(cCmd,"AT+CWJAP?\r\n");
	vTaskDelay(1000);
	return ESP8266_SendCommand(cCmd,"E",2000);
}

/**
* @brief 	ESP8266模块连接WIFI
* @param 	SSID WIFI的SSID
* @param	PASSWORD WIFI密码
* @return  成功返回ESP8266_OK 失败返回ESP8266_ERROR
*/
ESP8266_Status_t ESP8266_JOIN_AP(char* pSSID,char* pPASSWORD)
{
	char cCmd[120];
	sprintf(cCmd,"AT+CWJAP=\"%s\",\"%s\"\r\n",pSSID,pPASSWORD);
	vTaskDelay(1000);
	return ESP8266_SendCommand(cCmd,"OK",5000);
}
/**
* @brief 设置MQTT客户端参数
* @param <LinkID>：当前仅支持 link ID 0。
* @param <scheme>：选择MQTT over TCP
* @param <"client_id">：MQTT 客户端 ID，最大长度：256 字节
* @param <”username”>：用户名，用于登陆 MQTT broker，最大长度：64 字节。
* @param <”password”>：密码，用于登陆 MQTT broker，最大长度：64 字节。
* @param <cert_key_ID>：证书 ID，目前 ESP-AT 仅支持一套 cert 证书，参数为 0。
* @param <CA_ID>：CA ID，目前 ESP-AT 仅支持一套 CA 证书，参数为 0
* @param <"path">：资源路径，最大长度：32 字节。
* @return 成功返回ESP8266_OK 失败返回ESP8266_ERROR
*/
ESP8266_Status_t ESP8266_MQTTUSERCFG(char* pclient_id,char* pusername,char* ppassword)
{
	char cCmd[256];
	sprintf(cCmd,"AT+MQTTUSERCFG=0,1,\"%s\",\"%s\",\"%s\",0,0,\"\"\r\n",pclient_id,pusername,ppassword);
	printf("%s\n",cCmd);									 //通过串口打印json出来
	printf("%d\n",strlen(cCmd));
	return ESP8266_SendCommand(cCmd,"OK",5000);
}
/**
* @brief MQTT连接
* @param <LinkID>：当前仅支持 link ID 0。
* @param <"host">：MQTT broker 域名，最大长度：128 字节。
* @param <port>：MQTT broker 端口，最大端口：65535
* @param <"path">：资源路径，最大长度：32 字节。
* @return 成功返回ESP8266_OK 失败返回ESP8266_ERROR
*/
ESP8266_Status_t ESP8266_MQTTCONN(char* phost)
{
	char cCmd[120];
	sprintf(cCmd,"AT+MQTTCONN=0,\"%s\",1883,1\r\n",phost);
	return ESP8266_SendCommand(cCmd,"OK",2000);
}

ESP8266_Status_t ESP8266_MQTTSTAUS(void)
{
	char cCmd[120];
	sprintf(cCmd,"AT+MQTTCONN?\r\n");
	return ESP8266_SendCommand(cCmd,"MQTTCONN:0",2000);
}

/**
* @brief MQTT订阅主题并发布消息
* @param a <LinkID>：当前仅支持 link ID 0。
* @param <"topic">：MQTT topic，最大长度：128 字节。
* @param <data>：MQTT 字符串消息。
* @param <qos>：发布消息的 QoS，参数可选 0、1、或 2，默认值：0。
* @param <retain>：发布 retain。
* @return 成功返回ESP8266_OK 失败返回ESP8266_ERROR
*/
ESP8266_Status_t ESP8266_MQTTPUB(char* ptopic,char* str)
{
	char cCmd[256];
	sprintf(cCmd,"AT+MQTTPUB=0,\"%s\",\"%s\",1,0\r\n",ptopic,str);
	return ESP8266_SendCommand(cCmd,"OK",2000);
}

/**
* @brief 订阅指定 MQTT topic 的指定 QoS，支持订阅多个 topic（最多支持订阅 10 个 topic）。
* @param <"topic">：MQTT topic，最大长度：128 字节。
* @return 成功返回ESP8266_OK 失败返回ESP8266_ERROR
*/
ESP8266_Status_t ESP8266_MQTTSUB(char* ptopic)
{
	char cCmd[256];
	sprintf(cCmd,"AT+MQTTSUB=0,\"%s\",1\r\n",ptopic);
	return ESP8266_SendCommand(cCmd,"OK",2000);
}
