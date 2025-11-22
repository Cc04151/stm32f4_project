#include "Command.h"
#include "bsp_i2c_ee.h"
#include "bsp_zigbee.h"

// 指令的最小长度
#define COMMAND_MIN_LENGTH 12
#define ZIGBEE_COMMAND_MIN_LENGTH 3
static uint8_t command[Get_Command_Size];
static int commandLength = 0;
ZigBee_Config zigbee_temp;
TCP_Packet rcv_msg_pkt;

// 初始化缓冲区
void CommandBuffer_Init(CommandBuffer_t* cmdBuf, uint8_t* buf, uint16_t size,QueueHandle_t xQueue, SemaphoreHandle_t sem) {
    cmdBuf->buffer = buf;
    cmdBuf->size = size;
    cmdBuf->writeIndex = 0;
		cmdBuf->readIndex = 0;
		cmdBuf->xQueue = xQueue;
    cmdBuf->sem = sem;
}

/**
* @brief 增加读索引
* @param length 要增加的长度
*/
void Command_AddcmdBuf(CommandBuffer_t* cmdBuf,uint16_t length) {
    cmdBuf->readIndex += length;
    cmdBuf->readIndex %= cmdBuf->size;
}

/**
* @brief 读取第i位数据 超过缓存区长度自动循环
* @param i 要读取的数据索引
*/

uint8_t Command_Read(CommandBuffer_t* cmdBuf,uint16_t i) {
    uint16_t index = i % cmdBuf->size;
    return cmdBuf->buffer[index];
}

/**
* @brief 计算未处理的数据长度
* @return 未处理的数据长度
* @retval 0 缓冲区为空
* @retval 1~cmdBuf->size-1 未处理的数据长度
* @retval cmdBuf->size 缓冲区已满
*/
//uint8_t Command_GetLength() {
//  // 读索引等于写索引时，缓冲区为空
//  if (cmdBuf->readIndex == cmdBuf->writeIndex) {
//    return 0;
//  }
//  // 如果缓冲区已满,返回cmdBuf->size
//  if (cmdBuf->writeIndex + 1 == cmdBuf->readIndex || (cmdBuf->writeIndex == cmdBuf->size - 1 && cmdBuf->readIndex == 0)) {
//    return cmdBuf->size;
//  }
//  // 如果缓冲区未满,返回未处理的数据长度
//  if (cmdBuf->readIndex <= cmdBuf->writeIndex) {
//    return cmdBuf->writeIndex - cmdBuf->readIndex;
//  } else {
//    return cmdBuf->size - cmdBuf->readIndex + cmdBuf->writeIndex;
//  }
//}

uint16_t Command_GetLength(CommandBuffer_t* cmdBuf) {
    return (cmdBuf->writeIndex + cmdBuf->size - cmdBuf->readIndex) % cmdBuf->size;
}


/**
* @brief 计算缓冲区剩余空间
* @return 剩余空间
* @retval 0 缓冲区已满
* @retval 1~cmdBuf->size-1 剩余空间
* @retval cmdBuf->size 缓冲区为空
*/
uint16_t Command_GetRemain(CommandBuffer_t* cmdBuf) {
    return cmdBuf->size - Command_GetLength(cmdBuf);
}

/**
* @brief 向缓冲区写入数据
* @param data 要写入的数据指针
* @param length 要写入的数据长度
* @return 写入的数据长度
*/
uint16_t Command_Write(CommandBuffer_t* cmdBuf,uint8_t *data, uint16_t length) {
//		SafePrint("Remain: %u, Length: %u, write length: %u\n", Command_GetRemain(cmdBuf), Command_GetLength(cmdBuf),length);
    // 如果缓冲区不足 则不写入数据 返回0
    if (Command_GetRemain(cmdBuf) < length) {
//				SafePrint("[ERR]Remain: %u, Length: %u, write length: %u\n", Command_GetRemain(cmdBuf), Command_GetLength(cmdBuf),length);
        return 0;
    }
    // 使用memcpy函数将数据写入缓冲区
    if (cmdBuf->writeIndex + length < cmdBuf->size) {
        memcpy(cmdBuf->buffer + cmdBuf->writeIndex, data, length);
        cmdBuf->writeIndex += length;
    } else {
        uint16_t firstLength = cmdBuf->size - cmdBuf->writeIndex;
        memcpy(cmdBuf->buffer + cmdBuf->writeIndex, data, firstLength);
        memcpy(cmdBuf->buffer, data + firstLength, length - firstLength);
        cmdBuf->writeIndex = length - firstLength;
    }
    return length;
}





// 计算 CRC-16/MODBUS
static uint16_t Calculate_CRC16(CommandBuffer_t* cmdBuf,uint16_t length) {
    uint16_t usRegCRC = 0xFFFF;  // CRC 初始值
    for (uint16_t i = 0; i < length - 2; i++) {  // 计算除最后 2 字节（CRC 字段）外的数据
        usRegCRC ^= Command_Read(cmdBuf,cmdBuf->readIndex + i);  // 异或当前字节
        for (uint16_t j = 0; j < 8; j++) {  // 处理每个 bit
            if (usRegCRC & 0x0001) {
                usRegCRC = (usRegCRC >> 1) ^ 0xA001;  // 多项式 0xA001（MODBUS）
            } else {
                usRegCRC >>= 1;
            }
        }
    }
    return usRegCRC;
}

/**
* @brief 尝试获取一条指令
* @param command 指令存放指针
* @return 获取的指令长度
* @retval 0 没有获取到指令
*/
uint16_t Command_GetCommand(CommandBuffer_t* cmdBuf,uint8_t *command) {
    // 寻找完整指令
    while (1) {
			// 如果缓冲区长度小于COMMAND_MIN_LENGTH 则不可能有完整的指令
			if (Command_GetLength(cmdBuf) < COMMAND_MIN_LENGTH) {
			return 0;
			}
	
			// 如果不是包头 则跳过 重新开始寻找
			if (Command_Read(cmdBuf,cmdBuf->readIndex) != 0x55) {
			Command_AddcmdBuf(cmdBuf,1);
			continue;
			}
			if (Command_Read(cmdBuf,cmdBuf->readIndex+1) != 0xAA) {
			Command_AddcmdBuf(cmdBuf,1);
			continue;
			}
			// 如果缓冲区长度小于指令长度 则不可能有完整的指令
			uint16_t length = (Command_Read(cmdBuf,cmdBuf->readIndex + 4) ) << 8 | Command_Read(cmdBuf,cmdBuf->readIndex + 5);
			if (Command_GetLength(cmdBuf) < length) {
			return 0;
			}
			// 如果校验和不正确 则跳过 重新开始寻找
			//CRC小端存储
			uint16_t read_crc = Command_Read(cmdBuf,cmdBuf->readIndex + length - 2) << 8 | Command_Read(cmdBuf,cmdBuf->readIndex + length - 1);
			uint16_t count_crc = Calculate_CRC16(cmdBuf,length);
			printf("read crc :%04x count crc:%04x ",read_crc,count_crc);
			if (read_crc != count_crc) {
			Command_AddcmdBuf(cmdBuf,1);
			continue;
			}
			// 如果找到完整指令 则将指令写入command 返回指令长度
			for (uint16_t i = 0; i < length; i++) {
			command[i] = Command_Read(cmdBuf,cmdBuf->readIndex + i);
//			printf("command[%d]:%x",i,command[i]);
			}
			Command_AddcmdBuf(cmdBuf,length);
      return length;
    }
}
/**
* @brief 尝试获取一条Zigbee指令  55固定包头(1)一字节长度(除开包头)一字节命令类型、一字节命令码、一字节校验码(不包含包头和长度)
* @param command 指令存放指针
* @return 获取的指令长度
* @retval 0 没有获取到指令
*/
uint16_t Command_GetCommand_Zigbee(CommandBuffer_t* cmdBuf,uint8_t *command) {
    // 寻找完整指令
    while (1) {
			// 如果缓冲区长度小于COMMAND_MIN_LENGTH 则不可能有完整的指令
			if (Command_GetLength(cmdBuf) < ZIGBEE_COMMAND_MIN_LENGTH) {
			return 0;
			}
	
			// 如果不是包头 则跳过 重新开始寻找
			if (Command_Read(cmdBuf,cmdBuf->readIndex) != 0x55) {
			Command_AddcmdBuf(cmdBuf,1);
			continue;
			}
			// 如果缓冲区长度小于指令长度 则不可能有完整的指令(这里长度不包含包头和命令长度，包含XOR8和校验)
			uint16_t length = Command_Read(cmdBuf,cmdBuf->readIndex + 1);
			if (Command_GetLength(cmdBuf) < length) {
			return 0;
			}
			// 如果校验和不正确 则跳过 重新开始寻找
			//这里校验不包含包头和长度
			uint8_t read_crc = Command_Read(cmdBuf,cmdBuf->readIndex + length + 1);// +1 ->  +2-1 补偿未计算的两字节
			uint8_t count_crc = calculateXORChecksum(cmdBuf->buffer + cmdBuf->readIndex+2,length-1);   // -1
			printf("read crc :%01x count crc:%01x ",read_crc,count_crc);
			if (read_crc != count_crc) {
			Command_AddcmdBuf(cmdBuf,1);
			continue;
			}
			// 如果找到完整指令 则将指令写入command 返回指令长度
			for (uint16_t i = 0; i < length+2; i++) {
			command[i] = Command_Read(cmdBuf,cmdBuf->readIndex+i);
//			printf("command[%d]:%x",i,command[i]);
			}
			Command_AddcmdBuf(cmdBuf,length+2);
      return (length+2);
    }
}
/*                  ZIGBEE模组协议解析API  亿佰特                              */
/**
* @brief 计算两个数的和
* @param a 第一个整数
* @param b 第二个整数
* @return 两数之和
*/
void Get_ZigBee_Config(ZigBee_Config* zigbee_struct,uint8_t* command_zigbee)
{
	zigbee_struct->status = command_zigbee[4];
	zigbee_struct->type = command_zigbee[5];
	if((command_zigbee[1]>0x0D) )  //判断是否已经组网
	{
		zigbee_struct->mac_h = (uint32_t)command_zigbee[6] << 24 | 
													 (uint32_t)command_zigbee[7] << 16 | 
													 (uint32_t)command_zigbee[8] << 8  | 
													 (uint32_t)command_zigbee[9];
		zigbee_struct->mac_l = (uint32_t)command_zigbee[10] << 24 | 
													 (uint32_t)command_zigbee[11] << 16 | 
													 (uint32_t)command_zigbee[12] << 8  | 
													 (uint32_t)command_zigbee[13];
		zigbee_struct->Channel = command_zigbee[14];
		zigbee_struct->PANID  = (uint16_t)command_zigbee[15]<< 8 | command_zigbee[16];
		zigbee_struct->s_ADDR = (uint16_t)command_zigbee[17]<< 8 | command_zigbee[18];
	}
	//打印读取到的参数
	printf("ZigBee模组状态: %02x\r\n",zigbee_struct->status);
	printf("ZigBee模组类型: %02x\r\n",zigbee_struct->type);
	if((command_zigbee[1]>0x0D) )  //判断是否已经组网	if((command_zigbee[1]>0x0D) && (command_zigbee[4]!= 0xFF))  //判断是否已经组网
	{
		printf("ZigBee模组MAC地址: %08x%08x\r\n",zigbee_struct->mac_h,zigbee_struct->mac_l);
		printf("ZigBee模组信道: %02x\r\n",zigbee_struct->Channel);
		printf("ZigBee模组PANID: %04x\r\n",zigbee_struct->PANID);
		printf("ZigBee模组短地址: %04x\r\n",zigbee_struct->s_ADDR);
	}
	//写入读到的参数到eeprom
	zigbee_PANID_Write(zigbee_struct->PANID);
	zigbee_ShortAddr_Write(zigbee_struct->s_ADDR);
	zigbee_Channel_write(zigbee_struct->Channel);
}

void change_ZigBee_Config(ZigBee_Config* zigbee_struct,uint8_t* command_zigbee)
{
	if(command_zigbee[4] == 0x00)
		printf("已经组网\r\n");
	else if(command_zigbee[4] == 0x02)
		printf("网络打开\r\n");
	if((command_zigbee[1]>=0x29) && (command_zigbee[4]!= 0xFF))  //判断是否已经组网
	{
		zigbee_struct->mac_h = (uint32_t)command_zigbee[5] << 24 | 
													 (uint32_t)command_zigbee[6] << 16 | 
													 (uint32_t)command_zigbee[7] << 8  | 
													 (uint32_t)command_zigbee[8];
		zigbee_struct->mac_l = (uint32_t)command_zigbee[9] << 24 | 
													 (uint32_t)command_zigbee[10] << 16 | 
													 (uint32_t)command_zigbee[11] << 8  | 
													 (uint32_t)command_zigbee[12];
		zigbee_struct->Channel = command_zigbee[13];
		zigbee_struct->PANID  = (uint16_t)command_zigbee[14]<< 8 | command_zigbee[15];
		zigbee_struct->s_ADDR = (uint16_t)command_zigbee[16]<< 8 | command_zigbee[17];
	}
	//写入读到的参数到eeprom
	zigbee_PANID_Write(zigbee_struct->PANID);
	zigbee_ShortAddr_Write(zigbee_struct->s_ADDR);
	zigbee_Channel_write(zigbee_struct->Channel);
}

/*           信道列表获取                */
void ZigBee_channel_get(uint8_t* command_zigbee,uint8_t Channel_lenth)
{
	Channel_lenth = command_zigbee[1]-4;
	int arr[Channel_lenth];
	// 初始化数组
	for(int i = 0; i < Channel_lenth; i++) {
			arr[i] = command_zigbee[5+i];
	}
	printf("信道列表: ");
	for(int i = 0; i < Channel_lenth; i++) {
			printf("%d、", arr[i]);
	}
	printf("\n");
}

/*                  ZIGBEE模组协议解析  亿佰特                         */
/**
* @brief 计算两个数的和
* @param a 第一个整数
* @param b 第二个整数
* @return 两数之和
*/
void Process_ZigbeeData(CommandBuffer_t* TcbcmdBuf,ZigBee_Config* zigbee_struct)
{
	static uint8_t command_zigbee[64];
	uint32_t cmd_lenth;
	uint8_t Channel_lenth;
	uint16_t panid;
	if((cmd_lenth = Command_GetCommand_Zigbee(TcbcmdBuf,command_zigbee))) 
	{
		uint16_t cmd = command_zigbee[2]<<8 | command_zigbee[3];
		printf("%02x\r\n",cmd);
//		UINT data_length = commandLength-1;
		switch(cmd)
		{
			/*         查询模组状态                  */
			case 0x0000:
				Get_ZigBee_Config( zigbee_struct,command_zigbee);
				break;
			/*           设置节点类型成功                */
			case 0x0005://高字节表示命令类型 低字节表示命令码
				if(command_zigbee[4] == 0x00)
					printf("节点类型设置成功\r\n");
				break;
			/*           信道列表获取                */
			case 0x0006:
				printf("信道查询/设置成功\r\n");
				Channel_lenth = command_zigbee[1]-4;
				ZigBee_channel_get(command_zigbee,Channel_lenth);
				break;
			/*           PANID查询                */
			case 0x0007:
				panid = (uint16_t)command_zigbee[5]<<8|command_zigbee[6];
				printf("PANID查询:%04x\r\n",panid);
				break;
			case 0x0008:
				if(command_zigbee[4] == 0x00)
					printf("PANID设置成功\r\n");
			case 0x0004:
				if(command_zigbee[4] == 0x00)
					printf("退出网络/重置成功\r\n");
				break;
			case 0x0002:
				if(command_zigbee[4] == 0x00)
					printf("开始配网\r\n");
				break;
			case 0x0003:
				if(command_zigbee[4] == 0x00)
					printf("关闭配网\r\n");
				break;
			case 0x000A:
				if(command_zigbee[4] == 0x00)
					printf("加组成功\r\n");
				break;
			/*        设备启动                    */
			case 0x8000:
				break;
			/*        网络状态变更                */
			//功能：模组组网成功，模组组网失败，已入网的模组打开网络，都会产生该异步命令
			case 0x8001:
				printf("网络状态变更\r\n");
				//检测到网络状态变更，重新写入zigbee信息
				change_ZigBee_Config(&zigbee_temp,command_zigbee);
				break;
				//change_ZigBee_Config( zigbee_struct,command_zigbee);
				//ZIGBEE_SEND(command_zigbee,cmd_lenth);
			/*        允许入网时间窗口通知         */
			case 0x0802:
				if(command_zigbee[4] == 0x00)
					printf("网络关闭\r\n");
				else if(command_zigbee[4] <= 0xB4) //最大打开网络时间0xB4 180s
					printf("网络关闭:%d\r\n",command_zigbee[4]);
				break;
			/*        节点短地址通知               */
			case 0x0804:
				printf("节点短地址通知\r\n");
				break;
				
		}
		ProcessData_SemaphoreTake(TcbcmdBuf->sem);
	}
}

void ProcessData_SemaphoreTake(SemaphoreHandle_t sem)
{
	#if DEBUG_USART
	if (xSemaphoreGive(sem) == pdTRUE) {
	SafePrint("[Write] Sem given. Count=%d\n", uxSemaphoreGetCount(sem));
	} else {
			SafePrint("[Write] Sem give failed!\n");
	}
  #else 
	xSemaphoreGive(sem);
  #endif
	//解析命令完成、释放信号量去获取命令
}

void ProcessFirmwareData(CommandBuffer_t* TcbcmdBuf)
{
	if((commandLength = Command_GetCommand(TcbcmdBuf,command))) 
	{
		uint16_t cmd = command[2]<<8 | command[3];
		UINT data_length = commandLength-12;
		switch(cmd)
		{
			case 0x650A://下载数据包
//				rcv_msg_pkt.data_addr = command+6;
//				rcv_msg_pkt.data_len = data_length;
//				xQueueSendToBack(TcbcmdBuf->xQueue,&rcv_msg_pkt,portMAX_DELAY);
				DownLoadUpdatafile(command+6,data_length);
				break;
			case 0xF1A0://跳转APP
				vHandleRemoteControl();
				SafePrint("jump to app\r\n");
				break;
			case 0xF0A1://开始命令
				SafePrint("start");
				UpdataRequest(command+6,data_length);
				clear_data();			
				break;
				//结束命令
			case 0xF0A2:
				SafePrint("close_socket\r\n");
				Get_Updata_Bank();
				break;
			case 0x0E0D:
					SafePrint("[free heart] \r\n");
					update_activity();
//				send_buf(command+6,data_length);
				break;
			case 0xF0A3:
				download_bin(Get_Updata_Bank());
				break;
			case 0x0601://zigbee参数查询
				SafePrint("zigbee join start\r\n");
				ZIGBEE_Send_Start_Join();
				break;
			case 0x0602://zigbee退网
				SafePrint("zigbee into config\r\n");
				ZIGBEE_Send_Reset_Module();
				break;
			case 0x0603://zigbee参数设置，发送完毕后重启zigbee模组
				SafePrint("zigbee set config\r\n");
				if(command[6]==0x01)//短地址
				{
					//不支持修改短地址
				}
				else if(command[6]==0x02)//PANID
				{
					ZIGBEE_Send_Set_PANID((uint16_t)(command[7]<<8 | command[8]));
				}
				else if(command[6]==0x03)//目标端口
				{
					zigbee_TAport_write((uint16_t)(command[7]<<8 | command[8]));
				}
				else if(command[6]==0x04)//目标短地址
				{
					ZIGBEE_Send_Set_TAshortAddr((uint16_t)(command[7]<<8 | command[8]));
				}
				else if(command[6]==0x05)//节点类型
				{
					ZIGBEE_Send_Set_NodeType(command[7]);
				}
				else if(command[6]==0x06)//信道
				{
					ZIGBEE_Send_Set_Channel(&command[8],command[7]);
				}
				break;
			case 0x0604://zigbee进入透传模式
				SafePrint("zigbee into transparent\r\n");
				ZIGBEE_Send_Enter_Passthrough();
				break;
		}
		//命令处理完成
		ProcessData_SemaphoreTake(TcbcmdBuf->sem);
	}
	else
	{
		//无完整命令处理
		//不释放信号量
	}
}

/*    读取升级文件      */
//	uint8_t read_buffer[Read_Buffer_Size];//#define Read_Buffer_Size 512(这里优化删除了)
//	static UINT total_read =0;
//	UINT tmp_read =0;
//	FSIZE_t update_bin_size =0; //文件的总大小

				#if 0 //读取文件
				SafePrint("EXTI");
				res = f_open(&fp, "1:/update.bin", FA_READ | FA_OPEN_EXISTING);
				if (res != FR_OK) {
						SafePrint("F-Open: %d\n", res);
						f_mount(NULL, "0:", 0);  // 
						return;
				}
				update_bin_size	= f_size(&fp);//获取文件大小
				SafePrint("updata.bin:\r\n");
				while(total_read < update_bin_size)//读取文件内容
				{
					UINT to_read = (update_bin_size-total_read)>Read_Buffer_Size ? Read_Buffer_Size :(update_bin_size-total_read);
					res = f_read(&fp,read_buffer,to_read,&tmp_read);
					if (res != FR_OK) {
							SafePrint("F-Read: %d\n", res);
							f_mount(NULL, "0:", 0);  // 
							break;
					}
					for(int i=0 ;i<tmp_read;i++)
					{
						SafePrint("%02x",read_buffer[i]);//处理数据
					}
					total_read += tmp_read;
				}
				total_read = 0;
				res = f_close(&fp);
				if (res != FR_OK) {
						SafePrint("F-Close: %d\n", res);
						f_mount(NULL, "0:", 0);  // 
						break;
				}
        #endif
/*    打开并复位升级文件      */
// 1. 创建/打开文件（FA_CREATE_ALWAYS = 存在则覆盖之前数据，不存在则创建）
//				res = f_open(&fp, "1:/update.bin", FA_WRITE | FA_CREATE_ALWAYS);
//				if (res != FR_OK) {
//						SafePrint("file open file: %d\n", res);
//						f_mount(NULL, "0:", 0);  // 卸载
//						return;
//				}
//				f_close(&fp);
//				SafePrint("***************** scan_files ****************\r\n");
//				strcpy(fpath, "1:");
//				res = scan_files(fpath);
