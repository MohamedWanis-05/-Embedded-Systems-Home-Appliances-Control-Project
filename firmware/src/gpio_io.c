/*
 * gpio_io.c - Relay outputs (PA2 lamp, PA3 plug) and door input (PA4).
 *
 * The lamp relay contacts are wired in parallel with the wall switch, so the
 * firmware reports the relay state, not whether the lamp is actually lit.
 */
#include "tm4c123_regs.h"
#include "drivers.h"
#include "config.h"

#define PIN_LAMP   (1UL << 2)   /* PA2 */
#define PIN_PLUG   (1UL << 3)   /* PA3 */
#define PIN_DOOR   (1UL << 4)   /* PA4 */

#define LAMP_DATA  GPIO_DATA_BITS(GPIO_PORTA_BASE, PIN_LAMP)
#define PLUG_DATA  GPIO_DATA_BITS(GPIO_PORTA_BASE, PIN_PLUG)
#define DOOR_DATA  GPIO_DATA_BITS(GPIO_PORTA_BASE, PIN_DOOR)

static int lamp_on;
static int plug_on;

static void relay_write(volatile uint32_t *data, uint32_t pin, int on)
{
#if RELAY_ACTIVE_LOW
    *data = on ? 0U : pin;
#else
    *data = on ? pin : 0U;
#endif
}

void gpio_io_init(void)
{
    SYSCTL_RCGCGPIO_R |= SYSCTL_GPIO_A;
    while ((SYSCTL_PRGPIO_R & SYSCTL_GPIO_A) == 0U) { }

    /* Plain digital GPIO on PA2..PA4. */
    GPIO_AMSEL(GPIO_PORTA_BASE) &= ~(PIN_LAMP | PIN_PLUG | PIN_DOOR);
    GPIO_AFSEL(GPIO_PORTA_BASE) &= ~(PIN_LAMP | PIN_PLUG | PIN_DOOR);
    GPIO_PCTL(GPIO_PORTA_BASE)  &= ~0x000FFF00UL;

    /* Relays: set the OFF level first, then turn the pins into outputs,
       so the relays do not click on during boot. */
    lamp_on = 0;
    plug_on = 0;
    relay_write(&LAMP_DATA, PIN_LAMP, 0);
    relay_write(&PLUG_DATA, PIN_PLUG, 0);
    GPIO_DR2R(GPIO_PORTA_BASE) |= PIN_LAMP | PIN_PLUG;
    GPIO_DEN(GPIO_PORTA_BASE)  |= PIN_LAMP | PIN_PLUG;
    GPIO_DIR(GPIO_PORTA_BASE)  |= PIN_LAMP | PIN_PLUG;

    /* Door: input with pull-up; the switch shorts PA4 to GND. */
    GPIO_DIR(GPIO_PORTA_BASE)  &= ~PIN_DOOR;
    GPIO_PDR(GPIO_PORTA_BASE)  &= ~PIN_DOOR;
    GPIO_PUR(GPIO_PORTA_BASE)  |=  PIN_DOOR;
    GPIO_DEN(GPIO_PORTA_BASE)  |=  PIN_DOOR;
}

void relay_lamp_set(int on)
{
    lamp_on = on ? 1 : 0;
    relay_write(&LAMP_DATA, PIN_LAMP, lamp_on);
}

void relay_plug_set(int on)
{
    plug_on = on ? 1 : 0;
    relay_write(&PLUG_DATA, PIN_PLUG, plug_on);
}

int relay_lamp_get(void) { return lamp_on; }
int relay_plug_get(void) { return plug_on; }

int door_read_raw_open(void)
{
    int pin_high = (DOOR_DATA & PIN_DOOR) != 0U;
#if DOOR_CLOSED_WHEN_LOW
    return pin_high;          /* high = switch open = door open */
#else
    return !pin_high;
#endif
}
