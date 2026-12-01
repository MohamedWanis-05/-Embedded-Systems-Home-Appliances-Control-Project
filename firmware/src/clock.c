/*
 * clock.c - System clock: 16 MHz crystal -> PLL (400 MHz) / 5 = 80 MHz.
 *
 * The clock is set explicitly here so the firmware behaves the same whether
 * or not the IDE's SystemInit() already changed it (Keil's default does).
 */
#include "tm4c123_regs.h"
#include "drivers.h"
#include "config.h"

void clock_init(void)
{
    uint32_t timeout;

    /* Make sure the main oscillator is running before selecting it. */
    SYSCTL_RCC_R &= ~SYSCTL_RCC_MOSCDIS;
    for (timeout = 100000U; timeout != 0U; timeout--) {
        if (SYSCTL_RIS_R & SYSCTL_RIS_MOSCPUPRIS) {
            break;
        }
    }

    /* 1. Use RCC2 and run from the raw oscillator while the PLL is changed. */
    SYSCTL_RCC2_R |= SYSCTL_RCC2_USERCC2;
    SYSCTL_RCC2_R |= SYSCTL_RCC2_BYPASS2;

    /* 2. Crystal = 16 MHz, source = main oscillator. */
    SYSCTL_RCC_R  = (SYSCTL_RCC_R  & ~SYSCTL_RCC_XTAL_M)    | SYSCTL_RCC_XTAL_16MHZ;
    SYSCTL_RCC2_R = (SYSCTL_RCC2_R & ~SYSCTL_RCC2_OSCSRC2_M) | SYSCTL_RCC2_OSCSRC2_MO;

    /* 3. Power up the PLL. */
    SYSCTL_RCC2_R &= ~SYSCTL_RCC2_PWRDN2;

    /* 4. Divide 400 MHz by (4 + 1) = 80 MHz. */
    SYSCTL_RCC2_R |= SYSCTL_RCC2_DIV400;
    SYSCTL_RCC2_R  = (SYSCTL_RCC2_R & ~SYSCTL_RCC2_SYSDIV2_M) | (4UL << 22);

    /* 5. Wait for lock, then switch over to the PLL. */
    while ((SYSCTL_RIS_R & SYSCTL_RIS_PLLLRIS) == 0U) {
    }
    SYSCTL_RCC2_R &= ~SYSCTL_RCC2_BYPASS2;
}
