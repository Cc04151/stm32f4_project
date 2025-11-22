#include <bsp_usart.h>

CommandBuffer_t usart_ringbuffer;
__attribute__((section(".ccmram"))) uint8_t rx_buf[RECV_MAX_NUM];    // 接收缓冲区
SemaphoreHandle_t g_xSemFwUsartData;
//数据传输队列
static QueueHandle_t xQueue_Usart_Updatafile;

QueueHandle_t GetxQueue_Usart_Updata(void)
{
	return xQueue_Usart_Updatafile;
}

#if RECV_USART_DEBUG
char rx_hex_toascII[RECV_MAX_NUM*2+1];    // 接收缓冲区
#endif

static void NVIC_Configuration(void)
{
  NVIC_InitTypeDef NVIC_InitStructure;
  /* 配置中断源：按键1 */
  NVIC_InitStructure.NVIC_IRQChannel = USART1_IRQn;
  /* 配置抢占优先级：1 */
  NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority =8;
  /* 配置子优先级：1 */
  NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
  /* 使能中断通道 */
  NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
  NVIC_Init(&NVIC_InitStructure);
  
  /* 配置中断源：按键2，其他使用上面相关配置 */ 
}


void Usart_Init(void)
{
	//打开外设时钟
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA,ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1, ENABLE);
	//初始化GPIO
	GPIO_InitTypeDef GPIO_InitStructure;
	//配置TX口
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9; 
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;
  GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
  GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;  
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
  GPIO_Init(GPIOA, &GPIO_InitStructure);
	//配置RX口
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10; 
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;
	GPIO_Init(GPIOA, &GPIO_InitStructure);
	
	GPIO_PinAFConfig(GPIOA, GPIO_PinSource9, GPIO_AF_USART1);
	GPIO_PinAFConfig(GPIOA, GPIO_PinSource10, GPIO_AF_USART1);
	
	//配置串口
	USART_InitTypeDef USART_InitStructure;

	USART_InitStructure.USART_BaudRate = 115200;
  USART_InitStructure.USART_WordLength = USART_WordLength_8b;
  USART_InitStructure.USART_StopBits = USART_StopBits_1;
  USART_InitStructure.USART_Parity = USART_Parity_No;
  USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
  USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
  USART_Init(USART1, &USART_InitStructure); 
	
	NVIC_Configuration();
	
	USART_ITConfig(USART1,USART_IT_RXNE, ENABLE);
	USART_ITConfig(USART1,USART_IT_IDLE, ENABLE);  //使能空闲中断
	//使能串口
	USART_Cmd(USART1, ENABLE);
	//信号量初始化
	g_xSemFwUsartData = xSemaphoreCreateCounting(1, 1);
	//队列初始化
	xQueue_Usart_Updatafile = xQueueCreate( QueueUsartUpdatafile_LEN, sizeof(TCP_Packet));
	CommandBuffer_Init(&usart_ringbuffer, rx_buf, RECV_MAX_NUM,xQueue_Usart_Updatafile, g_xSemFwUsartData);
}

void send_byte(uint8_t ch)
{
	USART_SendData(USART1, ch);
	while(USART_GetFlagStatus(USART1,USART_FLAG_TXE ) == RESET);
}

void send_String(uint8_t* sfr)
{
	while(*sfr != '\0')
	{send_byte(*sfr++);}
}

void send_buf(uint8_t *buf,uint16_t len)
{
	for(int i=0;i<len;i++)
	{
		send_byte(buf[i]);
	}
}

void UsartX_send_byte(USART_TypeDef* USARTx,uint8_t ch)
{
	USART_SendData(USARTx, ch);
	while(USART_GetFlagStatus(USARTx,USART_FLAG_TXE ) == RESET);
}

void UsartX_send_buffer(USART_TypeDef* USARTx,uint8_t *buf,uint16_t len)
{
	for(int i=0;i<len;i++)
	{
		UsartX_send_byte(USARTx,buf[i]);
	}
}

void UsartX_send_String(USART_TypeDef* USARTx,unsigned char* sfr)
{
	while(*sfr != '\0')
	{UsartX_send_byte(USARTx,*sfr++);}
}

int fputc(int ch, FILE *f)
{
	send_byte(ch);
	return(ch);
}

uint8_t rx_buf_2[RECV_MAX_NUM];    // 接收缓冲区
//uint8_t rx_buf_3[RECV_MAX_NUM];    // 接收缓冲区
uint8_t rxd_flag_uart1 = 0;		//单个数据包接收完成标志位
//uint8_t rxd_flag_uart3 = 0;		//单个数据包接收完成标志位
uint16_t rxd_index = 0;	//接收索引


void USART1_IRQHandler(void)
{
	uint16_t clear;
	uint8_t tmp_rcv;
	BaseType_t HigherPriorityTaskWoken = pdFALSE;  // 必须初始化！
	if(USART_GetITStatus(USART1, USART_IT_RXNE)!= RESET)
	{
		tmp_rcv = USART_ReceiveData(USART1);  //缓冲区接收数据
		//待改进，未使用环形缓冲区
		Command_Write(&usart_ringbuffer,&tmp_rcv, 1);
//		UsartX_send_byte(USART3,tmp_rcv);
//		rx_buf[rxd_index++] = USART_ReceiveData(USART1);  //缓冲区接收数据
//		//待改进，未使用环形缓冲区
//		if(rxd_index>=RECV_MAX_NUM)
//		rxd_index =0;
		USART_ClearITPendingBit(USART1,USART_IT_RXNE);
	}
	else if(USART_GetITStatus(USART1, USART_IT_IDLE)!= RESET)
	{
		//空闲中断释放信号量
		xSemaphoreGiveFromISR(g_xSemFwUsartData,&HigherPriorityTaskWoken);
		//数据包传输完成，复位IDLE标志位
		clear = USART1->SR;
		clear = USART1->DR;
	}
}


//void USART1_IRQHandler(void)
//{
//	uint16_t clear;
//	uint8_t tmp_rcv;
//	BaseType_t HigherPriorityTaskWoken = pdFALSE;  // 必须初始化！
//	if(USART_GetITStatus(USART1, USART_IT_RXNE)!= RESET)
//	{
//		tmp_rcv = USART_ReceiveData(USART1);  //缓冲区接收数据
////		//待改进，未使用环形缓冲区
//		Command_Write(&usart_ringbuffer,&tmp_rcv, 1);
////	UsartX_send_byte(USART3,tmp_rcv);
//		rx_buf_2[rxd_index++] = tmp_rcv;  //缓冲区接收数据
//		//待改进，未使用环形缓冲区
//		if(rxd_index>=RECV_MAX_NUM)
//		rxd_index =0;
//		USART_ClearITPendingBit(USART1,USART_IT_RXNE);
//	}
//	else if(USART_GetITStatus(USART1, USART_IT_IDLE)!= RESET)
//	{
//		//空闲中断释放信号量
//		xSemaphoreGiveFromISR(g_xSemFwUsartData,&HigherPriorityTaskWoken);
//		rxd_flag_uart1 = 1;
//		//数据包传输完成，复位IDLE标志位
//		clear = USART1->SR;
//		clear = USART1->DR;
//		
//	}
//}

//void USART3_IRQHandler(void)
//{
//	uint16_t clear;
//	uint8_t tmp_rcv;
//	if(USART_GetITStatus(USART3, USART_IT_RXNE)!= RESET)
//	{
//		tmp_rcv = USART_ReceiveData(USART3);  //缓冲区接收数据
////		//待改进，未使用环形缓冲区
////		Command_Write(&usart_ringbuffer,&tmp_rcv, 1);
////		UsartX_send_byte(USART1,tmp_rcv);
//		rx_buf_3[rxd_index++] = tmp_rcv;  //缓冲区接收数据
//		//待改进，未使用环形缓冲区
//		if(rxd_index>=RECV_MAX_NUM)
//		rxd_index =0;
//		USART_ClearITPendingBit(USART3,USART_IT_RXNE);
//	}
//	else if(USART_GetITStatus(USART3, USART_IT_IDLE)!= RESET)
//	{
//		//空闲中断释放信号量
////		xSemaphoreGiveFromISR(g_xSemFwUsartData,&HigherPriorityTaskWoken);
//		rxd_flag_uart3 = 1;
//		//数据包传输完成，复位IDLE标志位
//		clear = USART3->SR;
//		clear = USART3->DR;
//	}
//}

void Usart1_showdata(void)
{
	if(rxd_flag_uart1 == 1)
	{
		printf("[send]");
		UsartX_send_String(USART1,rx_buf_2);
		UsartX_send_String(USART3,rx_buf_2);
		printf("\r\n");
		memset(rx_buf_2,0,rxd_index);
		rxd_index = 0;	
		rxd_flag_uart1 = 0;
	}
}


//void Usart3_showdata(void)
//{
//	if(rxd_flag_uart3 == 1)
//	{
//		printf("[recv]");
//		UsartX_send_String(USART1,rx_buf_3);
//		printf("\r\n");
//		memset(rx_buf_3,0,rxd_index);
//		rxd_index = 0;	
//		rxd_flag_uart3 = 0;
//	}
//}
/**
 * 将16进制值转换为对应的ASCII字符
 * @param val 16进制值(0-15)
 * @param uppercase 是否使用大写字母
 * @return 对应的ASCII字符，失败返回'\0'
 */
char hex_to_ascii(int val, bool uppercase) {
    if (val >= 0 && val <= 9) {
        return val + '0';
    } else if (val >= 10 && val <= 15) {
        return (uppercase ? 'A' : 'a') + (val - 10);
    }
    return '\0'; // 非法值
}

/**
 * 将字节转换为两个ASCII字符
 * @param byte 要转换的字节
 * @param buf 存放结果的缓冲区(至少2字节)
 * @param uppercase 是否使用大写字母
 */
void byte_to_hexchars(uint8_t byte, char buf[2], bool uppercase) {
    buf[0] = hex_to_ascii((byte >> 4) & 0x0F, uppercase);
    buf[1] = hex_to_ascii(byte & 0x0F, uppercase);
}

/**
 * 将字节数组转换为ASCII十六进制字符串
 * @param data 字节数组
 * @param len 数据长度
 * @param output 输出缓冲区(至少需要len*2+1字节)
 * @param uppercase 是否使用大写字母
 */
void bytes_to_hexstring(const uint8_t *data, size_t len, char *output, bool uppercase) {
    for (size_t i = 0; i < len; i++) {
        byte_to_hexchars(data[i], &output[i*2], uppercase);
    }
    output[len*2] = '\0'; // 字符串结尾
		for (int i = 0; output[i] != '\0'; i++) {
		printf("%c", output[i]);  // 每个字符后加空格
		}
}

void UsartProcess(void)
{
	while(1)
	{
		xSemaphoreTake(g_xSemFwUsartData, portMAX_DELAY);
//		bytes_to_hexstring(rx_buf,rxd_index,rx_hex_toascII,1);
//		rxd_index =0;
//		bytes_to_hexstring();
		ProcessFirmwareData(&usart_ringbuffer);
//		UBaseType_t uxHighWaterMark;
//		uxHighWaterMark = uxTaskGetStackHighWaterMark( NULL );
//		SafePrint("[TASK] task name: %s \n StackHighWaterMark : %u  used : %d%%","ProcessFirmwareData",uxHighWaterMark,100-(uxHighWaterMark *100 /APP_CFG_TASK_TCP_ProcessFirmwareData_STK_SIZE));
	}
}

void print_hex(const unsigned char *data, int length) {
    for (int i = 0; i < length; i++) {
        SafePrint("%02x ", data[i]);
//        if ((i + 1) % 16 == 0) SafePrint("\n");
    }
    SafePrint("\n");
}

#if RECV_USART_DEBUG
void rcv_ascii(const uint8_t *data, size_t len)
{
	bytes_to_hexstring(data,len,rx_hex_toascII,1);
}
#endif



