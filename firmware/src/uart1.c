/*
 * uart1.c - Interrupt-driven UART1 driver for the HC-05 Bluetooth module.
 *
 *   PB0 = U1Rx (from HC-05 TXD), PB1 = U1Tx (to HC-05 RXD), 8N1.
 *
 * Received bytes go into an RX ring buffer from the ISR; the main loop pulls
 * them out with uart1_getc(). Transmit is queued in a TX ring buffer and fed
 * to the 16-byte hardware FIFO from the ISR, so sending a line never stalls
 * the main loop (unless the 256-byte TX buffer is completely full).
 */
#include "tm4c123_regs.h"
#include "drivers.h"
#include "config.h"

#define RX_BUF_SIZE 128U   /* must be a power of two */
#define TX_BUF_SIZE 256U   /* must be a power of two */

static volatile uint8_t  rx_buf[RX_BUF_SIZE];
static volatile uint16_t rx_head;          /* written by ISR  */
static volatile uint16_t rx_tail;          /* written by main */

static volatile uint8_t  tx_buf[TX_BUF_SIZE];
static volatile uint16_t tx_head;          /* written by main */
static volatile uint16_t tx_tail;          /* written by tx_fill() only */

/*
 * Move queued bytes into the hardware FIFO and arm/disarm the TX interrupt.
 * Called from the ISR, and from main code with interrupts disabled, so it
 * never runs twice at the same time.
 */
static void tx_fill(void)
{
    while ((tx_tail != tx_head) && ((UART_FR(UART1_BASE) & UART_FR_TXFF) == 0U)) {
        UART_DR(UART1_BASE) = tx_buf[tx_tail];
        tx_tail = (uint16_t)((tx_tail + 1U) & (TX_BUF_SIZE - 1U));
    }
    if (tx_tail != tx_head) {
        UART_IM(UART1_BASE) |= UART_INT_TX;     /* more to send: wake us later */
    } else {
        UART_IM(UART1_BASE) &= ~UART_INT_TX;    /* all queued data is in the FIFO */
    }
}

static void tx_kick(void)
{
    IRQ_DISABLE();
    tx_fill();
    IRQ_ENABLE();
}

void uart1_init(uint32_t baud)
{
    uint32_t div64;

    SYSCTL_RCGCUART_R |= SYSCTL_UART1;
    SYSCTL_RCGCGPIO_R |= SYSCTL_GPIO_B;
    while ((SYSCTL_PRUART_R & SYSCTL_UART1) == 0U) { }
    while ((SYSCTL_PRGPIO_R & SYSCTL_GPIO_B) == 0U) { }

    /* PB0/PB1 -> UART1 alternate function (PCTL value 1). */
    GPIO_AMSEL(GPIO_PORTB_BASE) &= ~0x03UL;
    GPIO_AFSEL(GPIO_PORTB_BASE) |=  0x03UL;
    GPIO_PCTL(GPIO_PORTB_BASE)   = (GPIO_PCTL(GPIO_PORTB_BASE) & ~0xFFUL) | 0x11UL;
    GPIO_PUR(GPIO_PORTB_BASE)   |=  0x01UL;   /* keep RX idle-high if HC-05 is unplugged */
    GPIO_DEN(GPIO_PORTB_BASE)   |=  0x03UL;

    /*
     * Baud divisor = SYSCLK / (16 * baud), kept in 1/64 steps and rounded:
     * 80 MHz, 9600 baud -> 520.833 -> IBRD 520, FBRD 53.
     */
    div64 = ((SYSCLK_HZ * 4UL) + (baud / 2UL)) / baud;   /* = SYSCLK*64/(16*baud) */

    UART_CTL(UART1_BASE)  &= ~UART_CTL_UARTEN;
    UART_IBRD(UART1_BASE)  = div64 >> 6;
    UART_FBRD(UART1_BASE)  = div64 & 0x3FUL;
    UART_LCRH(UART1_BASE)  = UART_LCRH_WLEN_8 | UART_LCRH_FEN;  /* 8N1, FIFOs on */
    UART_CC(UART1_BASE)    = 0U;                                /* clock = system clock */
    UART_IFLS(UART1_BASE)  = UART_IFLS_RX_HALF | UART_IFLS_TX_HALF;

    rx_head = rx_tail = 0U;
    tx_head = tx_tail = 0U;

    /* RX: FIFO half full or receive timeout (catches short lines). */
    UART_ICR(UART1_BASE) = 0x7FFUL;
    UART_IM(UART1_BASE)  = UART_INT_RX | UART_INT_RT | UART_INT_OE;

    /* NVIC: UART1 = IRQ 6, priority 1 (bits 23:21 of PRI1). */
    NVIC_PRI1_R = (NVIC_PRI1_R & ~0x00E00000UL) | (1UL << 21);
    NVIC_EN0_R  = 1UL << INT_UART1;

    UART_CTL(UART1_BASE) = UART_CTL_UARTEN | UART_CTL_TXE | UART_CTL_RXE;
}

int uart1_getc(void)
{
    uint8_t c;
    if (rx_tail == rx_head) {
        return -1;
    }
    c = rx_buf[rx_tail];
    rx_tail = (uint16_t)((rx_tail + 1U) & (RX_BUF_SIZE - 1U));
    return (int)c;
}

void uart1_putc(char c)
{
    uint16_t next = (uint16_t)((tx_head + 1U) & (TX_BUF_SIZE - 1U));
    while (next == tx_tail) {
        tx_kick();            /* buffer full: let the hardware drain it */
    }
    tx_buf[tx_head] = (uint8_t)c;
    tx_head = next;
}

void uart1_puts(const char *s)
{
    while (*s != '\0') {
        uart1_putc(*s++);
    }
    tx_kick();
}

void uart1_send_line(const char *s)
{
    while (*s != '\0') {
        uart1_putc(*s++);
    }
    uart1_putc('\n');
    tx_kick();
}

void uart1_flush(void)
{
    while (tx_tail != tx_head) {
        tx_kick();
    }
    while (UART_FR(UART1_BASE) & UART_FR_BUSY) {
    }
}

void UART1_Handler(void)
{
    uint32_t status = UART_MIS(UART1_BASE);
    UART_ICR(UART1_BASE) = status;

    if (status & (UART_INT_RX | UART_INT_RT | UART_INT_OE)) {
        while ((UART_FR(UART1_BASE) & UART_FR_RXFE) == 0U) {
            uint32_t d = UART_DR(UART1_BASE);
            uint16_t next = (uint16_t)((rx_head + 1U) & (RX_BUF_SIZE - 1U));
            if (d & 0xF00UL) {           /* framing/parity/break/overrun error */
                UART_ECR(UART1_BASE) = 0U;
                continue;
            }
            if (next != rx_tail) {       /* drop the byte if the buffer is full */
                rx_buf[rx_head] = (uint8_t)d;
                rx_head = next;
            }
        }
    }

    if (status & UART_INT_TX) {
        tx_fill();
    }
}
