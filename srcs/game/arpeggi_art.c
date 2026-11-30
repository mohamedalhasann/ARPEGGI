#include "includes/arpeggi.h"

static const char *const walls[] = {
    "navy", "turquoise", "damaged", "concrete", "rock", "moss", "weedstone",
    "coralstone", "ripple", "prism", "metal", "window", "door", "exit",
    "mural", "panel", "mirror"
};
static const char *const floors[] = {"sand", "stone", "ceramic", "concrete", "prism"};
static const char *const ceilings[] = {
    "water", "architecture", "prism", "caustics_0", "caustics_1", "caustics_2", "caustics_3"
};
const SpriteDef sprite_defs[SPRITES] = {
    [SCHOOL] = {"fish/school", 1, 0.780, 0.047, true},
    [GUIDE] = {"fish/guide", 1, 0.430, 0.047, true},
    [DEEP] = {"fish/deep", -1, 0.430, 0.047, true},
    [ANGLER] = {"creatures/angler", 1, 0.430, 0.047, true},
    [JELLY] = {"creatures/jelly", 0, 0.350, 0.055, true},
    [SIPHON] = {"creatures/siphon", 0, 0.330, 0.059, true},
    [KELP] = {"plants/kelp", 0, 0.430, 0.000, true},
    [CORAL] = {"plants/coral", 0, 0.430, 0.000, false},
    [RELIC] = {"creatures/relic", 0, 0.430, 0.000, false},
    [BUBBLE] = {"particles/bubble", 0, 0.430, 0.000, false},
    [MOTE] = {"particles/mote", 0, 0.430, 0.047, false},
    [POLYP] = {"particles/polyp", 0, 0.430, 0.047, false},
    [SIGNAL] = {"particles/signal", 0, 0.430, 0.047, false},
    [DUMBO] = {"creatures/dumbo", 0, 0.400, 0.074, true},
    [SEA_ANGEL] = {"creatures/sea_angel", 0, 0.640, 0.072, true},
    [GULPER] = {"fish/gulper", 1, 0.360, 0.045, true},
    [ISOPOD] = {"creatures/isopod", 1, 0.220, 0.005, true},
    [VAMPIRE_SQUID] = {"creatures/vampire_squid", 0, 0.410, 0.074, true},
    [VEIL_SQUID] = {"creatures/veil_squid", 0, 0.290, 0.086, true},
    [BLOBFISH] = {"fish/blobfish", 1, 0.210, 0.019, true},
    [SNIPE_EEL] = {"fish/snipe_eel", 1, 0.580, 0.040, true},
    [RED_CRAB] = {"creatures/red_crab", 0, 0.210, 0.004, true},
    [VIPERFISH] = {"fish/viperfish", 1, 0.540, 0.040, true},
    [BARRELEYE] = {"fish/barreleye", 1, 0.300, 0.038, true},
    [GOLDEN_FISH] = {"fish/golden_fish", -1, 0.520, 0.050, true},
    [SPIDER_CRAB] = {"creatures/spider_crab", 0, 0.200, 0.003, true},
    [DRAGONFISH] = {"fish/dragonfish", -1, 0.470, 0.041, true},
    [COELACANTH] = {"fish/coelacanth", 1, 0.310, 0.033, true},
    [GHOST_SHARK] = {"fish/ghost_shark", -1, 0.380, 0.037, true},
    [ORANGE_ROUGHY] = {"fish/orange_roughy", 1, 0.490, 0.048, true},
    [TUBE_WORMS] = {"creatures/tube_worms", 0, 0.180, 0.000, true},
    [ANEMONE_CRAB] = {"creatures/anemone_crab", 0, 0.180, 0.006, true},
    [PARROTFISH] = {"fish/parrotfish", 1, 0.570, 0.049, true},
    [NAUTILUS] = {"creatures/nautilus", -1, 0.260, 0.066, true},
    [TRIPODFISH] = {"fish/tripodfish", 1, 0.320, 0.039, true},
    [SEA_SNAIL] = {"creatures/sea_snail", 0, 0.170, 0.005, true},
    [PELICAN_EEL] = {"fish/pelican_eel", 1, 0.480, 0.047, true},
    [PALE_JELLY] = {"creatures/pale_jelly", 0, 0.330, 0.080, true},
};

static mlx_texture_t *load(const char *dir, const char *name, const char *suffix, bool sprite)
{
    char path[128];
    snprintf(path, sizeof(path), "assets/%s/%s%s.png", dir, name, suffix);
    mlx_texture_t *image = mlx_load_png(path);
    if (image && image->bytes_per_pixel == 4 && image->width == image->height
        && (sprite ? image->width >= 32 && image->width <= 128
            : image->width == 64 || image->width == 128))
        return image;
    fprintf(stderr, "Invalid or missing ARPEGGI image %s\n", path);
    if (image)
        mlx_delete_texture(image);
    return NULL;
}

bool load_art(Art *art)
{
    for (int i = 0; i < WALLS; ++i)
        if (!(art->wall[i] = load("textures/walls", walls[i], "", false)))
            return false;
    for (int i = 0; i < FLOORS; ++i)
        if (!(art->floor[i] = load("textures/floors", floors[i], "", false)))
            return false;
    for (int i = 0; i < CEILINGS; ++i)
        if (!(art->ceiling[i] = load("textures/ceilings", ceilings[i], "", false)))
            return false;
    for (int i = 0; i < SPRITES; ++i) {
        const SpriteDef *sprite = &sprite_defs[i];
        bool animated = sprite->animated;
        art->sprite[i][0] = load("sprites", sprite->path, animated ? "_0" : "", true);
        art->sprite[i][1] = animated ? load("sprites", sprite->path, "_1", true) : NULL;
        if (!art->sprite[i][0] || (animated && (!art->sprite[i][1]
                    || art->sprite[i][0]->width != art->sprite[i][1]->width)))
            return false;
    }
    return true;
}

void free_art(Art *art)
{
    for (int i = 0; i < WALLS; ++i)
        if (art->wall[i])
            mlx_delete_texture(art->wall[i]);
    for (int i = 0; i < FLOORS; ++i)
        if (art->floor[i])
            mlx_delete_texture(art->floor[i]);
    for (int i = 0; i < CEILINGS; ++i)
        if (art->ceiling[i])
            mlx_delete_texture(art->ceiling[i]);
    for (int i = 0; i < SPRITES; ++i)
        for (int j = 0; j < 2; ++j)
            if (art->sprite[i][j])
                mlx_delete_texture(art->sprite[i][j]);
}
