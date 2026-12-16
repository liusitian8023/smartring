/**
 ******************************************************************************
 * @file    main.c
 * @brief   Task08: DHT11 温湿度 -> USART1 -> PC（SysTick 精准时基）
 *
 * 硬件（野火"指南者" STM32F103VET6，原理图）:
 *   DHT11 DATA -> PE6 （DHT11/DS18B20 扩展接口，需外接模块，总线要上拉）
 *   USART1     -> PA9(TX)/PA10(RX), 115200-8-N-1, 板载 CH340G 转 USB
 *   KEY1(PA0)  -> 按一次红灯亮 / 再按一次灭
 *   KEY2(PC13) -> 按一次蜂鸣器响 / 再按一次停
 *   SysTick    -> 1ms 精准时基，驱动 DHT11 每 2 秒采样一次
 *
 * 串口输出（野火调试助手：115200 / 8N1 / 不勾十六进制显示）:
 *   ==== Task08 DHT11 -> USART1 -> PC (SysTick timing) ====
 *   Baud: 115200 8-N-1. Sampling DHT11 every 2 seconds.
 *   KEY1 toggles LED, KEY2 toggles BEEP. Type a char to echo.
 *   Temp:29C Humi:16%
 *   Temp:29C Humi:16%
 *   ...（每 2 秒一行；读不到时输出 DHT11 fail:1/2/3/4）
 *
 * 说明:
 *   1. DHT11 数据脚若接在别的 GPIO，只改下面 DHT11_GPIO_PORT/CLK/PIN 三个宏。
 *   2. DHT11 起始信号 20ms 用 SysTick 1ms 时基；微秒级时序用内核 DWT 周期计数器
 *      （精准，不受编译器优化影响）；2 秒采样周期同样基于 SysTick 时基，
 *      非阻塞、按键响应不受影响，全程不占通用定时器。
 *   3. 若一直出现 DHT11 fail:1/2/3（无响应）：确认模块接在 PE6、VCC 接 3V3/5V、
 *      GND 共地，且 DATA 有 4.7K 上拉（本程序另开了 PE6 内部上拉作兜底）。
 *      fail:4（校验错）多为时序偏差或接触不良，可检查接线是否松动。
 ******************************************************************************
 */

#include "stm32f10x.h"
#include "bsp_led.h"
#include "bsp_beep.h"
#include "bsp_key.h"
#include "bsp_usart.h"

/* ---------------- DHT11 引脚配置（原理图：DHT11/DS18B20 接口 = PE6） ---------------- */
#define DHT11_GPIO_PORT      GPIOE
#define DHT11_GPIO_CLK       RCC_APB2Periph_GPIOE
#define DHT11_GPIO_PIN       GPIO_Pin_6

#define DHT11_SAMPLE_MS      2000UL        /* 采样周期：DHT11 规范 >= 2s */
#define DHT11_TIMEOUT_US     10000UL       /* 等待电平超时 10ms，防死循环（DHT11 响应仅 80us） */

/* ---------------- SysTick 1ms 精准时基 ---------------- */
static volatile uint32_t g_tick_ms = 0;

/**
 * @brief SysTick 中断服务函数：每 1ms 自增
 * @note  本工程只有 main.c 参与编译该文件定义了此函数（bsp_delay.c 为查询方式，
 *        bsp_systick.c / stm32f10x_it.c 未加入工程），不会重复定义。
 */
void SysTick_Handler(void)
{
    g_tick_ms++;
}

static void SysTick_Init(void)
{
    /* SystemCoreClock = 72MHz，72000000/1000 = 72000 -> 1ms 一次中断 */
    SysTick_Config(SystemCoreClock / 1000UL);
}

static uint32_t SysTick_GetTick(void)
{
    return g_tick_ms;
}

/* ---------------- 精准微秒延时：基于 Cortex-M3 内核 DWT 周期计数器 ----------------
 * 旧 CMSIS 无 DWT 结构体定义，这里直接操作寄存器地址（Keil5 标准库通用），
 * 不依赖编译器优化等级。72MHz 下 1 tick = 1/72 us，计数精准。
 * 注意：DWT 在关中断期间仍继续计数，适合 DHT11 严格时序。
 */
#define DWT_CTRL_REG     (*(volatile uint32_t *)0xE0001000UL)
#define DWT_CYCCNT_REG   (*(volatile uint32_t *)0xE0001004UL)
#define DEMCR_REG        (*(volatile uint32_t *)0xE000EDFCUL)

static void Delay_us_Init(void)
{
    DEMCR_REG      |= (1UL << 24);   /* DEMCR.TRCENA：使能 DWT 跟踪模块 */
    DWT_CYCCNT_REG  = 0UL;           /* 清零周期计数器 */
    DWT_CTRL_REG   |= 1UL;           /* DWT_CTRL.CYCCNTENA：使能 CYCCNT 计数 */
}

static void Delay_us(uint32_t us)
{
    uint32_t ticks = us * (SystemCoreClock / 1000000UL);
    uint32_t start = DWT_CYCCNT_REG;
    while ((DWT_CYCCNT_REG - start) < ticks)
    {
    }
}

/* ---------------- DHT11 单总线底层 ---------------- */
static void DHT11_Mode_Output(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin   = DHT11_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(DHT11_GPIO_PORT, &GPIO_InitStructure);
}

static void DHT11_Mode_Input(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin  = DHT11_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;     /* 内部上拉，总线空闲为高 */
    GPIO_Init(DHT11_GPIO_PORT, &GPIO_InitStructure);
}

static uint8_t DHT11_ReadBit(void)
{
    return GPIO_ReadInputDataBit(DHT11_GPIO_PORT, DHT11_GPIO_PIN) ? 1U : 0U;
}

static void DHT11_Init(void)
{
    RCC_APB2PeriphClockCmd(DHT11_GPIO_CLK, ENABLE);
    DHT11_Mode_Input();          /* 空闲状态：输入上拉，总线保持高电平 */
}

/**
 * @brief 读取 DHT11 一次，解析出湿度、温度整数
 * @param humi: 输出湿度整数（%RH）
 * @param temp: 输出温度整数（℃）
 * @retval 0 = 成功，其它 = 失败（无响应 / 校验错）
 *
 * 时序依据奥松 DHT11 说明书表 6/7：
 *   起始：主机拉低 18~30ms（取 20ms），释放 10~35us（取 30us）
 *   响应：传感器拉低 83us + 拉高 87us
 *   数据：40bit，每 bit 先低 ~50us，再高 27us(=0) 或 70us(=1)
 *        用 DWT 测量高电平宽度，>=45us 判 1、否则判 0（比固定点采样鲁棒）
 */
static uint8_t DHT11_Read(uint8_t *humi, uint8_t *temp)
{
    uint8_t bytes[5] = {0, 0, 0, 0, 0};
    uint8_t i, j;
    uint32_t t, high_us;

    /* 1. 主机发起始信号：拉低 20ms（必须用 SysTick 精准定时，18~30ms 规范；
     *    软件空循环会因指令周期偏差超过 30ms 上限，导致传感器不响应）
     *    SysTick 已确认正常运行（2 秒周期稳定输出），此处不会卡死。 */
    DHT11_Mode_Output();
    GPIO_ResetBits(DHT11_GPIO_PORT, DHT11_GPIO_PIN);
    t = SysTick_GetTick();
    while ((SysTick_GetTick() - t) < 20UL)
    {
    }
    GPIO_SetBits(DHT11_GPIO_PORT, DHT11_GPIO_PIN);
    DHT11_Mode_Input();
    Delay_us(30UL);              /* 释放总线 30us */

    /* 2~3. 响应与 40bit 数据时序严格，关中断避免 SysTick 打断 */
    __disable_irq();

    /* 等待响应低电平（传感器拉低 83us） */
    t = 0;
    while ((DHT11_ReadBit() == 1U) && (t++ < DHT11_TIMEOUT_US))
    {
        Delay_us(1UL);
    }
    if (t >= DHT11_TIMEOUT_US)
    {
        __enable_irq();
        return 1;                /* 无响应：模块没接好或引脚不对 */
    }

    /* 等待响应高电平（87us） */
    t = 0;
    while ((DHT11_ReadBit() == 0U) && (t++ < DHT11_TIMEOUT_US))
    {
        Delay_us(1UL);
    }
    if (t >= DHT11_TIMEOUT_US)
    {
        __enable_irq();
        return 2;
    }

    /* 等待第一位数据的低电平到来（响应高结束后总线再次拉低） */
    t = 0;
    while ((DHT11_ReadBit() == 1U) && (t++ < DHT11_TIMEOUT_US))
    {
        Delay_us(1UL);
    }
    if (t >= DHT11_TIMEOUT_US)
    {
        __enable_irq();
        return 3;
    }

    /* 逐位读取 40bit：测量高电平宽度（bit0≈27us，bit1≈70us，分界取 45us） */
    for (i = 0; i < 5; i++)
    {
        uint8_t byte = 0;
        for (j = 0; j < 8; j++)
        {
            /* 等本 bit 的 50us 低电平结束、变高 */
            t = 0;
            while ((DHT11_ReadBit() == 0U) && (t++ < DHT11_TIMEOUT_US))
            {
                Delay_us(1UL);
            }
            /* 测量高电平持续了多久（用 DWT 读经过的周期数，精准，不靠循环计数） */
            {
                uint32_t cyc_start, cyc_end;
                __disable_irq();
                cyc_start = DWT_CYCCNT_REG;
                while ((DHT11_ReadBit() == 1U) && ((DWT_CYCCNT_REG - cyc_start) < (200UL * 72UL)))
                {
                }
                cyc_end = DWT_CYCCNT_REG;
                high_us = (cyc_end - cyc_start) / 72UL;  /* 72MHz: 72 周期 = 1us */
            }
            byte <<= 1;
            if (high_us >= 40UL) /* 高电平 >=40us 判为 1，否则为 0 */
            {
                byte |= 0x01U;
            }
        }
        bytes[i] = byte;
    }

    __enable_irq();

    /* 校验：湿度整数+湿度小数+温度整数+温度小数 == 校验字节 */
    if ((uint8_t)(bytes[0] + bytes[1] + bytes[2] + bytes[3]) != bytes[4])
    {
        return 4;                /* 校验失败，舍弃本次数据 */
    }

    *humi = bytes[0];            /* 湿度整数部分 */
    *temp = bytes[2];            /* 温度整数部分（DHT11 温度低字节多为 0） */
    return 0;
}

/* ---------------- 串口发送十进制数（不用 printf，避免额外开销） ---------------- */
static void USART1_SendNum(uint16_t num)
{
    char buf[6];
    uint8_t n = 0;

    if (num == 0U)
    {
        USART1_SendByte((uint8_t)'0');
        return;
    }
    while (num > 0U)
    {
        buf[n++] = (char)('0' + (num % 10U));
        num /= 10U;
    }
    while (n > 0U)
    {
        USART1_SendByte((uint8_t)buf[--n]);
    }
}

int main(void)
{
    uint8_t humi = 0;
    uint8_t temp = 0;
    uint8_t ret = 0;
    uint8_t cmd = 0;
    uint8_t led_state = 0;
    uint8_t beep_state = 0;
    uint32_t last_sample;

    LED_Init();                  /* PB5/PB0/PB1 推挽输出，默认全灭 */
    BEEP_Init();                 /* PA8 推挽输出，默认静音 */
    USART1_Init();               /* USART1 115200 + 接收中断回显 */
    KEY_Init();                  /* PA0/PC13 EXTI 上升沿中断 */
    DHT11_Init();                /* PE6 单总线 */
    SysTick_Init();              /* SysTick 1ms 精准时基 */
    Delay_us_Init();             /* DWT 微秒延时，DHT11 严格时序必须用 */

    /* 上电标题（与截图一致） */
    USART1_SendString("\r\n==== Task08 DHT11 -> USART1 -> PC (SysTick timing) ====\r\n");
    USART1_SendString("Baud: 115200 8-N-1. Sampling DHT11 every 2 seconds.\r\n");
    USART1_SendString("KEY1 toggles LED, KEY2 toggles BEEP. Type a char to echo.\r\n");

    last_sample = SysTick_GetTick();

    while (1)
    {
        /* 每 2 秒采样并输出一行（SysTick 精准时基，非阻塞） */
        if ((SysTick_GetTick() - last_sample) >= DHT11_SAMPLE_MS)
        {
            last_sample = SysTick_GetTick();

            ret = DHT11_Read(&humi, &temp);
            if (ret == 0U)
            {
                USART1_SendString("Temp:");
                USART1_SendNum(temp);
                USART1_SendString("C Humi:");
                USART1_SendNum(humi);
                USART1_SendString("%\r\n");
            }
            else
            {
                /* 失败时打印错误码：1/2/3=无响应，4=校验错 */
                USART1_SendString("DHT11 fail:");
                USART1_SendNum(ret);
                USART1_SendString("\r\n");
            }
        }

        /* K1：翻转红灯 */
        if (KEY1_GetEvent() != 0U)
        {
            led_state = (uint8_t)!led_state;
            if (led_state != 0U)
            {
                LED_SetColor(LED_COLOR_RED);
            }
            else
            {
                LED_AllOff();
            }
        }

        /* K2：翻转蜂鸣器 */
        if (KEY2_GetEvent() != 0U)
        {
            beep_state = (uint8_t)!beep_state;
            BEEP_Set(beep_state);
        }

        /* 串口字符命令（回显在中断里已完成）：1 红灯亮 2 红灯灭 3 响 4 停 */
        if (USART_GetCmd(&cmd) != 0U)
        {
            switch (cmd)
            {
                case '1':
                    LED_SetColor(LED_COLOR_RED);
                    led_state = 1;
                    break;
                case '2':
                    LED_AllOff();
                    led_state = 0;
                    break;
                case '3':
                    BEEP_On();
                    beep_state = 1;
                    break;
                case '4':
                    BEEP_Off();
                    beep_state = 0;
                    break;
                default:
                    break;       /* 其它字符只回显，不动作 */
            }
        }
    }
}
