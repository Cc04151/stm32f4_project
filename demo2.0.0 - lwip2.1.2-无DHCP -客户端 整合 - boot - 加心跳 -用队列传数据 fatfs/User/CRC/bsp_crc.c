#include "bsp_crc.h"

uint16_t  ModBusCRC16(unsigned char *data, unsigned int len)
{
    unsigned int i, j, tmp, CRC16;

    CRC16 = 0xFFFF;             //CRC寄存器初始值
    for (i = 0; i < len; i++)
    {
        CRC16 ^= data[i];
        for (j = 0; j < 8; j++)
        {
            tmp = (unsigned int)(CRC16 & 0x0001);
            CRC16 >>= 1;
            if (tmp == 1)
            {
                CRC16 ^= 0xA001;    //异或多项式
            }
        }
    }
    /* MODBUS标准要求高低字节交换 */
    return (CRC16 >> 8) | (CRC16 << 8);
}

//CRC校验
uint16_t calc_crc16(unsigned char *puchMsg, uint16_t usDataLen)
{
    int i, j;                         /* 循环变量 */
    unsigned short usRegCRC = 0xFFFF; /* 用于保存CRC值 */
 
    for (i = 0; i < usDataLen; ++i) /* 循环处理传输缓冲区消息 */
    {
        usRegCRC ^= *puchMsg++; /* 异或算法得到CRC值 */
        for (j = 0; j < 8; ++j) /* 循环处理每个 bit位 */
        {
            if (usRegCRC & 0x0001)
                usRegCRC = usRegCRC >> 1 ^ 0xA001;
            else
                usRegCRC >>= 1;
        }
    }
 
    return usRegCRC;
}

unsigned int CRC32(const unsigned char *data, int len) {
    uint32_t crc = 0xFFFFFFFF;  // 初始值
    for (size_t i = 0; i < len; i++) {
        crc ^= (uint32_t)data[i] << 24;  // MSB First
        for (int j = 0; j < 8; j++) {
            crc = (crc & 0x80000000) ? (crc << 1) ^ 0x04C11DB7 : (crc << 1);
        }
    }
    return crc;  // 不进行最终异或
}
/**
* @brief 二进制（带补码）转十进制
* @param a 输入二进制数
* @return 十进制
*/
int binaryToDecimal(const char*binary)
{
	int len =strlen(binary);
	if(binary[0]==1)
	{
		int decimal = 0;
		int base=0;
		for(int i=len -1;i>=0;i--)
		{
			if(binary[i]=='1')
			{
				decimal+=base;
			}
			base*=2;
		}
		return decimal;
	}else{
		int decimal =0;
		int base=0;
		int carry=1;
		for(int i=len-1;i>=0;i--)
		{
			int bit = (binary[i] == '0')?1:0;
			int sum = bit+carry;
			if (sum%2 == 1)
			{
				decimal +=base; 
			}
			base*=2;
		}
		return -decimal;
	}
}
/*            uint16_t转整形                              */
int uint16ComplementToInt(uint16_t data)
{
	return (int)(int16_t)data;
}



/*            字符串进制转换                 */
/**
* @brief 将整数转换为小数，如249转换为24.9
* @param value 整数
* @param decimalPlaces 小数偏移位置
* @return double类型小数
*/
double toDouble(int value,int decimalPlaces)
{
	double divsor =1.0;
	for(int i=0;i<decimalPlaces;i++)
	{
		divsor*=10.0;
	}
	return value/divsor;
}

int hexToDecimal(char *hex) {
   
    int decimal = strtol(hex, NULL, 0);
    return decimal;
}

/*           XOR8单字节和校验                 */
/**
* @brief XOR8单字节和校验 
* @param *data 数组
* @param length 长度
* @return double类型小数
*/
unsigned char calculateXORChecksum(const unsigned char *data, int length) {
    unsigned char checksum = 0;
    
    for (int i = 0; i < length; i++) {
        checksum ^= data[i];
    }
    
    return checksum;
}

