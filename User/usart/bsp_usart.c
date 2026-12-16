/**
 ******************************************************************************
 * @file    bsp_usart.c
 * @brief   USART1 驱动：中断接收，收到一个字符立刻原样发回（Echo）
 *
 * 不使用定时器、不使用轮询等待接收；
 * 发送用 TXE 标志判断，不依赖 SysTick。
 ******************************************************************************
 */

#include "bsp_usart.h"

/* 串口命令队列（环形缓冲） */
volatile uint8_t  g_cmd_buf[USART_CMD_BUF_SIZE];
volatile uint16_t g_cmd_head = 0;
volatile uint16_t g_cmd_tail = 0;

/**
 * @brief 从队列取出一个命令字符
 * @retval 1 = 取到, 0 = 队列空
 */
uint8_t USART_GetCmd(uint8_t *cmd)
{
    if (g_cmd_head == g_cmd_tail)
    {
        return 0;               /* 队列空 */
    }

    *cmd = g_cmd_buf[g_cmd_tail];
    g_cmd_tail = (g_cmd_tail + 1) % USART_CMD_BUF_SIZE;
    return 1;
}

/**
 * @brief 初始化 USART1: PA9(TX) / PA10(RX), 115200-8-N-1, 接收中断
 */
void USART1_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    USART_InitTypeDef USART_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    /* 1. 时钟：USART1、GPIOA、AFIO（引脚复用需要） */
    RCC_APB2PeriphClockCmd(DEBUG_USART_CLK | DEBUG_USART_GPIO_CLK | RCC_APB2Periph_AFIO, ENABLE);

    /* 2. PA9 复用推挽输出 -> TX */
    GPIO_InitStructure.GPIO_Pin   = DEBUG_USART_TX_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(DEBUG_USART_GPIO_PORT, &GPIO_InitStructure);

    /* 3. PA10 浮空输入 -> RX（外部由 CH340G 驱动） */
    GPIO_InitStructure.GPIO_Pin  = DEBUG_USART_RX_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(DEBUG_USART_GPIO_PORT, &GPIO_InitStructure);

    /* 4. USART 参数 */
    USART_InitStructure.USART_BaudRate            = DEBUG_USART_BAUDRATE;
    USART_InitStructure.USART_WordLength          = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits            = USART_StopBits_1;
    USART_InitStructure.USART_Parity              = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode                = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(DEBUG_USART, &USART_InitStructure);

    /* 5. 使能接收中断（收到一个字节就进中断） */
    USART_ITConfig(DEBUG_USART, USART_IT_RXNE, ENABLE);

    /* 6. NVIC */
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);

    NVIC_InitStructure.NVIC_IRQChannel                   = DEBUG_USART_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0x01;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 0x01;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    /* 7. 开启串口 */
    USART_Cmd(DEBUG_USART, ENABLE);
}

/**
 * @brief 发送一个字符
 */
void USART1_SendByte(uint8_t ch)
{
    /* 等待发送寄存器空 */
    while (USART_GetFlagStatus(DEBUG_USART, USART_FLAG_TXE) == RESET)
    {
    }
    USART_SendData(DEBUG_USART, ch);
}

/**
 * @brief 发送字符串
 */
void USART1_SendString(const char *str)
{
    while (*str != '\0')
    {
        USART1_SendByte((uint8_t)*str++);
    }
}

/**
 * @brief USART1 中断服务函数：收到一个字符就原样回发一个字符
 */
void USART1_IRQHandler(void)
{
    uint8_t ch;

    if (USART_GetITStatus(DEBUG_USART, USART_IT_RXNE) != RESET)
    {
        ch = (uint8_t)USART_ReceiveData(DEBUG_USART);   /* 读 DR 会自动清 RXNE */

        /* 入队：只要队列未满就保存，防止 \r\n 等字符把命令挤掉 */
        {
            uint16_t next = (g_cmd_head + 1) % USART_CMD_BUF_SIZE;
            if (next != g_cmd_tail)
            {
                g_cmd_buf[g_cmd_head] = ch;
                g_cmd_head = next;
            }
        }
        USART1_SendByte(ch);                            /* 原样发回 */

        /* 防止溢出错误导致后续接收卡死 */
        if (USART_GetFlagStatus(DEBUG_USART, USART_FLAG_ORE) != RESET)
        {
            (void)USART_ReceiveData(DEBUG_USART);
        }
    }
}
