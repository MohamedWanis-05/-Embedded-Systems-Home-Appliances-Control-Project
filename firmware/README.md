# Firmware — TM4C123GH6PM

Bare-metal C (register level, no TivaWare needed). Runs at 80 MHz from the
LaunchPad's 16 MHz crystal.

## Pin map

| Component            | Module pin | TM4C123 pin |
|----------------------|------------|-------------|
| Lamp relay           | IN         | PA2         |
| Plug relay           | IN         | PA3         |
| Magnetic door switch | one wire (other wire to GND) | PA4 (internal pull-up) |
| LM35                 | OUT        | PE3 (AIN0)  |
| HC-05                | TXD        | PB0 (U1Rx)  |
| HC-05                | RXD        | PB1 (U1Tx)  |

Relays, LM35 and HC-05 are powered from the external 5 V supply; its GND must
be connected to a LaunchPad GND.

## Protocol (ASCII lines ending in `\n`, 9600 baud 8N1)

| Direction    | Message                              | Notes |
|--------------|--------------------------------------|-------|
| App → board  | `LAMP:1` / `LAMP:0`                  | Lamp relay on / off |
| App → board  | `PLUG:1` / `PLUG:0`                  | Plug relay on / off |
| App → board  | `LIMIT:30`                           | Whole °C, accepted range −55 … 150 |
| App → board  | `STATUS?`                            | |
| Board → app  | `ACK:<command>`                      | Echo of every valid command, e.g. `ACK:LAMP:1` |
| Board → app  | `STATUS:LAMP=1,PLUG=0,DOOR=CLOSED,TEMP=27.5,ALARM=0,LIMIT=30` | Sent right after `ACK:STATUS?` |
| Board → app  | `TEMP:27.5`                          | Every second (average of 10 samples) |
| Board → app  | `DOOR:OPEN` / `DOOR:CLOSED`          | On every debounced change only |
| Board → app  | `ALARM:1` / `ALARM:0`                | On change: 1 when temp > limit, 0 when temp ≤ limit |
| Board → app  | `ERR:<line>`                         | Unknown or malformed command |

Details the app should know:

* Commands are case-insensitive and may end in `\n` or `\r\n`. Lines longer
  than 32 characters are ignored.
* The status reply is a **single line** of `key=value` fields, so the app never
  mistakes it for a real door event and logs it.
* A new `LIMIT` is checked against the current temperature immediately, so
  `ALARM:` may follow its `ACK:` right away.
* Nothing is sent on boot except the first `TEMP:` after one second. The app
  should send `STATUS?` after connecting to get the full state.
* `LAMP=` reports the relay, not the bulb: the wall switch is in parallel, so
  the lamp can be lit with `LAMP=0`.

## Settings (`inc/config.h`)

* `RELAY_ACTIVE_LOW` — `1` for the common optocoupler relay boards that switch
  on when IN is LOW. Set `0` if yours switches on with IN HIGH.
* `DOOR_CLOSED_WHEN_LOW` — `1` for a normally-open reed switch (closed when the
  magnet is near). Flip it if OPEN/CLOSED come out reversed.
* `DOOR_DEBOUNCE_MS` (50), `DEFAULT_TEMP_LIMIT_C` (30), sample/report periods.

## Layout

```
firmware/
  inc/config.h         board settings
  inc/tm4c123_regs.h   register addresses used by the drivers
  inc/drivers.h        driver API
  inc/logic.h          hardware-independent logic API
  src/main.c           init + main loop (commands, door, temperature, alarm)
  src/clock.c          80 MHz PLL
  src/systick.c        1 ms tick, millis()
  src/uart1.c          HC-05 driver: interrupt-driven RX/TX ring buffers
  src/adc_temp.c       ADC0 SS3 on AIN0, 64x hardware averaging
  src/gpio_io.c        relay outputs, door input
  src/logic.c          line assembly, parser, temp conversion, alarm, debounce
  startup/             startup_iar.c (IAR), startup_gcc.c + linker script (GCC)
  tests/test_logic.c   PC unit tests for logic.c
```

## Building

### IAR Embedded Workbench for ARM (EWARM)

1. *Project → Create New Project* → toolchain **ARM** → template **Empty project**.
2. Add every file in `src/` **and `startup/startup_iar.c`** (not `startup_gcc.c`).
3. *Project → Options*:
   * **General Options → Target → Device**: `TexasInstruments TM4C123GH6PM`.
   * **C/C++ Compiler → Preprocessor → Additional include directories**:
     `$PROJ_DIR$\inc` (adjust to where `inc/` is).
   * **Debugger → Setup → Driver**: **TI Stellaris**.
   * **Debugger → Download**: tick **Use flash loader(s)** (and *Verify download*).
4. Plug in the LaunchPad's **DEBUG** USB port (power switch on *DEBUG*).
5. *Project → Download and Debug* (Ctrl+D), then *Go* (F5). To run without
   the debugger, stop the session and press the board's RESET button.

Windows needs the **Stellaris ICDI** driver. If Device Manager shows
"In-Circuit Debug Interface" with a warning sign, install the driver from TI
(package `SW-ICDI-DRIVERS`).

### Keil µVision

1. New project → device **TM4C123GH6PM**. In *Manage Run-Time Environment*
   tick **CMSIS → CORE** and **Device → Startup**.
2. Add every file in `src/` to the project (not `startup/`, Keil supplies its
   own startup file).
3. *Options → C/C++ → Include Paths*: add `inc`.
4. *Options → Debug*: **Stellaris ICDI**. Build and download.

Keil's `startup_TM4C123.s` already uses the names `SysTick_Handler` and
`UART1_Handler`, so no edits are needed. Its `SystemInit()` may change the
clock, but `clock_init()` sets 80 MHz explicitly afterwards.

### Code Composer Studio

Create a TM4C123GH6PM project, add `src/` and `inc/`, and in the generated
`tm4c123gh6pm_startup_ccs.c` declare `extern void SysTick_Handler(void);` and
`extern void UART1_Handler(void);` and put them in the *SysTick* and
*UART1 Rx and Tx* slots of the vector table.

### GCC (command line)

```sh
cd firmware
make            # build/firmware.elf / .bin / .hex
make flash      # needs lm4flash (lm4tools)
make test       # runs the logic unit tests on the PC
```

## Quick test without the app

Pair the phone with the HC-05 (PIN `1234` or `0000`) and use any Bluetooth
serial terminal app with newline line endings. Send `STATUS?`, `LAMP:1`,
`LIMIT:20`, and watch `TEMP:` lines arrive every second.
