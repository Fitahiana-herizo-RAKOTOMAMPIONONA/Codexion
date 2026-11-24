/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   simulation.c                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: hrakoto2 <hrakoto2@student.42antananari    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/19 10:01:46 by hrakoto2          #+#    #+#             */
/*   Updated: 2026/11/24 13:14:50 by hrakoto2         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "simulation.h"
#include "../scheduler/scheduler.h"
#include "../utils/utils.h"
#include "../monitor/monitor.h"

int init_simulation_sync(t_simulation *sim)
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


int start_simulation(t_simulation *sim)
{
    int i;

    sim->stop = 0;
    sim->start_time = get_current_time();

    i = 0;
    while (i < sim->flag.number_of_coders)
    {
        sim->coders[i].last_compile_start = sim->start_time;
        i++;
    }

    if (pthread_create(&sim->scheduler_thread, NULL,
            scheduler_routine, sim) != 0)
        return (0);

    i = 0;
    while (i < sim->flag.number_of_coders)
    {
        if (pthread_create(&sim->coders[i].thread, NULL,
                coder_routine, &sim->coders[i]) != 0)
        {
            
            return (0);
        }
        i++;
    }

    if (pthread_create(&sim->monitor, NULL,
        monitor_routine, sim) != 0)
        return (0);
    pthread_join(sim->monitor, NULL);
    return (1);
}

int simulation_stopped(t_simulation *sim)
{
    int stopped;

    pthread_mutex_lock(&sim->state_mutex);
    stopped = sim->stop;
    pthread_mutex_unlock(&sim->state_mutex);
    return (stopped);
}