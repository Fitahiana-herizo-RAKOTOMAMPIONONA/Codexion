/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   init_coders.c                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: hrakoto2 <hrakoto2@student.42antananari    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/16 09:40:45 by hrakoto2          #+#    #+#             */
/*   Updated: 2026/11/24 13:47:08 by hrakoto2         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "coders.h"
#include "../simulation/simulation.h"
#include "../utils/utils.h"
#include <stdlib.h>
#include "../scheduler/scheduler.h"

int init_coders(t_simulation *sim)
{
    int i;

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

void destroy_coders_mutexes(t_simulation *sim, int count)
{
    int i;

    i = 0;
    while (i < count)
    {
        pthread_cond_destroy(&sim->coders[i].cond);
        pthread_mutex_destroy(&sim->coders[i].mutex);
        i++;
    }
}


int init_dongle(t_simulation *sim)
{
    int i;
    
    sim->dongles = ft_calloc(sim->flag.number_of_coders , sizeof(t_dongle));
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

void assign_dongle(t_simulation *sim)
{
    int i;
    int count;

    i = 0;
    count = sim->flag.number_of_coders;
    while (i < count)
    {
        sim->coders[i].left = &sim->dongles[(i + count - 1) % count];
        sim->coders[i].right = &sim->dongles[i];
        i++;
    }
}

int take_dongles(t_simulation *sim, t_coder *coder, long current_time)
{
    if (can_take_dongles(coder, current_time))
        return (0);

    coder->left->available = 1;
    coder->right->available = 1;

    print_format(sim, TAKE, get_elapsed_time(sim->start_time), coder->id);
    print_format(sim, TAKE, get_elapsed_time(sim->start_time), coder->id);
    return (1);
}

void release_dongles(t_simulation *sim, t_coder *coder,
    long current_time, int dongle_cooldown)
{
    pthread_mutex_lock(&sim->scheduler_mutex);

    coder->left->available = 0;
    coder->right->available = 0;

    coder->left->available_at = current_time + dongle_cooldown;
    coder->right->available_at = current_time + dongle_cooldown;

    pthread_cond_broadcast(&sim->scheduler_cond);

    pthread_mutex_unlock(&sim->scheduler_mutex);
}

int     can_take_dongles(t_coder *coder, long current_time)
{
    if (coder->left->available == 0
        && coder->right->available == 0)
    {
        if (current_time >= coder->left->available_at
            && current_time >= coder->right->available_at)
            return (1);
    }
    return (0);
}

int compile(t_simulation *sim, t_coder *coder)
{
    pthread_mutex_lock(&sim->state_mutex);
    coder->last_compile_start = get_current_time();
    coder->compile_count++;
    pthread_mutex_unlock(&sim->state_mutex);

    print_format(sim, COMPILE,
        get_elapsed_time(sim->start_time), coder->id);

    return (interruptible_sleep(sim, sim->flag.time_to_compile));
}

int debug(t_simulation *sim, t_coder *coder)
{
    print_format(sim, DEBUG,
        get_elapsed_time(sim->start_time), coder->id);

    return (interruptible_sleep(sim, sim->flag.time_to_debug));
}

int refactoring(t_simulation *sim, t_coder *coder)
{
    print_format(sim, REFACTOR,
        get_elapsed_time(sim->start_time), coder->id);

    return (interruptible_sleep(sim, sim->flag.time_to_refactor));
}

void *coder_routine(void *arg)
{
    t_coder         *coder;
    t_simulation    *sim;

    coder = (t_coder *)arg;
    sim = coder->sim;

    while (1)
    {
        pthread_mutex_lock(&sim->state_mutex);
        if (sim->stop
            || coder->compile_count >= sim->flag.number_of_compiles_required)
        {
            pthread_mutex_unlock(&sim->state_mutex);
            break ;
        }
        pthread_mutex_unlock(&sim->state_mutex);

        if (!submit_request(sim, coder))
        {
            pthread_mutex_lock(&sim->state_mutex);
            sim->stop = 1;
            pthread_mutex_unlock(&sim->state_mutex);
            break ;
        }
        wait_for_grant(coder);

        pthread_mutex_lock(&sim->state_mutex);
        if (sim->stop)
        {
            pthread_mutex_unlock(&sim->state_mutex);
            break ;
        }
        pthread_mutex_unlock(&sim->state_mutex);
        take_dongles(sim, coder, get_current_time());
        if (!compile(sim, coder))
        {
            release_dongles(sim, coder, get_current_time(),
                sim->flag.dongle_cooldown);
            return (NULL);
        }

        release_dongles(sim, coder, get_current_time(),
            sim->flag.dongle_cooldown);

        if (!debug(sim, coder))
            return (NULL);

        if (!refactoring(sim, coder))
            return (NULL);
    }
    return (NULL);
}

void free_coders_dongles(t_simulation *sim)
{
    free_requests(&sim->heap.queue);
    free(sim->coders);
    free(sim->dongles);
}