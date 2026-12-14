#include "bsp_delay.h"

/**
  * @brief  毫秒延时
  * @param  ms: 延时的毫秒数
  * @note   SysTick 时钟源设为 HCLK (= SystemCoreClock)，通过查询 COUNTFLAG
  *         完成延时，无需开启 SysTick 中断。
  */
void Delay_ms(uint32_t ms)
{
    SysTick->CTRL &= ~SysTick_CTRL_ENABLE_Msk;
    SysTick->LOAD  = (SystemCoreClock / 1000UL) - 1UL;
    SysTick->VAL   = 0UL;
    SysTick->CTRL  = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_ENABLE_Msk;

    while (ms-- != 0UL)
    {
        while ((SysTick->CTRL & SysTick_CTRL_COUNTFLAG_Msk) == 0UL)
        {
        }
    }

    SysTick->CTRL &= ~SysTick_CTRL_ENABLE_Msk;
}
