/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   assets.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: malhassa <malhassa@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/09/14 16:27:25 by malhassa          #+#    #+#             */
/*   Updated: 2026/09/16 15:29:13 by malhassa         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../../includes/arpeggi.h"

static void	free_string_array(char **array) 
{
	int	i;

	i = 0;
	if (!array)
		return ;
	while (array[i])
	{
		free(array[i]);
		i++;
	}
	free(array);
}

static void	destroy_texture(t_game *game, t_img *texture)
{
	(void)game;
	if (texture->xpm)
	{
		mlx_delete_xpm42(texture->xpm);
		texture->xpm = NULL;
	}
}

static void	free_game_map(t_game *game)
{
	free_string_array(game->map.file_content);
	free_string_array(game->map.grid);
	free_string_array(game->map.tmp_map);
	free_string_array(game->map.padded);
	free(game->map.north_path);
	free(game->map.south_path);
	free(game->map.west_path);
	free(game->map.east_path);
	game->map.file_content = NULL;
	game->map.grid = NULL;
	game->map.tmp_map = NULL;
	game->map.padded = NULL;
	game->map.north_path = NULL;
	game->map.south_path = NULL;
	game->map.west_path = NULL;
	game->map.east_path = NULL;
}

void	close_game(t_game *game)
{
	if (!game)
		return ;
	arpeggi_destroy(game->arpeggi);
	game->arpeggi = NULL;
	destroy_texture(game, &game->map.north_image);
	destroy_texture(game, &game->map.south_image);
	destroy_texture(game, &game->map.west_image);
	destroy_texture(game, &game->map.east_image);
	if (game->mlx && game->frame)
		mlx_delete_image(game->mlx, game->frame);
	if (game->mlx)
		mlx_terminate(game->mlx);
	game->frame = NULL;
	game->mlx = NULL;
	free_game_map(game);
}

void	print_error_message(t_game *game, char *message)
{
	ft_putendl_fd(message, 2);
	close_game(game);
	exit(1);
}
