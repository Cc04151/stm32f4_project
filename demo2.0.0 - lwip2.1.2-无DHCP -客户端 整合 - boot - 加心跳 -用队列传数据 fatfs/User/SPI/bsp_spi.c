#include <bsp_spi.h>

uint8_t FLASH_TIME_OUT_CODE(uint8_t error_num);
uint32_t spi_time;
uint8_t SPI_ID;
uint8_t SPI_FLAG_BUSY;
void GPIO_SPI_Config(void)
{
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB|RCC_AHB1Periph_GPIOG,ENABLE);
	
	GPIO_InitTypeDef GPIO_InitStruct;
	GPIO_InitStruct.GPIO_Pin=GPIO_Pin_3|GPIO_Pin_4|GPIO_Pin_5;
	GPIO_InitStruct.GPIO_Mode=GPIO_Mode_AF;
	GPIO_InitStruct.GPIO_OType=GPIO_OType_PP;
	GPIO_InitStruct.GPIO_PuPd=GPIO_PuPd_NOPULL;
	GPIO_InitStruct.GPIO_Speed=GPIO_High_Speed;
	GPIO_Init(GPIOB,&GPIO_InitStruct);
	
	GPIO_InitStruct.GPIO_Mode=GPIO_Mode_OUT;
	GPIO_InitStruct.GPIO_Pin=GPIO_Pin_6;
	GPIO_Init(GPIOG,&GPIO_InitStruct);
	
	GPIO_PinAFConfig(GPIOB,GPIO_PinSource3,GPIO_AF_SPI1);
	GPIO_PinAFConfig(GPIOB,GPIO_PinSource4,GPIO_AF_SPI1);
	GPIO_PinAFConfig(GPIOB,GPIO_PinSource5,GPIO_AF_SPI1);
	
}

void FLASH_SPI_Config(void)
{
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_SPI1,ENABLE);
	
	SPI_InitTypeDef SPI_InitStruct;
	SPI_InitStruct.SPI_BaudRatePrescaler=SPI_BaudRatePrescaler_2;
	SPI_InitStruct.SPI_CPHA=SPI_CPHA_1Edge;
	SPI_InitStruct.SPI_CPOL=SPI_CPOL_Low;
	SPI_InitStruct.SPI_CRCPolynomial=0;
	SPI_InitStruct.SPI_DataSize=SPI_DataSize_8b;
	SPI_InitStruct.SPI_Direction=SPI_Direction_2Lines_FullDuplex;
	SPI_InitStruct.SPI_FirstBit=SPI_FirstBit_MSB;
	SPI_InitStruct.SPI_Mode=SPI_Mode_Master;
	SPI_InitStruct.SPI_NSS=SPI_NSS_Soft;
	SPI_Init(SPI1,&SPI_InitStruct);
	
	SPI_Cmd(SPI1,ENABLE);
	
}
//SPI初始化
void spi_Init(void)
{
	GPIO_SPI_Config();
	
	FLASH_SPI_Config();
}

uint8_t SPI_WRITE_Byte(uint8_t DATA)
{
	uint8_t rec_data;
	spi_time=SPI_TIME_OUT;
	SPI_I2S_SendData(SPI1,DATA);
	while(SPI_I2S_GetFlagStatus(SPI1,SPI_I2S_FLAG_TXE) == RESET)
	{
		spi_time--;
		if(spi_time == 0)
		{
			return FLASH_TIME_OUT_CODE(1);
		}
	}
	spi_time=SPI_TIME_OUT;
	while(SPI_I2S_GetFlagStatus(SPI1,SPI_I2S_FLAG_RXNE) == RESET)
	{
		spi_time--;
		if(spi_time == 0)
		{
			return FLASH_TIME_OUT_CODE(2);
		}
	}
	rec_data=SPI_I2S_ReceiveData(SPI1);
	return rec_data;
}	
//读取设备ID
uint8_t SPI_Read_ID(void)
{
	
	START_FlASH_SPI;
	
	SPI_WRITE_Byte(0xAB);
	
	SPI_WRITE_Byte(DUMMy);
	SPI_WRITE_Byte(DUMMy);
	SPI_WRITE_Byte(DUMMy);
	
	SPI_ID=SPI_WRITE_Byte(DUMMy);
	FINISH_FlASH_SPI;
//	printf("FLASH设备ID为：%x",SPI_ID);
	return SPI_ID;
}
//SPI块擦除
void SPI_ERASE_SECTOR(uint32_t addr)
{
	SPI_Write_Enable();      
	START_FlASH_SPI;
	
	SPI_WRITE_Byte(0x20);
	SPI_WRITE_Byte((addr>>16)&0xFF);
	SPI_WRITE_Byte((addr>>8)&0xFF);
	SPI_WRITE_Byte(addr&0xFF);
	
	FINISH_FlASH_SPI;
	SPI_Wait_Write_Enable();
}



//SPI读取数据
void SPI_Read_BUFFER(uint32_t addr,uint8_t *rec_data,uint32_t data_SIZE)
{
	START_FlASH_SPI;
	SPI_WRITE_Byte(0x03);
	
	SPI_WRITE_Byte((addr>>16)&0xFF);
	SPI_WRITE_Byte((addr>>8)&0xFF);
	SPI_WRITE_Byte(addr&0xFF);
	while(data_SIZE--)
	{
		*rec_data = SPI_WRITE_Byte(DUMMy);
		rec_data++;
	}
	FINISH_FlASH_SPI;
}


//任意位置写入任意数据

void SPI_ANYWRITE_PAGES(uint32_t addr,uint8_t *byte,uint32_t data_SIZE)
{
	uint32_t count=0;
	while(data_SIZE--)
	{
		count++;
		if(count == 1||(count%256)==1||(addr%256)==0)
		{
			FINISH_FlASH_SPI;
			SPI_Wait_Write_Enable();
			
			SPI_Write_Enable();
			START_FlASH_SPI;
			
			SPI_WRITE_Byte(0x02);
			
			SPI_WRITE_Byte((addr>>16)&0xFF);
			SPI_WRITE_Byte((addr>>8)&0xFF);
			SPI_WRITE_Byte(addr&0xFF);
		}
		SPI_WRITE_Byte(*byte);
		byte++;
		addr++;
	}
	FINISH_FlASH_SPI;
	SPI_Wait_Write_Enable();
}

//等待flash空闲，可以擦除或写入数据
void SPI_Wait_Write_Enable(void)
{
	START_FlASH_SPI;
	
	SPI_WRITE_Byte(0x05);
	spi_time=SPI_TIME_OUT;
	while(1)//等待FLASH空闲
	{
		SPI_FLAG_BUSY=SPI_WRITE_Byte(DUMMy);
		spi_time--;
		if((SPI_FLAG_BUSY&0x01) == 0)
		 break;
		if(spi_time == 0)
		{
			FLASH_TIME_OUT_CODE(3);
			break;
		}
	}
	FINISH_FlASH_SPI;
}
//调试，返回值的函数
uint8_t FLASH_TIME_OUT_CODE(uint8_t error_num)
{
//	printf("FLASH读写超时，error_CODE:%d\r\n",error_num);
	return error_num;
}

//SPI写入使能
void SPI_Write_Enable(void)
{
	START_FlASH_SPI;
	
	SPI_WRITE_Byte(0x06);
	
	FINISH_FlASH_SPI;
}


//===================================主函数例子==============================================
//#include <stm32f4xx.h>
//#include <bsp_led.h>
//#include <bsp_key.h>
//#include <bsp_usart.h>
//#include <bsp_i2c.h>
//#include <string.h>
//#include <bsp_spi.h>

//#define data_size 20
//void delay(uint32_t count)
//{
//	for(;count!=0;count--);
//}
//uint32_t i;
//uint8_t read_buff[4096];
//uint8_t init_data[4096];




//int main(void)
//{
//	for(i=0;i<4096;i++)
//	{
//		init_data[i] = 0x00;
//	}
//	Usart_Init();
//	I2c_Config();
//	spi_Init();
//	SPI_Read_ID();
//	printf("\r\n擦除开始");
//	SPI_ERASE_SECTOR(0);
//	SPI_ERASE_SECTOR(4096);
//	printf("\r\n擦除完成\r\n");
////	SPI_PAGE_PROGRAM(0,init_data,256);
//	SPI_ANYWRITE_PAGES(10,init_data,512);
//	SPI_Read_BUFFER(0,read_buff,522);
//	for(i=0;i<4096;i++)
//	{
//		if(read_buff[i] != 0x00)
//		{
//			printf("读写失败");
//		}
//		printf("0x%02x ",read_buff[i]);
//	}
//	printf("\r\n读取完成");
//	while(1)
//	{
//		
//	}
//}
