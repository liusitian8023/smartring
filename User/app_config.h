/*
 * app_config.h —— 应用层全局配置
 * 野火「指南者」STM32F103VET6 + FreeRTOS V10.4.3
 */
#ifndef __APP_CONFIG_H
#define __APP_CONFIG_H

#include "stm32f10x.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"

/* ===== 任务优先级与栈深 ===== */
#define TASK_PRIO_COMMON            ( 2 )   /* 5 个业务任务同优先级 -> 时间片轮转 */
#define TASK_PRIO_APP_MAIN          ( 3 )   /* 主任务创建完子任务后自删 */

#define TASK_STACK_LED              ( 128 )
#define TASK_STACK_BEEP             ( 128 )
#define TASK_STACK_KEY              ( 128 )
#define TASK_STACK_UART             ( 256 )
#define TASK_STACK_DHT11            ( 256 )
#define TASK_STACK_APP_MAIN         ( 256 )

#define BEEP_QUEUE_LEN              ( 8 )
#define LED_QUEUE_LEN               ( 8 )
#define UART_RX_QUEUE_LEN           ( 64 )

/* ===== 任务间消息 ===== */
typedef struct
{
    uint8_t  beep_on;
    uint16_t beep_ms;
} BeepMsg_t;

typedef enum
{
    LED_CMD_BLINK = 0,
    LED_CMD_ON,
    LED_CMD_OFF,
    LED_CMD_TOGGLE
} LedCmd_t;

typedef struct
{
    LedCmd_t cmd;
    uint16_t period_ms;
} LedMsg_t;

typedef struct
{
    uint8_t temperature;
    uint8_t humidity;
    uint8_t valid;
} Dht11Data_t;

/* ===== 通信资源（task.c 中创建） ===== */
extern QueueHandle_t     g_beep_queue;
extern QueueHandle_t     g_led_queue;
extern QueueHandle_t     g_uart_rx_queue;
extern SemaphoreHandle_t g_uart_print_mutex;
extern Dht11Data_t       g_dht11_data;

void AppTaskCreate(void *pvParameters);

#endif /* __APP_CONFIG_H */
