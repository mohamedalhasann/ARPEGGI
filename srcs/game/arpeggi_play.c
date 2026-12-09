#include "includes/arpeggi.h"

void camera_pose(t_arpeggi *g, double x, double y, double angle)
{
    g->angle = angle;
    g->base->player.pos_x = x;
    g->base->player.pos_y = y;
    g->base->player.dir_x = cos(angle);
    g->base->player.dir_y = sin(angle);
    g->base->player.plane_x = -g->base->player.dir_y * .76;
    g->base->player.plane_y = g->base->player.dir_x * .76;
}

void reset_play(t_arpeggi *g)
{
    camera_pose(g, g->world.spawn.x, g->world.spawn.y, g->world.angle);
    g->clock = 0;
    g->pitch = 0;
    g->mood = 0;
    g->step = 0;
    g->fade = 0;
    g->area = 0;
    g->moved = false;
    g->music_cued = false;
    g->shoal_time = 0;
    g->waypoint = 1;
    g->guide_wait = 0;
    g->guide_x = g->world.path[0].x;
    g->guide_y = g->world.path[0].y;
    g->guide_visible = g->world.n_path > 1;
    g->world.relay = false;
    for (int i = 0; i < g->world.n_doors; ++i) {
        g->world.doors[i].opened = false;
        g->world.doors[i].lift = 0;
    }
}

static void update_guide(t_arpeggi *g, double dt)
{
    if (g->clock <= GUIDE_GREETING_SECONDS)
        return;
    if (g->waypoint >= g->world.n_path) {
        if (g->guide_visible && (g->area == 3
                    || hypot(g->guide_x-g->base->player.pos_x, g->guide_y-g->base->player.pos_y) < 2.2))
            g->guide_visible = false;
        return;
    }
    Point target = g->world.path[g->waypoint];
    double x = target.x - g->guide_x, y = target.y - g->guide_y;
    double range = hypot(g->guide_x-g->base->player.pos_x, g->guide_y-g->base->player.pos_y);
    double distance = hypot(x, y);
    if (g->guide_wait > 0) {
        g->guide_wait -= dt;
        return;
    }
    if (distance < .015) {
        ++g->waypoint;
        g->guide_wait = .16 + (g->waypoint % 5 == 0) * 1.15;
        return;
    }
    if (range > 7 + (g->area == 1 ? 1.6 : 0))
        return;
    double move = fmin(distance, dt * (g->world.speed * 1.18 + (range < 2) * .24));
    double nx = g->guide_x + x * move / distance;
    double ny = g->guide_y + y * move / distance;
    if (passable(&g->world, nx, ny, .12)) {
        g->guide_x = nx;
        g->guide_y = ny;
    }
}

void update_world(t_arpeggi *g, double dt, double forward, double strafe, double turn, bool sprint)
{
    g->clock += dt;
    double length = hypot(forward, strafe);
    if (length > 1) {
        forward /= length;
        strafe /= length;
    }
    t_player *p = &g->base->player;
    double x = p->pos_x, y = p->pos_y;
    double speed = g->world.speed * dt * (sprint ? SPRINT_MULTIPLIER : 1);
    g->angle += turn;
    rotate_player(p, turn);
    move_player(g->base,
        (p->dir_x*forward-p->dir_y*strafe)*speed,
        (p->dir_y*forward+p->dir_x*strafe)*speed);
    g->moved = hypot(x-p->pos_x, y-p->pos_y) > .0001;
    g->step = lerp(g->step, g->moved ? 1 : 0, fmin(1, dt*8));
    x = p->pos_x;
    y = p->pos_y;
    Cell c = cell_at(&g->world, (int)x, (int)y);
    g->area = c.area;
    if (g->world.music_cue == g->area)
        g->music_cued = true;
    g->mood = lerp(g->mood, g->area, fmin(1, dt*1.4));
    for (int i = 0; i < g->world.n_doors; ++i) {
        Door *d = &g->world.doors[i];
        if (d->opened)
            d->lift = fmin(1, d->lift + dt*.95);
    }
    if (g->world.shoal_door >= 0 && g->world.doors[g->world.shoal_door].opened)
        g->shoal_time += dt;
    update_guide(g, dt);
    if (c.tile == '!') {
        g->mode = FADE;
        g->fade = 0;
    }
}

static Cell interaction_target(const t_arpeggi *g, int *x, int *y)
{
    int last_x = -1, last_y = -1;
    for (double d = .12; d <= 1.62; d += .08) {
        *x = (int)floor(g->base->player.pos_x + g->base->player.dir_x*d);
        *y = (int)floor(g->base->player.pos_y + g->base->player.dir_y*d);
        if (*x == last_x && *y == last_y)
            continue;
        last_x = *x;
        last_y = *y;
        Cell c = cell_at(&g->world, *x, *y);
        if (c.door >= 0) {
            const Door *door = &g->world.doors[c.door];
            if (!door->opened && (door->kind != '?' || g->world.relay))
                return c;
            if (door->lift < .93)
                break;
        } else if (c.tile == 'o' && !g->world.relay) {
            return c;
        } else if (wall_material(c.tile) >= 0) {
            break;
        }
    }
    return (Cell){.door = -1};
}

bool can_interact(const t_arpeggi *g)
{
    int x, y;
    Cell c = interaction_target(g, &x, &y);
    return c.door >= 0 || c.tile == 'o';
}

bool interact(t_arpeggi *g)
{
    int x, y;
    Cell c = interaction_target(g, &x, &y);
    if (c.door >= 0) {
        g->world.doors[c.door].opened = true;
        if (c.tile == '$' && g->world.music_cue == MUSIC_EXIT)
            g->music_cued = true;
    } else if (c.tile == 'o') {
        g->world.relay = true;
        for (int i = 0; i < g->world.n_doors; ++i)
            if (g->world.doors[i].kind == '?'
                && hypot(g->world.doors[i].at.x-x-.5, g->world.doors[i].at.y-y-.5) < 8)
                g->world.doors[i].opened = true;
    } else {
        return false;
    }
    audio_event(g->audio);
    return true;
}
