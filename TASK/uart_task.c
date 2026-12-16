/*
 * uart_task.c —— 原 bsp_usart.c 改造为独立 FreeRTOS 任务
 * 中断只入队（xQueueSendFromISR），命令解析放到 UartTask 任务里。
 * 保留原裸机版串口命令：1=红灯亮 2=红灯灭 3=响 4=停；
 * 另兼容 help / led / beep / dht 字符串命令。
 */
#include "uart_task.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include <stdarg.h>

void USART1_Init(uint32_t baudrate)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    USART_InitTypeDef USART_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    RCC_APB2PeriphClockCmd(DEBUG_USART_CLK | DEBUG_USART_GPIO_CLK | RCC_APB2Periph_AFIO, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = DEBUG_USART_TX_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(DEBUG_USART_GPIO_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin  = DEBUG_USART_RX_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(DEBUG_USART_GPIO_PORT, &GPIO_InitStructure);

    USART_InitStructure.USART_BaudRate            = baudrate;
    USART_InitStructure.USART_WordLength          = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits            = USART_StopBits_1;
    USART_InitStructure.USART_Parity              = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode                = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(DEBUG_USART, &USART_InitStructure);

    /* 优先级 6 >= configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY(5)，可在 ISR 调用 FreeRTOS API */
    NVIC_InitStructure.NVIC_IRQChannel                   = DEBUG_USART_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 6;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    USART_ITConfig(DEBUG_USART, USART_IT_RXNE, ENABLE);
    USART_Cmd(DEBUG_USART, ENABLE);
}

void USART1_SendByte(uint8_t ch)
{
    while (USART_GetFlagStatus(DEBUG_USART, USART_FLAG_TXE) == RESET);
    USART_SendData(DEBUG_USART, ch);
}

void USART1_SendString(const char *str)
{
    while (*str) USART1_SendByte((uint8_t)*str++);
}

/* 轻量打印：支持 %d %u %s %% ，自带互斥锁，多任务共用串口不串字符 */
void USART1_Printf(const char *fmt, ...)
{
    va_list ap;
    const char *p = fmt;

    xSemaphoreTake(g_uart_print_mutex, portMAX_DELAY);

    va_start(ap, fmt);
    while (*p)
    {
        if (*p != '%')
        {
            USART1_SendByte((uint8_t)*p++);
            continue;
        }
        p++;
        if (*p == 'd' || *p == 'u')
        {
            int val = va_arg(ap, int);
            char buf[12];
            uint8_t n = 0;
            uint8_t neg = 0;
            unsigned int v;

            if (val < 0) { neg = 1; v = (unsigned int)(-val); }
            else v = (unsigned int)val;

            if (v == 0) buf[n++] = '0';
            while (v) { buf[n++] = (char)('0' + (v % 10)); v /= 10; }
            if (neg) USART1_SendByte((uint8_t)'-');
            while (n) USART1_SendByte((uint8_t)buf[--n]);
            p++;
        }
        else if (*p == 's')
        {
            char *s = va_arg(ap, char *);
            if (s) USART1_SendString(s);
            p++;
        }
        else if (*p == '%')
        {
            USART1_SendByte((uint8_t)'%');
            p++;
        }
        else if (*p == '\0')
        {
            break;
        }
        else
        {
            USART1_SendByte((uint8_t)*p++);
        }
    }
    va_end(ap);

    xSemaphoreGive(g_uart_print_mutex);
}

/* 串口接收中断：只入队 + 回显，不做业务解析 */
void USART1_IRQHandler(void)
{
    uint8_t data;
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;

    if (USART_GetITStatus(DEBUG_USART, USART_IT_RXNE) != RESET)
    {
        data = (uint8_t)USART_ReceiveData(DEBUG_USART);
        xQueueSendFromISR(g_uart_rx_queue, &data, &xHigherPriorityTaskWoken);
        USART1_SendByte(data);   /* 保留原版回显 */
    }
    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}

/* 命令解析（任务上下文，不在中断里做）—— 单字符即时响应，与原裸机版行为一致 */
static void Uart_ProcessCmd(char c)
{
    if (c == '1')   /* 兼容原裸机命令 */
    {
        LedMsg_t msg = { LED_CMD_ON, 0 };
        xQueueSend(g_led_queue, &msg, 0);
    }
    else if (c == '2')
    {
        LedMsg_t msg = { LED_CMD_OFF, 0 };
        xQueueSend(g_led_queue, &msg, 0);
    }
    else if (c == '3')
    {
        BeepMsg_t msg = { pdTRUE, 0 };
        xQueueSend(g_beep_queue, &msg, 0);
    }
    else if (c == '4')
    {
        BeepMsg_t msg = { pdFALSE, 0 };
        xQueueSend(g_beep_queue, &msg, 0);
    }
    else if (c == 'd' || c == 'D')
    {
        USART1_Printf("\r\n[DHT11] Temp:%dC Hum:%d%%\r\n",
                      (int)g_dht11_data.temperature, (int)g_dht11_data.humidity);
    }
    else if (c == 'h' || c == 'H')
    {
        USART1_Printf("\r\n[CMD] 1=LED on  2=LED off  3=BEEP on  4=BEEP off  d=DHT11\r\n");
    }
}

void UartTask(void *pvParameters)
{
    uint8_t ch;

    (void)pvParameters;
    USART1_Printf("\r\n==== FreeRTOS MultiTask (V10.4.3) Ready ====\r\n");
    USART1_Printf("Cmd: 1=LED on 2=LED off 3=BEEP on 4=BEEP off d=DHT11 h=help\r\n");

    while (1)
    {
        if (xQueueReceive(g_uart_rx_queue, &ch, portMAX_DELAY) == pdTRUE)
        {
            /* 与原裸机版一致：收到一个字符立即解析，不需要按回车 */
            if (ch != '\r' && ch != '\n')
            {
                Uart_ProcessCmd((char)ch);
            }
        }
    }
}
