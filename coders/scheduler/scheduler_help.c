/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   scheduler_help.c                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: hrakoto2 <hrakoto2@student.42antananari    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/25 11:20:03 by hrakoto2          #+#    #+#             */
/*   Updated: 2026/11/25 11:20:18 by hrakoto2         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../header/codexion.h"

t_coder	*find_coder(t_simulation *sim, int coder_id)
{
	if (coder_id < 1 || coder_id > sim->flag.number_of_coders)
		return (NULL);
	return (&sim->coders[coder_id - 1]);
}

int	submit_request(t_simulation *sim, t_coder *coder)
{
	t_request	request;
	long		current_time;
	long		deadline;

	current_time = get_current_time();
	deadline = coder->last_compile_start + sim->flag.time_to_burnout;
	request = create_request(coder->id, current_time, deadline);
	pthread_mutex_lock(&sim->scheduler_mutex);
	if (!heap_insert(&sim->heap, request, sim->flag.scheduler))
	{
		pthread_mutex_unlock(&sim->scheduler_mutex);
		return (0);
	}
	pthread_cond_signal(&sim->scheduler_cond);
	pthread_mutex_unlock(&sim->scheduler_mutex);
	return (1);
}

int	wait_for_grant(t_coder *coder)
{
	t_simulation	*sim;

	sim = coder->sim;
	pthread_mutex_lock(&coder->mutex);
	while (!coder->granted && !simulation_stopped(sim))
		pthread_cond_wait(&coder->cond, &coder->mutex);
	if (simulation_stopped(sim))
	{
		pthread_mutex_unlock(&coder->mutex);
		return (0);
	}
	coder->granted = 0;
	pthread_mutex_unlock(&coder->mutex);
	return (1);
}
