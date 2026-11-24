/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   scheduler.c                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: hrakoto2 <hrakoto2@student.42antananari    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/19 09:29:52 by hrakoto2          #+#    #+#             */
/*   Updated: 2026/11/24 13:19:34 by hrakoto2         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */


#include "scheduler.h"
#include "../utils/utils.h"

int submit_request(t_simulation *sim, t_coder *coder)
{
    t_request   request;
    long        current_time;
    long        deadline;

    current_time = get_current_time();
    deadline = coder->last_compile_start
        + sim->flag.time_to_burnout;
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



int wait_for_grant(t_coder *coder)
{
    t_simulation *sim;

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

static t_coder *find_coder(t_simulation *sim, int coder_id)
{
    if (coder_id < 1 || coder_id > sim->flag.number_of_coders)
        return (NULL);
    return (&sim->coders[coder_id - 1]);
}

static void wait_for_cooldown(t_simulation *sim, long available_at)
{
    struct timespec timeout;
    long            remaining;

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
    pthread_cond_timedwait(&sim->scheduler_cond,
        &sim->scheduler_mutex, &timeout);
}

void *scheduler_routine(void *arg)
{
    t_simulation    *sim;
    t_request       request;
    t_coder         *coder;
    long            current_time;
    long            available_at;

    sim = (t_simulation *)arg;
    pthread_mutex_lock(&sim->scheduler_mutex);
    while (!simulation_stopped(sim))
    {
        if (!heap_peek(&sim->heap, &request))
        {
            pthread_cond_wait(&sim->scheduler_cond,
                &sim->scheduler_mutex);
            continue ;
        }
        coder = find_coder(sim, request.coder_id);
        if (!coder)
        {
            heap_extract(&sim->heap, &request, sim->flag.scheduler);
            continue ;
        }
        current_time = get_current_time();
        if (coder->left->available || coder->right->available)
        {
            pthread_cond_wait(&sim->scheduler_cond,
                &sim->scheduler_mutex);
            continue ;
        }
        available_at = coder->left->available_at;
        if (coder->right->available_at > available_at)
            available_at = coder->right->available_at;
        if (current_time < available_at)
        {
            wait_for_cooldown(sim, available_at);
            continue ;
        }
        heap_extract(&sim->heap, &request, sim->flag.scheduler);
        coder->left->available = 1;
        coder->right->available = 1;
        pthread_mutex_lock(&coder->mutex);
        coder->granted = 1;
        pthread_cond_signal(&coder->cond);
        pthread_mutex_unlock(&coder->mutex);
    }
    pthread_mutex_unlock(&sim->scheduler_mutex);
    return (NULL);
}

