/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   codexion.c                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: hrakoto2 <hrakoto2@student.42antananari    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/25 08:13:39 by hrakoto2          #+#    #+#             */
/*   Updated: 2026/11/25 14:26:23 by hrakoto2         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "header/codexion.h"
#include "utils/utils.h"
#include <stdio.h>

int	main(int argc, char **argv)
{
	t_simulation	sim;

	if (!parsing_flag(argc, argv, &sim.flag))
		return (1);
	if (!initilize_simulation(&sim))
		return (1);
	if (!init_simulation_sync(&sim))
	{
		printf("Error initializing simulation synchronization\n");
		return (1);
	}
	if (!start_simulation(&sim))
		return (1);
	join_simulation(&sim);
	free_coders_dongles(&sim);
	return (0);	
}
