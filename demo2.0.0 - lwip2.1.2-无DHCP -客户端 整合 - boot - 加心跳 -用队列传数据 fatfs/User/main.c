//#include <stm32f4xx.h>
//#include <bsp_led.h>
//#include <bsp_key.h>
//#include <bsp_usart.h>
//#include <string.h>
//#include <bsp_fsmc.h>
//#include "FreeRTOS.h"
//#include "task.h"
#include "main.h"
device_t dev;
static StaticTask_t xIdleTaskTCBBuffer;          
static StackType_t xIdleTaskStackBuffer[configMINIMAL_STACK_SIZE];

static StaticTask_t xTimerTaskTCBBuffer;
static StackType_t xTimerTaskStackBuffer[configTIMER_TASK_STACK_DEPTH];

#define Start_STACK_SIZE 768

#define START_TASK_PRIO		3
static StackType_t g_pucStackofStartTask[Start_STACK_SIZE];// 静态分配的栈，就是一个buffer
static StaticTask_t g_TCBofStartTask;// 静态分配的任务结构体的指针，用它来操作这个任务
static TaskHandle_t StartTaskHandle;// 静态分配的句柄
#define LED1_TASK_PRIO	4
static StackType_t g_pucStackofLED1Task[128];// 静态分配的栈，就是一个buffer
static StaticTask_t g_TCBofLED1Task;// 静态分配的任务结构体的指针，用它来操作这个任务
static TaskHandle_t xLED1TaskHandle;// 静态分配的句柄

static TaskHandle_t TcpCilentTaskHandle;// 静态分配的句柄

//void delay(uint32_t count)
//{
//	for(;count!=0;count--);
//}
//FATFS fs[FF_VOLUMES];  // 两个文件系统对象

FATFS fs;
FRESULT res;
UINT bw;
UINT br;
BYTE work_buf[FF_MIN_SS];  
uint32_t EthStatus = 0;

void start_task(void *pvParameters);
void led1_task(void);
void print_task(void *pvParameters);
void ETh_init(void);

void vApplicationGetIdleTaskMemory( StaticTask_t **ppxIdleTaskTCBBuffer, StackType_t **ppxIdleTaskStackBuffer, uint32_t *pulIdleTaskStackSize )
{ 
	*ppxIdleTaskTCBBuffer=&xIdleTaskTCBBuffer;
	*ppxIdleTaskStackBuffer=xIdleTaskStackBuffer;
	*pulIdleTaskStackSize=configMINIMAL_STACK_SIZE;
}

void vApplicationGetTimerTaskMemory( StaticTask_t **ppxTimerTaskTCBBuffer, StackType_t **ppxTimerTaskStackBuffer, uint32_t *pulTimerTaskStackSize )
{
	*ppxTimerTaskTCBBuffer=&xTimerTaskTCBBuffer;
	*ppxTimerTaskStackBuffer=xTimerTaskStackBuffer;
	*pulTimerTaskStackSize=configTIMER_TASK_STACK_DEPTH;
}

int main(void)
{
	const Version firmware_version = 
	{
		.major = GET_BIT(FW_VERSION,2),
		.minor = GET_BIT(FW_VERSION,1),
		.patch = GET_BIT(FW_VERSION,0),
	};
//	ip_addr_t ipaddr = {0}, netmask = {0}, gw = {0}; // ip地址,子网掩码,默认网关
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4);	//设置NVIC中断分组2:2位抢占优先级，2位响应优先级
//	FSMC_Init();							//初始化外部SRAM
	LED_GPIO_config();
	KEY_GPIO_Init();
	Usart_Init();
	printf("Boot_VERSION :%d.%d.%d\r\n" ,firmware_version.major,firmware_version.minor,firmware_version.patch);
	res = f_mount (&fs,"1:",1);
	printf("启动文件系统：res=%x",res);
//	res = FR_NO_FILESYSTEM;
	if(res == FR_NO_FILESYSTEM)
	{
	  res=f_mkfs("1:",0,work_buf, sizeof(work_buf));//创建fat卷
		printf("创建fat卷：res=%x",res);
		
		res = f_mount (NULL,"1:",1);    //初始化之后需要重新挂载
		printf("重新挂载系统：res=%x",res);	
		
		res = f_mount (&fs,"1:",1);
		printf("启动文件系统：res=%x",res);
	}  
  
	
	ESP8266_Init();
	ETh_init();//phy(lan8720初始化、初始化协议栈、添加网口)
	RS485_Init();
	InitPrintSystem();
	RTC_CLK_Config();
	Zigbee_Init();
	if (ee_CheckOk() == 0)
	{
		/* 没有检测到EEPROM */
		printf("没有检测到串行EEPROM!\r\n");
				
		return 0;
	}
	lvgl_ccram_mem_init();
	
	lv_init();
	lv_port_disp_init();
//	lv_port_indev_init();
	
	StartTaskHandle = xTaskCreateStatic((TaskFunction_t)start_task,
																			(const char*)  "start_task",
																			Start_STACK_SIZE,
																			NULL,
																			START_TASK_PRIO,
																			g_pucStackofStartTask,
																			&g_TCBofStartTask);
																	
   /* 启动任务调度 */           
  if(NULL != StartTaskHandle)
    vTaskStartScheduler();   /* 启动任务，开启调度 */
  else
    return -1;  
  														
}

void start_task(void *pvParameters)
{
	taskENTER_CRITICAL();
	xLED1TaskHandle = xTaskCreateStatic((TaskFunction_t)led1_task,
																			(const char*)  "led1_task",
																			128,
																			NULL,
																			LED1_TASK_PRIO,
																			g_pucStackofLED1Task,
																			&g_TCBofLED1Task);
	if(NULL != xLED1TaskHandle)/* 创建成功 */
		printf("LED_Task任务创建成功!\n");
	else
		printf("LED_Task任务创建失败!\n");
	
	TcpCilentTaskHandle = xTaskCreateStatic((TaskFunction_t)AppTaskTcpCilent,
										(const char*)  "TcpClient",
										APP_CFG_TASK_TCP_CLIENT_STK_SIZE,
										NULL,
										4,
										g_pucStackofAppTaskTcpClientStk,
										&g_TCBofAppTaskTcpClientTCB);	
	if(NULL != TcpCilentTaskHandle)/* 创建成功 */
		printf("AppTaskTcpCilent任务创建成功!\n");
	else
		printf("AppTaskTcpCilent任务创建失败!\n");
	InitAppTaskStart();										
	vTaskDelete(StartTaskHandle);		//删除开始任务
	taskEXIT_CRITICAL();            //退出临界区
}	

void led1_task(void)
{
	while(1)
	{
		LED_GREEN;
		vTaskDelay(1000);
		LED_RGBOFF
		vTaskDelay(1000);
	}
}



void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName) {
    (void)xTask;  // 避免未使用变量警告
    
    /* 打印错误信息（需实现串口打印函数） */
    printf("ERROR: Stack Overflow in Task '%s'\n", pcTaskName);
    
    /* 进入死循环或触发复位 */
    while (1);  // 调试时停在此处
    // NVIC_SystemReset();  // 或者直接复位系统
}

// 全局变量保存上一次的链路状态
static uint32_t last_link_state = 0;
uint16_t        link_status_new = 0;
uint16_t        link_status_old = 0;
void LAN8720_Link_Poll_Task(void *pvParameters) {
    uint16_t current_link_state = 0;
    const TickType_t xPollInterval = pdMS_TO_TICKS(1500); // 每1500ms轮询一次

    // 初始读取一次状态
    current_link_state = ETH_ReadPHYRegister(PHY_ADDR, PHY_BSR);
    last_link_state = current_link_state & PHY_LINKED_STATUS;

    for (;;) {
				//static u8 i=0;
				link_status_new = ((ETH_ReadPHYRegister(PHY_ADDR, PHY_BSR)) & (PHY_AutoNego_Complete | PHY_Linked_Status));
//				printf("link_status_new is  %d\r\n",link_status_new);
				if(EthStatus != ETH_SUCCESS)
				{
												printf("EthStatus != ETH_SUCCESS \r\n");

												if((ETH_ReadPHYRegister(PHY_ADDR, PHY_BSR)) & PHY_Linked_Status)
												{
														/* Configure Ethernet */
														ETH_InitTypeDef ETH_InitStructure;
														ETH_StructInit(&ETH_InitStructure); 	 	//初始化网络为默认值  
														///网络MAC参数设置 
														ETH_InitStructure.ETH_AutoNegotiation = ETH_AutoNegotiation_Enable;   			//开启网络自适应功能
														ETH_InitStructure.ETH_LoopbackMode = ETH_LoopbackMode_Disable;					//关闭反馈
														ETH_InitStructure.ETH_RetryTransmission = ETH_RetryTransmission_Disable; 		//关闭重传功能
														ETH_InitStructure.ETH_AutomaticPadCRCStrip = ETH_AutomaticPadCRCStrip_Disable; 	//关闭自动去除PDA/CRC功能 
														ETH_InitStructure.ETH_ReceiveAll = ETH_ReceiveAll_Disable;						//关闭接收所有的帧
														ETH_InitStructure.ETH_BroadcastFramesReception = ETH_BroadcastFramesReception_Enable;//允许接收所有广播帧
														ETH_InitStructure.ETH_PromiscuousMode = ETH_PromiscuousMode_Disable;			//关闭混合模式的地址过滤  
														ETH_InitStructure.ETH_MulticastFramesFilter = ETH_MulticastFramesFilter_Perfect;//对于组播地址使用完美地址过滤   
														ETH_InitStructure.ETH_UnicastFramesFilter = ETH_UnicastFramesFilter_Perfect;	//对单播地址使用完美地址过滤 
														#ifdef CHECKSUM_BY_HARDWARE
														ETH_InitStructure.ETH_ChecksumOffload = ETH_ChecksumOffload_Enable; 			//开启ipv4和TCP/UDP/ICMP的帧校验和卸载   
														#endif
														//当我们使用帧校验和卸载功能的时候，一定要使能存储转发模式,存储转发模式中要保证整个帧存储在FIFO中,
														//这样MAC能插入/识别出帧校验值,当真校验正确的时候DMA就可以处理帧,否则就丢弃掉该帧
														ETH_InitStructure.ETH_DropTCPIPChecksumErrorFrame = ETH_DropTCPIPChecksumErrorFrame_Enable; //开启丢弃TCP/IP错误帧
														ETH_InitStructure.ETH_ReceiveStoreForward = ETH_ReceiveStoreForward_Enable;     //开启接收数据的存储转发模式    
														ETH_InitStructure.ETH_TransmitStoreForward = ETH_TransmitStoreForward_Enable;   //开启发送数据的存储转发模式  

														ETH_InitStructure.ETH_ForwardErrorFrames = ETH_ForwardErrorFrames_Disable;     	//禁止转发错误帧  
														ETH_InitStructure.ETH_ForwardUndersizedGoodFrames = ETH_ForwardUndersizedGoodFrames_Disable;	//不转发过小的好帧 
														ETH_InitStructure.ETH_SecondFrameOperate = ETH_SecondFrameOperate_Enable;  		//打开处理第二帧功能
														ETH_InitStructure.ETH_AddressAlignedBeats = ETH_AddressAlignedBeats_Enable;  	//开启DMA传输的地址对齐功能
														ETH_InitStructure.ETH_FixedBurst = ETH_FixedBurst_Enable;            			//开启固定突发功能    
														ETH_InitStructure.ETH_RxDMABurstLength = ETH_RxDMABurstLength_32Beat;     		//DMA发送的最大突发长度为32个节拍   
														ETH_InitStructure.ETH_TxDMABurstLength = ETH_TxDMABurstLength_32Beat;			//DMA接收的最大突发长度为32个节拍
														ETH_InitStructure.ETH_DMAArbitration = ETH_DMAArbitration_RoundRobin_RxTx_2_1;
														EthStatus = ETH_Init(&ETH_InitStructure,PHY_ADDR);
														if(EthStatus==ETH_SUCCESS)
														{
																ETH_DMAITConfig(ETH_DMA_IT_NIS|ETH_DMA_IT_R,ENABLE);   
																printf("EthStatus == ETH_SUCCESS \r\n");
														}
												}                       
//												link_status_old = ((ETH_ReadPHYRegister(PHY_ADDR, PHY_BSR)) & (PHY_AutoNego_Complete | PHY_Linked_Status));
//												printf("link_status_new is  %d\r\n",link_status_new);
//												printf("link_status_old is  %d\r\n",link_status_old);
				}
				else                                                               
				{
					if((link_status_new != 0)&&(link_status_old == 0))
					{
													link_status_old = link_status_new;
													netif_set_link_up(&dev.netif);//set link up for re link callbalk function
													printf("netif_set_link_up \r\n");
					}
					else if((link_status_new == 0)&&(link_status_old != 0))
					{
													link_status_old = link_status_new;
													netif_set_link_down(&dev.netif);//set link down for re link callbalk function  
													printf("netif_set_link_down \r\n");
					}			 
				}
				
//        // 读取当前PHY状态
//        current_link_state = ETH_ReadPHYRegister(PHY_ADDR, PHY_BSR);
//        current_link_state = current_link_state & PHY_LINKED_STATUS; // 提取链路状态位

//        // 检查状态是否发生变化
//        if (current_link_state != last_link_state) {
//            if (current_link_state) {
//                printf("Polling: Link is UP!\n");
//								netif_set_link_up(&dev.netif);
////								netif_set_up(&dev.netif);		// 打开netif网口
//            } else {
//                printf("Polling: Link is DOWN!\n");
//                netif_set_link_down(&dev.netif);
////								netif_set_down(&dev.netif);		// 打开netif网口
//            }
//            // 更新上一次的状态
//            last_link_state = current_link_state;
//        }

        // 挂起任务，等待下一次轮询
        vTaskDelay(xPollInterval);
    }
}

void ETh_init(void)
{
	ip_addr_t ipaddr = {0}, netmask = {0}, gw = {0}; // ip地址,子网掩码,默认网关
	printf("PHY Init\r\n");
	
	phy_init();
	if(ETH_PHY_Init() != 1)
	{
		printf("[1]EthStatus == ETH_SUCCESS \r\n");
	}
	else
	{
		printf("[1]ETH_PHY_Init Fail \r\n");
	}
	tcpip_init(NULL, NULL);
	
#if !LWIP_DHCP // 使用静态IP
	// 设置静态IP
	IP4_ADDR(&ipaddr, 192, 168, 1, 30);
	IP4_ADDR(&netmask, 255, 255, 255, 0);
	IP4_ADDR(&gw, 192, 168, 1, 1);
	netif_add(&dev.netif, &ipaddr, &netmask, &gw, NULL, &ethernetif_init, &tcpip_input);
	printf("\r\nStatic IP <<-------------------------- %u.%u.%u.%u\r\n", (uint8_t)(dev.netif.ip_addr.addr & 0XFF), (uint8_t)((dev.netif.ip_addr.addr >> 8) & 0XFF), (uint8_t)((dev.netif.ip_addr.addr >> 16) & 0XFF), (uint8_t)((dev.netif.ip_addr.addr >> 24) & 0XFF));
	printf("Net Mask  <<-------------------------- %u.%u.%u.%u\r\n", (uint8_t)(dev.netif.netmask.addr & 0XFF), (uint8_t)((dev.netif.netmask.addr >> 8) & 0XFF), (uint8_t)((dev.netif.netmask.addr >> 16) & 0XFF), (uint8_t)((dev.netif.netmask.addr >> 24) & 0XFF));
	printf("Default Gateway       <<-------------- %u.%u.%u.%u\r\n", (uint8_t)(dev.netif.gw.addr & 0XFF), (uint8_t)((dev.netif.gw.addr >> 8) & 0XFF), (uint8_t)((dev.netif.gw.addr >> 16) & 0XFF), (uint8_t)((dev.netif.gw.addr >> 24) & 0XFF));
	printf("Network Card [%c%c] MAC <<-------------- %02X:%02X:%02X:%02X:%02X:%02X\r\n", dev.netif.name[0], dev.netif.name[1], dev.netif.hwaddr[0], dev.netif.hwaddr[1], dev.netif.hwaddr[2], dev.netif.hwaddr[3], dev.netif.hwaddr[4], dev.netif.hwaddr[5]);
#else
	netif_add(&aibe.netif, &ipaddr, &netmask, &gw, NULL, &ethernetif_init, &tcpip_input);
#endif
	netif_set_default(&dev.netif); // 设置netif为默认网口
	netif_set_up(&dev.netif);		// 打开netif网口
}

void vApplicationTickHook( void ){
    lv_tick_inc(1);
}
