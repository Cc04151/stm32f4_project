#include <bsp_led.h>

void LED_GPIO_config(void)
{
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOF, ENABLE);
	
	GPIO_InitTypeDef GPIO_InitStruct;
	GPIO_InitStruct.GPIO_Mode = GPIO_Mode_OUT;
	GPIO_InitStruct.GPIO_Pin = GPIO_Pin_6|GPIO_Pin_7|GPIO_Pin_8;
  GPIO_InitStruct.GPIO_Speed = GPIO_Speed_2MHz;
  GPIO_InitStruct.GPIO_OType = GPIO_OType_PP;//推挽输出
//  GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_UP; 
	GPIO_Init(GPIOF,&GPIO_InitStruct);
	
	GPIO_SetBits(GPIOF,GPIO_Pin_6);
	GPIO_SetBits(GPIOF,GPIO_Pin_7);
	GPIO_SetBits(GPIOF,GPIO_Pin_8);
	
//	GPIO_ResetBits(GPIOF,GPIO_Pin_6);
//	GPIO_ResetBits(GPIOF,GPIO_Pin_7);
//	GPIO_ResetBits(GPIOF,GPIO_Pin_8);
}

void LED_RED_GPIO_TURN(void)
{
	GPIO_ToggleBits(GPIOF,GPIO_Pin_6);
}
