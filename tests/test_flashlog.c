/* The examiner. Pulls the plug at the worst moments. */

#include <string.h>
#include <unistd.h>
#include "flashlog.h"
#include "test.h"

#define SLOTS 4
static uint8_t flash[SLOTS * SLOT_SIZE];
/* Helper: the last temperature, or -9999 if there is none. */
static int latest(const flashlog_t *l) { int16_t t = 0; return flashlog_latest(l, &t) == 0 ? t : -9999; }

/* Write it, read it back. */
static void append(void)
{
    flashlog_t l;
    memset(flash, 0xFF, sizeof flash); /* erased flash is all 0xFF */
    flashlog_open(&l, flash, SLOTS);
    CHECK(latest(&l) == -9999);
    flashlog_append(&l, -12);
    CHECK(latest(&l) == -12);
    flashlog_append(&l, 35);
    CHECK(latest(&l) == 35);
}

/* After every write we restart and must still know the last value. */
static void reboot(void)
{
    flashlog_t l;
    memset(flash, 0xFF, sizeof flash);
    flashlog_open(&l, flash, SLOTS);
    for (int i = 1; i <= 11; i++) { /* wraps around more than twice */
        flashlog_append(&l, (int16_t)(i * 10));
        flashlog_t again;
        flashlog_open(&again, flash, SLOTS);
        CHECK(latest(&again) == i * 10);
        l = again;
    }
}

/* One byte is broken. The older record must save us. */
static void damage(void)
{
    int bad = 0;
    for (int byte = 0; byte < SLOT_SIZE; byte++) {
        flashlog_t l;
        memset(flash, 0xFF, sizeof flash);
        flashlog_open(&l, flash, SLOTS);
        flashlog_append(&l, 21);
        flashlog_append(&l, 22);
        flash[SLOT_SIZE + byte] ^= 0x5A; /* power was lost while writing record 2 */
        flashlog_open(&l, flash, SLOTS);
        bad += latest(&l) != 21;
        flashlog_append(&l, 23);
        flashlog_open(&l, flash, SLOTS);
        bad += latest(&l) != 23;
    }
    CHECK(bad == 0);
}

/* Empty memory must not look like a real record. */
static void zeros_are_not_data(void)
{
    flashlog_t l;
    memset(flash, 0x00, sizeof flash);
    flashlog_open(&l, flash, SLOTS);
    CHECK(latest(&l) == -9999);
    flashlog_append(&l, 5);
    CHECK(latest(&l) == 5);
}

/* Old records can be read until they are overwritten. */
static void history(void)
{
    flashlog_t l;
    int16_t t = 0;
    memset(flash, 0xFF, sizeof flash);
    flashlog_open(&l, flash, SLOTS);
    for (int i = 1; i <= 6; i++) flashlog_append(&l, (int16_t)i);
    CHECK(flashlog_read(&l, 3, &t) == 0 && t == 3);
    CHECK(flashlog_read(&l, 2, &t) == -1); /* record 6 took its place */
    CHECK(flashlog_read(&l, 7, &t) == -1);
}

/* Runs all the checks. */
int main(void)
{
    alarm(20);
    RUN(append); RUN(reboot); RUN(damage); RUN(zeros_are_not_data); RUN(history);
    return REPORT();
}
