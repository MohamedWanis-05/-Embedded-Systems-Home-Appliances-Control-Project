/*
 * main.c - Bluetooth home-appliance controller, TM4C123GH6PM + HC-05.
 *
 * Protocol (ASCII lines ending in '\n', 9600 baud):
 *
 *   App -> board                 Board -> app
 *   LAMP:1 / LAMP:0              ACK:LAMP:1 ...      (echo of the command)
 *   PLUG:1 / PLUG:0              ACK:PLUG:0 ...
 *   LIMIT:<int>                  ACK:LIMIT:30
 *   STATUS?                      ACK:STATUS?
 *                                STATUS:LAMP=1,PLUG=0,DOOR=CLOSED,TEMP=27.5,ALARM=0,LIMIT=30
 *   (anything else)              ERR:<line>
 *
 *   Unsolicited:
 *     TEMP:27.5                  every second
 *     DOOR:OPEN / DOOR:CLOSED    on every debounced door change
 *     ALARM:1 / ALARM:0          when the temperature goes above / back to the limit
 *
 * STATUS is one line with key=value fields so that it can never be mistaken
 * for a real DOOR: event (the app logs every DOOR: line it receives).
 */
#include "tm4c123_regs.h"
#include "drivers.h"
#include "logic.h"
#include "config.h"

static line_asm_t g_line;
static debounce_t g_door;
static int32_t    g_limit_c = DEFAULT_TEMP_LIMIT_C;
static int32_t    g_temp_tenths;
static int        g_alarm;

/* ---------------- Small string builder (no printf needed) --------------- */
static size_t append(char *dst, size_t pos, const char *src)
{
    while (*src != '\0') {
        dst[pos++] = *src++;
    }
    dst[pos] = '\0';
    return pos;
}

/* ---------------- Outgoing messages ------------------------------------- */
static void send_temp(void)
{
    char msg[16];
    size_t n = append(msg, 0U, "TEMP:");
    (void)fmt_tenths(&msg[n], g_temp_tenths);
    uart1_send_line(msg);
}

static void send_alarm(void)
{
    uart1_send_line(g_alarm ? "ALARM:1" : "ALARM:0");
}

static void send_door(void)
{
    uart1_send_line(g_door.stable ? "DOOR:OPEN" : "DOOR:CLOSED");
}

static void send_ack(const char *line)
{
    uart1_puts("ACK:");
    uart1_send_line(line);
}

static void send_status(void)
{
    char msg[96];
    size_t n = 0U;
    n = append(msg, n, "STATUS:LAMP=");
    n = append(msg, n, relay_lamp_get() ? "1" : "0");
    n = append(msg, n, ",PLUG=");
    n = append(msg, n, relay_plug_get() ? "1" : "0");
    n = append(msg, n, ",DOOR=");
    n = append(msg, n, g_door.stable ? "OPEN" : "CLOSED");
    n = append(msg, n, ",TEMP=");
    n += fmt_tenths(&msg[n], g_temp_tenths);
    n = append(msg, n, ",ALARM=");
    n = append(msg, n, g_alarm ? "1" : "0");
    n = append(msg, n, ",LIMIT=");
    n += fmt_int(&msg[n], g_limit_c);
    uart1_send_line(msg);
}

/* ---------------- Alarm ------------------------------------------------- */
static void update_alarm(void)
{
    int now = alarm_eval(g_temp_tenths, g_limit_c);
    if (now != g_alarm) {
        g_alarm = now;
        send_alarm();
    }
}

/* ---------------- Incoming commands ------------------------------------- */
static void handle_line(const char *line)
{
    command_t cmd = protocol_parse(line);

    switch (cmd.type) {
    case CMD_LAMP:
        relay_lamp_set((int)cmd.value);
        send_ack(line);
        break;
    case CMD_PLUG:
        relay_plug_set((int)cmd.value);
        send_ack(line);
        break;
    case CMD_LIMIT:
        g_limit_c = cmd.value;
        send_ack(line);
        update_alarm();               /* new limit takes effect immediately */
        break;
    case CMD_STATUS:
        send_ack(line);
        send_status();
        break;
    default:
        uart1_puts("ERR:");
        uart1_send_line(line);
        break;
    }
}

/* ---------------- Baud-rate finder (BT_BAUD_SCAN = 1) ------------------- */
#if BT_BAUD_SCAN
static void wait_ms(uint32_t ms)
{
    uint32_t start = millis();
    while ((uint32_t)(millis() - start) < ms) {
        WAIT_FOR_IRQ();
    }
}

static void baud_scan_forever(void)
{
    static const uint32_t rates[] = { 9600UL, 19200UL, 38400UL, 57600UL, 115200UL };
    char msg[24];
    size_t i, n;
    int k;

    for (;;) {
        for (i = 0U; i < sizeof(rates) / sizeof(rates[0]); i++) {
            uart1_init(rates[i]);
            n = append(msg, 0U, "BAUD=");
            (void)fmt_int(&msg[n], (int32_t)rates[i]);
            for (k = 0; k < 3; k++) {
                uart1_send_line(msg);
                uart1_flush();
                wait_ms(400U);
            }
        }
        wait_ms(1500U);   /* gap so each round is easy to tell apart */
    }
}
#endif

/* ---------------- Main -------------------------------------------------- */
int main(void)
{
    uint32_t t_sample, t_report, now;
    uint32_t raw_sum = 0U, raw_count = 0U;
    int c;

    gpio_io_init();          /* first, so the relays are OFF as early as possible */
    clock_init();
    systick_init();
    uart1_init(BT_BAUD);
    adc_temp_init();

    line_asm_reset(&g_line);
    debounce_init(&g_door, door_read_raw_open());
    g_temp_tenths = temp_raw_to_tenths(adc_temp_read_raw(), ADC_VREF_MV);
    g_alarm = 0;

    IRQ_ENABLE();

#if BT_BAUD_SCAN
    baud_scan_forever();
#endif

    now = millis();
    t_sample = now;
    t_report = now;

    for (;;) {
        /* 1. Commands from the phone. */
        while ((c = uart1_getc()) >= 0) {
            if (line_asm_feed(&g_line, (char)c)) {
                handle_line(g_line.buf);
            }
        }

        now = millis();

        /* 2. Door switch, debounced. */
        if (debounce_update(&g_door, door_read_raw_open(), now, DOOR_DEBOUNCE_MS)) {
            send_door();
        }

        /* 3. Temperature sample every 100 ms. */
        if ((uint32_t)(now - t_sample) >= TEMP_SAMPLE_PERIOD_MS) {
            t_sample += TEMP_SAMPLE_PERIOD_MS;
            raw_sum += adc_temp_read_raw();
            raw_count++;
        }

        /* 4. Every second: average, report, check the limit. */
        if ((uint32_t)(now - t_report) >= TEMP_REPORT_PERIOD_MS) {
            t_report += TEMP_REPORT_PERIOD_MS;
            if (raw_count != 0U) {
                uint32_t avg = (raw_sum + raw_count / 2U) / raw_count;
                g_temp_tenths = temp_raw_to_tenths(avg, ADC_VREF_MV);
            }
            raw_sum = 0U;
            raw_count = 0U;
            send_temp();
            update_alarm();
        }

        /* Sleep until the next interrupt (SysTick wakes us every 1 ms). */
        WAIT_FOR_IRQ();
    }
}
