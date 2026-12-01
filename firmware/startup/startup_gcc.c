/*
 * startup_gcc.c - Vector table and reset handler for arm-none-eabi-gcc.
 *
 * Keil and CCS projects use the IDE's own startup file instead. The handler
 * names here (SysTick_Handler, UART1_Handler) match Keil's startup_TM4C123.s.
 */
#include <stdint.h>

extern int main(void);
extern uint32_t _etext, _sdata, _edata, _sbss, _ebss, _estack;

void Reset_Handler(void);
void Default_Handler(void);
void SysTick_Handler(void);
void UART1_Handler(void);

#define NUM_VECTORS (16 + 139)

__attribute__((section(".isr_vector"), used))
void (* const g_vectors[NUM_VECTORS])(void) = {
    [0]  = (void (*)(void))(&_estack),
    [1]  = Reset_Handler,
    [2 ... NUM_VECTORS - 1] = Default_Handler,
    [15] = SysTick_Handler,
    [16 + 6] = UART1_Handler,
};

void Reset_Handler(void)
{
    uint32_t *src = &_etext;
    uint32_t *dst = &_sdata;

    while (dst < &_edata) {
        *dst++ = *src++;
    }
    for (dst = &_sbss; dst < &_ebss; ) {
        *dst++ = 0U;
    }
    (void)main();
    for (;;) { }
}

void Default_Handler(void)
{
    for (;;) { }   /* unexpected interrupt or fault: stop here for the debugger */
}
