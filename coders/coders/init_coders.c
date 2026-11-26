/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   init_coders.c                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: hrakoto2 <hrakoto2@student.42antananari    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/16 09:40:45 by hrakoto2          #+#    #+#             */
/*   Updated: 2026/11/25 09:59:45 by hrakoto2         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../header/codexion.h"

int	init_coders(t_simulation *sim)
{
	int	i;

	sim->coders = ft_calloc(sim->flag.number_of_coders, sizeof(t_coder));
	if (!sim->coders)
		return (0);
	i = 0;
	while (i < sim->flag.number_of_coders)
	{
		sim->coders[i].id = i + 1;
		sim->coders[i].compile_count = 0;
		sim->coders[i].last_compile_start = 0;
		sim->coders[i].granted = 0;
		sim->coders[i].waiting = 0;
		sim->coders[i].sim = sim;
		if (pthread_mutex_init(&sim->coders[i].mutex, NULL) != 0)
			return (destroy_coders_mutexes(sim, i), 0);
		if (pthread_cond_init(&sim->coders[i].cond, NULL) != 0)
		{
			pthread_mutex_destroy(&sim->coders[i].mutex);
			return (destroy_coders_mutexes(sim, i), 0);
		}
		i++;
	}
	return (1);
}

int	condition_break(t_simulation *sim, t_coder *coder)
{
	pthread_mutex_lock(&sim->state_mutex);
	if (sim->stop
		|| coder->compile_count >= sim->flag.number_of_compiles_required)
	{
		pthread_mutex_unlock(&sim->state_mutex);
		return (0);
	}
	pthread_mutex_unlock(&sim->state_mutex);
	if (!submit_request(sim, coder))
	{
		pthread_mutex_lock(&sim->state_mutex);
		sim->stop = 1;
		pthread_mutex_unlock(&sim->state_mutex);
		return (0);
	}
	wait_for_grant(coder);
	pthread_mutex_lock(&sim->state_mutex);
	if (sim->stop)
	{
		pthread_mutex_unlock(&sim->state_mutex);
		return (0);
	}
	pthread_mutex_unlock(&sim->state_mutex);
	return (1);
}

static int general_routine(t_simulation *sim, t_coder *coder)
{
	take_dongles(sim, coder, get_current_time());
	if (!compile(sim, coder))
	{
		release_dongles(sim, coder, get_current_time(),
			sim->flag.dongle_cooldown);
		return (0);
	}
	release_dongles(sim, coder, get_current_time(),
		sim->flag.dongle_cooldown);
	if (!debug(sim, coder))
		return (0);
	if (!refactoring(sim, coder))
		return (0);
	return(1);
}

void	*coder_routine(void *arg)
{
	t_coder			*coder;
	t_simulation	*sim;

	coder = (t_coder *)arg;
	sim = coder->sim;
	if (sim->flag.number_of_coders == 1)
	{
		print_format(sim, TAKE, get_elapsed_time(sim->start_time), coder->id);
		interruptible_sleep(sim, sim->flag.time_to_burnout + 10);
		return (NULL);
	}
	while (1)
	{
		if (!condition_break(sim, coder))
			break ;
		if(!general_routine(sim,coder))
			return (NULL);
	}
	return (NULL);
}

void	free_coders_dongles(t_simulation *sim)
{
	free_requests(&sim->heap.queue);
	free(sim->coders);
	free(sim->dongles);
}
