/* The map of the project: a diary of temperatures that survives a power cut. */

#ifndef FLASHLOG_H
#define FLASHLOG_H
#include <stdint.h>

#define SLOT_SIZE 8 /* number (4 bytes), temperature (2), checksum (2) */

typedef struct {
    uint8_t *flash; /* slots * SLOT_SIZE bytes. Here it is an array, on a board it is flash. */
    uint32_t slots;
    uint32_t last;  /* number of the newest record, 0 = none */
} flashlog_t;

/* Looks through all slots and finds the newest valid record, as after a reboot. */
void flashlog_open(flashlog_t *log, uint8_t *flash, uint32_t slots);

/* Writes the next record. Numbers start at 1. Record n goes to slot (n - 1) % slots,
 * so the oldest record is overwritten. */
void flashlog_append(flashlog_t *log, int16_t temperature);

/* Returns 0 and the temperature of record n, or -1 if it is gone or damaged. */
int flashlog_read(const flashlog_t *log, uint32_t number, int16_t *temperature);

/* Returns 0 and the newest valid temperature, or -1 if there is none. */
int flashlog_latest(const flashlog_t *log, int16_t *temperature);
#endif
