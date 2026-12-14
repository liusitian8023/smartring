#include "stm32f10x.h"
#include "bsp_beep.h"
#include "bsp_delay.h"

/**
  * @brief  主函数：蜂鸣器循环播放「短短长」提示音
  * @note   BEEP(1) 响，BEEP(0) 静音；BEEP_PlayShortShortLong() 播放短短长
  */
int main(void)
{
    BEEP_GPIO_Config();     /* 初始化 PA8，上电默认静音 */

    while (1)
    {
        BEEP_PlayShortShortLong();   /* 短 - 短 - 长，然后停顿，循环播放 */
    }
}

/*********************************************END OF FILE**********************/
