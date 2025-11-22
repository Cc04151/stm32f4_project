#include "FatFs_manager.h"
#include <bsp_rtc.h>
BYTE SD_work_buf[FF_MIN_SS];
FATFS sd_fs;
FRESULT SD_result;
DIR DirInf;
uint32_t sd_bw;
uint32_t fil_size;
double temp;
double hum;
FIL SD_file;

BYTE WriteBuffer[] =              /* 写缓冲区*/
"欢迎使用野火STM32 F407开发板 今天是个好日子，新建文件系统测试文件\r\n";  
UINT fnum;            					  /* 文件成功读写数量 */
BYTE ReadBuffer[1024]={0}; 

void wirte_temp(Environmental_data_DOUBLE env);
void SD_history(void)
{
	Environmental_data_DOUBLE env_SD;
	static UINT file_day = 0;
	taskENTER_CRITICAL();
	SD_result = f_mount (&sd_fs,"0:",0);
	printf("启动文件系统：res=%x",SD_result);
//	SD_result = FR_NO_FILESYSTEM;
	if(SD_result == FR_NO_FILESYSTEM)
	{
	  SD_result=f_mkfs("0:",0,SD_work_buf, sizeof(SD_work_buf));//创建fat卷
		printf("创建fat卷：res=%x",SD_result);
		
		SD_result = f_mount (NULL,"0:",0);    //初始化之后需要重新挂载
		printf("重新挂载系统：res=%x",SD_result);	
		
		SD_result = f_mount (&sd_fs,"0:",0);
		printf("启动文件系统：res=%x",SD_result);
	}
	taskEXIT_CRITICAL();
	// 创建文件夹（只需一次）
	SD_result = f_mkdir("0:/Tempdate");
	if(SD_result != FR_OK && SD_result != FR_EXIST) {
			printf("创建文件夹失败: %d\n", SD_result);
			return;
	}
	// 检查文件系统状态
	DWORD free_clusters;
	FATFS *fs_ptr;
	SD_result = f_getfree("0:", &free_clusters, &fs_ptr);
	if (SD_result != FR_OK) {
			printf("获取空闲空间失败: %d\n", SD_result);
	}
	printf("SD sem get\r\n");
	vTaskDelay(1000);
	while(1)
	{
		MessageBus_ReceiveSensorData(&env_SD,portMAX_DELAY);
		printf("[FATfs]:Temp: %.1f humidity :%.1f",env_SD.temp,env_SD.humidity);//测试队列读取是否正确
		wirte_temp(env_SD);
	}
}

  
void wirte_temp(Environmental_data_DOUBLE env)
{
	static uint8_t last_date;
	DateTime SD_tm;
	// 格式化到字符串变量中
	SD_tm = get_time();
	// 生成新文件名
	char filename[50];
	sprintf(filename, "0:/Tempdate/20%02d-%02d-%02d.csv", SD_tm.year, SD_tm.month, SD_tm.date);
		
		//打开日期文件
		SD_result = f_open(&SD_file, filename, FA_READ|FA_WRITE | FA_OPEN_ALWAYS );
		SafePrint("f_open 返回值: %d\n", SD_result);
		if (SD_result == FR_OK) {
			UINT bw;
			// 如果是新文件，写入表头
//			f_lseek(&file, 0);  // 移动到文件开始检查是否为空
			if(f_size(&SD_file) == 0) {
					SD_result = f_write(&SD_file, "DATE,TEMP,HUM\r\n", 15, &bw);
					if (SD_result != FR_OK) {
					SafePrint("F-Write1: %d\n", SD_result); 
					return;
				}
			}
			last_date=SD_tm.date;
			//移动指针到文件末尾
			fil_size = f_size(&SD_file);
			char buffer[100];
			SD_result = f_lseek(&SD_file,fil_size);
			sprintf(buffer, "20%02d/%02d/%02d/%02d:%02d:%02d,%.1f,%.1f\r\n",SD_tm.year, SD_tm.month, SD_tm.date,SD_tm.hour,SD_tm.min,SD_tm.sec,env.temp,env.humidity);
			SD_result = f_write(&SD_file,buffer,strlen(buffer),&bw);
			if (SD_result != FR_OK) {
					SafePrint("F-Write2: %d\n", SD_result);
					f_mount(NULL, "0:", 0);  // 
					return;
			}
			f_close(&SD_file);
			printf("文件创建并写入成功\n");
		}
		else
		{
			printf("创建CSV文件失败: %d\n", SD_result);
		}
}


