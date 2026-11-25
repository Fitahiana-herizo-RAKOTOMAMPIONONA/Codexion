/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   time.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: hrakoto2 <hrakoto2@student.42antananari    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/25 08:31:53 by hrakoto2          #+#    #+#             */
/*   Updated: 2026/11/25 08:31:54 by hrakoto2         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../header/codexion.h"
#include "time.h"
#include <errno.h>
#include <sys/time.h>

long	get_current_time(void)
{
	struct timeval	tv;

	gettimeofday(&tv, NULL);
	return ((tv.tv_sec * 1000) + (tv.tv_usec / 1000));
}

long	get_elapsed_time(long start_time)
{
	return (get_current_time() - start_time);
}

void	precise_sleep(long duration_ms)
{
	struct timespec	req;

	req.tv_sec = duration_ms / 1000;
	req.tv_nsec = (duration_ms % 1000) * 1000000L;
	while (nanosleep(&req, &req) == -1)
	{
	}
}

int	interruptible_sleep(t_simulation *sim, long duration)
{
	struct timespec	deadline;
	int				ret;

	clock_gettime(CLOCK_REALTIME, &deadline);
	deadline.tv_sec += duration / 1000;
	deadline.tv_nsec += (duration % 1000) * 1000000L;
	if (deadline.tv_nsec >= 1000000000L)
	{
		deadline.tv_sec++;
		deadline.tv_nsec -= 1000000000L;
	}
	pthread_mutex_lock(&sim->state_mutex);
	while (!sim->stop)
	{
		ret = pthread_cond_timedwait(&sim->sleep_cond, &sim->state_mutex,
				&deadline);
		if (ret == ETIMEDOUT)
			break ;
		if (ret != 0)
			break ;
	}
	ret = !sim->stop;
	pthread_mutex_unlock(&sim->state_mutex);
	return (ret);
}
