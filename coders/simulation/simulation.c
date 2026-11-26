/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   simulation.c                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: hrakoto2 <hrakoto2@student.42antananari    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/19 10:01:46 by hrakoto2          #+#    #+#             */
/*   Updated: 2026/11/25 10:03:36 by hrakoto2         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../header/codexion.h"

int	init_simulation_sync(t_simulation *sim)
{
	if (pthread_mutex_init(&sim->print_mutex, NULL) != 0)
		return (0);
	if (pthread_mutex_init(&sim->state_mutex, NULL) != 0)
	{
		pthread_mutex_destroy(&sim->print_mutex);
		return (0);
	}
	if (pthread_mutex_init(&sim->scheduler_mutex, NULL) != 0)
	{
		pthread_mutex_destroy(&sim->state_mutex);
		pthread_mutex_destroy(&sim->print_mutex);
		return (0);
	}
	if (pthread_cond_init(&sim->scheduler_cond, NULL) != 0)
	{
		pthread_cond_destroy(&sim->scheduler_cond);
		pthread_mutex_destroy(&sim->scheduler_mutex);
		pthread_mutex_destroy(&sim->state_mutex);
		pthread_mutex_destroy(&sim->print_mutex);
		return (0);
	}
	pthread_cond_init(&sim->sleep_cond, NULL);
	return (1);
}

static void	coders_int_compile_start(t_simulation *sim)
{
	int	i;

	i = 0;
	while (i < sim->flag.number_of_coders)
	{
		sim->coders[i].last_compile_start = sim->start_time;
		i++;
	}
}

int	start_simulation(t_simulation *sim)
{
	int	i;

	sim->stop = 0;
	sim->start_time = get_current_time();
	coders_int_compile_start(sim);
	if (pthread_create(&sim->scheduler_thread, NULL, scheduler_routine,
			sim) != 0)
		return (0);
	i = 0;
	while (i < sim->flag.number_of_coders)
	{
		if (pthread_create(&sim->coders[i].thread, NULL, coder_routine,
				&sim->coders[i]) != 0)
		{
			return (0);
		}
		i++;
	}
	if (pthread_create(&sim->monitor, NULL, monitor_routine, sim) != 0)
		return (0);
	pthread_join(sim->monitor, NULL);
	return (1);
}

int	join_simulation(t_simulation *sim)
{
	int	i;

	i = 0;
	while (i < sim->flag.number_of_coders)
	{
		pthread_join(sim->coders[i].thread, NULL);
		i++;
	}
	pthread_join(sim->scheduler_thread, NULL);
	return (1);
}

int	initilize_simulation(t_simulation *sim)
{
	if (!init_coders(sim))
	{
		printf("Error initialisation coders");
		return (0);
	}
	if (!init_dongle(sim))
	{
		printf("Error initialisation dongle");
		free_coders_dongles(sim);
		return (0);
	}
	assign_dongle(sim);
	init_heap(&sim->heap, sim->flag.number_of_coders);
	return (1);
}