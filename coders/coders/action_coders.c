/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   action_coders.c                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: hrakoto2 <hrakoto2@student.42antananari    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/25 08:11:43 by hrakoto2          #+#    #+#             */
/*   Updated: 2026/11/25 08:22:35 by hrakoto2         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../header/codexion.h"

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
        if (current_time >= coder->left->available_at
            && current_time >= coder->right->available_at)
            return (1);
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
