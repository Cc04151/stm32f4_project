#ifndef BSP_CRC_H
#define BSP_CRC_H

#include "stm32f4xx.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
typedef struct
{
	double value;					//存储的整数值
	double decimalPlaces; //小数位数
}FixedPointNumber;

uint16_t calc_crc16(unsigned char *puchMsg, uint16_t usDataLen);
unsigned int CRC32(const unsigned char *data, int len);
uint16_t ModBusCRC16(unsigned char *data, unsigned int len);
int uint16ComplementToInt(uint16_t data);
double toDouble(int value,int decimalPlaces);
unsigned char calculateXORChecksum(const unsigned char *data, int length);

int binaryToDecimal(const char*binary);
int hexToDecimal(char *hex);
#endif
