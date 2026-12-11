#pragma once
#include "common.h"

// One frame of the N64 pad, as the Unreal version's FControls (from its N64 pad mapping).
// Bools without "held" are presses.
typedef struct {
    float move_x, move_y;    // +x right, +y forward (relative to the camera): stick or D-pad
    float cam_snap;          // -1 / +1: a 45 degree step (C-Left / C-Right)
    int zoom;                // -1 closer, +1 further (C-Up / C-Down)
    bool jump, jump_held;    // A
    bool attack, attack_held;   // B
    bool crouch, crouch_held;   // Z
    bool recenter;           // R or L
    bool l, r;               // ... which
    bool start;
    bool confirm, back;
    int menu_dir;            // 1 up, 2 down, 3 left, 4 right (repeating while held)
} controls_t;

void input_init(void);
void input_poll(void);
void input_read(controls_t *c, float dt);                   // polls, then reads pad 1
void input_read_port(controls_t *c, int port, float dt);    // 0: pad 1, 1: pad 2 (after input_poll)
void input_rumble(float seconds);                           // Sparky's pad
void input_rumble_port(int who, float seconds);            // 0: Sparky's pad, 1: Leo's
void input_swap(bool swapped);                              // Leo's is pad 1, Sparky's pad 2
bool input_plugged(void);
bool input_plugged_port(int port);
