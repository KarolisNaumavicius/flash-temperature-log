/* Uses a normal file as if it were a flash chip, so you can switch the program off and on. */

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "flashlog.h"

enum { SLOTS = 64, FLASH_SIZE = SLOTS * SLOT_SIZE };

/* Loads the "chip". If there is none yet, we get a new empty one. */
static int load(const char *path, uint8_t *flash)
{
    memset(flash, 0xFF, FLASH_SIZE);
    FILE *f = fopen(path, "rb");
    if (!f) return errno == ENOENT ? 0 : -1;
    size_t n = fread(flash, 1, FLASH_SIZE, f);
    int failed = ferror(f) || n != FLASH_SIZE;
    fclose(f);
    if (failed) errno = EINVAL;
    return failed ? -1 : 0;
}

static int save(const char *path, const uint8_t *flash)
{
    FILE *f = fopen(path, "wb");
    if (!f) return -1;
    size_t n = fwrite(flash, 1, FLASH_SIZE, f);
    return fclose(f) == 0 && n == FLASH_SIZE ? 0 : -1;
}

/* Prints all the records that are still there, oldest first. */
static void show(const flashlog_t *log)
{
    uint32_t first = log->last > log->slots ? log->last - log->slots + 1 : 1;
    if (log->last == 0) puts("empty");
    for (uint32_t n = first; n != log->last + 1; n++) {
        int16_t t;
        if (flashlog_read(log, n, &t) == 0) printf("#%u  %d C\n", n, t);
        else printf("#%u  damaged\n", n);
    }
}

/* Reads the temperature from the command line. */
static int parse_temperature(const char *text, int16_t *out)
{
    char *end;
    long v = strtol(text, &end, 10);
    if (end == text || *end != '\0' || v < -273 || v > INT16_MAX) return -1;
    *out = (int16_t)v;
    return 0;
}

int main(int argc, char **argv)
{
    int adding = argc >= 4 && strcmp(argv[2], "add") == 0;
    int showing = argc == 3 && strcmp(argv[2], "show") == 0;
    if (!adding && !showing) {
        fprintf(stderr, "Usage: %s FILE add TEMPERATURE...\n       %s FILE show\n", argv[0], argv[0]);
        return 2;
    }

    static uint8_t flash[FLASH_SIZE];
    flashlog_t log;
    if (load(argv[1], flash) != 0) {
        perror(argv[1]);
        return 1;
    }
    flashlog_open(&log, flash, SLOTS);

    if (showing) {
        show(&log);
        return 0;
    }
    for (int i = 3; i < argc; i++) {
        int16_t t;
        if (parse_temperature(argv[i], &t) != 0) {
            fprintf(stderr, "%s is not a temperature\n", argv[i]);
            return 1;
        }
        flashlog_append(&log, t);
    }
    if (save(argv[1], flash) != 0) {
        perror(argv[1]);
        return 1;
    }
    return 0;
}
