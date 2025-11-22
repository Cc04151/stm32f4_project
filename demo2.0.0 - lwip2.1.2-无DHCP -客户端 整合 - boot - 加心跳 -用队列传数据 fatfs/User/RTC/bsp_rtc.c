#include <bsp_rtc.h>


ErrorStatus RTC_Set_Time(uint8_t hour, uint8_t min, uint8_t sec, uint8_t ampm)
{
	RTC_TimeTypeDef RTC_TimeTypeInitStructure;
 
	RTC_TimeTypeInitStructure.RTC_Hours = hour;
	RTC_TimeTypeInitStructure.RTC_Minutes = min;
	RTC_TimeTypeInitStructure.RTC_Seconds = sec;
	RTC_TimeTypeInitStructure.RTC_H12 = ampm;
 
	return RTC_SetTime(RTC_Format_BIN, &RTC_TimeTypeInitStructure);
}


ErrorStatus RTC_Set_Date(uint8_t year, uint8_t month, uint8_t date, uint8_t week)
{
	// year 1970 month 1-12 date 1-31 week:1-7
	RTC_DateTypeDef RTC_DateTypeInitStructure;
	RTC_DateTypeInitStructure.RTC_Date = date;
	RTC_DateTypeInitStructure.RTC_Month = month;
	RTC_DateTypeInitStructure.RTC_WeekDay = week;  //1-7
	RTC_DateTypeInitStructure.RTC_Year = year;
	return RTC_SetDate(RTC_Format_BIN, &RTC_DateTypeInitStructure);
}

/*[..] 在重置后，备份域（实时钟注册器、实时钟备份数据注册器和备份SRAM）受到保护，
以防止可能的不必要的写访问。
[..] 要启用对RTC域和RTC注册器的访问，请按如下步骤进行：
( ) 使用RCC_APB1PeriphClockCmd()函数启用电源控制器（PWR）APB1接口时钟。
( ) 使用PWR_BackupAccessCmd()函数启用对RTC域的访问。
( ) 使用RCC_RTCCLKConfig()函数选择RTC时钟源。
( ) 使用RCC_RTCCLKCmd()函数启用RTC时钟。*/
void RTC_CLK_Config(void)
{
	RTC_InitTypeDef RTC_InitStructure;
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_PWR,ENABLE);
	
	PWR_BackupAccessCmd(ENABLE);
	#if RTC_USE_LSI
	RCC_LSICmd(ENABLE);
	while(RCC_GetFlagStatus(RCC_FLAG_LSIRDY) != SET){};
	RCC_RTCCLKConfig(RCC_RTCCLKSource_LSI);
	
	#else
	RCC_LSEConfig(RCC_LSE_ON);
	while(RCC_GetFlagStatus(RCC_FLAG_LSERDY) != SET){};
	RCC_RTCCLKConfig(RCC_RTCCLKSource_LSE);
	#endif
	RCC_RTCCLKCmd(ENABLE);
	RTC_WaitForSynchro();
	RTC_InitStructure.RTC_HourFormat = RTC_HourFormat_24;  
	RTC_InitStructure.RTC_AsynchPrediv = 0x7F; 
	RTC_InitStructure.RTC_SynchPrediv = 0xFF; 
	if(RTC_Init(&RTC_InitStructure) != ERROR)
		printf("[RTC] init successs\r\n");
	else
		printf("[RTC] init fail\r\n");
	
	RTC_Set_Time(0, 0, 0, RTC_H12_AM); // 设置时间,23 点 59 分 56 秒
	RTC_Set_Date(0, 1, 1, 1);		  // 设置日期,14 年 5 月 5 日星期 1
	RTC_WriteBackupRegister(RTC_BKP_DRX, RTC_BKP_DATA);
}

void RTC_TimeAndDate_Set(uint32_t UnixTime)
{
	struct tm *time;
	uint16_t year;
  uint8_t month, day, week, hour, minute, second;
	time_t timestamp = UnixTime - SEVENTY_YEARS;
	    /* 北京时间补偿 */
    timestamp += 8*60*60;
	/* 调用系统函数 */
  time = localtime(&timestamp);

	year = time->tm_year;   /* 自1900年算起 */
	month = time->tm_mon;   /* 从1月算起，范围0-11 */
	week = time->tm_wday;   /* 从周末算起，范围0-6 */
	day = time->tm_mday;    /* 日: 1-31 */
	hour = time->tm_hour;   /* 小时:0-23点,UTC+0时间 */
	minute = time->tm_min;  /* 分钟:0-59 */
	second = time->tm_sec;  /* 0-60，偶尔出现的闰秒 */
	
	/* 时间校正 */
	year -= 100; //stm32以2000计算、实际计算时间为1900开始
	month += 1;
	week += 1;
	printf("[year]:%d",year);
	RTC_Set_Time(hour, minute, second, RTC_H12_AM); // 设置时间,23 点 59 分 56 秒
	RTC_Set_Date(year, month, day, week);		  // 设置日期,14 年 5 月 5 日星期 1
	RTC_WriteBackupRegister(RTC_BKP_DRX, RTC_BKP_DATA);
}

void RTC_AlarmSet(uint32_t RTC_Alarm_X,uint8_t hour, uint8_t min, uint8_t sec, uint8_t ampm)
{
	NVIC_InitTypeDef  NVIC_InitStructure;
	EXTI_InitTypeDef EXTI_InitStructure;		 // 定义外部中断线结构体
	RTC_AlarmTypeDef RTC_AlarmTypeInitStructure; // 定义RTC闹钟结构体
	RTC_TimeTypeDef  RTC_TimeTypeInitStructure;	 // 定义RTC时间结构体
	uint32_t RTC_FLAG_ALRXF=RTC_FLAG_ALRAF;
	uint32_t RTC_IT_ALRX = RTC_IT_ALRA;
	
	EXTI_InitStructure.EXTI_Line = EXTI_Line17;
	EXTI_InitStructure.EXTI_Mode = EXTI_Mode_Interrupt; //配置为中断，能够即时响应 ，事件是在合适和时候处理
	EXTI_InitStructure.EXTI_LineCmd = ENABLE;
	EXTI_InitStructure.EXTI_Trigger =EXTI_Trigger_Rising;
	
	EXTI_Init(&EXTI_InitStructure);
	
	    /* 使能RTC闹钟中断 */
	NVIC_InitStructure.NVIC_IRQChannel = RTC_Alarm_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_Init(&NVIC_InitStructure);
	
	RTC_AlarmCmd(RTC_Alarm_X, DISABLE);
	RTC_TimeTypeInitStructure.RTC_H12 = RTC_HourFormat_24;
	RTC_TimeTypeInitStructure.RTC_Hours =  hour;
	RTC_TimeTypeInitStructure.RTC_Minutes = min;
	RTC_TimeTypeInitStructure.RTC_Seconds = sec;
	RTC_AlarmTypeInitStructure.RTC_AlarmTime = RTC_TimeTypeInitStructure;
	RTC_AlarmTypeInitStructure.RTC_AlarmMask =  RTC_AlarmMask_None;//有关置位0有关置为1
	RTC_AlarmTypeInitStructure.RTC_AlarmDateWeekDaySel = RTC_AlarmDateWeekDaySel_Date;
	RTC_AlarmTypeInitStructure.RTC_AlarmDateWeekDay = 1;
	RTC_SetAlarm(RTC_Format_BIN, RTC_Alarm_X, &RTC_AlarmTypeInitStructure);
	if(RTC_Alarm_X == RTC_Alarm_A)
	{
		RTC_FLAG_ALRXF = RTC_FLAG_ALRAF;
		RTC_IT_ALRX = RTC_IT_ALRA;
	}
	else
	{
		RTC_FLAG_ALRXF =RTC_FLAG_ALRBF;
		RTC_IT_ALRX = RTC_IT_ALRB;
	}
	RTC_ClearFlag(RTC_FLAG_ALRXF);	 // 清除RTC闹钟A的标志
	EXTI_ClearITPendingBit(EXTI_Line17); // 清除LINE17上的中断标志位
 
	RTC_ITConfig(RTC_IT_ALRX, ENABLE); // 开启闹钟A中断
	RTC_AlarmCmd(RTC_Alarm_X, ENABLE); // 开启闹钟A
}

// 闹钟中断服务函数
void RTC_Alarm_IRQHandler(void)
{
    if (RTC_GetITStatus(RTC_IT_ALRA) != RESET) {
        RTC_ClearITPendingBit(RTC_IT_ALRA);
        EXTI_ClearITPendingBit(EXTI_Line17);
    }
		if (RTC_GetITStatus(RTC_IT_ALRB) != RESET) {
		RTC_ClearITPendingBit(RTC_IT_ALRA);
		EXTI_ClearITPendingBit(EXTI_Line17);
    }
    /* 闹钟时间到，蜂鸣器响 */
    printf("Alarm callback\r\n");
}

DateTime get_time(void)
{
    RTC_TimeTypeDef RTC_TimeStruct;
    RTC_DateTypeDef RTC_DateStruct;
    DateTime time;
    
    RTC_GetTime(RTC_Format_BCD, &RTC_TimeStruct);
    RTC_GetDate(RTC_Format_BCD, &RTC_DateStruct);
    
    time.year = RTC_DateStruct.RTC_Year;
    time.month = RTC_DateStruct.RTC_Month;
    time.date = RTC_DateStruct.RTC_Date;
    time.hour = RTC_TimeStruct.RTC_Hours;
    time.min = RTC_TimeStruct.RTC_Minutes;
    time.sec = RTC_TimeStruct.RTC_Seconds;
    
    return time;
}

