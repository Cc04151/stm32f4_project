#ifndef _BSP_IAP_H_
#define _BSP_IAP_H_

#include <main.h>
#include <stdio.h>
#include "bsp_crc.h"

#define MODULE_IAP_DEBUG    0

#define __APP1_START_ADDR	0x08020000U //固件起始地址
#define __APP2_START_ADDR	0x08080000U //固件起始地址

#define __APP_CRC_ADDR (__APP_START_ADDR + stIap.FwFrameIndex-4)

//#define sysparam ((SystemParamTypeDef*)0x08008000)
#define fwsystem1version 0x0802001Cu //App1版本地址
#define fwsystem2version 0x0808001Cu //App2版本地址
#define SYSTEMPARAM_ADDRESS (uint32_t*)0x080E0000u
#define SYSTEMPARAM_ADDRESS_CRC (uint8_t*)0x080E0000U

typedef enum{
	ERASE_COMMAND,
	HEADER_ERROR,
	COMMAND_NOTFOUND,
	LEN_ERROR,
	CRC_ERROR,
	ERASESECTOR_ERROR,
	PROGRAMDATA_ERROR,
	PARSE_OK
}Parse_Status;

typedef enum 
{
	IAP_START,
	IAP_TRANFER,
	IAP_COMPLETE,
} IAP_Status;
 
typedef struct
{
	uint16_t	u16Length;		// 当前接受到数据帧的帧长
	uint8_t		u8Data[300];		// 当前接受到的数据
} RcvFrame_S;
 
typedef struct IAP
{
	uint32_t  current_bank;		// IAP升级的目标bank
//	RcvFrame_S stRcvFrame;	// 接受到的数据
	uint32_t	FwFrameRequestNum;		// 固件数据帧总量
	uint32_t	FwFrameRecNum;		// 固件数据帧总量
	uint32_t  FwFrameIndex;	// 固件数据帧偏移
	uint16_t  FwFramePackNum;
	uint16_t  FwFramePackindex;
	uint32_t u32WriteAddrIndex;	// 写地址偏移
} IAP_S;

typedef	struct{
	uint32_t Version;		// APP0软件版本
	uint32_t Bank;		// APP1软件版本
}SystemInfoTypeDef;

typedef enum {
	APPLICATION_NORMAL = 1,		// APP能正常稳定运行
	APPLICATION_UPDATED,		// APP刚更新完成，等待测试启动
	APPLICATION_ERROR,			// APP错误，不能正常工作
}Application_Status_t;

__packed typedef struct{
  uint32_t Firmware_Status;
	uint32_t Application0_Version;		// APP0软件版本
	uint32_t Application1_Version;		// APP1软件版本
  uint32_t Application0_Status;  //
	uint32_t Application1_Status;
	uint32_t SystemParamCRC;
}SystemParamTypeDef;

void DownLoadUpdatafile(uint8_t* data,uint32_t length);
void UpdataRequest(uint8_t* data,uint32_t length);
uint8_t verify_app_crc(void);
void jump_to_app(void);
void numtest(void);
void vJumpTask(void *pvParameters);
void clear_data(void);
void Set_Msg_Input(void);

int download_bin(uint32_t start_addr);
uint32_t Get_Updata_Bank(void);
#endif

