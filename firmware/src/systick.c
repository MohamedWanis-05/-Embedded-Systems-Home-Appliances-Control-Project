/*
 * systick.c - 1 ms system tick used for every timed task (debounce,
 * temperature sampling, the 1-second report).
 */
#include "tm4c123_regs.h"
#include "drivers.h"
#include "config.h"

static volatile uint32_t g_ms;

void systick_init(void)
{
    NVIC_ST_CTRL_R    = 0U;                          /* stop while configuring */
    NVIC_ST_RELOAD_R  = (SYSCLK_HZ / 1000UL) - 1UL;  /* 1 ms period */
    NVIC_ST_CURRENT_R = 0U;
    /* Priority 2 (bits 31:29); UART1 stays at the higher priority 1. */
    NVIC_SYS_PRI3_R   = (NVIC_SYS_PRI3_R & 0x1FFFFFFFUL) | (2UL << 29);
    NVIC_ST_CTRL_R    = NVIC_ST_CTRL_CLK_SRC | NVIC_ST_CTRL_INTEN | NVIC_ST_CTRL_ENABLE;
}

uint32_t millis(void)
{
    return g_ms;   /* 32-bit aligned read is atomic on Cortex-M4 */
}

void SysTick_Handler(void)
{
    g_ms++;
}
