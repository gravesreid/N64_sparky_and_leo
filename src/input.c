#include <libdragon.h>
#include "input.h"

// per pad: 0 is player 1, 1 is player 2
static int menu_last[2];
static float menu_repeat[2];
static float rumble_time[2];
static bool rumble_on[2];
static bool swapped;

void input_init(void) { joypad_init(); }

bool input_plugged(void) { return joypad_is_connected(JOYPAD_PORT_1); }
bool input_plugged_port(int port) { return joypad_is_connected(port ? JOYPAD_PORT_2 : JOYPAD_PORT_1); }

void input_rumble(float seconds) { input_rumble_port(0, seconds); }
void input_swap(bool on) { swapped = on; }
void input_rumble_port(int who, float seconds)
{
    int port = swapped ? !who : who;
    if (seconds > rumble_time[port]) rumble_time[port] = seconds;
}

static float axis(int v)
{
    // real pads reach about 85; a small dead zone (the Unreal version's 0.2 of full)
    float f = clampf(v / 82.0f, -1, 1);
    float a = fabsf(f);
    if (a < 0.15f) return 0;
    return (f < 0 ? -1 : 1) * clampf((a - 0.15f) / 0.85f, 0, 1);
}

void input_poll(void) { joypad_poll(); }

void input_read_port(controls_t *c, int i, float dt)
{
    joypad_port_t port = i ? JOYPAD_PORT_2 : JOYPAD_PORT_1;
    *c = (controls_t){ 0 };
    if (!joypad_is_connected(port)) {
        if (rumble_on[i]) { joypad_set_rumble_active(port, false); rumble_on[i] = false; }
        rumble_time[i] = 0;
        menu_last[i] = 0;
        return;
    }
    joypad_inputs_t in = joypad_get_inputs(port);
    joypad_buttons_t pr = joypad_get_buttons_pressed(port);
    float sx = axis(in.stick_x), sy = axis(in.stick_y);
    float dx = (in.btn.d_right ? 1 : 0) - (in.btn.d_left ? 1 : 0), dy = (in.btn.d_up ? 1 : 0) - (in.btn.d_down ? 1 : 0);
    c->move_x = sx + dx;
    c->move_y = sy + dy;
    float l = sqrtf(c->move_x * c->move_x + c->move_y * c->move_y);
    if (l > 1) { c->move_x /= l; c->move_y /= l; }
    c->jump = pr.a;
    c->jump_held = in.btn.a;
    c->attack = pr.b;
    c->attack_held = in.btn.b;
    c->crouch = pr.z;
    c->crouch_held = in.btn.z;
    c->recenter = pr.r || pr.l;
    c->l = pr.l;
    c->r = pr.r;
    c->start = pr.start;
    c->confirm = pr.a || pr.start;
    c->back = pr.b;
    if (pr.c_left) c->cam_snap = -1;
    if (pr.c_right) c->cam_snap = 1;
    if (pr.c_up) c->zoom = -1;
    if (pr.c_down) c->zoom = 1;

    // menu directions repeat while held
    int dir = 0;
    if (in.stick_y > 50 || in.btn.d_up) dir = 1;
    else if (in.stick_y < -50 || in.btn.d_down) dir = 2;
    else if (in.stick_x < -50 || in.btn.d_left) dir = 3;
    else if (in.stick_x > 50 || in.btn.d_right) dir = 4;
    if (dir != menu_last[i]) {
        c->menu_dir = dir;
        menu_repeat[i] = 0.4f;
    } else if (dir) {
        menu_repeat[i] -= dt;
        if (menu_repeat[i] <= 0) { c->menu_dir = dir; menu_repeat[i] = 0.12f; }
    }
    menu_last[i] = dir;

    // the rumble pak
    if (rumble_time[i] > 0) {
        rumble_time[i] -= dt;
        if (!rumble_on[i] && joypad_get_rumble_supported(port)) { joypad_set_rumble_active(port, true); rumble_on[i] = true; }
    } else if (rumble_on[i]) {
        joypad_set_rumble_active(port, false);
        rumble_on[i] = false;
    }
}

void input_read(controls_t *c, float dt)
{
    input_poll();
    input_read_port(c, 0, dt);
}
