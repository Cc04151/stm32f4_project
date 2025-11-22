#include <bsp_iap.h>

IAP_S stIap;
uint8_t Pack_Index=0;
static uint8_t openfile_flag;
static FIL file;	
static BYTE buffer[128];
FRESULT result;
SystemParamTypeDef SystemParam;
void System_SelectBootAddress(SystemParamTypeDef *pData);

QueueSetHandle_t xQueueCreateSetInput;
QueueHandle_t QueueTcp;
QueueHandle_t QueueUsart;

void check_update(void);
//CRC校验
//uint16_t calc_crc16(unsigned char *puchMsg, uint16_t usDataLen)
//{
//    int i, j;                         /* 循环变量 */
//    unsigned short usRegCRC = 0xFFFF; /* 用于保存CRC值 */
// 
//    for (i = 0; i < usDataLen; ++i) /* 循环处理传输缓冲区消息 */
//    {
//        usRegCRC ^= *puchMsg++; /* 异或算法得到CRC值 */
//        for (j = 0; j < 8; ++j) /* 循环处理每个 bit位 */
//        {
//            if (usRegCRC & 0x0001)
//                usRegCRC = usRegCRC >> 1 ^ 0xA001;
//            else
//                usRegCRC >>= 1;
//        }
//    }
// 
//    return usRegCRC;
//}

#define POLY 0x04C11DB7L // CRC32生成多项式

//unsigned int CRC32(const unsigned char *data, int len) {
//    uint32_t crc = 0xFFFFFFFF;  // 初始值
//    for (size_t i = 0; i < len; i++) {
//        crc ^= (uint32_t)data[i] << 24;  // MSB First
//        for (int j = 0; j < 8; j++) {
//            crc = (crc & 0x80000000) ? (crc << 1) ^ 0x04C11DB7 : (crc << 1);
//        }
//    }
//    return crc;  // 不进行最终异或
//}

//计算文件CRC
uint32_t count_file_crc(const char* filename)
{
	UINT bytes_read;
	if (f_open(&file, filename, FA_READ) != FR_OK) {
			return 0xFFFFFFFF; // 打开文件失败
	}
		// 获取文件大小
	FSIZE_t file_size = f_size(&file);
	// 读取除最后4字节外的所有内容
	uint32_t calculated_crc;
	FSIZE_t data_size = file_size - 4;
	printf("file size : %u\n", file_size);  //任务降级不使用SafePrint，应为任务优先级不一样，否则会报该错误Error:..\..\freeRTOS\src\tasks.c,2913
	// 重置文件指针到开头
	f_lseek(&file, 0);
	
	// 分段读取并计算CRC
	calculated_crc = 0xFFFFFFFF; // 初始化
	while (data_size > 0) {
			UINT chunk_size = (data_size > sizeof(buffer)) ? sizeof(buffer) : data_size;
			f_read(&file, buffer, chunk_size, &bytes_read);
			// 更新CRC计算
			for (UINT i = 0; i < bytes_read; i++) {
					calculated_crc ^= (uint32_t)buffer[i] << 24;
					for (int j = 0; j < 8; j++) {
							calculated_crc = (calculated_crc & 0x80000000) ? (calculated_crc << 1) ^ 0x04C11DB7 : (calculated_crc << 1);
					}
			}
			data_size -= bytes_read;
	}
	
	f_close(&file);
	return calculated_crc;
}
//读取系统参数
void FLASH_If_Read(uint32_t* read_addr,uint32_t *systemaddr,size_t len)
{
	memcpy(read_addr,systemaddr,len);
}
//检查系统参数
void System_ParamReadCheck(SystemParamTypeDef *pData)
{
	uint32_t crcdatalen = 0;
	SystemParamTypeDef sysparam={0};
	FLASH_If_Read((uint32_t*)&sysparam,SYSTEMPARAM_ADDRESS,sizeof(SystemParamTypeDef));
	crcdatalen=sizeof(SystemParamTypeDef)-4;
	if(CRC32(SYSTEMPARAM_ADDRESS_CRC,crcdatalen) == sysparam.SystemParamCRC)
	{
		printf("System parameter main sector data checked OK\r\n");
	}
	memcpy(pData, &sysparam, sizeof(SystemParamTypeDef));
	printf("Firmware Status = 0x%08X\r\n", pData->Firmware_Status);
	printf("Application0 Status = 0x%08X\r\n", pData->Application0_Status);
	printf("Application1 Status = 0x%08X\r\n", pData->Application1_Status);
	printf("Application1 version = 0x%08X\r\n", pData->Application0_Version);
	printf("Application2 version = 0x%08X\r\n", pData->Application1_Version);
}

//更新系统参数
int System_ParamUpdate(uint32_t* flashaddr,uint32_t* ram_addr)
{
	uint32_t system_param_crc=CRC32((uint8_t*)&SystemParam,sizeof(SystemParamTypeDef)-4);
	SystemParam.SystemParamCRC = system_param_crc;
	/* 检查指针是否有效 */
	if (ram_addr == NULL || flashaddr == NULL)
	{
			return -1;
	}
	// 禁用中断（防止 Flash 操作被中断）
	__disable_irq();
	// 解锁 Flash
	FLASH_Unlock();
	// 检查是否真正解锁（LOCK 位应为 0）
	if (FLASH->CR & FLASH_CR_LOCK)
	{
			__enable_irq();
			return -1;  // 解锁失败
	}
	// 擦除扇区（确保 FLASH_Sector_11 正确）
	if (FLASH_EraseSector(FLASH_Sector_11, VoltageRange_3) != FLASH_COMPLETE)
	{
			FLASH_Lock();
			__enable_irq();
			return -1;  // 擦除失败
	}
	// 写入数据
	for (uint16_t i = 0; i < sizeof(SystemParamTypeDef) / 4; i++)
	{
			if (FLASH_ProgramWord((uint32_t)flashaddr, *ram_addr) != FLASH_COMPLETE)
			{
					FLASH_Lock();
					__enable_irq();
					return -1;  // 写入失败
			}
			flashaddr++;  // 每次 +4 字节（uint32_t* 指针自增）
			ram_addr++;
	}
	// 重新上锁 Flash 并恢复中断
	FLASH_Lock();
	__enable_irq();
	return 0;
}


//获取文件末尾crc
uint32_t ReadStoredCrcFromFile(const char* filename) {
    uint32_t storedCrc;
    UINT bytesRead;
    
    if (f_open(&file, filename, FA_READ) != FR_OK) {
        return 0xFFFFFFFF; // 打开文件失败
    }
    
    // 定位到文件末尾-4字节
    f_lseek(&file, f_size(&file) - 4);
    
    // 读取存储的CRC值
    f_read(&file, &storedCrc, 4, &bytesRead);
    f_close(&file);
    
    return storedCrc;
}

int FLASH_IAP_EraseSector_APP1(void)
{
	//Flash解锁
	FLASH_Unlock();
	uint32_t uwSectorCounter = FLASH_Sector_5;
	while (uwSectorCounter <= FLASH_Sector_7) 
  {
    /* VoltageRange_3 以“字”的大小进行操作 */ 
    if (FLASH_EraseSector(uwSectorCounter, VoltageRange_3) != FLASH_COMPLETE)
    { 
      /*擦除出错，返回，实际应用中可加入处理 */
			return 	-1;
    }
    /* 计数器指向下一个扇区 */
    if (uwSectorCounter == FLASH_Sector_11)
    {
      uwSectorCounter += 40;
    } 
    else 
    {
      uwSectorCounter += 8;
    }
  }
	//Flash上锁
	FLASH_Lock();
	return 0;
}

int FLASH_IAP_EraseSector_APP2(void)
{
	//Flash解锁
	FLASH_Unlock();
	uint32_t uwSectorCounter = FLASH_Sector_8;
	while (uwSectorCounter <= FLASH_Sector_10) 
  {
    /* VoltageRange_3 以“字”的大小进行操作 */ 
    if (FLASH_EraseSector(uwSectorCounter, VoltageRange_3) != FLASH_COMPLETE)
    { 
      /*擦除出错，返回，实际应用中可加入处理 */
			return 	-1;
    }
    /* 计数器指向下一个扇区 */
    if (uwSectorCounter == FLASH_Sector_11)
    {
      uwSectorCounter += 40;
    } 
    else 
    {
      uwSectorCounter += 8;
    }
  }
	//Flash上锁
	FLASH_Lock();
	return 0;
}


int FLASH_IAP_ProgramData_APP1(uint16_t len,uint8_t *data_addr)
{
	
	uint32_t uwAddresults = ((uint32_t)0x08010000);
  for(uint16_t i=0;i < len;i++)
  {
    if (FLASH_ProgramByte(uwAddresults, *(data_addr+i)) == FLASH_COMPLETE)
    {
      uwAddresults = uwAddresults + 1;
    }
    else
    { 
      /*写入出错，返回，实际应用中可加入处理 */
			return -1;
    }
  }
	return 0;
}

void UpdataRequest(uint8_t* data,uint32_t length)
{
	//接收固件大小
	stIap.FwFrameRequestNum = (uint32_t)data[0] << 24 | 
														(uint32_t)data[1] << 16 | 
														(uint32_t)data[2] << 8  | 
														(uint32_t)data[3];
	//接收包数量
	stIap.FwFramePackNum = (uint32_t)data[4] << 24 | 
												 (uint32_t)data[5] << 16 | 
												 (uint32_t)data[6] << 8  | 
												 (uint32_t)data[7];
	SafePrint("rec Fireware size :%d packnum: %u",stIap.FwFrameRequestNum,stIap.FwFramePackNum);
	// 1. 创建/打开文件（FA_CREATE_ALWAYS = 存在则覆盖之前数据，不存在则创建）
	result = f_open(&file, "1:/update.bin", FA_WRITE | FA_CREATE_ALWAYS);
	if (result != FR_OK) {
			SafePrint("file open file: %d\n", result);
			f_mount(NULL, "0:", 0);  // 卸载
			return;
	}
	f_close(&file);	
}

void clear_data(void)
{
	stIap.FwFrameRecNum = 0;
	stIap.FwFramePackindex =0;
}


//下载文件
//uint8_t* data数据数组指针
//length   文件数据长度 字节
void DownLoadUpdatafile(uint8_t* data,uint32_t length)
{
	UINT index;
	if(openfile_flag != 1)
	{
		result = f_open(&file, "1:/update.bin", FA_READ|FA_WRITE | FA_OPEN_APPEND);
		if (result != FR_OK) {
		SafePrint("F-Open: %d\n", result);
		f_mount(NULL, "0:", 0);  // 
		return;
		}
		openfile_flag=1;
	}


	result = f_write(&file,data,length,&index);
	if (result != FR_OK) {
			SafePrint("F-Write: %d\n", result);
			f_mount(NULL, "0:", 0);  // 
			return;
	}
//	result = f_close(&file);
//	if (result != FR_OK) {
//			SafePrint("F-Close: %d\n", result);
//			f_mount(NULL, "0:", 0);  // 
//			return;
//	}
	stIap.FwFrameIndex = index;
	stIap.FwFrameRecNum += stIap.FwFrameIndex;         //更新接收数据长度
	stIap.FwFramePackindex++;
	SafePrint("[PROGresultS] %u (%u / %u bytes) [=====>    ]\r\n ",(stIap.FwFrameRecNum*100/stIap.FwFrameRequestNum),stIap.FwFrameRecNum,stIap.FwFrameRequestNum);
	SafePrint("[PROGresultS] packinx ：%u\r\n ",stIap.FwFramePackindex);
	if(stIap.FwFramePackNum <= stIap.FwFramePackindex)
	{
		stIap.FwFrameRecNum = 0;
		stIap.FwFramePackindex =0;
		if(openfile_flag!=0)
		{
			result = f_close(&file);
			if (result != FR_OK) {
				SafePrint("F-Close: %d\n", result);
				f_mount(NULL, "0:", 0);  // 
				return;
			}
			openfile_flag =0;
		}
		SystemParam.Firmware_Status=1;
		printf("Firmware Status = 0x%08X\r\n", SystemParam.Firmware_Status);
		printf("Application0 Status = 0x%08X\r\n", SystemParam.Application0_Status);
		printf("Application1 Status = 0x%08X\r\n", SystemParam.Application1_Status);
		System_ParamUpdate(SYSTEMPARAM_ADDRESS,(uint32_t*)&SystemParam);
		System_ParamReadCheck(&SystemParam);
		System_SelectBootAddress(&SystemParam);
		SafePrint("current bank:%x\r\n", stIap.current_bank);
//		SendTaskToNotify();
		uint32_t count_crc = count_file_crc("1:/update.bin");
		uint32_t read_crc = ReadStoredCrcFromFile("1:/update.bin");
		SafePrint("count_crc : %x read_crc : %x",count_crc,read_crc);
		if(count_crc != read_crc)
		{
			SafePrint("ota download fail");
		}
		else SafePrint("ota download success");
		
		if(stIap.current_bank == 0xFFFFFFFFu || stIap.current_bank == NULL)
		{
			printf("jump fail\r\n");
			// 跳转失败，自我删除
		}
		else
		{
			printf("SystemReset\r\n");
			vTaskDelay(1000);
			#if MODULE_IAP_DEBUG
      NVIC_SystemReset();
      #endif
		}
//		if(openfile_flag!=0)
//		{
//			result = f_close(&file);
//			if (result != FR_OK) {
//				SafePrint("F-Close: %d\n", result);
//				f_mount(NULL, "0:", 0);  // 
//				return;
//			}
//			openfile_flag =0;
//		}
	}
}

void Set_Msg_Input(void)
{
	TCP_Packet usart_packet,tcp_packet;
	//接收 队列集读取队列的返回值
	QueueSetMemberHandle_t xQueueHandle;
	//创建队列集
	xQueueCreateSetInput = xQueueCreateSet(QueueTCPUpdatafile_LEN+QueueUsartUpdatafile_LEN);
	QueueTcp = GetxQueue_Tcp_Updata();
	QueueUsart = GetxQueue_Usart_Updata();
	//添加队列到队列集里面
	BaseType_t tcp = xQueueAddToSet(QueueTcp,xQueueCreateSetInput);
	if(tcp == pdTRUE)
		SafePrint("tcp success\r\n");
	BaseType_t usart = xQueueAddToSet(QueueUsart,xQueueCreateSetInput);
	if(usart == pdTRUE)
		SafePrint("uasrt success\r\n");
	while(1)
	{
		UBaseType_t uxHighWaterMark;
		uxHighWaterMark = uxTaskGetStackHighWaterMark( NULL );
		SafePrint("[TASK3] task name: %s \n StackHighWaterMark : %u  used : %d%%","Set_Msg_Input",uxHighWaterMark,100-(uxHighWaterMark *100 /MsgInput_STACK_SIZE));
		xQueueHandle =  xQueueSelectFromSet( xQueueCreateSetInput,portMAX_DELAY);
		if(xQueueHandle == NULL)
		{
			SafePrint("xQueueHandle NULL\r\n");
		}
		if(xQueueHandle == QueueTcp)
		{
			xQueueReceive(QueueTcp,&tcp_packet,0);
			DownLoadUpdatafile(tcp_packet.data_addr,tcp_packet.data_len);
			
		}
		else if(xQueueHandle == QueueUsart)
		{
			xQueueReceive(QueueUsart,&usart_packet,0);
			DownLoadUpdatafile(usart_packet.data_addr,usart_packet.data_len);
		}
	}
}

void numtest(void)
{
	stIap.FwFrameRecNum =0;
}

void jump_to_app(void)
{
	uint32_t i =0;
	__IO uint32_t AppAddr = stIap.current_bank;  //boot程序占用64kb
	//定义一个函数指针，用于指向app入口
	void (*appfun)(void);
	
	//关闭全局中断
	__set_FAULTMASK(1); 
	//所有时钟的默认状态
	RCC_DeInit();
	
	/* 关闭滴答定时器，复位到默认值 */
	SysTick->CTRL = 0;
	SysTick->LOAD = 0;
	SysTick->VAL = 0;
	//复位各种外设
	GPIO_DeInit(GPIOF);
	GPIO_DeInit(GPIOA); //串口
	GPIO_DeInit(GPIOC);
	
	/* 关闭所有中断，清除所有中断挂起标志 */
	for (i = 0; i < 8; i++)
	{
					NVIC->ICER[i]=0xFFFFFFFF; //关闭使能
					NVIC->ICPR[i]=0xFFFFFFFF;
	}        
	//使能全局中断
	__set_FAULTMASK(0); 
	/* 跳转到系统BootLoader，首地址是MSP，地址+4是复位中断服务程序地址 */
	appfun = (void (*)(void)) (*((uint32_t *) (AppAddr + 4)));

	/* 设置主堆栈指针 */
	__set_MSP(*(uint32_t *)AppAddr);
	/*RTOS工程中设置为特权模式，使用MSP指针 */
	__set_CONTROL(0);
	/* 跳转到系统BootLoader */
	appfun();
	
	/* 跳转成功的话，不会执行到这里，用户可以在这里添加代码 */
	while (1)
	{
	}
	
}

uint32_t calc_flash_crc(uint32_t start_addr, uint32_t size_bytes) {
		RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_CRC,ENABLE);
    // 1. 检查对齐和长度有效性
    if(start_addr % 4 != 0 || size_bytes % 4 != 0) {
			printf("CRC_len_error\r\n");
        return 0; // 或处理错误
    }

    // 2. 复位CRC模块
    CRC->CR |= CRC_CR_RESET;

    // 3. 计算32位字数量
    uint32_t word_count = size_bytes / 4;
    uint32_t* p_data = (uint32_t*)start_addr;

    // 4. 硬件CRC计算
    for(uint32_t i = 0; i < word_count; i++) {
        CRC->DR = __REV(p_data[i]); // 需要字节序转换
    }
		uint32_t hardware_crc = __REV(CRC->DR);
		printf("hardware_crc%x:\r\n",hardware_crc);
		printf("CRC->DR%x:\r\n",CRC->DR);
    // 5. 获取结果（STM32硬件CRC输出是32位）
    return CRC->DR;
}

//uint8_t verify_app_crc(void) {
//    // 1. 计算实际固件长度（排除CRC本身占用的4字节）
//    uint32_t app_size = stIap.FwFrameIndex - 4;
//    
//    // 2. 计算CRC
//    uint32_t calc_crc = calc_flash_crc(__APP_START_ADDR, app_size);
//    
//    // 3. 读取存储的CRC值（假设以小端序存储）
//    uint32_t stored_crc = *(__IO uint32_t*)__APP_CRC_ADDR;
//    printf("calc_crc%x:\r\n",calc_crc);
//		printf("stored_crc%x:\r\n",stored_crc);
//    // 4. 比较校验结果
//    return (calc_crc == stored_crc) ? 1 : 0;
//}

//获取更新文件软件版本
uint32_t Get_updata_Version(void)
{
	uint32_t tmp;
	UINT bytesRead;
	result = f_open(&file,  "1:/update.bin", FA_READ);
	printf("OPpen file：result=%x",result);
	
	// 定位到文件末尾-4字节
	f_lseek(&file, 28);
	// 读取存储的CRC值
	f_read(&file, &tmp, 4, &bytesRead);
	f_close(&file);
	return tmp;
}

uint32_t Get_Updata_Bank(void)
{
	uint32_t tmp;
	UINT bytesRead;
	result = f_open(&file,  "1:/update.bin", FA_READ);
	printf("OPpen file：result=%x",result);
	// 定位到文件末尾-4字节
	f_lseek(&file, 4);
	// 读取存储的CRC值
	f_read(&file, &tmp, 4, &bytesRead);
	printf("Get_Updata_Bank(small): 0x%08X",tmp);
	f_close(&file);
	if(tmp<__APP2_START_ADDR)
	{
		stIap.current_bank = __APP1_START_ADDR;
		return 0x08020000;
	}
	else
	{
		stIap.current_bank = __APP2_START_ADDR;
		return 0x08080000;
	}
//	return 0;
}
//获取系统最高版本
uint32_t Get_System_Version(void)
{
	
	if(SystemParam.Application0_Version == 0xFFFFFFFF)
	{
		if(SystemParam.Application1_Version != 0xFFFFFFFF)
		{
			return SystemParam.Application1_Version;
		}
		else
		{
			return 0;
		}
	}
	if(SystemParam.Application1_Version == 0xFFFFFFFF)
	{
		if(SystemParam.Application0_Version != 0xFFFFFFFF)
		{
			return SystemParam.Application0_Version;
		}
		else return 0;
	}
	return SystemParam.Application0_Version>=SystemParam.Application1_Version ? SystemParam.Application0_Version :SystemParam.Application1_Version;
//	return (*(__IO uint32_t*)fwsystem2version < *(__IO uint32_t*)fwsystem1version) ? *(__IO uint32_t*)fwsystem2version : *(__IO uint32_t*)fwsystem1version;
}

int download_bin(uint32_t start_addr)
{
	UINT bytes_read;
	if (f_open(&file, "1:/update.bin", FA_READ) != FR_OK) {
			return 0xFFFFFFFF; // 打开文件失败
	}
		// 获取文件大小
	FSIZE_t file_size = f_size(&file);
	printf("file size : %u\n", file_size);  //任务降级不使用SafePrint，应为任务优先级不一样，否则会报该错误Error:..\..\freeRTOS\src\tasks.c,2913
	// 重置文件指针到开头
	f_lseek(&file, 0);
	//Flash解锁
	FLASH_Unlock();
	// 分段写入bin文件
	stIap.u32WriteAddrIndex = 0;
	while (file_size > 0) {
			UINT chunk_size = (file_size > sizeof(buffer)) ? sizeof(buffer) : file_size;
			f_read(&file, buffer, chunk_size, &bytes_read);
			// 更新CRC计算
			for (int i = 0; i < bytes_read; i+=4) {
				FLASH_ProgramWord(start_addr+stIap.u32WriteAddrIndex, *((uint32_t*)&buffer[i]));
				stIap.u32WriteAddrIndex += 4; //写入的地址加4
			}
			file_size -= bytes_read;
//			SafePrint("ota_receive:6\r\n");
	}
	//Flash上锁
	FLASH_Lock();	
	f_close(&file);
	return 0;
}

void vJumpTask(void *pvParameters)
{
	uint8_t wait_ms = 5;
	while(1){
    // 等待3秒
		for(uint8_t i=0;i<wait_ms;i++)
		{
			SafePrint("============wait for control:%d s ===========\r\n",i);
			if(ulTaskNotifyTake( pdTRUE, pdMS_TO_TICKS(1000))>0)
			{
				// 收到通知，自我删除
				vTaskDelete(NULL);
				break;
			}
		}
		
		// 超时未收到通知，执行跳转
		printf("jump to app\r\n");
		System_ParamReadCheck(&SystemParam);
		System_SelectBootAddress(&SystemParam);
		SafePrint("current bank:%x\r\n", stIap.current_bank);
		if(stIap.current_bank == 0xFFFFFFFFu || stIap.current_bank == NULL)
		{
			printf("jump fail\r\n");
			// 跳转失败，自我删除
			vTaskDelete(NULL);
		}
		else
		{
			printf("jump to app\r\n");
			#if MODULE_IAP_DEBUG
      jump_to_app();	
      #endif
			vTaskDelete(NULL);
		}
//		printf("jump fail\r\n");
//		// 跳转失败，自我删除
//		vTaskDelete(NULL);	
	}
}

uint32_t System_GetStableFirmwareAddress(void)
{
	System_ParamReadCheck(&SystemParam);
	//APP1版本大
	if(SystemParam.Application0_Version >= SystemParam.Application1_Version)
	{
		if(SystemParam.Application0_Status == APPLICATION_NORMAL)//判断app1是否正常
		{
			return __APP1_START_ADDR;
		}
		else
		{
			if(SystemParam.Application1_Status == APPLICATION_NORMAL)//判断app2是否正常
			{
			return __APP2_START_ADDR;
			}else
			{
				return 0xFFFFFFFFu;
			}
		}
	}
	//APP2版本大
	else
	{
		if(SystemParam.Application1_Status == APPLICATION_NORMAL)//判断app2是否正常
		{
			return __APP2_START_ADDR;
		}
		else
		{
			if(SystemParam.Application0_Status == APPLICATION_NORMAL)//判断app1是否正常
			{
			return __APP1_START_ADDR;
			}else
			{
				return 0xFFFFFFFFu;
			}
		}
	}
}

/**************************
文件下载未完成状态
判断是否有更新标志
判断系统烧录是否完成
====================
擦除之后更新系统参数
烧录完成之后更新系统参数
**************************/
void System_SelectBootAddress(SystemParamTypeDef *pData)
{
	//文件下载完成状态
	if(SystemParam.Firmware_Status == 1)
	{
		//	SystemInfoTypeDef Updata,System;
		uint32_t Updateversion = Get_updata_Version();
		uint32_t Systemversion = Get_System_Version();
		SafePrint("Updata version: %x Systemversion version:%x",Updateversion,Systemversion);

		//有比系统更高版本、开始更新
		if((Updateversion>Systemversion))
		{
			
			//擦除扇区开始更新
			SafePrint("======Down load=======\r\n");
			uint32_t current_bank = Get_Updata_Bank();
			switch(current_bank)
			{
				case __APP1_START_ADDR:
					if(FLASH_IAP_EraseSector_APP1() != 0){
						printf("erase err\r\n");}
					else{//擦除完成更新标志
						SystemParam.Application0_Status=APPLICATION_UPDATED;
						System_ParamUpdate(SYSTEMPARAM_ADDRESS,(uint32_t*)&SystemParam);
						printf("erase success\r\n");
						if(download_bin(__APP1_START_ADDR) != 0){
							printf("download fail\r\n");}
						else{//烧录完成、更新标志
							SystemParam.Application0_Status=APPLICATION_NORMAL;
							SystemParam.Application0_Version=Updateversion;
							System_ParamUpdate(SYSTEMPARAM_ADDRESS,(uint32_t*)&SystemParam);
							printf("download success\r\n");}
					}
				break;
				case __APP2_START_ADDR:
					if(FLASH_IAP_EraseSector_APP2() != 0){
						printf("erase err\r\n");}
					else{//擦除完成更新标志
						SystemParam.Application0_Status=APPLICATION_UPDATED;
						System_ParamUpdate(SYSTEMPARAM_ADDRESS,(uint32_t*)&SystemParam);
						printf("erase success\r\n");
						if(download_bin(__APP2_START_ADDR) != 0){
							printf("download fail\r\n");}
						else{//烧录完成、更新标志
							SystemParam.Application1_Status=APPLICATION_NORMAL;
							SystemParam.Application1_Version=Updateversion;
							System_ParamUpdate(SYSTEMPARAM_ADDRESS,(uint32_t*)&SystemParam);
							printf("download success\r\n");}
					}
				break;
			}
			stIap.current_bank = current_bank;
		}
		else//没有更新、跳过更新
		{
			//跳过更新  版本相同默认启动APP1
			printf("skip update");
//		if((*(__IO uint32_t*)fwsystem1version < *(__IO uint32_t*)fwsystem2version))// A区
			stIap.current_bank = System_GetStableFirmwareAddress();
		}
	}
	else//更新文件不完整、选择稳定版本
	{
		stIap.current_bank = System_GetStableFirmwareAddress();
	}
}

