/*
 * dht11_task.c —— 原 main.c 中 DHT11 逻辑改造为独立 FreeRTOS 任务
 * 精确时序沿用原版 DWT 周期计数器方法（PE6，72MHz）。
 * 20ms 起始低电平用 vTaskDelay 会让出 CPU（期间中断/DWT 照常运行），
 * 之后 40bit 读取关中断以保证严格时序（约 5ms，可接受）。
 */
#include "dht11_task.h"
#include "FreeRTOS.h"
#include "task.h"
#include "uart_task.h"

#define DHT11_SAMPLE_MS   2000UL
#define DHT11_TIMEOUT_US  10000UL

#define DWT_CTRL_REG   (*(volatile uint32_t *)0xE0001000UL)
#define DWT_CYCCNT_REG (*(volatile uint32_t *)0xE0001004UL)
#define DEMCR_REG      (*(volatile uint32_t *)0xE000EDFCUL)

static void Delay_us_Init(void)
{
    DEMCR_REG      |= (1UL << 24);
    DWT_CYCCNT_REG  = 0UL;
    DWT_CTRL_REG   |= 1UL;
}

static void Delay_us(uint32_t us)
{
    uint32_t ticks = us * (SystemCoreClock / 1000000UL);
    uint32_t start = DWT_CYCCNT_REG;
    while ((DWT_CYCCNT_REG - start) < ticks) { }
}

static void DHT11_Mode_Output(void)
{
    GPIO_InitTypeDef g;
    g.GPIO_Pin   = DHT11_GPIO_PIN;
    g.GPIO_Mode  = GPIO_Mode_Out_PP;
    g.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(DHT11_GPIO_PORT, &g);
}

static void DHT11_Mode_Input(void)
{
    GPIO_InitTypeDef g;
    g.GPIO_Pin  = DHT11_GPIO_PIN;
    g.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(DHT11_GPIO_PORT, &g);
}

static uint8_t DHT11_ReadBit(void)
{
    return DHT11_READ() ? 1U : 0U;
}

void DHT11_Init(void)
{
    RCC_APB2PeriphClockCmd(DHT11_GPIO_CLK, ENABLE);
    DHT11_Mode_Input();
    Delay_us_Init();
}

uint8_t DHT11_Read(uint8_t *humi, uint8_t *temp)
{
    uint8_t bytes[5] = {0}, i, j;
    uint32_t t, cyc_start, cyc_end, high_us;

    /* 起始信号：拉低 20ms —— 用 FreeRTOS 延时让出 CPU（DWT 仍在计数） */
    DHT11_Mode_Output();
    GPIO_ResetBits(DHT11_GPIO_PORT, DHT11_GPIO_PIN);
    vTaskDelay(pdMS_TO_TICKS(20));
    GPIO_SetBits(DHT11_GPIO_PORT, DHT11_GPIO_PIN);
    DHT11_Mode_Input();
    Delay_us(30);

    taskDISABLE_INTERRUPTS();   /* 40bit 读取期间关中断，保证时序 */

    t = 0;
    while ((DHT11_ReadBit() == 1U) && (t++ < DHT11_TIMEOUT_US)) Delay_us(1);
    if (t >= DHT11_TIMEOUT_US) { taskENABLE_INTERRUPTS(); return 1; }

    t = 0;
    while ((DHT11_ReadBit() == 0U) && (t++ < DHT11_TIMEOUT_US)) Delay_us(1);
    if (t >= DHT11_TIMEOUT_US) { taskENABLE_INTERRUPTS(); return 2; }

    t = 0;
    while ((DHT11_ReadBit() == 1U) && (t++ < DHT11_TIMEOUT_US)) Delay_us(1);
    if (t >= DHT11_TIMEOUT_US) { taskENABLE_INTERRUPTS(); return 3; }

    for (i = 0; i < 5; i++)
    {
        uint8_t byte = 0;
        for (j = 0; j < 8; j++)
        {
            t = 0;
            while ((DHT11_ReadBit() == 0U) && (t++ < DHT11_TIMEOUT_US)) Delay_us(1);
            cyc_start = DWT_CYCCNT_REG;
            while ((DHT11_ReadBit() == 1U) && ((DWT_CYCCNT_REG - cyc_start) < (200UL * 72UL))) { }
            cyc_end = DWT_CYCCNT_REG;
            high_us = (cyc_end - cyc_start) / 72UL;
            byte <<= 1;
            if (high_us >= 40UL) byte |= 0x01U;
        }
        bytes[i] = byte;
    }

    taskENABLE_INTERRUPTS();

    if ((uint8_t)(bytes[0] + bytes[1] + bytes[2] + bytes[3]) != bytes[4])
        return 4;

    *humi = bytes[0];
    *temp = bytes[2];
    return 0;
}

void DHT11Task(void *pvParameters)
{
    uint8_t humi = 0, temp = 0, ret;
    uint8_t err_cnt = 0;

    (void)pvParameters;

    while (1)
    {
        ret = DHT11_Read(&humi, &temp);
        if (ret == 0U)
        {
            g_dht11_data.humidity    = humi;
            g_dht11_data.temperature = temp;
            g_dht11_data.valid       = 1;
            USART1_Printf("Temp:%dC Humi:%d%%\r\n", (int)temp, (int)humi);
            err_cnt = 0;
        }
        else
        {
            g_dht11_data.valid = 0;
            if (++err_cnt >= 3)
            {
                USART1_Printf("DHT11 fail:%d\r\n", (int)ret);
                err_cnt = 0;
            }
        }

        vTaskDelay(pdMS_TO_TICKS(DHT11_SAMPLE_MS));  /* 2s 采样周期，期间任务挂起 */
    }
}
