/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   monitor.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: hrakoto2 <hrakoto2@student.42antananari    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/24 10:10:00 by hrakoto2          #+#    #+#             */
/*   Updated: 2026/11/25 11:01:02 by hrakoto2         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../header/codexion.h"

int	simulation_finished(t_simulation *sim)
{
	int	i;

	i = 0;
	pthread_mutex_lock(&sim->state_mutex);
	while (i < sim->flag.number_of_coders)
	{
		if (sim->coders[i].compile_count < sim->flag.number_of_compiles_required)
		{
			pthread_mutex_unlock(&sim->state_mutex);
			return (0);
		}
		i++;
	}
	pthread_mutex_unlock(&sim->state_mutex);
	return (1);
}

void	set_simulation_stop(t_simulation *sim)
{
	int	i;

	pthread_mutex_lock(&sim->state_mutex);
	sim->stop = 1;
	pthread_cond_broadcast(&sim->sleep_cond);
	pthread_mutex_unlock(&sim->state_mutex);
	pthread_mutex_lock(&sim->scheduler_mutex);
	pthread_cond_broadcast(&sim->scheduler_cond);
	pthread_mutex_unlock(&sim->scheduler_mutex);
	i = 0;
	while (i < sim->flag.number_of_coders)
	{
		pthread_mutex_lock(&sim->coders[i].mutex);
		pthread_cond_broadcast(&sim->coders[i].cond);
		pthread_mutex_unlock(&sim->coders[i].mutex);
		i++;
	}
}

// int	check_burnout(t_simulation *sim, t_coder *coder)
// {
// 	long	current_time;
// 	long	elapsed_time;

// 	current_time = get_current_time();
// 	elapsed_time = current_time - coder->last_compile_start;
// 	if (elapsed_time >= sim->flag.time_to_burnout)
// 		return (1);
// 	return (0);
// }
int	check_burnout(t_simulation *sim, t_coder *coder)
{
	long	current_time;
	long	elapsed_time;
	long	last_compile_start;

	pthread_mutex_lock(&sim->state_mutex);
	last_compile_start = coder->last_compile_start;
	pthread_mutex_unlock(&sim->state_mutex);
	current_time = get_current_time();
	elapsed_time = current_time - last_compile_start;
	if (elapsed_time >= sim->flag.time_to_burnout)
		return (1);
	return (0);
}

int	conditionned_return_null(t_simulation *sim, int stopped, int i)
{
	if (stopped)
		return (0);
	if (check_burnout(sim, &sim->coders[i]))
	{
		print_format(sim, BURNOUT, get_elapsed_time(sim->start_time),
			sim->coders[i].id);
		set_simulation_stop(sim);
		return (0);
	}
	return (1);
}

void	*monitor_routine(void *arg)
{
	t_simulation	*sim;
	int				i;
	int				stopped;

	sim = (t_simulation *)arg;
	while (!simulation_finished(sim))
	{
		i = 0;
		while (i < sim->flag.number_of_coders)
		{
			pthread_mutex_lock(&sim->state_mutex);
			stopped = sim->stop;
			pthread_mutex_unlock(&sim->state_mutex);
			if (!conditionned_return_null(sim, stopped, i))
				return (NULL);
			i++;
		}
		precise_sleep(1);
	}
	set_simulation_stop(sim);
	return (NULL);
}
