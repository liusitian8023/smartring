#ifndef __BSP_DELAY_H
#define __BSP_DELAY_H

#include "stm32f10x.h"

/**
  * @brief  毫秒延时（基于 SysTick 查询 COUNTFLAG，不占用 SysTick 中断）
  * @param  ms: 延时的毫秒数
  */
void Delay_ms(uint32_t ms);

#endif /* __BSP_DELAY_H */
