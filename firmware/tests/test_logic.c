/*
 * test_logic.c - PC unit tests for logic.c (run with `make test`).
 */
#include <stdio.h>
#include <string.h>
#include "logic.h"
#include "config.h"

static int failures, checks;

#define CHECK(cond) do { checks++; if (!(cond)) { failures++; \
    printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); } } while (0)

/* Feed a whole string; return how many lines completed, last one in out. */
static int feed(line_asm_t *la, const char *s, char *out)
{
    int lines = 0;
    while (*s) {
        if (line_asm_feed(la, *s++)) {
            lines++;
            strcpy(out, la->buf);
        }
    }
    return lines;
}

static void test_line_asm(void)
{
    line_asm_t la;
    char out[64] = "";
    line_asm_reset(&la);

    CHECK(feed(&la, "LAMP:1\n", out) == 1 && strcmp(out, "LAMP:1") == 0);
    CHECK(feed(&la, "plug:0\r\n", out) == 1 && strcmp(out, "PLUG:0") == 0);   /* CRLF + lower case */
    CHECK(feed(&la, "  STATUS?  \n", out) == 1 && strcmp(out, "STATUS?") == 0);
    CHECK(feed(&la, "\n\r\n", out) == 0);                                       /* empty lines ignored */
    CHECK(feed(&la, "LIM", out) == 0 && feed(&la, "IT:30\n", out) == 1 && strcmp(out, "LIMIT:30") == 0);
    CHECK(feed(&la, "XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX\n", out) == 0); /* too long: dropped */
    CHECK(feed(&la, "LAMP:0\n", out) == 1 && strcmp(out, "LAMP:0") == 0);      /* recovers afterwards */
    CHECK(feed(&la, "LAMP:1\nPLUG:1\n", out) == 2 && strcmp(out, "PLUG:1") == 0);
}

static void test_parse(void)
{
    command_t c;
    c = protocol_parse("LAMP:1");   CHECK(c.type == CMD_LAMP && c.value == 1);
    c = protocol_parse("LAMP:0");   CHECK(c.type == CMD_LAMP && c.value == 0);
    c = protocol_parse("PLUG:1");   CHECK(c.type == CMD_PLUG && c.value == 1);
    c = protocol_parse("PLUG:0");   CHECK(c.type == CMD_PLUG && c.value == 0);
    c = protocol_parse("LIMIT:30"); CHECK(c.type == CMD_LIMIT && c.value == 30);
    c = protocol_parse("LIMIT:-5"); CHECK(c.type == CMD_LIMIT && c.value == -5);
    c = protocol_parse("LIMIT:0");  CHECK(c.type == CMD_LIMIT && c.value == 0);
    c = protocol_parse("LIMIT:150");CHECK(c.type == CMD_LIMIT && c.value == 150);
    c = protocol_parse("STATUS?");  CHECK(c.type == CMD_STATUS);

    CHECK(protocol_parse("LAMP:2").type == CMD_INVALID);
    CHECK(protocol_parse("LAMP:").type == CMD_INVALID);
    CHECK(protocol_parse("LAMP:10").type == CMD_INVALID);
    CHECK(protocol_parse("LAMP1").type == CMD_INVALID);
    CHECK(protocol_parse("LIMIT:").type == CMD_INVALID);
    CHECK(protocol_parse("LIMIT:3a").type == CMD_INVALID);
    CHECK(protocol_parse("LIMIT:30.5").type == CMD_INVALID);
    CHECK(protocol_parse("LIMIT:151").type == CMD_INVALID);
    CHECK(protocol_parse("LIMIT:-56").type == CMD_INVALID);
    CHECK(protocol_parse("LIMIT:99999999").type == CMD_INVALID);
    CHECK(protocol_parse("STATUS").type == CMD_INVALID);
    CHECK(protocol_parse("STATUS?X").type == CMD_INVALID);
    CHECK(protocol_parse("HELLO").type == CMD_INVALID);
    CHECK(protocol_parse("").type == CMD_INVALID);
}

static void test_temp(void)
{
    char b[16];
    CHECK(temp_raw_to_tenths(0, 3300) == 0);
    CHECK(temp_raw_to_tenths(4095, 3300) == 3300);
    /* 27.5 degC = 275 mV -> raw = 275 * 4095 / 3300 = 341.25 */
    CHECK(temp_raw_to_tenths(341, 3300) == 275);
    CHECK(temp_raw_to_tenths(5000, 3300) == 3300);   /* clamped */

    fmt_tenths(b, 275);  CHECK(strcmp(b, "27.5") == 0);
    fmt_tenths(b, 0);    CHECK(strcmp(b, "0.0") == 0);
    fmt_tenths(b, 5);    CHECK(strcmp(b, "0.5") == 0);
    fmt_tenths(b, 1000); CHECK(strcmp(b, "100.0") == 0);
    fmt_tenths(b, -35);  CHECK(strcmp(b, "-3.5") == 0);
    fmt_int(b, 30);      CHECK(strcmp(b, "30") == 0);
    fmt_int(b, -55);     CHECK(strcmp(b, "-55") == 0);
    fmt_int(b, 0);       CHECK(strcmp(b, "0") == 0);
}

static void test_alarm(void)
{
    CHECK(alarm_eval(301, 30) == 1);   /* 30.1 > 30 */
    CHECK(alarm_eval(300, 30) == 0);   /* exactly at the limit = no alarm */
    CHECK(alarm_eval(299, 30) == 0);
    CHECK(alarm_eval(-40, -5) == 1);   /* -4.0 > -5 */
}

static void test_debounce(void)
{
    debounce_t d;
    debounce_init(&d, 0);                         /* closed */

    CHECK(debounce_update(&d, 1, 0, 50) == 0);    /* opens ...      */
    CHECK(debounce_update(&d, 1, 20, 50) == 0);
    CHECK(debounce_update(&d, 0, 25, 50) == 0);   /* ... bounces    */
    CHECK(debounce_update(&d, 1, 30, 50) == 0);   /* timer restarts */
    CHECK(debounce_update(&d, 1, 79, 50) == 0);
    CHECK(debounce_update(&d, 1, 80, 50) == 1 && d.stable == 1);  /* 50 ms stable */
    CHECK(debounce_update(&d, 1, 200, 50) == 0);  /* no repeat event */

    /* Works across the 32-bit millisecond wrap. */
    debounce_init(&d, 1);
    CHECK(debounce_update(&d, 0, 0xFFFFFFF0u, 50) == 0);
    CHECK(debounce_update(&d, 0, 0x00000022u, 50) == 1 && d.stable == 0);
}

int main(void)
{
    test_line_asm();
    test_parse();
    test_temp();
    test_alarm();
    test_debounce();
    printf("%d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
