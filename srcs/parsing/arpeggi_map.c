#include "includes/arpeggi.h"
#include <string.h>

Cell cell_at(const World *world, int x, int y)
{
    if (x < 0 || x >= world->w || y < 0 || y >= world->h)
        return (Cell){.tile = 'E', .door = -1, .ceiling = 1};
    return world->cell[y][x];
}

int wall_material(char tile)
{
    if (tile >= 'A' && tile <= 'Q')
        return tile - 'A';
    if (tile == '+')
        return DOOR;
    if (tile == '?')
        return MOSS;
    if (tile == '$')
        return EXIT;
    return -1;
}

static bool clear_cell(const World *world, int x, int y)
{
    Cell c = cell_at(world, x, y);
    if (c.door >= 0)
        return world->doors[c.door].lift >= .93;
    return wall_material(c.tile) < 0;
}

bool passable(const World *world, double x, double y, double radius)
{
    int left = (int)floor(x-radius), right = (int)floor(x+radius);
    int top = (int)floor(y-radius), bottom = (int)floor(y+radius);
    return clear_cell(world, left, top) && clear_cell(world, left, bottom)
        && clear_cell(world, right, top) && clear_cell(world, right, bottom);
}

bool arpeggi_can_move(t_game *base, double x, double y)
{
    const double r = .19;
    return !is_wall(&base->map, (int)floor(x-r), (int)floor(y-r))
        && !is_wall(&base->map, (int)floor(x+r), (int)floor(y-r))
        && !is_wall(&base->map, (int)floor(x-r), (int)floor(y+r))
        && !is_wall(&base->map, (int)floor(x+r), (int)floor(y+r))
        && passable(&base->arpeggi->world, x, y, r);
}

static bool within(const World *w, double x, double y)
{
    return x >= 1 && y >= 1 && x < w->w-1 && y < w->h-1
        && (wall_material(cell_at(w, (int)x, (int)y).tile) < 0
            || cell_at(w, (int)x, (int)y).door >= 0);
}

static bool read_grid(char ***lines, World *w)
{
    const char *row;
    bool spawn = false, done = false;
    while ((row = **lines)) {
        ++*lines;
        if (!strcmp(row, "--")) {
            done = true;
            break;
        }
        int n = (int)strlen(row);
        if (n < 3 || n > WORLD_W || (w->w && w->w != n) || w->h == WORLD_H)
            return false;
        w->w = n;
        int y = w->h++;
        for (int x = 0; x < n; ++x) {
            char c = row[x];
            if (!strchr("0123@!o+?$ABCDEFGHIJKLMNOPQ", c))
                return false;
            Cell *cell = &w->cell[y][x];
            *cell = (Cell){.tile = c, .area = c >= '0' && c <= '3' ? c - '0' : 0,
                .door = -1, .ceiling = 1};
            if (c == '@') {
                if (spawn)
                    return false;
                spawn = true;
                w->spawn = (Point){x+.5, y+.5};
            }
            if (strchr("+?$", c)) {
                if (w->n_doors >= MAX_DOORS)
                    return false;
                cell->door = w->n_doors++;
                w->doors[cell->door] = (Door){.at = {x+.5, y+.5}, .kind = c};
            }
        }
    }
    if (!done || !spawn || w->h < 3)
        return false;
    for (int y = 0; y < w->h; ++y)
        for (int x = 0; x < w->w; ++x)
            if ((x == 0 || x == w->w-1 || y == 0 || y == w->h-1)
                && (wall_material(w->cell[y][x].tile) < 0 || strchr("+?$L", w->cell[y][x].tile)))
                return false;
    for (int i = 0; i < w->n_doors; ++i) {
        Door *d = &w->doors[i];
        int x = (int)d->at.x, y = (int)d->at.y;
        d->vertical = wall_material(cell_at(w, x, y-1).tile) >= 0
            && wall_material(cell_at(w, x, y+1).tile) >= 0;
    }
    return true;
}

static bool actor_line(World *w, const char *line)
{
    char name[24], extra;
    Actor a = {0};
    bool encounter = !strncmp(line, "encounter ", 10);
    if (encounter)
        line += 10;
    int count = sscanf(line, "%23s %lf %lf %lf %lf %lf %lf %c", name, &a.home.x,
        &a.home.y, &a.z, &a.size, &a.drift, &a.reveal, &extra);
    if ((count != 6 && !(encounter && count == 7 && a.reveal > 0 && a.reveal <= 20))
        || !within(w, a.home.x, a.home.y) || !(a.z >= 0 && a.z <= MAX_CEILING_HEIGHT)
        || !(a.size > 0 && a.size <= 3) || !(a.drift >= 0 && a.drift <= 8)
        || w->n_actors == MAX_ACTORS)
        return false;
    for (int i = 0; i < SPRITES; ++i) {
        const char *path = sprite_defs[i].path;
        if (strcmp(name, strrchr(path, '/')+1))
            continue;
        if (encounter && strncmp(path, "fish/", 5) && i != ANGLER)
            return false;
        a.kind = i;
        a.phase = w->n_actors * 2.399963;
        if (encounter && count == 6)
            a.reveal = .65 + (w->n_actors % 6)*.16;
        w->actors[w->n_actors++] = a;
        return true;
    }
    return false;
}

static bool light_line(World *w, const char *line)
{
    double x, y, radius, gain;
    if (sscanf(line, "light %lf %lf %lf %lf", &x, &y, &radius, &gain) != 4
        || !within(w, x, y) || !(radius >= 1 && radius <= 16) || !(gain > 0 && gain <= 1))
        return false;
    for (int row = 0; row < w->h; ++row)
        for (int col = 0; col < w->w; ++col) {
            double falloff = fmax(0, 1-hypot(col+.5-x, row+.5-y)/radius);
            w->light[row][col] += (float)(gain*falloff*falloff);
        }
    return true;
}

static bool ceiling_line(World *w, const char *line)
{
    int x0, y0, x1, y1;
    double height;
    char extra;
    if (sscanf(line, "ceiling %3d %3d %3d %3d %lf %c", &x0, &y0, &x1, &y1, &height, &extra) != 5
        || x0 < 1 || y0 < 1 || x1 < x0 || y1 < y0 || x1 >= w->w-1 || y1 >= w->h-1
        || (height != 0 && !(height >= 1 && height <= MAX_CEILING_HEIGHT)))
        return false;
    for (int y = y0; y <= y1; ++y)
        for (int x = x0; x <= x1; ++x)
            w->cell[y][x].ceiling = (float)height;
    return true;
}

static bool shaft_line(World *w, const char *line)
{
    LightShaft l;
    char extra;
    if (sscanf(line, "shaft %lf %lf %lf %lf %c", &l.at.x, &l.at.y, &l.radius, &l.strength, &extra) != 4
        || !within(w, l.at.x, l.at.y) || !(l.radius >= .1 && l.radius <= 4)
        || !(l.strength > 0 && l.strength <= 1) || w->n_shafts == MAX_SHAFTS)
        return false;
    w->shafts[w->n_shafts++] = l;
    return true;
}

static bool read_directive(World *w, const char *line)
{
    double x, y;
    if (!strcmp(line, "music shoal")) {
        w->music_cue = MUSIC_SHOAL;
        w->shoal_door = -1;
        return true;
    }
    if (!strncmp(line, "music shoal ", 12)) {
        int col, row;
        char extra;
        if (sscanf(line+12, "%3d %3d %c", &col, &row, &extra) != 2)
            return false;
        Cell cell = cell_at(w, col, row);
        if (cell.door < 0)
            return false;
        w->music_cue = MUSIC_SHOAL;
        w->shoal_door = cell.door;
        return true;
    }
    if (!strcmp(line, "music exit")) {
        w->music_cue = MUSIC_EXIT;
        w->shoal_door = -1;
        return true;
    }
    if (!strncmp(line, "music area ", 11)) {
        char area = line[11];
        if (area < '0' || area > '3' || line[12])
            return false;
        w->music_cue = area-'0';
        w->shoal_door = -1;
        return true;
    }
    if (!strncmp(line, "ceiling ", 8))
        return ceiling_line(w, line);
    if (!strncmp(line, "shaft ", 6))
        return shaft_line(w, line);
    if (!strncmp(line, "light ", 6))
        return light_line(w, line);
    if (!strncmp(line, "angle ", 6))
        return sscanf(line+6, "%lf", &w->angle) == 1 && isfinite(w->angle);
    if (!strncmp(line, "speed ", 6))
        return sscanf(line+6, "%lf", &w->speed) == 1 && w->speed >= .25 && w->speed <= 4;
    if (!strcmp(line, "fixture")) {
        w->fixture = true;
        return true;
    }
    if (sscanf(line, "guidepoint %lf %lf", &x, &y) == 2) {
        if (w->n_path == MAX_WAYPOINTS || !within(w, x, y))
            return false;
        w->path[w->n_path++] = (Point){x, y};
        return true;
    }
    return actor_line(w, line);
}

static Point neighbor(Point p, int direction)
{
    static const int dx[] = {1, -1, 0, 0}, dy[] = {0, 0, 1, -1};
    return (Point){p.x + dx[direction], p.y + dy[direction]};
}

static bool reachable(const World *w, bool relayed, char marker)
{
    bool visited[WORLD_H][WORLD_W] = {{0}};
    Point queue[WORLD_W * WORLD_H];
    int head = 0, tail = 0;
    queue[tail++] = w->spawn;
    visited[(int)w->spawn.y][(int)w->spawn.x] = true;
    while (head < tail) {
        Point p = queue[head++];
        if (cell_at(w, (int)p.x, (int)p.y).tile == marker)
            return true;
        for (int i = 0; i < 4; ++i) {
            Point next = neighbor(p, i);
            int x = (int)next.x, y = (int)next.y;
            if (within(w, next.x, next.y) && !visited[y][x]
                && (relayed || cell_at(w, x, y).tile != '?')) {
                visited[y][x] = true;
                queue[tail++] = next;
            }
        }
    }
    return false;
}

static bool check_route(const World *w)
{
    if (!w->fixture && (w->n_path < 2 || !reachable(w, false, 'o')
            || !reachable(w, true, '!')))
        return false;
    for (int i = 1; i < w->n_path; ++i) {
        Point a = w->path[i-1], b = w->path[i];
        int steps = 1+(int)ceil(hypot(b.x-a.x, b.y-a.y)*30);
        for (int j = 0; j <= steps; ++j) {
            double x = lerp(a.x, b.x, j/(double)steps), y = lerp(a.y, b.y, j/(double)steps);
            if (!within(w, x-.12, y-.12) || !within(w, x+.12, y-.12)
                || !within(w, x-.12, y+.12) || !within(w, x+.12, y+.12))
                return false;
        }
    }
    return true;
}

static void limit_drift(World *w)
{
    for (int i = 0; i < w->n_actors; ++i) {
        Actor *a = &w->actors[i];
        double d = a->drift;
        while (d > .005) {
            bool safe = true;
            for (int j = 0; j < 32 && safe; ++j) {
                double angle = j*(6.28318530718/32);
                double x = a->home.x+d*cos(angle), y = a->home.y+.64*d*sin(angle);
                safe = passable(w, x, y, .15);
            }
            if (safe)
                break;
            d *= .75;
        }
        a->drift = d > .005 ? d : 0;
    }
}

/* Assign the room's palette to semantic tiles by proximity. */
static void complete_areas(World *w)
{
    for (int y = 1; y < w->h-1; ++y)
        for (int x = 1; x < w->w-1; ++x) {
            Cell *c = &w->cell[y][x];
            if (!strchr("o!+?$", c->tile))
                continue;
            for (int i = 0; i < 4; ++i) {
                Point p = neighbor((Point){x, y}, i);
                char tile = cell_at(w, (int)p.x, (int)p.y).tile;
                if (tile >= '0' && tile <= '3') {
                    c->area = tile - '0';
                    break;
                }
            }
        }
}

/* The base parser uses this grid for its ordinary enclosure and spawn checks. */
static bool make_cub_grid(t_map *map, const World *w)
{
    char **grid = calloc((size_t)w->h + 1, sizeof(*grid));
    if (!grid)
        return false;
    for (int y = 0; y < w->h; ++y) {
        grid[y] = malloc((size_t)w->w + 1);
        if (!grid[y]) {
            while (y > 0)
                free(grid[--y]);
            free(grid);
            return false;
        }
        for (int x = 0; x < w->w; ++x) {
            Cell cell = w->cell[y][x];
            grid[y][x] = cell.tile == '@' ? 'E'
                : wall_material(cell.tile) >= 0 && cell.door < 0 ? '1' : '0';
        }
        grid[y][w->w] = 0;
    }
    map->grid = grid;
    return true;
}

bool arpeggi_load_map(t_game *base, char **lines)
{
    t_arpeggi *g = calloc(1, sizeof(*g));
    if (!g)
        return false;
    g->base = base;
    base->arpeggi = g;
    World *w = &g->world;
    w->speed = 1.12;
    w->music_cue = MUSIC_NONE;
    w->shoal_door = -1;
    bool ok = read_grid(&lines, w);
    while (ok && *lines) {
        if (**lines && **lines != '#')
            ok = read_directive(w, *lines);
        ++lines;
    }
    bool has_exit = false;
    for (int i = 0; i < w->n_doors; ++i)
        has_exit |= w->doors[i].kind == '$';
    bool has_shoal = false;
    for (int i = 0; i < w->n_actors; ++i)
        has_shoal |= w->actors[i].reveal > 0;
    if (!ok || (w->music_cue == MUSIC_EXIT && !has_exit)
        || (w->music_cue == MUSIC_SHOAL && !has_shoal) || !check_route(w)) {
        fprintf(stderr, "%s: invalid ARPEGGI layout, directive, or route\n", base->map.file_name);
        return false;
    }
    complete_areas(w);
    limit_drift(w);
    return make_cub_grid(&base->map, w);
}
