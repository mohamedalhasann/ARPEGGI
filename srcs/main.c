/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: malhassa <malhassa@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/09/14 16:27:32 by malhassa          #+#    #+#             */
/*   Updated: 2026/09/16 14:35:30 by malhassa         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../includes/arpeggi.h"
#include <string.h>

void	init_mlx(t_game *game)
{
	if (game->arpeggi)
		game->mlx = mlx_init(1152, 648, "ARPEGGI", true);
	else
		game->mlx = mlx_init(SCREEN_WIDTH, SCREEN_HEIGHT, "cub3D", true);
	if (!game->mlx)
		print_error_message(game, "error\n MLX initialization failed");
	game->frame = mlx_new_image(game->mlx, game->mlx->width, game->mlx->height);
	if (!game->frame)
		print_error_message(game, "error \nimage creation failed \n");
	if (mlx_image_to_window(game->mlx, game->frame, 0, 0) < 0)
		print_error_message(game, "Error\nimage display failed \n");
	if (!game->arpeggi)
		load_game_textures(game);
}

void	init_ray_direction(t_player *player, t_ray *ray, int x, int width)
{
	const double	epsilon = 1e-6;

	ray->camera_x = 2.0 * (x + 0.5) / width - 1.0;
	ray->ray_x = player->dir_x + player->plane_x * ray->camera_x;
	ray->ray_y = player->dir_y + player->plane_y * ray->camera_x;
	ray->map_x = (int)player->pos_x;
	ray->map_y = (int)player->pos_y;
	if (fabs(ray->ray_x) < epsilon)
		ray->delta_dist_x = 1e30;
	else
		ray->delta_dist_x = fabs(1.0 / ray->ray_x);
	if (fabs(ray->ray_y) < epsilon)
		ray->delta_dist_y = 1e30;
	else
		ray->delta_dist_y = fabs(1.0 / ray->ray_y);
}

typedef struct {
    const char *map, *music, *frame;
    int width, height;
    double x, y, angle, pitch;
    bool view, title, tilt;
} Options;

static bool number(const char *s, double *value)
{
    char *end;
    *value = strtod(s, &end);
    return *s && !*end && isfinite(*value);
}

static bool options(Options *o, int argc, char **argv)
{
    int i = 1;
    if (i < argc && argv[i][0] != '-')
        o->map = argv[i++];
    for (; i < argc; ++i) {
        const char *arg = argv[i];
        if (!strcmp(arg, "--title")) {
            o->title = true;
        } else if (!strcmp(arg, "--view") && i+3 < argc) {
            if (!number(argv[++i], &o->x) || !number(argv[++i], &o->y)
                || !number(argv[++i], &o->angle))
                return false;
            o->view = true;
        } else if (i+1 >= argc) {
            return false;
        } else if (!strcmp(arg, "--pitch")) {
            if (!number(argv[++i], &o->pitch) || fabs(o->pitch) > LOOK_LIMIT*57.2957795131)
                return false;
            o->tilt = true;
        } else if (!strcmp(arg, "--music")) {
            o->music = argv[++i];
        } else if (!strcmp(arg, "--frame")) {
            o->frame = argv[++i];
        } else if (!strcmp(arg, "--resolution")) {
            char extra;
            if (sscanf(argv[++i], "%4dx%4d%c", &o->width, &o->height, &extra) != 2
                || o->width < 256 || o->width > 960 || o->height < 180 || o->height > 540
                || o->width*9 < o->height*12 || o->width*9 > o->height*23)
                return false;
        } else {
            return false;
        }
    }
    return (!o->title && !o->view && !o->tilt) || o->frame;
}

static bool snapshot(t_arpeggi *g, const Options *o)
{
    if (o->view) {
        if (o->x < 1 || o->y < 1 || o->x >= g->world.w-1 || o->y >= g->world.h-1
            || !passable(&g->world, o->x, o->y, .03)) {
            fprintf(stderr, "Invalid snapshot position.\n");
            return false;
        }
        camera_pose(g, o->x, o->y, o->angle*.0174532925199433);
        g->mood = g->area = cell_at(&g->world, (int)o->x, (int)o->y).area;
    }
    g->clock = 9;
    g->pitch = o->pitch*.0174532925199433;
    g->mode = o->title ? TITLE : PLAY;
    render_world(g);
    if (o->title)
        render_interface(g);
    return write_frame(g, o->frame);
}

static const char *local_music(const char *requested)
{
    static const char *const candidates[] = {
        "assets/audio/music.wav",
        DEFAULT_MUSIC,
        "assets/audio/Radiohead_-_Weird_Fishes_-_by_Tobias_Stretch.wav"
    };

    if (requested)
        return requested;
    for (size_t i = 0; i < sizeof(candidates)/sizeof(candidates[0]); ++i)
        if (access(candidates[i], R_OK) == 0)
            return candidates[i];
    fprintf(stderr, "No local soundtrack found. Put a WAV at assets/audio/music.wav or use --music PATH.\n");
    return NULL;
}

int main(int argc, char **argv)
{
    t_game game = {0};
    Options o = {.map = "maps/arpeggi.cub", .width = 384, .height = 216};
    if (!options(&o, argc, argv)) {
        fprintf(stderr, "Usage: %s [map.cub] [--music WAV] [--resolution WIDTHxHEIGHT]"
            " [--frame PPM [--view X Y DEGREES] [--pitch DEGREES] [--title]]\n", argv[0]);
        return 1;
    }
    if (!parse_map_file(&game, o.map)) {
        ft_putendl_fd("error\ninvalid map file", 2);
        return 1;
    }
    if (o.frame && !game.arpeggi)
        print_error_message(&game, "Frame capture requires an AR map");
    if (game.arpeggi && !arpeggi_prepare(game.arpeggi, o.width, o.height))
        print_error_message(&game, "Error preparing ARPEGGI");
    if (o.frame) {
        bool ok = snapshot(game.arpeggi, &o);
        close_game(&game);
        return ok ? 0 : 1;
    }
    init_mlx(&game);
    if (game.arpeggi) {
        const char *music = game.arpeggi->world.music_cue == MUSIC_NONE ? NULL : local_music(o.music);
        arpeggi_attach(game.arpeggi, music);
    }
    if (!mlx_loop_hook(game.mlx, render_game, &game))
        print_error_message(&game, "Error installing game loop");
    mlx_loop(game.mlx);
    close_game(&game);
    return 0;
}
