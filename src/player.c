// Sparky, as the Unreal version's ASparkyCharacter. Third person, N64 style: the stick moves
// relative to the camera, A jumps (again in the air for a somersault, with Z held for a backflip
// or long jump), B swipes (in the air: a pounce), Z in the air ground-pounds. Sticks to velcro
// walls and jumps off them. Holds B at a broken conduit to weld it once he has the welder.

#include "game.h"

player_t player;

#define HALF_HEIGHT 44.0f
#define SWIPE_TIME 0.3f
#define POUNCE_TIME 0.45f
#define FLIP_DURATION 0.5f

static void end_cling(bool jump_off);
static void finish_slam(void);

void player_init(void)
{
    memset(&player, 0, sizeof player);
    body_init(&player.body, V(0, 0, 200), 36, HALF_HEIGHT);
    body_t *b = &player.body;
    b->max_speed = 720;
    b->max_accel = 2600;
    b->braking = 3000;
    b->friction = 8;
    b->jump_z = 760;
    b->jump_hold_max = 0.14f;
    b->air_control = 0.8f;
    b->gravity = 2.4f;
    b->orient_to_move = true;
    b->rot_rate = 1100;
    b->step = 30;
    player.base_gravity = 2.4f;
    player.health = MAX_HEALTH;
    camera_init();
    player.interact = -1;
#ifdef DEV_GOD
    player.god = true;
#endif
    rig_build(&player.rig, CR_SPARKY, 0);
    player.rig.base_z = -HALF_HEIGHT;
}

// ---------------------------------------------------------------- the chapter's state

void player_set_hat(bool on)
{
    player.hat = on;
    rig_set_hat(&player.rig, on && !player.big);
}

void player_set_gravity(float scale)
{
    player.base_gravity = scale;
    if (!player.cling) player.body.gravity = scale;
}

void player_set_zone_gravity(float scale)
{
    player.zone_gravity = scale;
    player.zone_time = 0.1f;
}

void player_set_ice(float a)
{
    player.ice = a;
    player.body.friction = lerpf(8, 0.5f, a);
    player.body.braking = lerpf(3000, 200, a);
    player.body.max_accel = lerpf(2600, 900, a);
}

// Chapter 6: play as transformed Fluffernutter (true) or Sparky (false)
void player_set_form(bool fluff)
{
    if (fluff == player.big) return;
    player.big = fluff;
    // keep the feet where they are while the capsule changes size
    float old_half = player.body.half, new_half = fluff ? 82 : HALF_HEIGHT;
    player.body.radius = fluff ? 58 : 36;
    player.body.half = new_half;
    player.body.pos.z += new_half - old_half;
    bool hat = player.hat;
    rig_build(&player.rig, fluff ? CR_FLUFFBIG : CR_SPARKY, 0);
    player.rig.base_z = -new_half;
    player.hat = hat;
    rig_set_hat(&player.rig, hat && !fluff);
    player.body.jump_z = fluff ? 700 : 760;
    cams[0].zoom = fluff ? 2 : 1;
}

void player_set_checkpoint(vec3 pos, float yaw)
{
    player.checkpoint = pos;
    player.checkpoint_yaw = yaw;
    player.has_checkpoint = true;
}

void player_place(vec3 pos, float yaw)
{
    if (player.cling) end_cling(false);
    player.slam_state = 0;
    player.attack_time = 0;
    player.pounce = false;
    player.flip_time = 0;
    body_teleport(&player.body, pos);
    player.body.yaw = yaw;
    if (riding()) ride_placed(0);
    player.body.gravity = player.base_gravity;
    camera_place(0, pos, yaw);
    if (!player.has_checkpoint) player_set_checkpoint(pos, yaw);
}

void player_reset_for_chapter(void)
{
    player_set_form(false);
    player.model_hidden = false;
    player.health = MAX_HEALTH;
    player.invuln = 0;
    player.down = false;
    player.welding = false;
    player_set_hat(false);
    player.welder = false;
    player_set_gravity(2.4f);
    player_set_ice(0);
    player.has_checkpoint = false;
    player.rig.flash = 0;
    player.cinematic = false;
    player.attract = false;
    player.body.frozen = false;
    cams[0].shake = 0;
    player.ammo = 0;
    player.fire_cd = 0;
}

void player_cinematic(bool on, vec3 pos, vec3 look)
{
    player.cinematic = on;
    player.cine_pos = pos;
    player.cine_look = look;
    if (on) {
        player.welding = false;
        player.body.vel.x = player.body.vel.y = 0;
    }
}

void player_attract(bool on, vec3 center, float radius)
{
    player.attract = on;
    player.attract_center = center;
    player.attract_radius = radius;
    player.rig.hidden = on;
    player.body.frozen = on;
}

// ---------------------------------------------------------------- damage and respawning

static void knockback(vec3 from, float strength)
{
    vec3 dir = vnorm2d(vsub(player.body.pos, from));
    if (vzero(dir)) dir = vmul(yaw_vec(player.body.yaw), -1);
    body_launch(&player.body, vadd(vmul(dir, strength), V(0, 0, 520)), true, true);
}

void player_hurt(int amount, vec3 from)
{
    if (player.invuln > 0 || player.god || player.down || !playing()) return;
    if (riding() && race_active()) {
        // racing: a hit spins the kart out, nothing worse (and not again right away)
        if (ride.k.spin > 0 || ride.k.spin_safe > 0) return;
        ride_hurt(0, from);
        player.invuln = 1.2f;
        input_rumble(0.25f);
        sfx_at(SFX_HURT, player.body.pos, 0.8f);
        return;
    }
    player.health = maxi(0, player.health - amount);
    player.invuln = 1.6f;
    if (player.cling) end_cling(false);
    player.slam_state = 0;
    player.welding = false;
    if (riding()) ride_hurt(0, from);
    else knockback(from, 650);
    player_shake(6);
    player.rig.flash = 0.8f;
    input_rumble(0.3f);
    sfx_at(SFX_HURT, player.body.pos, 1);
    if (player.health <= 0) {
        player.down = true;
        player.down_time = 0;
        sfx(SFX_DEATH, 1);
        on_player_down();
    }
}

void player_heal(int amount) { player.health = mini(MAX_HEALTH, player.health + amount); }

void player_bounce(float vz, bool reset_jumps)
{
    if (player.slam_state == 1) player.slam_state = 0;
    if (player.body.vel.z < vz) body_launch(&player.body, V(0, 0, vz), false, true);
    if (reset_jumps) {
        player.double_used = false;
        player.pounce_used = false;
    }
}

void player_respawn(void)
{
    if (player.down) player.health = MAX_HEALTH;
    player.down = false;
    player.invuln = 2;
    // (a checkpoint's a cat's height up: a truck's middle is higher, or it'd be in the floor, and through it)
    player_place(vadd(player.checkpoint, V(0, 0, maxf(0, player.body.half - HALF_HEIGHT))), player.checkpoint_yaw);
    player.rig.flash = 0;
    coop_sparky_back();   // (or by Leo, if he'd rather)
}

// Fell in the bog / off into space: lose a paw and go back to the checkpoint
void player_fell_out(void)
{
    if (player.down) return;
    player.health = maxi(0, player.health - 1);
    if (player.health <= 0) {
        player.down = true;
        player.down_time = 0;
        sfx(SFX_DEATH, 1);
        on_player_down();
        return;
    }
    sfx(SFX_HURT, 1);
    player_respawn();
}

// ---------------------------------------------------------------- moves

static void start_slam(void)
{
    player.slam_state = 1;
    player.slam_time = 0;
    player.flip_time = 0;
    player.attack_time = 0;
    player.pounce = false;
    sfx_at(SFX_SWIPE, player.body.pos, 0.6f);
}

static void end_cling(bool jump_off)
{
    player.cling = false;
    player.cling_cd = 0.2f;
    player.body.no_gravity = false;
    player.body.gravity = player.base_gravity;
    player.body.yaw = vec_yaw(player.cling_normal);
    if (jump_off) {
        body_launch(&player.body, vadd(vmul(player.cling_normal, 620), V(0, 0, 1080)), true, true);
        player.flip_time = FLIP_DURATION;
        sfx_at(SFX_VELCRO, player.body.pos, 0.7f);
        sfx_at(SFX_JUMP, player.body.pos, 0.6f);
    }
}

static void try_cling(void)
{
    // NotifyHit: a velcro wall, hit sideways while in the air: stick!
    body_t *b = &player.body;
    if (player.cling || player.cling_cd > 0 || player.down || !b->falling || b->hit < 0) return;
    if (!w_shape_flag(b->hit, SF_VELCRO) || fabsf(b->hit_normal.z) > 0.35f) return;
    player.cling = true;
    player.cling_normal = vnorm2d(b->hit_normal);
    player.slam_state = 0;
    player.pounce = false;
    player.attack_time = 0;
    player.flip_time = 0;
    player.double_used = false;
    player.pounce_used = false;
    b->no_gravity = true;
    b->vel = V(0, 0, 0);
    b->yaw = vec_yaw(vmul(player.cling_normal, -1));
    sfx_at(SFX_VELCRO, b->pos, 1);
}

static void update_attack(void)
{
    if (player.attack_time <= 0) return;
    vec3 fwd = yaw_vec(player.body.yaw);
    vec3 center = vmad(player.body.pos, fwd, player.pounce ? 30 : 60);
    float radius = (player.pounce ? 95 : 105) * (player.big ? 1.7f : 1);
    for (int i = 0; i < MAX_ENEMIES; i++) {
        enemy_t *e = &enemies[i];
        if (!e->alive || e->dead || player.hit_this_swing[i]) continue;
        vec3 ec = e->body.pos;
        if (vdist2d(ec, center) < radius + e->body.radius && fabsf(ec.z - center.z) < 60 + enemy_top(e) - ec.z) {
            player.hit_this_swing[i] = true;
            enemy_take_hit(e, player.big ? 2 : 1, player.body.pos, false);
            player_shake(3);
            if (player.pounce) {
                // bounce back off whatever we pounced on
                body_launch(&player.body, vadd(vmul(fwd, -350), V(0, 0, 650)), true, true);
                player.attack_time = 0;
                player.pounce = false;
                player.pounce_used = false;
                player.double_used = false;
            }
        }
    }
}

static void update_stomp(void)
{
    if (player.body.vel.z > -80) return;
    vec3 F = player_feet();
    for (int i = 0; i < MAX_ENEMIES; i++) {
        enemy_t *e = &enemies[i];
        if (!e->alive || e->dead) continue;
        float top = enemy_top(e);
        if (vdist2d(F, e->body.pos) < e->body.radius + 28 && F.z > top - 35 && F.z < top + 50) {
            bool slam = player.slam_state == 2;
            if (enemy_prickly(e) && !slam) {
                player_hurt(1, e->body.pos);
                player_bounce(700, true);
                return;
            }
            enemy_take_hit(e, slam ? 3 : 1, player.body.pos, true);
            player.slam_state = 0;
            player_bounce(slam ? 1100 : 950, true);
            sfx_at(SFX_BOING, F, 0.8f);
            return;
        }
    }
}

static void finish_slam(void)
{
    player.slam_state = 0;
    vec3 F = player_feet();
    sfx_at(SFX_GROUNDPOUND, F, 1);
    fx_spawn(FX_POOF, F, C3(0.9f, 0.85f, 0.75f), 1.6f);
    player_shake(9);
    input_rumble(0.15f);
    for (int i = 0; i < MAX_ENEMIES; i++) {
        enemy_t *e = &enemies[i];
        if (e->alive && !e->dead && vdist2d(e->body.pos, F) < (player.big ? 400 : 230) && fabsf(e->body.pos.z - F.z) < 150)
            enemy_take_hit(e, player.big ? 3 : 2, F, false);
    }
    if (pods_try_slam(F)) player_bounce(1000, true);
}

#ifdef DEV_AUTO
void player_autoplay(controls_t *c, float dt)
{
    // dev: wander, jump and swipe at random (soak tests, screenshots); 2: weld; 3: climb velcro
    static float t;
    static float dir_x, dir_y = 1;
    t += dt;
#if DEV_AUTO == 2
    player.welder = true;
    c->move_x = c->move_y = 0;
    c->attack_held = true;
    c->confirm |= fmodf(t, 1.5f) < dt;
    return;
#elif DEV_AUTO == 3
    c->move_x = 0;
    c->move_y = t < 0.6f ? -1 : 0;
    c->jump = fmodf(t, 0.55f) < dt && t > 1;
    c->jump_held = true;
    c->confirm |= fmodf(t, 1.5f) < dt;
    return;
#endif
    if (fmodf(t, 2) < dt) {
        vec3 d = vnorm(V(frange(-1, 1), frange(-0.2f, 1), 0));
        dir_x = d.x;
        dir_y = d.y;
    }
    c->move_x = dir_x;
    c->move_y = dir_y;
    c->jump |= frand() < dt * 0.8f;
    c->jump_held = true;
    c->attack |= frand() < dt * 0.5f;
    c->confirm |= fmodf(t, 1.5f) < dt;
}
#endif

void player_update(const controls_t *cin, float dt)
{
    if (riding()) { ride_update(0, cin, dt); return; }
    controls_t c = *cin;
    body_t *b = &player.body;
    b->no_gravity = player.cling;
    // off the edge of the world (whatever he's doing: ground-pounding off it, too)
    if (!player.down && !player.cinematic && b->pos.z < theme.kill_z) { on_fell(); return; }
    // gravity distortions (chapter 7) only hold while Sparky's inside them
    player.zone_time = maxf(0, player.zone_time - dt);
    if (!player.cling) b->gravity = player.base_gravity * (player.zone_time > 0 ? player.zone_gravity : 1);
    player.down_time = player.down ? player.down_time + dt : 0;
    if (player.cinematic) {
        player.welding = false;
        body_update(b, dt);
        return;
    }
    if (player.down) {
        body_update(b, dt);
        return;
    }
    player.invuln = maxf(0, player.invuln - dt);
    player.attack_time = maxf(0, player.attack_time - dt);
    player.flip_time = maxf(0, player.flip_time - dt);
    player.cling_cd = maxf(0, player.cling_cd - dt);
    player.fire_cd = maxf(0, player.fire_cd - dt);
    if (player.attack_time <= 0) player.pounce = false;
    bool air = b->falling;

    // someone to talk to?
    player.interact = -1;
    float best = 240;
    for (int i = 0; i < MAX_NPCS; i++) {
        npc_t *n = &npcs[i];
        if (!n->alive || !n->talk) continue;
        float d = vdist2d(n->pos, b->pos);
        if (d < best && fabsf(n->pos.z - b->pos.z) < 200) { best = d; player.interact = i; }
    }

    if (enemy_close(b->pos)) player.interact = -1;   // (no chatting in the middle of a fight: B swipes)
    vec3 fwd = yaw_vec(cams[0].yaw), right = yaw_vec(cams[0].yaw + 90);
    vec3 wish = vadd(vmul(fwd, c.move_y), vmul(right, c.move_x));
    float wish2 = vdot(wish, wish);

    // welding: hold B at a broken conduit
    repair_t *rep = player.welder && !air ? repair_near() : NULL;
    player.welding = rep && c.attack_held;
    if (player.welding) {
        b->yaw = fixed_turn(b->yaw, vec_yaw(vsub(rep->pos, b->pos)), 720 * dt);
        update_stomp();
        body_update(b, dt);
        return;
    }

    // stuck to velcro
    if (player.cling) {
        b->vel = V(0, 0, 0);
        if (c.jump) end_cling(true);
        else if (c.crouch) end_cling(false);
        body_update(b, dt);
        return;
    }

    // ground pound: hang a moment, then drop like a stone
    if (player.slam_state == 1) {
        player.slam_time += dt;
        b->vel = V(0, 0, 0);
        b->no_gravity = true;
        if (player.slam_time > 0.2f) {
            player.slam_state = 2;
            b->no_gravity = false;
            b->vel = V(0, 0, -2600);
        }
        body_update(b, dt);
        return;
    }
    if (player.slam_state == 2) {
        b->vel = V(0, 0, minf(b->vel.z, -2600));
        update_stomp();
        body_update(b, dt);
        if (!b->falling) finish_slam();
        return;
    }

    if (!player.pounce) body_input(b, wish, 1);

    // jumps
    if (c.jump) {
        if (!air) {
            if (c.crouch_held && wish2 < 0.1f) {
                // backflip: straight up, very high
                body_launch(b, vadd(vmul(yaw_vec(b->yaw), -250), V(0, 0, 1250)), true, true);
                player.flip_time = FLIP_DURATION;
                sfx_at(SFX_DOUBLEJUMP, b->pos, 0.8f);
            } else if (c.crouch_held) {
                // long jump
                vec3 dir = vnorm2d(wish);
                b->yaw = vec_yaw(dir);
                body_launch(b, vadd(vmul(dir, 1350), V(0, 0, 650)), true, true);
                sfx_at(SFX_POUNCE, b->pos, 0.8f);
            } else {
                body_jump(b);
                sfx_at(SFX_JUMP, b->pos, 0.7f);
            }
            player.double_used = false;
            player.pounce_used = false;
        } else if (!player.double_used) {
            // somersault
            player.double_used = true;
            b->vel.z = 880;
            b->jump_hold = 0;
            if (wish2 > 0.1f) {
                vec3 h = vmul(vnorm2d(wish), maxf(vlen2d(b->vel), 450));
                b->vel.x = h.x;
                b->vel.y = h.y;
            }
            player.flip_time = FLIP_DURATION;
            sfx_at(SFX_DOUBLEJUMP, b->pos, 0.8f);
        }
    }
    if (!c.jump_held) body_stop_jump(b);

    // B with rockets in the bazooka: fire one (unless there's somebody to talk to)
    if (c.attack && player.ammo > 0 && !(player.interact >= 0 && !air)) {
        if (player.fire_cd <= 0) {
            if (wish2 > 0.1f) b->yaw = vec_yaw(wish);
            bazooka_fire(b, 0);
            player.ammo--;
            player.fire_cd = 0.55f;
            player_shake(3);
            input_rumble(0.12f);
            if (player.ammo == 0) message("OUT OF ROCKETS", C3(1, 0.6f, 0.3f));
        }
        c.attack = false;
    }
    // B: talk, swipe, or pounce
    if (c.attack && player.attack_time <= 0) {
        if (player.interact >= 0 && !air) {
            on_talk(&npcs[player.interact]);
        } else if (air && !player.pounce_used) {
            player.pounce = true;
            player.pounce_used = true;
            player.attack_time = POUNCE_TIME;
            memset(player.hit_this_swing, 0, sizeof player.hit_this_swing);
            vec3 dir = wish2 > 0.1f ? vnorm2d(wish) : yaw_vec(b->yaw);
            b->yaw = vec_yaw(dir);
            body_launch(b, vadd(vmul(dir, 1150), V(0, 0, 280)), true, true);
            sfx_at(SFX_POUNCE, b->pos, 1);
        } else if (!air) {
            player.pounce = false;
            player.attack_time = SWIPE_TIME;
            memset(player.hit_this_swing, 0, sizeof player.hit_this_swing);
            body_launch(b, vmul(yaw_vec(b->yaw), 380), true, false);
            sfx_at(SFX_SWIPE, b->pos, 1);
        }
    }
    if (c.crouch && air && !player.cling) start_slam();
    player.crouch_amount = finterp(player.crouch_amount, c.crouch_held && !air ? 1 : 0, dt, 14);
    // crouch-walking: slow and quiet (sneaking up on Fluffernutter)
    player.sneaking = c.crouch_held && !air;
    b->max_speed = player.sneaking ? 230 : (player.big ? 640 : 720);

    update_attack();
    update_stomp();
    body_update(b, dt);
    try_cling();
    if (b->landed) {
        if (player.slam_state == 2) finish_slam();
        else if (player.slam_state == 0) sfx_at(SFX_LAND, player_feet(), 0.5f);
        player.flip_time = 0;
        player.double_used = false;
        player.pounce_used = false;
        if (player.pounce) { player.pounce = false; player.attack_time = 0; }
    }

    // footsteps
    if (!b->falling && body_speed2d(b) > 150) {
        player.step_time -= dt * body_speed2d(b) / 450;
        if (player.step_time <= 0) {
            player.step_time = 0.3f;
            sfx_at(SFX_FOOTSTEP, player_feet(), 0.25f);
        }
    }

}

// ---------------------------------------------------------------- the model

void player_animate(float dt)
{
    if (player.attract) return;
    if (riding()) {
        // sitting at the wheel
        pose_t p = { .crouch = 0.55f, .speed = 0 };
        rig_animate(&player.rig, dt, &p);
        player.rig.hidden = false;
        player.rig.flash = player.down ? 0.6f : maxf(0, player.invuln - 0.9f) * 2;
        return;
    }
    body_t *b = &player.body;
    pose_t p = { .speed = body_speed2d(b), .air = b->falling || player.cling, .vz = b->vel.z, .cling = player.cling, .weld = player.welding };
    if (player.attack_time > 0) p.attack = player.pounce ? 0.5f : 1 - player.attack_time / SWIPE_TIME;
    if (player.flip_time > 0) p.flip = 1 - player.flip_time / FLIP_DURATION;
    p.crouch = player.slam_state == 1 ? 0.8f : player.down ? 0.9f : player.crouch_amount * 0.5f;
    rig_animate(&player.rig, dt, &p);
    // blink while invulnerable
    bool blink = player.invuln > 0 && !player.down && fmodf(player.invuln, 0.16f) < 0.06f;
    player.rig.hidden = blink || player.model_hidden;
    if (!player.down) player.rig.flash = maxf(0, player.invuln - 1.3f) * 2.5f;
}

void player_draw(void)
{
    if (player.attract) return;
    if (riding()) { ride_draw(0); return; }
    if (player.ammo > 0) bazooka_draw(player.body.pos, player.body.yaw, player.body.half, false);
    col3 t = player.rig.tint;
    player.rig.tint = w_model_tint(player.body.pos);
    player.rig.flash_color = C3(1, 0.2f, 0.1f);
    rig_draw(&player.rig, player.body.pos, player.body.yaw);
    player.rig.tint = t;
}
