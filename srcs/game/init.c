/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   init.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: malhassa <malhassa@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/09/14 16:27:17 by malhassa          #+#    #+#             */
/*   Updated: 2026/09/16 14:35:25 by malhassa         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../../includes/cub3D.h"

static int	fill_content(char **content, char *argv)
{
	int		x;
	int		fd;
	char	*line;
	int		len;

	x = 0;
	fd = open(argv, O_RDONLY);
	if (fd < 0)
		return (0);
	line = get_next_line(fd);
	while (line)
	{
		len = ft_strlen(line);
		while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r'))
			line[--len] = '\0';
		content[x++] = line;
		line = get_next_line(fd);
	}
	close(fd);
	content[x] = NULL;
	return (1);
}

static int	count_lines(char *filename)
{
	int		fd;
	int		count;
	char	*line;

	fd = open(filename, O_RDONLY);
	count = 0;
	if (fd < 0)
		return (0);
	line = get_next_line(fd);
	while (line)
	{
		free(line);
		line = get_next_line(fd);
		count++;
	}
	close(fd);
	return (count);
}

int	parse_map_file(t_game *game, const char *path)
{
	game->map.file_name = (char *)path;
	game->map.file_len = count_lines(game->map.file_name);
	if (game->map.file_len == 0)
		return (0);
	game->map.file_content = calloc(game->map.file_len + 1, sizeof(char *));
	if (!game->map.file_content)
		return (0);
	if (!fill_content(game->map.file_content, (char *)path))
	{
		close_game(game);
		return (0);
	}
	game->map.av = (char *)path;
	game->map.map_len = game->map.file_len;
	game->map.fullmap = game->map.file_content;
	if (!check_map(game))
	{
		close_game(game);
		return (0);
	}
	return (1);
}
