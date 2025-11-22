#ifndef BSP_RTC_H
#define BSP_RTC_H

#include <stm32f4xx.h>
#include <bsp_usart.h>
#include <time.h>

#define RTC_USE_LSI 1
//#define RTC_USE_LSE 1

// 备份域寄存器宏定义
#define RTC_BKP_DRX          RTC_BKP_DR0
// 写入到备份寄存器的数据宏定义
#define RTC_BKP_DATA         0X32F2
#define SEVENTY_YEARS        2208988800UL  // 1900-1970的秒数差值
typedef struct {
    uint8_t year;
    uint8_t month;
    uint8_t date;
    uint8_t hour;
    uint8_t min;
    uint8_t sec;
} DateTime;


ErrorStatus RTC_Set_Time(uint8_t hour, uint8_t min, uint8_t sec, uint8_t ampm);
ErrorStatus RTC_Set_Date(uint8_t year, uint8_t month, uint8_t date, uint8_t week);
void RTC_CLK_Config(void);
void RTC_TimeAndDate_Set(uint32_t UnixTime);
DateTime get_time(void);
#endif
