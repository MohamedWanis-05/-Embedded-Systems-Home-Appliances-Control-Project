/*
 * logic.h - Hardware-independent parts of the firmware: line assembly,
 * command parsing, temperature conversion, alarm rule and door debounce.
 *
 * Nothing here touches a register, so it builds and is unit-tested on a PC
 * (see tests/test_logic.c, run with `make test`).
 */
#ifndef LOGIC_H
#define LOGIC_H

#include <stdint.h>
#include <stddef.h>

/* ---------------- Line assembler ---------------------------------------- */
#define LINE_MAX 32   /* longest accepted command, without the newline */

typedef struct {
    char   buf[LINE_MAX + 1];
    size_t len;
    int    overflow;      /* line too long: ignore it until the next newline */
} line_asm_t;

void line_asm_reset(line_asm_t *la);
/* Feed one received byte. Returns 1 when a complete, non-empty line is in
   la->buf (trimmed, upper-case, NUL-terminated); 0 otherwise. */
int  line_asm_feed(line_asm_t *la, char c);

/* ---------------- Command parser ---------------------------------------- */
typedef enum {
    CMD_INVALID = 0,
    CMD_LAMP,           /* LAMP:0 / LAMP:1   value = 0/1          */
    CMD_PLUG,           /* PLUG:0 / PLUG:1   value = 0/1          */
    CMD_LIMIT,          /* LIMIT:<int>       value = limit in deg C */
    CMD_STATUS          /* STATUS?                                 */
} cmd_type_t;

typedef struct {
    cmd_type_t type;
    int32_t    value;
} command_t;

command_t protocol_parse(const char *line);

/* ---------------- Temperature ------------------------------------------- */
/* LM35 = 10 mV/degC, so millivolts == tenths of a degree. */
int32_t temp_raw_to_tenths(uint32_t raw12, uint32_t vref_mv);

/* Writes e.g. "27.5", "-3.0" and returns the length (buf >= 8 bytes). */
size_t  fmt_tenths(char *buf, int32_t tenths);
/* Writes a signed decimal integer and returns the length (buf >= 12 bytes). */
size_t  fmt_int(char *buf, int32_t v);

/* ---------------- Alarm rule -------------------------------------------- */
/* 1 when the temperature is strictly above the limit, 0 at or below it. */
int alarm_eval(int32_t temp_tenths, int32_t limit_c);

/* ---------------- Door debounce ----------------------------------------- */
typedef struct {
    int      stable;      /* accepted level: 1 = open, 0 = closed */
    int      pending;     /* raw level differs from stable          */
    uint32_t since_ms;    /* when the difference was first seen     */
} debounce_t;

void debounce_init(debounce_t *d, int initial);
/* Returns 1 when the stable level just changed (read it from d->stable). */
int  debounce_update(debounce_t *d, int raw, uint32_t now_ms, uint32_t hold_ms);

#endif /* LOGIC_H */
