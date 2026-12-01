/*
 * drivers.h - Hardware drivers for the TM4C123GH6PM home-appliance board.
 *
 * Pin map (fixed by the project description):
 *   PA2  lamp relay IN        (output)
 *   PA3  plug relay IN        (output)
 *   PA4  magnetic door switch (input, internal pull-up, other wire to GND)
 *   PE3  LM35 OUT             (AIN0)
 *   PB0  U1Rx  <- HC-05 TXD
 *   PB1  U1Tx  -> HC-05 RXD
 */
#ifndef DRIVERS_H
#define DRIVERS_H

#include <stdint.h>
#include <stddef.h>

/* clock.c ---------------------------------------------------------------- */
void clock_init(void);                 /* 80 MHz from 16 MHz crystal + PLL */

/* systick.c -------------------------------------------------------------- */
void     systick_init(void);           /* 1 ms tick interrupt */
uint32_t millis(void);                 /* ms since boot, wraps after ~49 days */

/* uart1.c (HC-05) -------------------------------------------------------- */
void uart1_init(uint32_t baud);
int  uart1_getc(void);                 /* next received byte, or -1 if none */
void uart1_putc(char c);               /* queued; blocks only if TX buffer full */
void uart1_puts(const char *s);
void uart1_send_line(const char *s);   /* s + "\n" */
void uart1_flush(void);                /* wait until everything queued is sent */

/* adc_temp.c (LM35 on PE3/AIN0) ------------------------------------------ */
void     adc_temp_init(void);
uint32_t adc_temp_read_raw(void);      /* 12-bit result, 64x hardware average */

/* gpio_io.c (relays and door) -------------------------------------------- */
void gpio_io_init(void);               /* relays start OFF */
void relay_lamp_set(int on);
void relay_plug_set(int on);
int  relay_lamp_get(void);
int  relay_plug_get(void);
int  door_read_raw_open(void);         /* 1 = open, 0 = closed (not debounced) */

#endif /* DRIVERS_H */
