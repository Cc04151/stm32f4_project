#include "bsp_zigbee.h"
#include "bsp_i2c_ee.h"

CommandBuffer_t zigbee_ringbuffer;
uint8_t zigbee_rx_buf[ZIGBEE_RECV_MAX_NUM];    // 接收缓冲区
SemaphoreHandle_t g_xSemZIGBEE_Idle; 
ZigBee_Config zigbee_struct;

uint8_t zigbee_data_debug[128];
uint8_t ziebee_rxd_index=0;

static void NVIC_Configuration(void)
{
  NVIC_InitTypeDef NVIC_InitStructure;
  /* 配置中断源：按键1 */
  NVIC_InitStructure.NVIC_IRQChannel = ZIGBEE_IRQn;
  /* 配置抢占优先级：1 */
  NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 8;
  /* 配置子优先级：1 */
  NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
  /* 使能中断通道 */
  NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
  NVIC_Init(&NVIC_InitStructure);
  
  /* 配置中断源：按键2，其他使用上面相关配置 */ 
}

void Zigbee_Init(void)
{
	RCC_AHB1PeriphClockCmd(ZIGBEE_USART_GPIOTX_CLK|ZIGBEE_USART_GPIORX_CLK ,ENABLE);
	RCC_APB2PeriphClockCmd(ZIGBEE_CLK, ENABLE);
	GPIO_InitTypeDef GPIO_InitStructure;
	//配置TX口
	GPIO_InitStructure.GPIO_Pin = ZIGBEE_TX_Pin; 
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;
  GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
  GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;  
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
  GPIO_Init(ZIGBEE_TX_Port, &GPIO_InitStructure);
	//配置RX口
	GPIO_InitStructure.GPIO_Pin = ZIGBEE_RX_Pin; 
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;
	GPIO_Init(ZIGBEE_RX_Port, &GPIO_InitStructure);

	GPIO_PinAFConfig(ZIGBEE_TX_Port, GPIO_PinSource6, GPIO_AF_USART6);
	GPIO_PinAFConfig(ZIGBEE_RX_Port, GPIO_PinSource9, GPIO_AF_USART6);
	
		//配置串口
	USART_InitTypeDef USART_InitStructure;

	USART_InitStructure.USART_BaudRate = 115200;
  USART_InitStructure.USART_WordLength = USART_WordLength_8b;
  USART_InitStructure.USART_StopBits = USART_StopBits_1;
  USART_InitStructure.USART_Parity = USART_Parity_No;
  USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
  USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
  USART_Init(ZIGBEE_USART, &USART_InitStructure); 
	
	NVIC_Configuration();
	USART_ITConfig(ZIGBEE_USART,USART_IT_RXNE, ENABLE);
	USART_ITConfig(ZIGBEE_USART,USART_IT_IDLE, ENABLE);  //使能空闲中断
	//使能串口
	USART_Cmd(ZIGBEE_USART, ENABLE);
	//信号量初始化
	g_xSemZIGBEE_Idle = xSemaphoreCreateCounting(1, 1);
	//缓冲区初始化
	CommandBuffer_Init(&zigbee_ringbuffer, zigbee_rx_buf, ZIGBEE_RECV_MAX_NUM,NULL, g_xSemZIGBEE_Idle);
}

uint8_t ZIGBEE_rx_buf[RS485_RECV_MAX_NUM];    // 接收缓冲区
uint8_t rxd_flag_uart6 = 0;		//单个数据包接收完成标志位
uint16_t zigbee_rxd_index = 0;	//接收索引

//void ZIGBEE_IRQHandler(void)
//{
//	uint16_t clear;
//	uint8_t tmp_rcv;
//	BaseType_t HigherPriorityTaskWoken = pdFALSE;  // 必须初始化！
//	if(USART_GetITStatus(ZIGBEE_USART, USART_IT_RXNE)!= RESET)
//	{
//		tmp_rcv = USART_ReceiveData(ZIGBEE_USART);  //缓冲区接收数据
//		/*待改进，未使用环形缓冲区*/
//		/*DEBUG BEGIN*/
//		ZIGBEE_rx_buf[zigbee_rxd_index++] = tmp_rcv;  //缓冲区接收数据		
//		if(zigbee_rxd_index>=RS485_RECV_MAX_NUM)
//		zigbee_rxd_index =0;
//		/*DEBUG END*/
//		USART_ClearITPendingBit(ZIGBEE_USART,USART_IT_RXNE);
//	}
//	else if(USART_GetITStatus(ZIGBEE_USART, USART_IT_IDLE)!= RESET)
//	{
//		//数据包传输完成，复位IDLE标志位
////		xSemaphoreGiveFromISR(g_xSemZIGBEE_Idle,&HigherPriorityTaskWoken);
//		/*DEBUG BEGIN*/
////		rxd_flag_uart6 = 1;		
//		UsartX_send_buffer(USART6,ZIGBEE_rx_buf,zigbee_rxd_index);
//		Command_Write(&zigbee_ringbuffer,ZIGBEE_rx_buf, zigbee_rxd_index);
//		memset(ZIGBEE_rx_buf, 0, zigbee_rxd_index);
//    zigbee_rxd_index = 0;
//		/*DEBUG END*/
//		clear = ZIGBEE_USART->SR;
//		clear = ZIGBEE_USART->DR;
//	}
//}


void ZIGBEE_IRQHandler(void)
{
	uint16_t clear;
	uint8_t tmp_rcv;
	BaseType_t HigherPriorityTaskWoken = pdFALSE;  // 必须初始化！
	if(USART_GetITStatus(ZIGBEE_USART, USART_IT_RXNE)!= RESET)
	{
		tmp_rcv = USART_ReceiveData(ZIGBEE_USART);  //缓冲区接收数据
		//待改进，未使用环形缓冲区
		Command_Write(&zigbee_ringbuffer,&tmp_rcv, 1);
//		UsartX_send_byte(USART3,tmp_rcv);
		zigbee_data_debug[ziebee_rxd_index++] = tmp_rcv;  //缓冲区接收数据
//		//待改进，未使用环形缓冲区
		if(ziebee_rxd_index>=128)
		ziebee_rxd_index =0;
		USART_ClearITPendingBit(ZIGBEE_USART,USART_IT_RXNE);
	}
	else if(USART_GetITStatus(ZIGBEE_USART, USART_IT_IDLE)!= RESET)
	{
		//空闲中断释放信号量
		xSemaphoreGiveFromISR(g_xSemZIGBEE_Idle,&HigherPriorityTaskWoken);
		//数据包传输完成，复位IDLE标志位
		clear = ZIGBEE_USART->SR;
		clear = ZIGBEE_USART->DR;
	}
}

void Zigee_USER_IDLE(void)
{
	while(1)
	{
		xSemaphoreTake(g_xSemZIGBEE_Idle, portMAX_DELAY);
		printf("ZIGBEE SEM GET\r\n");
		SafePrint("Zigbee recv = ");
		print_hex(zigbee_data_debug,ziebee_rxd_index);
		printf("\r\n");
		memset(zigbee_data_debug,0,ziebee_rxd_index);
		ziebee_rxd_index = 0;	
		Process_ZigbeeData(&zigbee_ringbuffer,&zigbee_struct);
	}
}
void send_debug(uint8_t *data, int length)
{
	SafePrint("Zigbee send = ");
	print_hex(data,length);
	printf("\r\n");
}

// 依赖于EEPROM读写函数
//zigbee通讯协议 55（包头） 长度（1字节，不含包头的其他所有字段） 命令码（根据命令不同）数据 校验和（checksum）
//发送命令 查询模组状态
//发送命令 设置PANID 命令码 0x0008 数据2字节
void ZIGBEE_Send_Set_PANID(uint16_t panid)
{
	uint8_t send_buf[10];
	send_buf[0] = 0x55; //包头
	send_buf[1] = 0x05; //长度
	send_buf[2] = 0x00; //命令码高字节
	send_buf[3] = 0x08; //命令码低字节
	send_buf[4] = (uint8_t)(panid >> 8);   //数据高字节
	send_buf[5] = (uint8_t)(panid & 0xFF); //数据低字节
	//计算校验和
	uint8_t checksum = 0;
	for(int i=1;i<6;i++)
	{
		checksum += send_buf[i];
	}
	send_buf[6] = checksum;
	ZIGBEE_SEND(send_buf,7);
}

//发送命令 设置信道 命令码 0x0006 信道操作（02使能信道）信道列表变长n 数据1字节
void ZIGBEE_Send_Set_Channel(uint8_t* channel_list,uint8_t channel_num)
{
	uint8_t send_buf[64];
	send_buf[0] = 0x55; //包头
	send_buf[1] = 0x04 + channel_num; //长度
	send_buf[2] = 0x00; //命令码高字节
	send_buf[3] = 0x06; //命令码低字节
	send_buf[4] = 0x02; //信道操作 02使能信道
	for(int i=0;i<channel_num;i++)
	{
		send_buf[5+i] = channel_list[i]; //信道列表
	}
	//计算校验和
	uint8_t checksum = 0;
	for(int i=2;i<5+channel_num;i++)
	{
		checksum += send_buf[i];
	}
	send_buf[5+channel_num] = checksum;
	ZIGBEE_SEND(send_buf,6+channel_num);
}

//发送命令 设置目标端口 命令码 0x0011 00端口索引 02 00AttrID 目标端口 （1字节）
void ZIGBEE_Send_Set_TAport(uint8_t TAport)
{
	uint8_t send_buf[10];
	send_buf[0] = 0x55; //包头
	send_buf[1] = 0x06; //长度
	send_buf[2] = 0x00; //命令码高字节
	send_buf[3] = 0x11; //命令码低字节
	send_buf[4] = 0x00; //端口索引高字节
	send_buf[5] = 0x02; //端口索引低字节
	send_buf[6] = 0x00; //AttrID高字节
	send_buf[7] = 0x01; //AttrID低字节
	send_buf[8] = TAport; //数据 目标端口
	//计算校验和
	uint8_t checksum = 0;
	for(int i=2;i<9;i++)
	{
		checksum += send_buf[i];
	}
	send_buf[9] = checksum;
	ZIGBEE_SEND(send_buf,10);
}

//发送命令 设置目标短地址 命令码 0x0011 00端口索引 01 00AttrID 目标短地址（2字节）
void ZIGBEE_Send_Set_TAshortAddr(uint16_t TAshortAddr)
{
	uint8_t send_buf[11];
	send_buf[0] = 0x55; //包头
	send_buf[1] = 0x07; //长度
	send_buf[2] = 0x00; //命令码高字节
	send_buf[3] = 0x11; //命令码低字节
	send_buf[4] = 0x00; //端口索引高字节
	send_buf[5] = 0x01; //端口索引低字节
	send_buf[6] = 0x00; //AttrID高字节
	send_buf[7] = 0x01; //AttrID低字节
	send_buf[8] = (uint8_t)(TAshortAddr >> 8);   //数据高字节
	send_buf[9] = (uint8_t)(TAshortAddr & 0xFF); //数据低字节
	//计算校验和
	uint8_t checksum = 0;
	for(int i=2;i<10;i++)
	{
		checksum += send_buf[i];
	}
	send_buf[10] = checksum;
	ZIGBEE_SEND(send_buf,11);
}

//发送模组状态查询指令
void ZIGBEE_Send_Query_Status(void)
{
	uint8_t send_buf[5];
	send_buf[0] = 0x55; //包头
	send_buf[1] = 0x03; //长度，除了包头的所有字段
	send_buf[2] = 0x00; //命令码高字节
	send_buf[3] = 0x01; //命令码低字节
	//计算校验和
	uint8_t checksum = 0;
	for(int i=2;i<4;i++)
	{
		checksum += send_buf[i];
	}
	send_buf[4] = checksum;
	ZIGBEE_SEND(send_buf,5);
}

//发送开始配网指令 命令码 0x0002 
void ZIGBEE_Send_Start_Join(void)
{
    uint8_t send_buf[5];
    send_buf[0] = 0x55; //包头
    send_buf[1] = 0x03; //长度，除了包头的所有字段
    send_buf[2] = 0x00; //命令码高字节
    send_buf[3] = 0x02; //命令码低字节
    //计算校验和
    uint8_t checksum = 0;
    for(int i=2;i<4;i++)
    {
        checksum += send_buf[i];
    }
    send_buf[4] = checksum;
    ZIGBEE_SEND(send_buf,5);
}

//发送进入透传模式指令 命令码0x0011 0x00端口索引1字节 0300AttrID 01透传模式 校验只包含命令字段
void ZIGBEE_Send_Enter_Passthrough(void)
{
	uint8_t send_buf[9];
	send_buf[0] = 0x55; //包头
	send_buf[1] = 0x07; //长度
	send_buf[2] = 0x00; //命令码高字节
	send_buf[3] = 0x11; //命令码低字节
	send_buf[4] = 0x00; //端口索引高字节
	send_buf[5] = 0x03; //AttrID高字节
	send_buf[6] = 0x00; //AttrID低字节
	send_buf[7] = 0x01; //数据 透传模式
	//计算校验和
	uint8_t checksum = 0;
	for(int i=2;i<8;i++)
	{
		checksum += send_buf[i];
	}
	send_buf[8] = checksum;
	ZIGBEE_SEND(send_buf,9);
}

//发送设置节点类型命令 命令码0x0005 设备类型：0x00–协调器，0x01–路由器，0x02–终端节点，0x03–休眠终端节点
void ZIGBEE_Send_Set_NodeType(uint8_t node_type)
{
	uint8_t send_buf[6];
	send_buf[0] = 0x55; //包头
	send_buf[1] = 0x04; //长度
	send_buf[2] = 0x00; //命令码高字节
	send_buf[3] = 0x05; //命令码低字节
	send_buf[4] = node_type; //数据 设备类型
	//计算校验和
	uint8_t checksum = 0;
	for(int i=2;i<5;i++)
	{
		checksum += send_buf[i];
	}
	send_buf[5] = checksum;
	ZIGBEE_SEND(send_buf,6);
}

/*
 * eeprom AT24C02 PANID写入
 * 正常返回1，异常返回0
 */
uint8_t zigbee_PANID_Write(uint16_t panid) 
{
  uint8_t write_buf[2];
  
  write_buf[0] = (uint8_t)(panid >> 8);   //高字节
  write_buf[1] = (uint8_t)(panid & 0xFF); //低字节

  if (ee_WriteBytes(write_buf, EEPROM_ZIGBEE_PANID_ADDR, 2) == 0)
	{
		printf("写zigbee PANID出错！\r\n");
		return 0;
	}
	else
	{		
		printf("写zigbee PANID成功！\r\n");
	}
  
  /*写完之后需要适当的延时再去读，不然会出错*/
  ee_Delay(0x0FFFFF);

  return 1;
}

uint16_t zigbee_PANID_Read(void) 
{
  uint8_t read_buf[2];
  uint16_t panid;
  
  if (ee_ReadBytes(read_buf, EEPROM_ZIGBEE_PANID_ADDR, 2) == 0)
	{
		printf("读zigbee PANID出错！\r\n");
		return 0;
	}
	else
	{		
		panid = (uint16_t)(read_buf[0]<<8 | read_buf[1]);
		printf("读zigbee PANID成功，PANID= %04X\r\n",panid);
	}
  
  return panid;
}
/*
 * eeprom AT24C02 ShortAddr写入
 * 正常返回1，异常返回0
 */
uint8_t zigbee_ShortAddr_Write(uint16_t shortAddr) 
{
  uint8_t write_buf[2];
  
  write_buf[0] = (uint8_t)(shortAddr >> 8);   //高字节
  write_buf[1] = (uint8_t)(shortAddr & 0xFF); //低字节

  if (ee_WriteBytes(write_buf, EEPROM_ZIGBEE_PANID_ADDR+2, 2) == 0)
	{
		printf("写zigbee ShortAddr出错！\r\n");
		return 0;
	}
	else
	{		
		printf("写zigbee ShortAddr成功！\r\n");
	}
  
  /*写完之后需要适当的延时再去读，不然会出错*/
  ee_Delay(0x0FFFFF);

  return 1;
}

uint16_t zigbee_ShortAddr_Read(void) 
{
  uint8_t read_buf[2];
  uint16_t shortAddr;
  
  if (ee_ReadBytes(read_buf, EEPROM_ZIGBEE_PANID_ADDR+2, 2) == 0)
	{
		printf("读zigbee ShortAddr出错！\r\n");
		return 0;
	}
	else
	{		
		shortAddr = (uint16_t)(read_buf[0]<<8 | read_buf[1]);
		printf("读zigbee ShortAddr成功，ShortAddr= %04X\r\n",shortAddr);
	}
  
  return shortAddr;
}
/*
 * eeprom AT24C02 目标短地址写入
 * 正常返回1，异常返回0
 */
uint8_t zigbee_TAshortAddr_write(uint16_t TAshortAddr) 
{
  uint8_t write_buf[2];
  
  write_buf[0] = (uint8_t)(TAshortAddr >> 8);   //高字节
  write_buf[1] = (uint8_t)(TAshortAddr & 0xFF); //低字节

  if (ee_WriteBytes(write_buf, EEPROM_ZIGBEE_PANID_ADDR+4, 2) == 0)
	{
		printf("写zigbee TAshortAddr出错！\r\n");
		return 0;
	}
	else
	{		
		printf("写zigbee TAshortAddr成功！\r\n");
	}
  
  /*写完之后需要适当的延时再去读，不然会出错*/
  ee_Delay(0x0FFFFF);

  return 1;
}

uint16_t zigbee_TAshortAddr_read(void) 
{
  uint8_t read_buf[2];
  uint16_t TAshortAddr;
  
  if (ee_ReadBytes(read_buf, EEPROM_ZIGBEE_PANID_ADDR+4, 2) == 0)
	{
		printf("读zigbee TAshortAddr出错！\r\n");
		return 0;
	}
	else
	{		
		TAshortAddr = (uint16_t)(read_buf[0]<<8 | read_buf[1]);
		printf("读zigbee TAshortAddr成功，TAshortAddr= %04X\r\n",TAshortAddr);
	}
  
  return TAshortAddr;
}

/*
 * eeprom AT24C02 目标端口写入
 * 一字节
 * 正常返回1，异常返回0
 */
uint8_t zigbee_TAport_write(uint8_t TAport)
{
  if (ee_WriteBytes(&TAport, EEPROM_ZIGBEE_PANID_ADDR+6, 1) == 0)
	{
		printf("写zigbee TAport出错！\r\n");
		return 0;
	}
	else
	{		
		printf("写zigbee TAport成功！\r\n");
	}
  
  /*写完之后需要适当的延时再去读，不然会出错*/
  ee_Delay(0x0FFFFF);

  return 1;
}

uint8_t zigbee_TAport_read(void) 
{
  uint8_t read_buf[1];
  uint8_t TAport;
  
  if (ee_ReadBytes(read_buf, EEPROM_ZIGBEE_PANID_ADDR+6, 1) == 0)
	{
		printf("读zigbee TAport出错！\r\n");
		return 0;
	}
	else
	{		
		TAport = read_buf[0];
		printf("读zigbee TAport成功，TAport= %02X\r\n",TAport);
	}
  
  return TAport;
}

/*
 * eeprom AT24C02 信道写入
 * 一字节
 * 正常返回1，异常返回0
 */
uint8_t zigbee_Channel_write(uint8_t Channel)
{
  if (ee_WriteBytes(&Channel, EEPROM_ZIGBEE_PANID_ADDR+7, 1) == 0)
	{
		printf("写zigbee Channel出错！\r\n");
		return 0;
	}
	else
	{		
		printf("写zigbee Channel成功！\r\n");
	}
  
  /*写完之后需要适当的延时再去读，不然会出错*/
  ee_Delay(0x0FFFFF);

  return 1;
}

uint8_t zigbee_Channel_read(void) 
{
  uint8_t read_buf[1];
  uint8_t Channel;
  
  if (ee_ReadBytes(read_buf, EEPROM_ZIGBEE_PANID_ADDR+7, 1) == 0)
	{
		printf("读zigbee Channel出错！\r\n");
		return 0;
	}
	else
	{		
		Channel = read_buf[0];
		printf("读zigbee Channel成功，Channel= %02X\r\n",Channel);
	}
  
  return Channel;
}

/*发送复位模组指令 命令码0004
 *模式 1字节 0x00模组复位 0x01模组退网 0x02模组恢复出厂设置	这里用退网
 PANID 2字节
 信道 1字节
 */
void ZIGBEE_Send_Reset_Module(void)
{
	uint8_t send_buf[9];
	send_buf[0] = 0x55; //包头
	send_buf[1] = 0x07; //长度，除了包头的所有字段
	send_buf[2] = 0x00; //命令码高字节
	send_buf[3] = 0x04; //命令码低字节
	send_buf[4] = 0x01; //模式 退网
	//PANID EEPROM读取
	uint16_t panid = zigbee_PANID_Read();
	send_buf[5] = (uint8_t)(panid >> 8);   //PANID高字节
	send_buf[6] = (uint8_t)(panid & 0xFF); //PANID低字节
	//信道
	uint8_t channel = zigbee_Channel_read();
	send_buf[7] = channel; //信道
	//计算校验和
	send_buf[8] = calculateXORChecksum(&send_buf[2],send_buf[1]-1);
	ZIGBEE_SEND(send_buf,9);
	send_debug(send_buf,9);
}

