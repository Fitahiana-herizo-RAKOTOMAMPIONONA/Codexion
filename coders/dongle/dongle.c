/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   dongle.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: hrakoto2 <hrakoto2@student.42antananari    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/24 14:37:35 by hrakoto2          #+#    #+#             */
/*   Updated: 2026/11/25 08:31:14 by hrakoto2         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../header/codexion.h"

void	assign_dongle(t_simulation *sim)
{
	int	i;
	int	count;

	i = 0;
	count = sim->flag.number_of_coders;
	while (i < count)
	{
		sim->coders[i].left = &sim->dongles[(i + count - 1) % count];
		sim->coders[i].right = &sim->dongles[i];
		i++;
	}
}

int	init_dongle(t_simulation *sim)
{
	int	i;

	sim->dongles = ft_calloc(sim->flag.number_of_coders, sizeof(t_dongle));
	if (!sim->dongles)
		return (0);
	i = 0;
	while (i < sim->flag.number_of_coders)
	{
		sim->dongles[i].id = i + 1;
		sim->dongles[i].available_at = 0;
		i++;
	}
	return (1);
}
