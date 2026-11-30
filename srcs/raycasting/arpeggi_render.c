#include "includes/arpeggi.h"

typedef struct {
    double d, u, bottom, top, texture_top;
    int material, side;
} Surface;

typedef struct {
    double x, y, z, size, phase, heading;
    int kind;
} Sprite;

static const int floor_a[] = {CERAMIC, STONE, COLOR_FLOOR, CRACKED};
static const int ceiling_a[] = {CAUSTIC_0, WATER, COLOR_CEILING, ARCHITECTURE};
static const int haze[][3] = {{20,42,59}, {13,37,55}, {50,29,56}, {143,104,88}};
static const double fog_rate[] = {.073,.129,.064,.037};
static const double ambient[] = {.99,.86,.96,1.05};

static uint32_t sample(const mlx_texture_t *tex, int x, int y)
{
    const uint8_t *p = tex->pixels + ((size_t)y * tex->width + x)*4;
    return rgba(p[0], p[1], p[2], p[3]);
}

static uint32_t repeat(const mlx_texture_t *tex, double x, double y)
{
    int ix = (int)floor(x * tex->width) & (tex->width - 1);
    int iy = (int)floor(y * tex->height) & (tex->height - 1);
    return sample(tex, ix, iy);
}

static uint32_t blended(uint32_t src, uint32_t dst, unsigned a)
{
    unsigned rest = 255-a;
    return rgba(((src&255)*a+(dst&255)*rest)/255,
        (((src>>8)&255)*a+((dst>>8)&255)*rest)/255,
        (((src>>16)&255)*a+((dst>>16)&255)*rest)/255, 255);
}

static double local_light(const World *world, double x, double y)
{
    if (x < .5 || y < .5 || x >= world->w-1.5 || y >= world->h-1.5)
        return 0;
    double fx = x-.5, fy = y-.5;
    int a = (int)fx, b = (int)fy;
    return lerp(lerp(world->light[b][a], world->light[b][a+1], fx-a),
        lerp(world->light[b+1][a], world->light[b+1][a+1], fx-a), fy-b);
}

static uint32_t shade(const t_arpeggi *g, uint32_t c, double d, double light, int x, int y)
{
    static const int dither[4][4] = {
        {0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}
    };
    int area = (int)g->mood, next = area < 3 ? area+1 : area;
    double f = g->mood-area;
    double fog = d * lerp(fog_rate[area], fog_rate[next], f);
    double visible = 1 / (1 + fog * fog);
    double grain = (dither[y&3][x&3] - 7.5) * .41;
    int out[3];
    static const double warmth[] = {1.22, 1.02, .82};
    for (int k = 0; k < 3; ++k) {
        double base = ((c >> (k*8)) & 255) * light * lerp(1, warmth[k], fmax(0,g->mood-2));
        double rgb = lerp(lerp(haze[area][k], haze[next][k], f), base, visible) + grain;
        out[k] = (int)clamp(floor(rgb / 4)*4, 0, 255);
    }
    return rgba(out[0], out[1], out[2], c>>24);
}

static double caustic(const t_arpeggi *g, double x, double y)
{
    double tick = g->clock*2.4;
    int frame = (int)tick & 3;
    double u = x*.39 + g->clock*.025;
    double v = y*.39 - g->clock*.018;
    uint32_t a = repeat(g->art.ceiling[CAUSTIC_0+frame], u, v);
    uint32_t b = repeat(g->art.ceiling[CAUSTIC_0+((frame+1)&3)], u, v);
    return lerp(a&255, b&255, tick-floor(tick));
}

static uint32_t open_water(const t_arpeggi *g, double ray_x, double ray_y, double rise)
{
    double climb = clamp(rise*1.5, 0, 1);
    double towards_light = clamp((ray_x*.45-ray_y*.60+.22), 0, 1);
    double depth = (OPEN_WATER_HEIGHT-g->eye)/fmax(.14, rise);
    double x = g->base->player.pos_x+ray_x*depth;
    double y = g->base->player.pos_y+ray_y*depth;
    double ripples = .5+.5*sin(x*1.4+y*.78+g->clock*.62 + sin(y*1.1-g->clock*.35));
    double highlights = clamp((rise-.32)*2.4,0,1);
    double surface = highlights*highlights*fmax(0,caustic(g,x*.38,y*.38)-25)*.47;
    double glimmer = climb*climb*climb * ripples * (4+12*towards_light);
    double light = climb*(.60+.40*towards_light);
    return rgba(11+23*light+glimmer*.37+surface*.63, 29+80*light+glimmer*.92+surface,
        47+63*light+glimmer+surface*.87, 255);
}

static void planes(t_arpeggi *g, double focal, double brightness)
{
    const t_player *p = &g->base->player;
    double step_x = p->plane_x*2/g->width, step_y = p->plane_y*2/g->width;
    for (int y = 0; y < g->height; ++y) {
        double rise = (g->horizon-y-.5)/focal;
        double dist = g->eye/fmax(.0002,-rise);
        double ray_x = p->dir_x-p->plane_x+step_x*.5;
        double ray_y = p->dir_y-p->plane_y+step_y*.5;
        for (int x = 0; x < g->width; ++x, ray_x += step_x, ray_y += step_y) {
            size_t index = (size_t)y*g->width+x;
            if (rise >= 0) {
                g->pixels[index] = open_water(g, ray_x, ray_y, rise);
                g->depth[index] = INFINITY;
                continue;
            }
            double wx = p->pos_x + dist*ray_x, wy = p->pos_y + dist*ray_y;
            Cell c = cell_at(&g->world, (int)floor(wx), (int)floor(wy));
            int area = wall_material(c.tile) >= 0 ? g->area : c.area;
            int material = floor_a[area];
            if (area == 0 && ((int)floor(wx/5)+(int)floor(wy/4)+64)%4 == 2)
                material = SAND;
            const mlx_texture_t *tex = g->art.floor[material];
            double scale = area == 2 ? .55 : 1;
            uint32_t color = dist < 90 ? repeat(tex, wx*scale, wy*scale) : 0;
            double light = brightness*.83 + local_light(&g->world, wx, wy);
            if (dist < 28 && (area == 0 || (area == 1 && c.ceiling == 0)))
                light += fmax(0,caustic(g, wx, wy)-20)*(c.ceiling == 0 ? .0060 : .0038);
            g->pixels[index] = shade(g, color, dist*1.12, light, x, y);
            g->depth[index] = (float)dist;
        }
    }
}

static int screen_row(const t_arpeggi *g, double y)
{
    return (int)clamp(ceil(y-.5), 0, g->height);
}

/* A roof is visible only where its plane intersects this part of the grid ray. */
static void roof_span(t_arpeggi *g, Cell cell, double near, double far, double focal,
    double brightness, int x, t_ray ray)
{
    if (cell.ceiling <= 0)
        return;
    double height = (cell.ceiling-g->eye)*focal;
    int start = screen_row(g, g->horizon-height/fmax(.005,near));
    int end = screen_row(g, g->horizon-height/fmax(.005,far));
    int area = cell.area;
    for (int y = start; y < end; ++y) {
        double dist = height/(g->horizon-y-.5);
        size_t index = (size_t)y*g->width+x;
        if (g->depth[index] <= dist)
            continue;
        double wx = g->base->player.pos_x+dist*ray.ray_x;
        double wy = g->base->player.pos_y+dist*ray.ray_y;
        double light = brightness*.75+local_light(&g->world,wx,wy);
        uint32_t color;
        if (area == 0 && ((int)floor(wx/6)+(int)floor(wy/7)+128)%5 != 2) {
            double wave = caustic(g, wx, wy);
            color = rgba(wave, wave*1.36+12, wave*1.50+20, 255);
        } else {
            int material = area == 0 ? ARCHITECTURE : ceiling_a[area];
            double scale = area == 2 ? .55 : 1;
            color = repeat(g->art.ceiling[material],wx*scale,wy*scale);
        }
        g->pixels[index] = shade(g,color,dist*1.12,light,x,y);
        g->depth[index] = (float)dist;
    }
}

static Surface door_surface(const t_arpeggi *g, const Door *door, t_ray ray, int material)
{
    int side = door->vertical ? 0 : 1;
    double direction = side ? ray.ray_y : ray.ray_x;
    if (fabs(direction) < 1e-10)
        return (Surface){0};
    double d = side ? (door->at.y-g->base->player.pos_y)/direction
        : (door->at.x-g->base->player.pos_x)/direction;
    double u = side ? g->base->player.pos_x+ray.ray_x*d-floor(door->at.x)
        : g->base->player.pos_y+ray.ray_y*d-floor(door->at.y);
    if (d < .015 || u < 0 || u >= 1)
        return (Surface){0};
    return (Surface){d, direction < 0 ? 1-u : u, door->lift,
        1, 1+door->lift, material, side};
}

/* A reflected column begins at the glass and casts back into the visible room. */
typedef struct {
    t_player origin;
    double dx, dy, far, wall_u, roof;
    int material, area;
    double fish_x, fish_y, fish_w, fish_h;
    const mlx_texture_t *fish;
    bool flip;
} Reflection;

static Reflection mirror_view(const t_arpeggi *g, Surface hit, t_ray ray, double focal)
{
    const t_player *p = &g->base->player;
    double wx = p->pos_x+hit.d*ray.ray_x, wy = p->pos_y+hit.d*ray.ray_y;
    Reflection r = {0};
    r.dx = hit.side ? ray.ray_x : -ray.ray_x;
    r.dy = hit.side ? -ray.ray_y : ray.ray_y;
    r.origin.pos_x = wx+r.dx*.001;
    r.origin.pos_y = wy+r.dy*.001;
    t_ray bounce = {0};
    bounce.ray_x = r.dx;
    bounce.ray_y = r.dy;
    bounce.map_x = (int)floor(r.origin.pos_x);
    bounce.map_y = (int)floor(r.origin.pos_y);
    bounce.delta_dist_x = fabs(r.dx) > 1e-7 ? fabs(1/r.dx) : 1e30;
    bounce.delta_dist_y = fabs(r.dy) > 1e-7 ? fabs(1/r.dy) : 1e30;
    calculate_distance(&r.origin,&bounce);
    Cell cell = cell_at(&g->world,bounce.map_x,bounce.map_y);
    r.roof = cell.ceiling;
    r.area = cell.area;
    double d;
    do {
        d = dda_step(&bounce);
        cell = cell_at(&g->world,bounce.map_x,bounce.map_y);
        r.material = wall_material(cell.tile);
    } while (r.material < 0 || r.material == WINDOW
        || (cell.door >= 0 && g->world.doors[cell.door].lift >= .93));
    r.far = hit.d+.001+d;
    r.wall_u = bounce.side ? r.origin.pos_x+d*r.dx : r.origin.pos_y+d*r.dy;
    if (r.material == MIRROR)
        r.material = PANEL;

    double fx = hit.side ? 0 : 2*(wx-p->pos_x);
    double fy = hit.side ? 2*(wy-p->pos_y) : 0;
    double depth = fx*p->dir_x+fy*p->dir_y;
    if (depth > hit.d+.005) {
        double profile = hit.side ? 2*p->dir_x*p->dir_y : -2*p->dir_x*p->dir_y;
        double swim = sin(g->clock*2.45)+g->step*.55*sin(g->clock*6.8);
        r.fish_x = g->width*.5+(-fx*p->dir_y+fy*p->dir_x)*focal/depth;
        r.fish_y = g->horizon+(-.105+swim*.018)*focal/depth;
        r.fish_h = 1.28*focal/depth;
        r.fish_w = r.fish_h*(.85+.15*fabs(profile));
        r.flip = profile < -.025;
        int frame = (int)(g->clock*3+.35*g->step*sin(g->clock*6.8))&1;
        r.fish = g->art.sprite[PELICAN_EEL][frame];
    }
    return r;
}

static uint32_t mirror_pixel(const t_arpeggi *g, const Reflection *r, double near,
    double focal, int x, int y)
{
    static const uint32_t glass = 0xff5e4820;
    double rise = (g->horizon-y-.5)/focal;
    double height = g->eye+rise*r->far;
    double plane = 0;
    const mlx_texture_t *tex = NULL;
    if (height < 0) {
        tex = g->art.floor[floor_a[r->area]];
        plane = -g->eye/rise;
    } else if (r->roof > 0 && height > r->roof) {
        tex = g->art.ceiling[ceiling_a[r->area]];
        plane = (r->roof-g->eye)/rise;
    }
    uint32_t color;
    if (tex) {
        double d = fmax(0,plane-near);
        color = repeat(tex,r->origin.pos_x+r->dx*d,r->origin.pos_y+r->dy*d);
    } else if (r->roof == 0 && height > 3.5) {
        color = open_water(g,r->dx,r->dy,rise);
    } else {
        color = repeat(g->art.wall[r->material],r->wall_u,-height);
    }
    color = blended(glass,shade(g,color,r->far,.70,x,y),105);
    if (r->fish) {
        double u = (x+.5-r->fish_x)/r->fish_w+.5;
        double v = (y+.5-r->fish_y)/r->fish_h+.5;
        if (u >= 0 && u < 1 && v >= 0 && v < 1) {
            int tx = (int)(u*r->fish->width);
            if (r->flip)
                tx = r->fish->width-1-tx;
            uint32_t fish = sample(r->fish,tx,(int)(v*r->fish->height));
            if (fish>>24) {
                uint32_t lit = shade(g,fish,near,1.57,x,y);
                uint32_t teal = blended(rgba(95,169,161,255),lit,55);
                color = blended(teal,color,fish>>24);
            }
        }
    }
    return color;
}

static void column(t_arpeggi *g, Surface hit, double focal, double brightness, int x, t_ray ray)
{
    const mlx_texture_t *image = g->art.wall[hit.material];
    double projection = focal/fmax(.015,hit.d);
    int start = screen_row(g, g->horizon-(hit.top-g->eye)*projection);
    int end = screen_row(g, g->horizon-(hit.bottom-g->eye)*projection);
    int u = (int)clamp(hit.u*image->width, 0, image->width-1);
    double wx = g->base->player.pos_x+hit.d*ray.ray_x;
    double wy = g->base->player.pos_y+hit.d*ray.ray_y;
    double light = brightness*(hit.side ? .84 : 1)+local_light(&g->world,wx,wy);
    if (hit.material == EXIT)
        light = 1.60;
    if (hit.material == PRISM || hit.material == RIPPLE)
        light += .10*sin(g->clock*1.45+hit.d*.43);
    if (g->mood < 1.7 && hit.material != EXIT)
        light += fmax(0,caustic(g,wx,wy)-22)*.0038;
    bool mirror = hit.material == MIRROR;
    Reflection reflection;
    if (mirror && start < end)
        reflection = mirror_view(g,hit,ray,focal);
    for (int y = start; y < end; ++y) {
        size_t i = (size_t)y*g->width+x;
        if (g->depth[i] < hit.d-.001)
            continue;
        double z = g->eye+(g->horizon-y-.5)/projection;
        double tex_y = mirror ? (hit.top-z)/(hit.top-hit.bottom) : hit.texture_top-z;
        int v = (int)floor(tex_y*image->height) & (image->height-1);
        uint32_t color = sample(image, u, v);
        if (mirror) {
            uint32_t lit = shade(g,color,hit.d,light,x,y);
            uint32_t rear = (color>>24) == 255 ? 0
                : mirror_pixel(g,&reflection,hit.d,focal,x,y);
            g->pixels[i] = blended(lit,rear,color>>24);
            g->depth[i] = (float)hit.d;
        } else if (color>>24) {
            uint32_t lit = shade(g, color, hit.d, light, x, y);
            g->pixels[i] = blended(lit, g->pixels[i], color>>24);
            if ((color>>24) == 255)
                g->depth[i] = (float)hit.d;
        }
    }
}

static double ridge_height(const t_arpeggi *g, t_ray ray, double d)
{
    double x = g->base->player.pos_x+ray.ray_x*d;
    double y = g->base->player.pos_y+ray.ray_y*d;
    double profile = 3.55+.54*sin(x*.66+y*.26)+.32*cos(y*.90-x*.20);
    return floor(profile*9)/9;
}

/* A door keeps its own opening height below the full-height bulkhead. */
static void draw_door(t_arpeggi *g, Cell cell, t_ray ray, double focal, double brightness, int x)
{
    const Door *door = &g->world.doors[cell.door];
    int material = wall_material(cell.tile);
    Surface slab = door_surface(g,door,ray,material);
    if (slab.d <= 0)
        return;
    double roof = cell.ceiling > 0 ? cell.ceiling : ridge_height(g,ray,slab.d);
    if (roof > 1) {
        int bulkhead = cell.tile == '?' ? MOSS : PANEL;
        column(g,(Surface){slab.d,slab.u,1,roof,roof,bulkhead,slab.side},
            focal,brightness,x,ray);
    }
    if (door->lift < 1)
        column(g,slab,focal,brightness,x,ray);
}

static double mirror_u(const World *world, t_ray ray, double fraction)
{
    int dx = ray.side == 1, dy = ray.side == 0;
    int left = 0, right = 0;
    while (cell_at(world,ray.map_x-(left+1)*dx,ray.map_y-(left+1)*dy).tile == 'Q')
        ++left;
    while (cell_at(world,ray.map_x+(right+1)*dx,ray.map_y+(right+1)*dy).tile == 'Q')
        ++right;
    return (left+fraction)/(left+1.0+right);
}

static void walls(t_arpeggi *g, double focal, double brightness, bool glass)
{
    for (int x = 0; x < g->width; ++x) {
        Surface layers[WORLD_W+WORLD_H];
        int n = 0;
        t_ray ray = {0};
        init_ray_direction(&g->base->player, &ray, x, g->width);
        calculate_distance(&g->base->player, &ray);
        Cell previous = cell_at(&g->world,ray.map_x,ray.map_y);
        if (!glass && previous.door >= 0)
            draw_door(g,previous,ray,focal,brightness,x);
        double near = 0;
        for (;;) {
            double d = dda_step(&ray);
            Cell c = cell_at(&g->world,ray.map_x,ray.map_y);
            int material = wall_material(c.tile);
            bool solid = material >= 0 && material != WINDOW && c.door < 0;
            double u = ray.side ? g->base->player.pos_x+ray.ray_x*d : g->base->player.pos_y+ray.ray_y*d;
            u -= floor(u);
            if (material == MIRROR)
                u = mirror_u(&g->world,ray,u);
            if ((!ray.side && ray.ray_x > 0) || (ray.side && ray.ray_y < 0))
                u = 1-u;
            if (!glass) {
                roof_span(g,previous,near,d,focal,brightness,x,ray);
                if (solid || c.ceiling != previous.ceiling) {
                    double ridge = ridge_height(g,ray,d);
                    double a = previous.ceiling > 0 ? previous.ceiling : ridge;
                    double b = c.ceiling > 0 ? c.ceiling : ridge;
                    double top = solid ? a : fmax(a,b);
                    double bottom = solid ? 0 : fmin(a,b);
                    int face = solid ? material : (c.area == 0 && previous.area == 0 ? PANEL : ROCK);
                    double frame_top = face == MIRROR ? 1.48 : 1;
                    if (top > frame_top && (face == MURAL || face == DOOR || face == EXIT || face == MIRROR)) {
                        column(g,(Surface){d,u,frame_top,top,top,PANEL,ray.side},focal,brightness,x,ray);
                        top = frame_top;
                    }
                    column(g,(Surface){d,u,bottom,top,top,face,ray.side},focal,brightness,x,ray);
                }
                if (material == WINDOW) {
                    double roof = previous.ceiling > 0 ? previous.ceiling : ridge_height(g,ray,d);
                    if (roof > 1)
                        column(g,(Surface){d,u,1,roof,roof,PANEL,ray.side},focal,brightness,x,ray);
                }
            }
            if (solid)
                break;
            if (glass && material == WINDOW)
                layers[n++] = (Surface){d,u,0,1,1,material,ray.side};
            if (!glass && c.door >= 0)
                draw_door(g,c,ray,focal,brightness,x);
            previous = c;
            near = d;
        }
        while (n > 0)
            column(g,layers[--n],focal,brightness,x,ray);
    }
}

static void shafts(t_arpeggi *g, double focal)
{
    const t_player *p = &g->base->player;
    uint32_t color = rgba(113,185,180,255);
    for (int j = 0; j < g->world.n_shafts; ++j) {
        LightShaft shaft = g->world.shafts[j];
        double dx = shaft.at.x-p->pos_x, dy = shaft.at.y-p->pos_y;
        double depth = dx*p->dir_x+dy*p->dir_y;
        if (depth < .65 || depth > 38)
            continue;
        double roof = cell_at(&g->world,(int)shaft.at.x,(int)shaft.at.y).ceiling;
        double range = roof > 0 ? roof : OPEN_WATER_HEIGHT;
        double angle = dx*p->dir_y-dy*p->dir_x;
        double mid = g->width*.5-angle*focal/depth;
        double high = g->horizon-(range-g->eye)*focal/depth;
        double low = g->horizon+g->eye*focal/depth;
        double width = shaft.radius*focal/depth;
        double strength = shaft.strength/(1+depth*.075);
        for (int y = screen_row(g,high); y < screen_row(g,low); ++y) {
            double level = (y+.5-high)/(low-high);
            double center = mid + (level-.4)*width*.86;
            double spread = width*(.34 + .68*level);
            for (int x = (int)clamp(ceil(center-spread),0,g->width);
                    x < (int)clamp(ceil(center+spread),0,g->width); ++x) {
                size_t index = (size_t)y*g->width+x;
                if (g->depth[index] < depth)
                    continue;
                double off = (x+.5-center)/spread;
                double edge = fmax(0,1-off*off);
                double ripple = .55+.45*sin(off*13+level*2.6+g->clock*.80+j);
                unsigned opacity = (unsigned)(255*strength*edge*edge*(1-level)*(.58+.42*ripple));
                g->pixels[index] = blended(color,g->pixels[index],opacity);
            }
        }
    }
}

static bool draw_sprite(t_arpeggi *g, Sprite s, double focal, double brightness)
{
    double dx = s.x-g->base->player.pos_x, dy = s.y-g->base->player.pos_y;
    double z = dx*g->base->player.dir_x+dy*g->base->player.dir_y;
    if (z < .16 || z > 48)
        return false;
    double right = -dx*g->base->player.dir_y+dy*g->base->player.dir_x;
    double size = focal*s.size/z;
    double facing = sin(s.heading-g->angle);
    int profile = sprite_defs[s.kind].facing;
    double width = size*(profile ? .72+.28*fabs(facing) : 1);
    double left = g->width/2.0 + right*focal/z - width*.5;
    double top = g->horizon + (g->eye-s.z)*focal/z - size*.5;
    int x0 = (int)clamp(ceil(left), 0, g->width);
    int y0 = (int)clamp(ceil(top), 0, g->height);
    int x1 = (int)clamp(ceil(left+width), 0, g->width);
    int y1 = (int)clamp(ceil(top+size), 0, g->height);
    if (x0 == x1 || y0 == y1)
        return false;
    int frame = g->art.sprite[s.kind][1] && ((int)(g->clock*3+s.phase)&1);
    const mlx_texture_t *tex = g->art.sprite[s.kind][frame];
    bool reverse = profile * facing < 0;
    if (s.kind == GUIDE || s.kind == JELLY || s.kind == PALE_JELLY
        || s.kind == POLYP || s.kind == SIGNAL)
        brightness = fmax(1.28, brightness);
    bool visible = false;
    for (int y = y0; y < y1; ++y) {
        int v = (int)clamp((y+.5-top)*tex->height/size, 0, tex->height-1);
        for (int x = x0; x < x1; ++x) {
            size_t i = (size_t)y*g->width+x;
            if (z >= g->depth[i])
                continue;
            int u = (int)clamp((x+.5-left)*tex->width/width, 0, tex->width-1);
            uint32_t c = sample(tex, reverse ? (int)tex->width-u-1 : u, v);
            if (c>>24) {
                uint32_t lit = shade(g, c, z, brightness, x, y);
                g->pixels[i] = blended(lit, g->pixels[i], c>>24);
                g->depth[i] = (float)z;
                visible = true;
            }
        }
    }
    return visible;
}

static void actors(t_arpeggi *g, double focal, double brightness)
{
    double reveal_time = g->world.shoal_door >= 0 ? g->shoal_time : g->clock;
    bool hide_encounter = g->mode == TITLE
        || (g->mode == SETTINGS && g->previous_menu == TITLE)
        || (g->world.music_cue == MUSIC_SHOAL && audio_music_loading(g->audio));
    for (int i = 0; i < g->world.n_actors; ++i) {
        Actor a = g->world.actors[i];
        bool encounter = a.reveal > 0;
        if (encounter && (hide_encounter || reveal_time < a.reveal))
            continue;
        if (a.kind == SIGNAL && g->world.relay
            && cell_at(&g->world, (int)a.home.x, (int)a.home.y).tile == 'o')
            a.kind = POLYP;
        double phase = a.phase;
        if (a.kind == SCHOOL)
            phase = floor(a.home.x/4) + .18*(a.home.x+a.home.y);
        const SpriteDef *sprite = &sprite_defs[a.kind];
        double t = g->clock*sprite->swim_rate + phase;
        double x = a.home.x+a.drift*cos(t), y = a.home.y+a.drift*.64*sin(t);
        if (!passable(&g->world, x, y, .14)) {
            x = a.home.x;
            y = a.home.y;
        }
        double z = a.z + sin(t*1.31)*sprite->bob;
        if (a.kind == BUBBLE || a.kind == MOTE) {
            double ceiling = cell_at(&g->world,(int)x,(int)y).ceiling;
            if (a.kind == BUBBLE) {
                double height = ceiling > 0 ? ceiling : OPEN_WATER_HEIGHT;
                z = .1+(height-.23)*fmod(t*.42,1);
            } else if (ceiling == 0) {
                z += .10*sin(g->clock*.59+a.phase);
            }
        }
        bool visible = draw_sprite(g,
            (Sprite){x,y,z,a.size,a.phase,atan2(.64*cos(t),-sin(t)),a.kind},
            focal, encounter ? brightness*1.27 : brightness);
        if (visible && encounter && g->mode == PLAY && g->world.music_cue == MUSIC_SHOAL)
            g->music_cued = true;
    }
    if (g->guide_visible) {
        Point to = g->world.path[g->waypoint < g->world.n_path ? g->waypoint : g->world.n_path-1];
        double heading = atan2(to.y-g->guide_y, to.x-g->guide_x);
        double z = .57+.09*sin(g->clock*1.9);
        draw_sprite(g, (Sprite){g->guide_x,g->guide_y,z,.69,0,heading,GUIDE}, focal, 1.45);
        for (int i = 0; i < 2; ++i)
            draw_sprite(g, (Sprite){g->guide_x-.18*(i+1)*cos(heading),
                g->guide_y-.18*(i+1)*sin(heading),z-.04*(i+1),.047-i*.011,0,0,POLYP},
                focal, brightness);
    }
}

void render_world(t_arpeggi *g)
{
    int area = (int)g->mood, next = area < 3 ? area+1 : area;
    double light = lerp(ambient[area], ambient[next], g->mood-area);
    double focal = g->width/(2*.76);
    g->horizon = g->height*.5+focal*tan(g->pitch);
    g->eye = .51;
    if (g->settings.motion)
        g->eye += .019*sin(g->clock*1.42) + g->step*.012*sin(g->clock*5.7);
    planes(g, focal, light);
    walls(g, focal, light, false);
    shafts(g, focal);
    actors(g, focal, light);
    walls(g, focal, light, true);
}
