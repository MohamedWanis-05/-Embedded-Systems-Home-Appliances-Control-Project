/*
 * logic.c - Hardware-independent firmware logic. See logic.h.
 */
#include "logic.h"
#include "config.h"

/* ======================================================================== */
/* Line assembler                                                           */
/* ======================================================================== */
void line_asm_reset(line_asm_t *la)
{
    la->len = 0U;
    la->overflow = 0;
    la->buf[0] = '\0';
}

int line_asm_feed(line_asm_t *la, char c)
{
    if (c == '\n' || c == '\r') {
        int ready = 0;
        if (!la->overflow) {
            /* trim trailing blanks */
            while (la->len > 0U && (la->buf[la->len - 1U] == ' ' || la->buf[la->len - 1U] == '\t')) {
                la->len--;
            }
            la->buf[la->len] = '\0';
            ready = (la->len > 0U);   /* "\r\n" gives an empty second line: skip it */
        }
        la->len = 0U;
        la->overflow = 0;
        return ready;
    }

    if (la->overflow) {
        return 0;
    }
    if ((c == ' ' || c == '\t') && la->len == 0U) {
        return 0;                       /* skip leading blanks */
    }
    if ((unsigned char)c < 0x20U || (unsigned char)c > 0x7EU) {
        return 0;                       /* drop non-printable noise */
    }
    if (la->len >= LINE_MAX) {
        la->overflow = 1;
        return 0;
    }
    if (c >= 'a' && c <= 'z') {
        c = (char)(c - 'a' + 'A');      /* accept lower-case commands too */
    }
    la->buf[la->len++] = c;
    return 0;
}

/* ======================================================================== */
/* Command parser                                                           */
/* ======================================================================== */
static int starts_with(const char *s, const char *prefix, const char **rest)
{
    while (*prefix != '\0') {
        if (*s++ != *prefix++) {
            return 0;
        }
    }
    *rest = s;
    return 1;
}

static int parse_bit(const char *s, int32_t *out)
{
    if ((s[0] == '0' || s[0] == '1') && s[1] == '\0') {
        *out = s[0] - '0';
        return 1;
    }
    return 0;
}

static int parse_int(const char *s, int32_t *out)
{
    int32_t v = 0;
    int neg = 0;
    int digits = 0;

    if (*s == '-' || *s == '+') {
        neg = (*s == '-');
        s++;
    }
    while (*s >= '0' && *s <= '9') {
        if (digits >= 6) {
            return 0;                   /* way out of range */
        }
        v = v * 10 + (*s - '0');
        digits++;
        s++;
    }
    if (digits == 0 || *s != '\0') {
        return 0;
    }
    *out = neg ? -v : v;
    return 1;
}

command_t protocol_parse(const char *line)
{
    command_t cmd = { CMD_INVALID, 0 };
    const char *arg;

    if (starts_with(line, "LAMP:", &arg)) {
        if (parse_bit(arg, &cmd.value)) cmd.type = CMD_LAMP;
    } else if (starts_with(line, "PLUG:", &arg)) {
        if (parse_bit(arg, &cmd.value)) cmd.type = CMD_PLUG;
    } else if (starts_with(line, "LIMIT:", &arg)) {
        if (parse_int(arg, &cmd.value) &&
            cmd.value >= LIMIT_MIN_C && cmd.value <= LIMIT_MAX_C) {
            cmd.type = CMD_LIMIT;
        }
    } else if (starts_with(line, "STATUS?", &arg)) {
        if (*arg == '\0') cmd.type = CMD_STATUS;
    }
    if (cmd.type == CMD_INVALID) {
        cmd.value = 0;
    }
    return cmd;
}

/* ======================================================================== */
/* Temperature                                                              */
/* ======================================================================== */
int32_t temp_raw_to_tenths(uint32_t raw12, uint32_t vref_mv)
{
    if (raw12 > 4095U) {
        raw12 = 4095U;
    }
    /* mV = raw * Vref / 4095, rounded; 10 mV/degC -> mV == tenths of degC */
    return (int32_t)((raw12 * vref_mv + 2047U) / 4095U);
}

size_t fmt_int(char *buf, int32_t v)
{
    char tmp[11];
    size_t n = 0U, i = 0U;
    uint32_t u;

    if (v < 0) {
        buf[i++] = '-';
        u = (uint32_t)(-(v + 1)) + 1U;  /* safe for INT32_MIN */
    } else {
        u = (uint32_t)v;
    }
    do {
        tmp[n++] = (char)('0' + (u % 10U));
        u /= 10U;
    } while (u != 0U);
    while (n > 0U) {
        buf[i++] = tmp[--n];
    }
    buf[i] = '\0';
    return i;
}

size_t fmt_tenths(char *buf, int32_t tenths)
{
    size_t i = 0U;
    int32_t whole, frac;

    if (tenths < 0) {
        buf[i++] = '-';
        tenths = -tenths;
    }
    whole = tenths / 10;
    frac  = tenths % 10;
    i += fmt_int(&buf[i], whole);
    buf[i++] = '.';
    buf[i++] = (char)('0' + frac);
    buf[i] = '\0';
    return i;
}

/* ======================================================================== */
/* Alarm                                                                    */
/* ======================================================================== */
int alarm_eval(int32_t temp_tenths, int32_t limit_c)
{
    return temp_tenths > limit_c * 10;
}

/* ======================================================================== */
/* Door debounce                                                            */
/* ======================================================================== */
void debounce_init(debounce_t *d, int initial)
{
    d->stable = initial ? 1 : 0;
    d->pending = 0;
    d->since_ms = 0U;
}

int debounce_update(debounce_t *d, int raw, uint32_t now_ms, uint32_t hold_ms)
{
    raw = raw ? 1 : 0;
    if (raw == d->stable) {
        d->pending = 0;                 /* bounce back: start over */
        return 0;
    }
    if (!d->pending) {
        d->pending = 1;
        d->since_ms = now_ms;
        return 0;
    }
    if ((uint32_t)(now_ms - d->since_ms) >= hold_ms) {
        d->stable = raw;
        d->pending = 0;
        return 1;
    }
    return 0;
}
