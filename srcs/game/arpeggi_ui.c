#include "includes/arpeggi.h"
#include "assets/fonts/glyphs.h"
#include <string.h>

static const uint32_t cream = 0xffc5deeb;
static const uint32_t dim = 0xffa49a80;
static const uint32_t ember = 0xff8fa9e5;

static void box(t_arpeggi *g, int x, int y, int w, int h, uint32_t color)
{
    for (int j = y; j < y+h && j < g->height; ++j)
        for (int i = x; i < x+w && i < g->width; ++i)
            if (i >= 0 && j >= 0)
                g->pixels[j*g->width+i] = color;
}

static const unsigned char *glyph(char c)
{
    if (c >= 'A' && c <= 'Z')
        return glyphs[c-'A'];
    if (c >= '0' && c <= '9')
        return glyphs[c-'0'+26];
    const char *symbols = "./-+";
    const char *p = c ? strchr(symbols, c) : NULL;
    return p ? glyphs[36+p-symbols] : NULL;
}

static void label(t_arpeggi *g, int x, int y, int scale, const char *s, uint32_t color)
{
    for (; *s; ++s, x += scale*6) {
        const unsigned char *bits = glyph(*s);
        if (!bits)
            continue;
        for (int row = 0; row < 7; ++row)
            for (int col = 0; col < 5; ++col)
                if ((bits[row] >> (4-col))&1)
                    box(g, x+col*scale, y+row*scale, scale, scale, color);
    }
}

static void center(t_arpeggi *g, int y, int scale, const char *s, uint32_t color)
{
    label(g, (g->width-((int)strlen(s)*6-1)*scale)/2, y, scale, s, color);
}

static void veil(t_arpeggi *g, double amount, uint32_t target, bool gradient)
{
    for (int y = 0; y < g->height; ++y)
        for (int x = 0; x < g->width; ++x) {
            uint32_t c = g->pixels[y*g->width+x];
            double f = amount;
            if (gradient)
                f = clamp(amount + (.5-y/(double)g->height)*.40, 0, 1);
            int r = (int)lerp(c&255, target&255, f);
            int green = (int)lerp((c>>8)&255, (target>>8)&255, f);
            int b = (int)lerp((c>>16)&255, (target>>16)&255, f);
            g->pixels[y*g->width+x] = rgba(r, green, b, 255);
        }
}

static void menu_item(t_arpeggi *g, const char *title, int y, int index)
{
    bool selected = g->selection == index;
    int x = g->width/2;
    if (selected)
        box(g, x-66, y+2, 8, 2, ember);
    center(g, y, 1, title, selected ? cream : dim);
}

int menu_y(const t_arpeggi *g)
{
    if (g->mode == TITLE)
        return (int)(g->height*.61);
    return (int)(g->height*.40);
}

static void settings_screen(t_arpeggi *g)
{
    char rows[5][32];
    snprintf(rows[0], sizeof(rows[0]), "VOLUME  - %d +", g->settings.volume);
    snprintf(rows[1], sizeof(rows[1]), "MOUSE  - %d +", g->settings.sensitivity);
    snprintf(rows[2], sizeof(rows[2]), "FULLSCREEN  %s", g->settings.fullscreen ? "ON" : "OFF");
    snprintf(rows[3], sizeof(rows[3]), "CAMERA MOTION  %s", g->settings.motion ? "ON" : "OFF");
    snprintf(rows[4], sizeof(rows[4]), "BACK");
    center(g, g->height/5, 2, "SETTINGS", cream);
    for (int i = 0; i < 5; ++i)
        menu_item(g, rows[i], menu_y(g)+16*i, i);
}

static void guide_greeting(t_arpeggi *g)
{
    if (!g->guide_visible || g->clock >= GUIDE_GREETING_SECONDS + 2.5)
        return;
    const char *message = g->clock < GUIDE_GREETING_SECONDS
        ? "WELCOME TO THE DEEP" : "FOLLOW ME";
    int width = (int)strlen(message)*6 + 27;
    const t_player *player = &g->base->player;
    Point next = g->world.path[g->waypoint < g->world.n_path
        ? g->waypoint : g->world.n_path-1];
    double heading = atan2(next.y-g->guide_y, next.x-g->guide_x);
    double dx = g->guide_x + .28*cos(heading) - player->pos_x;
    double dy = g->guide_y + .28*sin(heading) - player->pos_y;
    double depth = dx*player->dir_x + dy*player->dir_y;
    if (depth < .45)
        return;
    double focal = g->width/(2*hypot(player->plane_x, player->plane_y));
    double sx = g->width*.5 + (-dx*player->dir_y + dy*player->dir_x)*focal/depth;
    double sy = g->horizon + (g->eye-guide_height(g->clock)-.43)*focal/depth;
    if (sx < 0 || sx >= g->width || sy < 0 || sy >= g->height
        || g->depth[(int)sy*g->width+(int)sx] < depth-.02)
        return;
    int x = (int)clamp(sx-width*.5, 0, g->width-width);
    int y = (int)sy-19;
    box(g, x, y, width, 19, 0xff241a12);
    box(g, x+1, y+18, width-2, 1, 0xff514033);
    box(g, x+7, y+9, 7, 1, ember);
    box(g, x+10, y+6, 1, 7, ember);
    label(g, x+19, y+6, 1, message, cream);
}

void render_interface(t_arpeggi *g)
{
    if (g->mode == PLAY) {
        guide_greeting(g);
        if (g->clock < 8.0)
            center(g, g->height-15, 1, "WASD / MOUSE / SHIFT RUN / E INTERACT", cream);
        else if (can_interact(g))
            center(g, g->height-15, 1, "E", cream);
        return;
    }
    if (g->mode == FADE) {
        veil(g, clamp(g->fade/2.8,0,1), 0xffcae4f8, false);
        return;
    }
    if (g->mode == ENDING) {
        box(g, 0, 0, g->width, g->height, 0xffcae4f8);
        center(g, g->height/2-6, 1, "SURFACE", 0xff6b596c);
        if (g->fade > 2)
            center(g, g->height-23, 1, "ENTER", 0xff6b596c);
        return;
    }
    veil(g, g->mode == TITLE ? .35 : .76, 0xff21191a, true);
    int y = menu_y(g);
    if (g->mode == TITLE) {
        int scale = g->width >= 350 ? 5 : 4;
        int top = (int)(g->height*.22);
        center(g, top+3, scale, "ARPEGGI", 0xff5e536d);
        center(g, top, scale, "ARPEGGI", cream);
        box(g, g->width/2-29, top+scale*7+9, 17, 1, 0xffa48766);
        box(g, g->width/2-12, top+scale*7+9, 28, 1, 0xff979360);
        box(g, g->width/2+16, top+scale*7+9, 13, 1, ember);
        menu_item(g, "START", y, 0);
        menu_item(g, "SETTINGS", y+16, 1);
        menu_item(g, "EXIT", y+32, 2);
    } else if (g->mode == SETTINGS) {
        settings_screen(g);
    } else {
        center(g, g->height/5, 2, "PAUSED", cream);
        menu_item(g, "RESUME", y, 0);
        menu_item(g, "SETTINGS", y+16, 1);
        menu_item(g, "TITLE", y+32, 2);
    }
}

bool write_frame(const t_arpeggi *g, const char *path)
{
    FILE *out = fopen(path, "wb");
    if (!out) {
        perror(path);
        return false;
    }
    fprintf(out, "P6\n%d %d\n255\n", g->width, g->height);
    for (int i = 0; i < g->width*g->height; ++i) {
        uint32_t c = g->pixels[i];
        unsigned char color[] = {c&255, (c>>8)&255, (c>>16)&255};
        if (fwrite(color, sizeof(color), 1, out) != 1)
            break;
    }
    bool ok = !ferror(out);
    return fclose(out) == 0 && ok;
}
