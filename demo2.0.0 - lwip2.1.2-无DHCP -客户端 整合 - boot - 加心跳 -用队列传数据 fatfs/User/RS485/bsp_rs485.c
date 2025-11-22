#include "bsp_rs485.h"

RS485_environmental_data Environmental;
SemaphoreHandle_t g_xSemRS485Data;
SemaphoreHandle_t g_xSemRECV_handle;
void modbus_handle(uint8_t *buf,uint16_t len);

unsigned char read_temp_hump[]={0x01,0x03,0x00,0x00,0x00,0x02,0xC4,0x0B};

#define RS485_RecvMode GPIO_ResetBits(RS485_DIR_GPIO_Prot,RS485_DIR_GPIO_Pin)
#define RS485_SendMode GPIO_SetBits(RS485_DIR_GPIO_Prot,RS485_DIR_GPIO_Pin)

static void NVIC_Configuration(void)
{
  NVIC_InitTypeDef NVIC_InitStructure;
  /* 配置中断源：按键1 */
  NVIC_InitStructure.NVIC_IRQChannel = USART2_IRQn;
  /* 配置抢占优先级：1 */
  NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 8;
  /* 配置子优先级：1 */
  NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
  /* 使能中断通道 */
  NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
  NVIC_Init(&NVIC_InitStructure);
  
  /* 配置中断源：按键2，其他使用上面相关配置 */ 
}

void RS485_Init(void)
{
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA|RCC_AHB1Periph_GPIOC ,ENABLE);
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2, ENABLE);
	
	GPIO_InitTypeDef GPIO_InitStructure;
	//配置TX口
	GPIO_InitStructure.GPIO_Pin = RS485_TX_Pin; 
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;
  GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
  GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;  
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
  GPIO_Init(RS485_TX_Port, &GPIO_InitStructure);
	//配置RX口
	GPIO_InitStructure.GPIO_Pin = RS485_RX_Pin; 
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;
	GPIO_Init(RS485_RX_Port, &GPIO_InitStructure);

	GPIO_PinAFConfig(RS485_TX_Port, GPIO_PinSource2, GPIO_AF_USART2);
	GPIO_PinAFConfig(RS485_RX_Port, GPIO_PinSource3, GPIO_AF_USART2);
	//配置使能GPIO PC0
	
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;
	GPIO_InitStructure.GPIO_Pin = RS485_DIR_GPIO_Pin;
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz;
  GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;//推挽输出
  GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP; 
	GPIO_Init(RS485_DIR_GPIO_Prot,&GPIO_InitStructure);
	
	GPIO_ResetBits(RS485_DIR_GPIO_Prot,RS485_DIR_GPIO_Pin);
		//配置串口
	USART_InitTypeDef USART_InitStructure;

	USART_InitStructure.USART_BaudRate = 9600;
  USART_InitStructure.USART_WordLength = USART_WordLength_8b;
  USART_InitStructure.USART_StopBits = USART_StopBits_1;
  USART_InitStructure.USART_Parity = USART_Parity_No;
  USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
  USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
  USART_Init(USART2, &USART_InitStructure); 
	
	NVIC_Configuration();
	USART_ITConfig(USART2,USART_IT_RXNE, ENABLE);
	USART_ITConfig(USART2,USART_IT_IDLE, ENABLE);  //使能空闲中断
	
	RS485_RecvMode;
	//使能串口
	USART_Cmd(USART2, ENABLE);
	//创建信号量
	g_xSemRS485Data = xSemaphoreCreateCounting(1, 0);
	g_xSemRECV_handle = xSemaphoreCreateCounting(1,0);
}

uint8_t RS485_rx_buf[RS485_RECV_MAX_NUM];    // 接收缓冲区
uint8_t rxd_flag_uart2 = 0;		//单个数据包接收完成标志位
uint16_t rs485_rxd_index = 0;	//接收索引

void USART2_IRQHandler(void)
{
	uint16_t clear;
	uint8_t tmp_rcv;
	BaseType_t HigherPriorityTaskWoken = pdFALSE;  // 必须初始化！
	if(USART_GetITStatus(USART2, USART_IT_RXNE)!= RESET)
	{
		tmp_rcv = USART_ReceiveData(USART2);  //缓冲区接收数据
//		//待改进，未使用环形缓冲区
//		Command_Write(&usart_ringbuffer,&tmp_rcv, 1);
//	UsartX_send_byte(USART3,tmp_rcv);
		RS485_rx_buf[rs485_rxd_index++] = tmp_rcv;  //缓冲区接收数据
		//待改进，未使用环形缓冲区
		if(rs485_rxd_index>=RS485_RECV_MAX_NUM)
		rs485_rxd_index =0;
		USART_ClearITPendingBit(USART2,USART_IT_RXNE);
	}
	else if(USART_GetITStatus(USART2, USART_IT_IDLE)!= RESET)
	{
		//空闲中断释放信号量
		xSemaphoreGiveFromISR(g_xSemRS485Data,&HigherPriorityTaskWoken);
//		rxd_flag_uart2 = 1;
		//数据包传输完成，复位IDLE标志位
		clear = USART2->SR;
		clear = USART2->DR;
		
	}
}

void RS485_Process(void)
{
	BaseType_t HigherPriorityTaskWoken = pdFALSE;  // 必须初始化！
	while(1)
	{
		
		xSemaphoreTake(g_xSemRS485Data, portMAX_DELAY);
		modbus_handle(RS485_rx_buf,rs485_rxd_index);
		print_hex(RS485_rx_buf,rs485_rxd_index);
		memset(RS485_rx_buf,0,rs485_rxd_index);
		rs485_rxd_index = 0;
		xSemaphoreGive(g_xSemRECV_handle);	
//		xSemaphoreGiveFromISR(g_xSemRECV_handle,&HigherPriorityTaskWoken);		
//		rxd_flag_uart1 = 0;		
	}
}

/**
* @brief RS485消息处理
地址1：温湿度传感器
* @param a 第一个整数
* @param b 第二个整数
* @return 两数之和
*/
void modbus_handle(uint8_t *buf,uint16_t len)
{
	unsigned int crc;
	unsigned char crch,crcl,device_addr;
	device_addr = buf[0];
	crc = ModBusCRC16(buf,len-2);
	crch = (crc>>8) &0xff;
	crcl = crc &0xff;
	if(crch != buf[len-2] || crcl != buf[len-1])
	{
		printf("count  crc:%x ",crc);
		printf("RS485 CRC ERROR\r\n");
		return;
	}
	switch(device_addr)
	{
		case 0x01:
		if(len != 9)
		{return;}
		Environmental.humidity = (uint16_t)(buf[3]<<8) + buf[4];
		Environmental.temp = (uint16_t)(buf[5]<<8) + buf[6];
			break;
	}
	printf("env_temp = %x\r\n",Environmental.temp);
	printf("env_humidity = %x\r\n",Environmental.humidity++);
}

uint16_t hal_get_RS485_Temp(void)
{
	return Environmental.temp;
}

uint16_t hal_get_RS485_Hum(void)
{
	return Environmental.humidity;
}

void USART2_send_byte(uint8_t ch)
{
	RS485_SendMode;
	USART_SendData(USART2, ch);
	while(USART_GetFlagStatus(USART2,USART_FLAG_TXE ) == RESET);
	RS485_RecvMode;
}

BaseType_t MessageBus_SensorData_handle(void)
{
	return xSemaphoreTake(g_xSemRECV_handle, portMAX_DELAY);
}

void RS485_send_buf(uint8_t *buf,uint16_t len)
{
	for(int i=0;i<len;i++)
	{
		USART2_send_byte(buf[i]);
	}
}

void RS485_TEMP_HUM_GET(void)
{
	RS485_send_buf(read_temp_hump,8);
}
