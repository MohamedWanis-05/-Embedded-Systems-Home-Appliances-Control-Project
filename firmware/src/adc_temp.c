/*
 * adc_temp.c - LM35 on PE3 (AIN0), ADC0 sample sequencer 3, software trigger.
 *
 * Each call does one conversion with 64x hardware averaging. The 1-second
 * average and the conversion to degrees live in logic.c.
 */
#include "tm4c123_regs.h"
#include "drivers.h"

void adc_temp_init(void)
{
    SYSCTL_RCGCADC_R  |= SYSCTL_ADC0;
    SYSCTL_RCGCGPIO_R |= SYSCTL_GPIO_E;
    while ((SYSCTL_PRGPIO_R & SYSCTL_GPIO_E) == 0U) { }
    while ((SYSCTL_PRADC_R  & SYSCTL_ADC0)   == 0U) { }

    /* PE3 as analog input. */
    GPIO_DIR(GPIO_PORTE_BASE)   &= ~0x08UL;
    GPIO_AFSEL(GPIO_PORTE_BASE) |=  0x08UL;
    GPIO_DEN(GPIO_PORTE_BASE)   &= ~0x08UL;
    GPIO_AMSEL(GPIO_PORTE_BASE) |=  0x08UL;

    ADC0_PC_R     = ADC_PC_125KSPS;          /* slower = more settling time */
    ADC0_ACTSS_R &= ~ADC_SS3;                /* disable SS3 while configuring */
    ADC0_EMUX_R  &= ~0xF000UL;               /* SS3 trigger = processor (PSSI) */
    ADC0_SSMUX3_R = 0U;                      /* channel AIN0 = PE3 */
    ADC0_SSCTL3_R = ADC_SSCTL_IE0 | ADC_SSCTL_END0;
    ADC0_SAC_R    = ADC_SAC_64X;             /* 64-sample hardware averaging */
    ADC0_IM_R    &= ~ADC_SS3;                /* polled, no interrupt */
    ADC0_ISC_R    = ADC_SS3;
    ADC0_ACTSS_R |= ADC_SS3;
}

uint32_t adc_temp_read_raw(void)
{
    uint32_t timeout = 100000U;
    uint32_t value;

    ADC0_PSSI_R = ADC_SS3;
    while (((ADC0_RIS_R & ADC_SS3) == 0U) && (timeout != 0U)) {
        timeout--;
    }
    value = ADC0_SSFIFO3_R & 0xFFFUL;
    ADC0_ISC_R = ADC_SS3;
    return value;
}
