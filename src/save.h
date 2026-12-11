#pragma once
#include "common.h"

// Settings and how far you've got, kept in the cartridge's EEPROM (the Unreal version kept
// Saved/SparkyLeo.ini): the music, the furthest chapter reached, and each chapter's records
#define NUM_CHAPTERS 24

typedef struct {
    bool music;
    uint8_t reached;                    // 1..NUM_CHAPTERS
    uint8_t best_catnip[NUM_CHAPTERS];  // the most catnip found
    uint32_t all_catnip;                // a bit per chapter: every catnip in it found
    uint16_t best_time[NUM_CHAPTERS];   // fastest clear, seconds (0: never)
} settings_t;

extern settings_t settings;
void save_init(void);
void save_write(void);
