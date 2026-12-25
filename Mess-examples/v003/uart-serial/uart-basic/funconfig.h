#ifndef _FUNCONFIG_H
#define _FUNCONFIG_H

#define CH32V003 1

// #define POLLING_TICKS_USE_UART 1 // 1: printf via USART1; 0: printf via debug interface

#if POLLING_TICKS_USE_UART
#define FUNCONF_USE_DEBUGPRINTF 0
#define FUNCONF_USE_UARTPRINTF 1
#else
#define FUNCONF_USE_DEBUGPRINTF 1
#define FUNCONF_USE_UARTPRINTF 0
#endif
#define FUNCONF_SYSTICK_USE_HCLK 1

#endif
