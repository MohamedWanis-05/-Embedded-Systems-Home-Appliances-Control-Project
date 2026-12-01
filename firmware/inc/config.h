/*
 * config.h - Board settings for the home-appliance controller.
 *
 * Change the values here to match your hardware; nothing else needs editing.
 */
#ifndef CONFIG_H
#define CONFIG_H

/* System clock after clock_init(): 80 MHz from the 16 MHz crystal via PLL. */
#define SYSCLK_HZ               80000000UL

/* HC-05 data-mode baud rate (protocol: 9600 baud, 8N1). */
#define BT_BAUD                 9600UL

/*
 * Baud-rate finder. Set to 1, flash, run, and connect the phone terminal:
 * the board repeats "BAUD=<rate>" at 9600, 19200, 38400, 57600 and 115200
 * in turn. The one line you can read is the HC-05's speed: put that value
 * in BT_BAUD above and set this back to 0. Normal operation is off while 1.
 */
#define BT_BAUD_SCAN            0

/*
 * Relay module input polarity.
 * Most 2-channel 5 V relay modules (the blue boards with optocouplers) switch
 * ON when IN is pulled LOW. Set to 0 if your module switches ON with IN HIGH.
 */
#define RELAY_ACTIVE_LOW        1

/*
 * Door switch polarity. PA4 has the internal pull-up enabled and the other
 * switch wire goes to GND. A normally-open reed switch closes when the magnet
 * is near, so a LOW pin means the door is CLOSED. Set to 0 for the reverse.
 */
#define DOOR_CLOSED_WHEN_LOW    1

/* The door input must hold a new level this long before it is accepted. */
#define DOOR_DEBOUNCE_MS        50U

/* Temperature: one ADC reading per sample period, averaged over 1 s. */
#define TEMP_SAMPLE_PERIOD_MS   100U
#define TEMP_REPORT_PERIOD_MS   1000U

/* Temperature limit at power-up, in whole degrees C (the app can change it). */
#define DEFAULT_TEMP_LIMIT_C    30

/* Range accepted by LIMIT:<n>. */
#define LIMIT_MIN_C             (-55)
#define LIMIT_MAX_C             150

/* ADC reference voltage in millivolts (VDDA on the LaunchPad = 3.3 V). */
#define ADC_VREF_MV             3300UL

#endif /* CONFIG_H */
