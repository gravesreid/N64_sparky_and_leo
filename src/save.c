#include <libdragon.h>
#include "save.h"

settings_t settings;

#define MAGIC 0x53504C33u       // "SPL3": the longer, harder chapters
#define MAGIC_SHORT 0x53504C32u // "SPL2": 24 chapters, before that (laid out the same)
#define MAGIC_OLD 0x53504C31u   // "SPL1": the first ten

typedef struct __attribute__((packed)) {
    uint32_t magic;
    uint8_t music, reached, pad0, pad1;
    uint32_t all_catnip;
    uint8_t best_catnip[NUM_CHAPTERS];
    uint16_t best_time[NUM_CHAPTERS];
    uint8_t check;
} blob_t;

// (the first ten chapters' saves: kept, and carried over)
typedef struct __attribute__((packed)) {
    uint32_t magic;
    uint8_t music, reached, all_catnip, pad;
    uint8_t best_catnip[10];
    uint16_t best_time[10];
    uint8_t check;
} old_blob_t;

static uint8_t old_checksum(const old_blob_t *b)
{
    const uint8_t *p = (const uint8_t *)b;
    uint8_t s = 0x5A;
    for (size_t i = 0; i < offsetof(old_blob_t, check); i++) s = (uint8_t)(s * 31 + p[i]);
    return s;
}

static uint8_t checksum(const blob_t *b)
{
    const uint8_t *p = (const uint8_t *)b;
    uint8_t s = 0x5A;
    for (size_t i = 0; i < offsetof(blob_t, check); i++) s = (uint8_t)(s * 31 + p[i]);
    return s;
}

static bool have_eeprom;

void save_init(void)
{
    settings = (settings_t){ .music = true, .reached = 1 };
    have_eeprom = eeprom_present() != EEPROM_NONE;
    if (!have_eeprom) return;
    uint8_t buf[(sizeof(blob_t) + 7) & ~7] = { 0 };
    eeprom_read_bytes(buf, 0, sizeof buf);
    blob_t b;
    memcpy(&b, buf, sizeof b);
    if (b.magic == MAGIC_OLD) {
        old_blob_t o;
        memcpy(&o, buf, sizeof o);
        if (o.check != old_checksum(&o)) return;
        settings.music = o.music;
        settings.reached = clampi(o.reached, 1, NUM_CHAPTERS);
        // (but not the records: the chapters have all grown since)
        if (o.best_time[9]) settings.reached = maxi(settings.reached, 11);   // the old ending: on to part two
        save_write();   // (in the new layout from now on)
        return;
    }
    if ((b.magic != MAGIC && b.magic != MAGIC_SHORT) || b.check != checksum(&b)) return;
    settings.music = b.music;
    settings.reached = clampi(b.reached, 1, NUM_CHAPTERS);
    if (b.magic == MAGIC_SHORT) { save_write(); return; }   // (how far, but not the records: they were on shorter, easier chapters)
    settings.all_catnip = b.all_catnip;
    memcpy(settings.best_catnip, b.best_catnip, sizeof b.best_catnip);
    memcpy(settings.best_time, b.best_time, sizeof b.best_time);
}

void save_write(void)
{
    if (!have_eeprom) return;
    blob_t b = { .magic = MAGIC, .music = settings.music, .reached = settings.reached, .all_catnip = settings.all_catnip };
    memcpy(b.best_catnip, settings.best_catnip, sizeof b.best_catnip);
    memcpy(b.best_time, settings.best_time, sizeof b.best_time);
    b.check = checksum(&b);
    uint8_t buf[(sizeof(blob_t) + 7) & ~7] = { 0 };
    memcpy(buf, &b, sizeof b);
    eeprom_write_bytes(buf, 0, sizeof buf);
}
