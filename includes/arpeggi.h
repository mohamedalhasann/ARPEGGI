#ifndef ARPEGGI_H
#define ARPEGGI_H

#include "cub3D.h"
#include <GLFW/glfw3.h>
#include <stdbool.h>
#include <stdint.h>

#define WORLD_W 128
#define WORLD_H 128
#define MAX_ACTORS 384
#define MAX_WAYPOINTS 160
#define MAX_DOORS 96
#define MAX_SHAFTS 16
#define MAX_CEILING_HEIGHT 8.0
#define OPEN_WATER_HEIGHT 11.0
#define LOOK_LIMIT .66
#define GUIDE_GREETING_SECONDS 4.0
#define DEFAULT_MUSIC "assets/audio/Radiohead_-_Weird_FishesArpeggi_(Instrumental_Original).wav"

enum { NAVY, TURQUOISE, DAMAGED, CONCRETE, ROCK, MOSS, WEEDSTONE,
    CORALSTONE, RIPPLE, PRISM, METAL, WINDOW, DOOR, EXIT, MURAL, PANEL, MIRROR, WALLS };
enum { SAND, STONE, CERAMIC, CRACKED, COLOR_FLOOR, FLOORS };
enum { WATER, ARCHITECTURE, COLOR_CEILING, CAUSTIC_0, CAUSTIC_1,
    CAUSTIC_2, CAUSTIC_3, CEILINGS };
enum { SCHOOL, GUIDE, DEEP, ANGLER, JELLY, SIPHON, KELP, CORAL, RELIC,
    BUBBLE, MOTE, POLYP, SIGNAL, DUMBO, SEA_ANGEL, GULPER, ISOPOD,
    VAMPIRE_SQUID, VEIL_SQUID, BLOBFISH, SNIPE_EEL, RED_CRAB, VIPERFISH,
    BARRELEYE, GOLDEN_FISH, SPIDER_CRAB, DRAGONFISH, COELACANTH, GHOST_SHARK,
    ORANGE_ROUGHY, TUBE_WORMS, ANEMONE_CRAB, PARROTFISH, NAUTILUS,
    TRIPODFISH, SEA_SNAIL, PELICAN_EEL, PALE_JELLY, SPRITES };
enum { TITLE, PLAY, PAUSE, SETTINGS, FADE, ENDING };
enum { MUSIC_SHOAL = -3, MUSIC_NONE = -2, MUSIC_EXIT = -1 };

typedef struct { double x, y; } Point;

typedef struct {
    const char *path;
    int facing; /* Zero for symmetric sprites, +1 for right-facing art, -1 for left. */
    double swim_rate, bob;
    bool animated;
} SpriteDef;

extern const SpriteDef sprite_defs[SPRITES];

typedef struct {
    mlx_texture_t *wall[WALLS], *floor[FLOORS], *ceiling[CEILINGS];
    mlx_texture_t *sprite[SPRITES][2];
} Art;

typedef struct {
    char tile;
    unsigned char area;
    short door;
    float ceiling; /* Zero where the room opens onto water. */
} Cell;

typedef struct {
    Point at;
    double lift;
    char kind;
    bool opened;
    bool vertical;
} Door;

typedef struct {
    Point home;
    double z, size, drift, phase, reveal;
    int kind;
} Actor;

typedef struct {
    Point at;
    double radius, strength;
} LightShaft;

typedef struct {
    Cell cell[WORLD_H][WORLD_W];
    float light[WORLD_H][WORLD_W];
    Door doors[MAX_DOORS];
    Actor actors[MAX_ACTORS];
    Point path[MAX_WAYPOINTS];
    LightShaft shafts[MAX_SHAFTS];
    int w, h, n_doors, n_actors, n_path, n_shafts, music_cue, shoal_door;
    Point spawn;
    double angle, speed;
    bool relay;
    bool fixture;
} World;

typedef struct {
    int volume, sensitivity;
    bool fullscreen, motion;
} Settings;

typedef struct Audio Audio;

struct s_arpeggi {
    t_game *base;
    World world;
    Art art;
    uint32_t *pixels;
    float *depth;
    int width, height;
    double angle, pitch, eye, clock, step, mood, horizon, fade;
    double guide_x, guide_y, guide_wait, title_time, shoal_time;
    int waypoint, area, mode, previous_menu, selection;
    bool guide_visible, mouse_ready, moved, music_cued;
    double mouse_x, mouse_y;
    int window_x, window_y, window_w, window_h;
    Settings settings;
    Audio *audio;
};

static inline double clamp(double x, double lo, double hi)
{
    return fmin(hi, fmax(lo, x));
}

static inline double lerp(double a, double b, double t)
{
    return a + (b - a) * t;
}

static inline uint32_t rgba(int r, int g, int b, int a)
{
    return (uint32_t)r | (uint32_t)g << 8 | (uint32_t)b << 16 | (uint32_t)a << 24;
}

static inline double guide_height(double time)
{
    return .57 + .09*sin(time*1.9);
}

bool load_art(Art *art);
void free_art(Art *art);
bool arpeggi_load_map(t_game *base, char **lines);
bool arpeggi_can_move(t_game *base, double x, double y);
bool arpeggi_prepare(t_arpeggi *g, int width, int height);
void arpeggi_attach(t_arpeggi *g, const char *music);
void arpeggi_tick(t_arpeggi *g);
void arpeggi_destroy(t_arpeggi *g);
Cell cell_at(const World *world, int x, int y);
int wall_material(char tile);
bool passable(const World *world, double x, double y, double radius);
void camera_pose(t_arpeggi *g, double x, double y, double angle);
void reset_play(t_arpeggi *g);
void update_world(t_arpeggi *g, double dt, double forward, double strafe, double turn, bool sprint);
bool interact(t_arpeggi *g);
bool can_interact(const t_arpeggi *g);
void render_world(t_arpeggi *g);
void render_interface(t_arpeggi *g);
int menu_y(const t_arpeggi *g);
bool write_frame(const t_arpeggi *g, const char *path);
Audio *audio_open(const char *music_path);
bool audio_music_loading(const Audio *audio);
void audio_play(Audio *audio, int volume, bool playing, int area, bool cued, bool music_playing);
void audio_event(Audio *audio);
void audio_close(Audio *audio);

#endif
