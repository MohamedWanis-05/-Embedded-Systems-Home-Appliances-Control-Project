/*
 * tm4c123_regs.h - Minimal register map for the TM4C123GH6PM.
 *
 * Only the registers this project uses are defined, so the firmware does not
 * depend on TivaWare or on the vendor header. Addresses and bit positions are
 * taken from the TM4C123GH6PM datasheet (SPMS376E).
 */
#ifndef TM4C123_REGS_H
#define TM4C123_REGS_H

#include <stdint.h>

#define REG32(addr) (*((volatile uint32_t *)(addr)))

/* ------------------------------------------------------------------------ */
/* System control                                                           */
/* ------------------------------------------------------------------------ */
#define SYSCTL_BASE         0x400FE000UL
#define SYSCTL_RIS_R        REG32(SYSCTL_BASE + 0x050)
#define SYSCTL_RCC_R        REG32(SYSCTL_BASE + 0x060)
#define SYSCTL_RCC2_R       REG32(SYSCTL_BASE + 0x070)
#define SYSCTL_RCGCGPIO_R   REG32(SYSCTL_BASE + 0x608)
#define SYSCTL_RCGCUART_R   REG32(SYSCTL_BASE + 0x618)
#define SYSCTL_RCGCADC_R    REG32(SYSCTL_BASE + 0x638)
#define SYSCTL_PRGPIO_R     REG32(SYSCTL_BASE + 0xA08)
#define SYSCTL_PRUART_R     REG32(SYSCTL_BASE + 0xA18)
#define SYSCTL_PRADC_R      REG32(SYSCTL_BASE + 0xA38)

#define SYSCTL_RIS_PLLLRIS      (1UL << 6)
#define SYSCTL_RIS_MOSCPUPRIS   (1UL << 8)

#define SYSCTL_RCC_MOSCDIS      (1UL << 0)
#define SYSCTL_RCC_XTAL_M       (0x1FUL << 6)
#define SYSCTL_RCC_XTAL_16MHZ   (0x15UL << 6)
#define SYSCTL_RCC_USESYSDIV    (1UL << 22)

#define SYSCTL_RCC2_USERCC2     (1UL << 31)
#define SYSCTL_RCC2_DIV400      (1UL << 30)
#define SYSCTL_RCC2_SYSDIV2_M   (0x7FUL << 22)   /* SYSDIV2 + SYSDIV2LSB */
#define SYSCTL_RCC2_PWRDN2      (1UL << 13)
#define SYSCTL_RCC2_BYPASS2     (1UL << 11)
#define SYSCTL_RCC2_OSCSRC2_M   (0x7UL << 4)
#define SYSCTL_RCC2_OSCSRC2_MO  (0x0UL << 4)

#define SYSCTL_GPIO_A   (1UL << 0)
#define SYSCTL_GPIO_B   (1UL << 1)
#define SYSCTL_GPIO_E   (1UL << 4)
#define SYSCTL_UART1    (1UL << 1)
#define SYSCTL_ADC0     (1UL << 0)

/* ------------------------------------------------------------------------ */
/* GPIO (APB aperture)                                                      */
/* ------------------------------------------------------------------------ */
#define GPIO_PORTA_BASE     0x40004000UL
#define GPIO_PORTB_BASE     0x40005000UL
#define GPIO_PORTE_BASE     0x40024000UL

/* DATA is address-masked: offset (mask << 2) touches only the bits in mask. */
#define GPIO_DATA_BITS(base, mask) REG32((base) + ((uint32_t)(mask) << 2))
#define GPIO_DIR(base)      REG32((base) + 0x400)
#define GPIO_AFSEL(base)    REG32((base) + 0x420)
#define GPIO_DR2R(base)     REG32((base) + 0x500)
#define GPIO_PUR(base)      REG32((base) + 0x510)
#define GPIO_PDR(base)      REG32((base) + 0x514)
#define GPIO_DEN(base)      REG32((base) + 0x51C)
#define GPIO_AMSEL(base)    REG32((base) + 0x528)
#define GPIO_PCTL(base)     REG32((base) + 0x52C)

/* ------------------------------------------------------------------------ */
/* UART1                                                                    */
/* ------------------------------------------------------------------------ */
#define UART1_BASE          0x4000D000UL
#define UART_DR(base)       REG32((base) + 0x000)
#define UART_ECR(base)      REG32((base) + 0x004)
#define UART_FR(base)       REG32((base) + 0x018)
#define UART_IBRD(base)     REG32((base) + 0x024)
#define UART_FBRD(base)     REG32((base) + 0x028)
#define UART_LCRH(base)     REG32((base) + 0x02C)
#define UART_CTL(base)      REG32((base) + 0x030)
#define UART_IFLS(base)     REG32((base) + 0x034)
#define UART_IM(base)       REG32((base) + 0x038)
#define UART_MIS(base)      REG32((base) + 0x040)
#define UART_ICR(base)      REG32((base) + 0x044)
#define UART_CC(base)       REG32((base) + 0xFC8)

#define UART_FR_TXFF        (1UL << 5)
#define UART_FR_RXFE        (1UL << 4)
#define UART_FR_BUSY        (1UL << 3)
#define UART_LCRH_WLEN_8    (0x3UL << 5)
#define UART_LCRH_FEN       (1UL << 4)
#define UART_CTL_UARTEN     (1UL << 0)
#define UART_CTL_TXE        (1UL << 8)
#define UART_CTL_RXE        (1UL << 9)
#define UART_INT_RX         (1UL << 4)
#define UART_INT_TX         (1UL << 5)
#define UART_INT_RT         (1UL << 6)
#define UART_INT_FE         (1UL << 7)
#define UART_INT_PE         (1UL << 8)
#define UART_INT_BE         (1UL << 9)
#define UART_INT_OE         (1UL << 10)
#define UART_IFLS_RX_HALF   (0x2UL << 3)
#define UART_IFLS_TX_HALF   (0x2UL << 0)

/* ------------------------------------------------------------------------ */
/* ADC0                                                                     */
/* ------------------------------------------------------------------------ */
#define ADC0_BASE           0x40038000UL
#define ADC0_ACTSS_R        REG32(ADC0_BASE + 0x000)
#define ADC0_RIS_R          REG32(ADC0_BASE + 0x004)
#define ADC0_IM_R           REG32(ADC0_BASE + 0x008)
#define ADC0_ISC_R          REG32(ADC0_BASE + 0x00C)
#define ADC0_EMUX_R         REG32(ADC0_BASE + 0x014)
#define ADC0_PSSI_R         REG32(ADC0_BASE + 0x028)
#define ADC0_SAC_R          REG32(ADC0_BASE + 0x030)
#define ADC0_SSMUX3_R       REG32(ADC0_BASE + 0x0A0)
#define ADC0_SSCTL3_R       REG32(ADC0_BASE + 0x0A4)
#define ADC0_SSFIFO3_R      REG32(ADC0_BASE + 0x0A8)
#define ADC0_PC_R           REG32(ADC0_BASE + 0xFC4)

#define ADC_SS3             (1UL << 3)
#define ADC_SSCTL_END0      (1UL << 1)
#define ADC_SSCTL_IE0       (1UL << 2)
#define ADC_SAC_64X         0x6UL
#define ADC_PC_125KSPS      0x1UL

/* ------------------------------------------------------------------------ */
/* Core peripherals: SysTick and NVIC                                       */
/* ------------------------------------------------------------------------ */
#define NVIC_ST_CTRL_R      REG32(0xE000E010UL)
#define NVIC_ST_RELOAD_R    REG32(0xE000E014UL)
#define NVIC_ST_CURRENT_R   REG32(0xE000E018UL)
#define NVIC_EN0_R          REG32(0xE000E100UL)
#define NVIC_PRI1_R         REG32(0xE000E404UL)
#define NVIC_SYS_PRI3_R     REG32(0xE000ED20UL)

#define NVIC_ST_CTRL_ENABLE   (1UL << 0)
#define NVIC_ST_CTRL_INTEN    (1UL << 1)
#define NVIC_ST_CTRL_CLK_SRC  (1UL << 2)

#define INT_UART1           6   /* IRQ number of UART1 */

/* ------------------------------------------------------------------------ */
/* Compiler-portable interrupt helpers (IAR, Keil ARMCC 5, ARMCLANG, GCC, TI) */
/* ------------------------------------------------------------------------ */
#if defined(__ICCARM__)
  #include <intrinsics.h>
  #define IRQ_DISABLE()  __disable_interrupt()
  #define IRQ_ENABLE()   __enable_interrupt()
  #define WAIT_FOR_IRQ() __WFI()
#elif defined(__CC_ARM)
  #define IRQ_DISABLE()  __disable_irq()
  #define IRQ_ENABLE()   __enable_irq()
  #define WAIT_FOR_IRQ() __wfi()
#elif defined(__TI_COMPILER_VERSION__) && !defined(__clang__)
  #define IRQ_DISABLE()  __asm("    cpsid i")
  #define IRQ_ENABLE()   __asm("    cpsie i")
  #define WAIT_FOR_IRQ() __asm("    wfi")
#else
  #define IRQ_DISABLE()  __asm volatile ("cpsid i" ::: "memory")
  #define IRQ_ENABLE()   __asm volatile ("cpsie i" ::: "memory")
  #define WAIT_FOR_IRQ() __asm volatile ("wfi")
#endif

#endif /* TM4C123_REGS_H */
