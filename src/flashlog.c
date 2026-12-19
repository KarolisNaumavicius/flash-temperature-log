/* The worker. Writes to the diary and finds the last good page. */

#include "flashlog.h"

#include <stddef.h>

/* CRC-16. Unlike a simple sum, it does not accept a page full of zeros. */
static uint16_t crc16(const uint8_t *data, size_t len)
{
    uint16_t crc = 0xFFFF;
    for (size_t i = 0; i < len; i++) {
        crc ^= (uint16_t)(data[i] << 8);
        for (int bit = 0; bit < 8; bit++)
            crc = (uint16_t)((crc & 0x8000) ? (crc << 1) ^ 0x1021 : crc << 1);
    }
    return crc;
}

/* Where record n lives. */
static uint8_t *slot_of(const flashlog_t *log, uint32_t n)
{
    return log->flash + (size_t)((n - 1) % log->slots) * SLOT_SIZE;
}

/* Packs a record into bytes, always in the same order on every processor. */
static void pack(uint8_t *slot, uint32_t number, int16_t temperature)
{
    uint16_t t = (uint16_t)temperature;
    for (int i = 0; i < 4; i++) slot[i] = (uint8_t)(number >> (8 * i));
    slot[4] = (uint8_t)t;
    slot[5] = (uint8_t)(t >> 8);
    uint16_t crc = crc16(slot, 6);
    slot[6] = (uint8_t)crc;
    slot[7] = (uint8_t)(crc >> 8);
}

/* Returns the number of the record, or 0 if the slot is empty or damaged. */
static uint32_t unpack(const uint8_t *slot, int16_t *temperature)
{
    uint16_t crc = (uint16_t)(slot[6] | slot[7] << 8);
    if (crc != crc16(slot, 6)) return 0;
    *temperature = (int16_t)(uint16_t)(slot[4] | slot[5] << 8);
    uint32_t number = 0;
    for (int i = 0; i < 4; i++) number |= (uint32_t)slot[i] << (8 * i);
    return number;
}

/* We just woke up. Where did we stop last time? */
void flashlog_open(flashlog_t *log, uint8_t *flash, uint32_t slots)
{
    log->flash = flash;
    log->slots = slots;
    log->last = 0;
    for (uint32_t i = 0; i < slots; i++) {
        int16_t t;
        uint32_t number = unpack(flash + (size_t)i * SLOT_SIZE, &t);
        if (number > log->last) log->last = number;
    }
}

/* Writes one new temperature over the oldest one. */
void flashlog_append(flashlog_t *log, int16_t temperature)
{
    log->last++;
    pack(slot_of(log, log->last), log->last, temperature);
}

/* Reads one record by its number. */
int flashlog_read(const flashlog_t *log, uint32_t number, int16_t *temperature)
{
    int16_t t;
    if (number == 0 || unpack(slot_of(log, number), &t) != number) return -1;
    *temperature = t;
    return 0;
}

/* What was the last temperature? */
int flashlog_latest(const flashlog_t *log, int16_t *temperature)
{
    return flashlog_read(log, log->last, temperature);
}
