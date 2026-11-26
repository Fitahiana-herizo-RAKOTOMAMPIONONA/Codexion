/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   scheduler.c                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: hrakoto2 <hrakoto2@student.42antananari    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/19 09:29:52 by hrakoto2          #+#    #+#             */
/*   Updated: 2026/11/25 11:22:49 by hrakoto2         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../header/codexion.h"

static void	wait_for_cooldown(t_simulation *sim, long available_at)
{
	struct timespec	timeout;
	long			remaining;

	remaining = available_at - get_current_time();
	if (remaining <= 0)
		return ;
	clock_gettime(CLOCK_REALTIME, &timeout);
	timeout.tv_sec += remaining / 1000;
	timeout.tv_nsec += (remaining % 1000) * 1000000;
	if (timeout.tv_nsec >= 1000000000)
	{
		timeout.tv_sec++;
		timeout.tv_nsec -= 1000000000;
	}
	pthread_cond_timedwait(&sim->scheduler_cond, &sim->scheduler_mutex,
		&timeout);
}

static int	find_ready_request(t_simulation *sim, long current_time)
{
	int		i;
	int		best_idx;
	t_coder	*coder;

	i = 0;
	best_idx = -1;
	while (i < sim->heap.queue.size)
	{
		coder = find_coder(sim, sim->heap.queue.requests[i].coder_id);
		if (coder && can_take_dongles(coder, current_time))
		{
			if (best_idx == -1 || compare_request(sim->heap.queue.requests[i],
					sim->heap.queue.requests[best_idx], sim->flag.scheduler))
				best_idx = i;
		}
		i++;
	}
	return (best_idx);
}

static long	get_min_cooldown(t_simulation *sim, long current_time)
{
	int		i;
	long	min_time;
	long	ready_at;
	t_coder	*coder;

	i = 0;
	min_time = 0;
	while (i < sim->heap.queue.size)
	{
		coder = find_coder(sim, sim->heap.queue.requests[i].coder_id);
		if (coder && coder->left->available == 0
			&& coder->right->available == 0)
		{
			ready_at = coder->left->available_at;
			if (coder->right->available_at > ready_at)
				ready_at = coder->right->available_at;
			if (ready_at > current_time
				&& (min_time == 0 || ready_at < min_time))
				min_time = ready_at;
		}
		i++;
	}
	return (min_time);
}

static void	grant_coder(t_simulation *sim, int idx)
{
	t_coder		*coder;
	t_request	req;

	req = sim->heap.queue.requests[idx];
	coder = find_coder(sim, req.coder_id);
	heap_remove_at(&sim->heap, idx, sim->flag.scheduler);
	if (!coder)
		return ;
	coder->left->available = 1;
	coder->right->available = 1;
	pthread_mutex_lock(&coder->mutex);
	coder->granted = 1;
	pthread_cond_signal(&coder->cond);
	pthread_mutex_unlock(&coder->mutex);
}

void	*scheduler_routine(void *arg)
{
	t_simulation	*sim;
	int				ready_idx;
	long			min_time;

	sim = (t_simulation *)arg;
	pthread_mutex_lock(&sim->scheduler_mutex);
	while (!simulation_stopped(sim))
	{
		ready_idx = find_ready_request(sim, get_current_time());
		if (ready_idx >= 0)
		{
			grant_coder(sim, ready_idx);
			continue ;
		}
		min_time = get_min_cooldown(sim, get_current_time());
		if (min_time > 0)
			wait_for_cooldown(sim, min_time);
		else
			pthread_cond_wait(&sim->scheduler_cond, &sim->scheduler_mutex);
	}
	pthread_mutex_unlock(&sim->scheduler_mutex);
	return (NULL);
}
