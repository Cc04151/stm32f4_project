#ifndef _PHY_H_
#define _PHY_H_

#include "stm32f4xx.h"
#include "stm32f4xx_conf.h"

#include "stm32f4x7_eth.h"
#include "stm32f4x7_eth_conf.h"

#define PHY_ADDR 0x00
#define PHY_LINKED_STATUS (1<<2)

void phy_init(void);
int ETH_PHY_Init(void);
int ETH_PHY_updata(void);
#if (PHY==LAN8720)


static inline uint32_t lan8720_get_speed()
{
	return ((ETH_ReadPHYRegister(PHY_ADDR,PHY_SR)&0x1C) >> 2);
}	


#endif

#endif
