//#include "Processdata.h"

//static uint8_t command[Get_Command_Size];
//static int commandLength = 0;

//void ProcessData_SemaphoreTake(SemaphoreHandle_t sem)
//{
//	//解析命令完成、释放信号量去获取命令
//	if (xSemaphoreGive(sem) == pdTRUE) {
//	SafePrint("[Write] Sem given. Count=%d\n", uxSemaphoreGetCount(sem));
//	} else {
//			SafePrint("[Write] Sem give failed!\n");
//	}
//}

//void ProcessFirmwareData(CommandBuffer_t* TcbcmdBuf)
//{
//	uint8_t read_buffer[Read_Buffer_Size];
//	FRESULT res;
//	FIL fp;
//	static UINT total_read =0;
////	SafePrint("[Process] Before take. Sem count=%d\n", uxSemaphoreGetCount(g_xSemProcessFirmwareData));
////	xSemaphoreTake(g_xSemProcessFirmwareData, portMAX_DELAY);
////	SafePrint("[Process] After take. Sem count=%d\n", uxSemaphoreGetCount(g_xSemProcessFirmwareData));
////	commandLength = Command_GetCommand(&TcbcmdBuf,command);
////	uint16_t cmd = command[2]<<8 | command[3];
////	printf("cmd:%x\r\n",cmd);
//	UINT tmp_read =0;
//	FSIZE_t update_bin_size =0; //文件的总大小
//	if((commandLength = Command_GetCommand(TcbcmdBuf,command))) 
//	{
////		commandLength = Command_GetCommand(TcbcmdBuf,command);
//		uint16_t cmd = command[2]<<8 | command[3];
//		UINT data_length = commandLength-12;
//		switch(cmd)
//		{
//			case 0x650A://下载数据包
//				DownLoadUpdatafile(command+6,data_length);
//				break;
//			case 0xF1A0://跳转APP
//				vHandleRemoteControl();
//				SafePrint("jump to app\r\n");
//				break;
//			case 0xF0A1://开始命令
//				SafePrint("start");
//				UpdataRequest(command+6,data_length);
//				// 1. 创建/打开文件（FA_CREATE_ALWAYS = 存在则覆盖之前数据，不存在则创建）
//				res = f_open(&fp, "1:/update.bin", FA_WRITE | FA_CREATE_ALWAYS);
//				if (res != FR_OK) {
//						SafePrint("文件打开失败: %d\n", res);
//						f_mount(NULL, "0:", 0);  // 卸载
//						return;
//				}
//				f_close(&fp);
////				SafePrint("***************** scan_files ****************\r\n");
////				strcpy(fpath, "1:");
////				res = scan_files(fpath);
//				break;
//				//结束命令
//			case 0xF0A2:
//				SafePrint("EXTI");
//				res = f_open(&fp, "1:/update.bin", FA_READ | FA_OPEN_EXISTING);
//				if (res != FR_OK) {
//						SafePrint("F-Open: %d\n", res);
//						f_mount(NULL, "0:", 0);  // 
//						return;
//				}
//				update_bin_size	= f_size(&fp);//获取文件大小
//				SafePrint("updata.bin:\r\n");
//				while(total_read < update_bin_size)//读取文件内容
//				{
//					UINT to_read = (update_bin_size-total_read)>Read_Buffer_Size ? Read_Buffer_Size :(update_bin_size-total_read);
//					res = f_read(&fp,read_buffer,to_read,&tmp_read);
//					if (res != FR_OK) {
//							SafePrint("F-Read: %d\n", res);
//							f_mount(NULL, "0:", 0);  // 
//							break;
//					}
//					for(int i=0 ;i<tmp_read;i++)
//					{
//						SafePrint("%02x",read_buffer[i]);//处理数据
//					}
//					total_read += tmp_read;
//				}
//				total_read = 0;
//				res = f_close(&fp);
//				if (res != FR_OK) {
//						SafePrint("F-Close: %d\n", res);
//						f_mount(NULL, "0:", 0);  // 
//						break;
//				}
//				break;
//				
//		}
//		//命令处理完成
//		ProcessData_SemaphoreTake(TcbcmdBuf->sem);
//	}
//	else
//	{
//		//无完整命令处理
//		//不释放信号量
//	}
//}

