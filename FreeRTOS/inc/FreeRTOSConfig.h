/*
 * FreeRTOSConfig.h
 * ----------------------------------------------------------------------------
 * 组件来源：FreeRTOS Kernel (https://www.freertos.org)
 * 开源协议：MIT License —— 允许商用、修改、闭源，但需在产品/文档中保留版权声明。
 *
 * 【关键改动点 1】本文件是裸机工程迁移到 FreeRTOS 的核心配置：
 *   - configUSE_PREEMPTION = 1  -> 固定优先级 + 抢占式调度
 *   - configUSE_TIME_SLICING = 1 -> 同优先级任务时间片轮转
 *   - configTICK_RATE_HZ = 100   -> SysTick 10ms 一次节拍（默认时间片 10ms）
 *   - 所有业务任务在 task.c 中统一使用同一优先级 TASK_PRIO_COMMON
 * ----------------------------------------------------------------------------
 */

#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

/* 与芯片相关的时钟定义：使用标准外设库 SystemCoreClock（72MHz） */
#include "stm32f10x.h"

/* ---------- 调度策略 ---------- */
#define configUSE_PREEMPTION                    1       /* 1=抢占式调度器 */
#define configUSE_TIME_SLICING                  1       /* 1=同优先级时间片轮转 */
#define configUSE_IDLE_HOOK                     0
#define configUSE_TICK_HOOK                     0
#define configIDLE_SHOULD_YIELD                 1       /* 空闲任务主动让出CPU给同优先级应用任务 */

/* ---------- 时钟与节拍 ---------- */
#define configCPU_CLOCK_HZ                      ( SystemCoreClock )   /* 72000000 */
#define configTICK_RATE_HZ                      ( ( TickType_t ) 100 )/* 100Hz -> 1 tick = 10ms */

/* ---------- 任务与内存 ---------- */
#define configMAX_PRIORITIES                    ( 5 )
#define configMINIMAL_STACK_SIZE                ( ( unsigned short ) 128 )  /* 单位：字(4字节) */
#define configTOTAL_HEAP_SIZE                   ( ( size_t ) ( 12 * 1024 ) )/* heap_4.c 动态内存池 */
#define configMAX_TASK_NAME_LEN                 ( 16 )
#define configUSE_16_BIT_TICKS                  0       /* 32位节拍计数，最大延时约49天 */

/* ---------- 内核功能裁剪（按需开启） ---------- */
#define configUSE_MUTEXES                       1
#define configUSE_RECURSIVE_MUTEXES             0
#define configUSE_COUNTING_SEMAPHORES           0
#define configUSE_QUEUE_SETS                    0
#define configUSE_TRACE_FACILITY                0
#define configSUPPORT_STATIC_ALLOCATION         0
#define configSUPPORT_DYNAMIC_ALLOCATION        1

/* ---------- 运行检查（调试期建议开启） ---------- */
#define configCHECK_FOR_STACK_OVERFLOW           2       /* 栈溢出钩子 vApplicationStackOverflowHook */
#define configUSE_MALLOC_FAILED_HOOK            1       /* 内存申请失败钩子 vApplicationMallocFailedHook */

/* ---------- 软件定时器（本例未使用，保留默认配置） ---------- */
#define configUSE_TIMERS                        1
#define configTIMER_TASK_PRIORITY               ( 3 )
#define configTIMER_QUEUE_LENGTH                10
#define configTIMER_TASK_STACK_DEPTH            ( configMINIMAL_STACK_SIZE )

/* ---------- 需要编译进内核的 API（不定义会链接报 Undefined symbol） ---------- */
#define INCLUDE_vTaskDelay                      1
#define INCLUDE_vTaskDelete                     1
#define INCLUDE_vTaskSuspend                    1
#define INCLUDE_xTaskGetSchedulerState          1
#define INCLUDE_vTaskPrioritySet                0
#define INCLUDE_uxTaskPriorityGet               0
#define INCLUDE_xTaskGetCurrentTaskHandle       0
#define INCLUDE_xTaskGetIdleTaskHandle          0
#define INCLUDE_eTaskGetState                   0
#define INCLUDE_xTimerPendFunctionCall          0

/* ---------- Cortex-M3 中断优先级（STM32F10x：4位抢占优先级） ---------- */
#define configPRIO_BITS                         4
#define configLIBRARY_LOWEST_INTERRUPT_PRIORITY          15
#define configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY    5
#define configKERNEL_INTERRUPT_PRIORITY \
        ( configLIBRARY_LOWEST_INTERRUPT_PRIORITY << ( 8 - configPRIO_BITS ) )
#define configMAX_SYSCALL_INTERRUPT_PRIORITY \
        ( configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY << ( 8 - configPRIO_BITS ) )

/* ---------- 将 FreeRTOS 中断处理函数映射到启动文件向量表 ---------- */
#define vPortSVCHandler         SVC_Handler
#define xPortPendSVHandler      PendSV_Handler
#define xPortSysTickHandler     SysTick_Handler

/* 断言：开发期打开，发布可注释掉 */
#define configASSERT( x )   if( ( x ) == 0 ) { taskDISABLE_INTERRUPTS(); for( ;; ); }

#endif /* FREERTOS_CONFIG_H */
