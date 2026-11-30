/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   dda_calculations.c                                 :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: malhassa <malhassa@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/09/14 16:27:07 by malhassa          #+#    #+#             */
/*   Updated: 2026/09/14 16:27:08 by malhassa         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../../includes/cub3D.h"

void	calculate_distance(t_player *p, t_ray *ray)
{
	if (ray->ray_x < 0)
	{
		ray->step_x = -1;
		ray->side_dist_x = (p->pos_x - ray->map_x) * ray->delta_dist_x;
	}
	else
	{
		ray->step_x = 1;
		ray->side_dist_x = (ray->map_x + 1.0 - p->pos_x) * ray->delta_dist_x;
	}
	if (ray->ray_y < 0)
	{
		ray->step_y = -1;
		ray->side_dist_y = (p->pos_y - ray->map_y) * ray->delta_dist_y;
	}
	else
	{
		ray->step_y = 1;
		ray->side_dist_y = (ray->map_y + 1.0 - p->pos_y) * ray->delta_dist_y;
	}
	ray->hit = 0;
}

/* Advance to the next grid boundary and return its perpendicular distance. */
double  dda_step(t_ray *ray)
{
    double distance;

    if (ray->side_dist_x < ray->side_dist_y)
    {
        distance = ray->side_dist_x;
        ray->side_dist_x += ray->delta_dist_x;
        ray->side = 0;
        ray->map_x += ray->step_x;
    }
    else
    {
        distance = ray->side_dist_y;
        ray->side_dist_y += ray->delta_dist_y;
        ray->side = 1;
        ray->map_y += ray->step_y;
    }
    return distance;
}

void    dda_algorithm(t_ray *ray, t_map *map)
{
    do
        ray->perp_wall_dist = dda_step(ray);
    while (!is_wall(map, ray->map_x, ray->map_y));
    ray->hit = 1;
}
