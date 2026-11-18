/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   init_coders.c                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: hrakoto2 <hrakoto2@student.42antananari    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/16 09:40:45 by hrakoto2          #+#    #+#             */
/*   Updated: 2026/11/18 11:06:09 by hrakoto2         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "coders.h"
#include "../simulation/simulation.h"
#include "../utils/utils.h"
#include <stdlib.h>

int init_coders(t_simulation *sim)
{
    int i;

    sim->coders = ft_calloc(sim->flag.number_of_coders , sizeof(t_coder));
    if (!sim->coders)
        return (0);

    i = 0;
    while (i < sim->flag.number_of_coders)
    {
        sim->coders[i].id = i + 1;
        sim->coders[i].compile_count = 0;
        sim->coders[i].last_compile_start = 0;
        i++;
    }
    return (1);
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
    if (!can_take_dongles(coder, current_time))
        return (0);

    coder->left->available = 1;
    coder->right->available = 1;

    // coder->left->available_at = get_current_time() + sim->flag.time_to_compile + sim->flag.dongle_cooldown;
    // coder->right->available_at = get_current_time() + sim->flag.time_to_compile + sim->flag.dongle_cooldown;
    
    print_format(TAKE, get_elapsed_time(sim->start_time), coder->id);
    print_format(TAKE, get_elapsed_time(sim->start_time), coder->id);
    return (1);
}

void release_dongles(t_coder *coder, long current_time, int dongle_cooldown)
{
    coder->left->available = 0;
    coder->right->available = 0;

    coder->left->available_at = current_time + dongle_cooldown;
    coder->right->available_at = current_time + dongle_cooldown;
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

void compile(t_simulation *sim, t_coder *coder)
{
    coder->last_compile_start = get_current_time();
    coder->compile_count++;

    print_format(COMPILE,
        get_elapsed_time(sim->start_time),
        coder->id);

    precise_sleep(sim->flag.time_to_compile);
}

void    debug(t_simulation *sim, t_coder *coder)
{
    print_format(DEBUG, get_elapsed_time(sim->start_time), coder->id);
    precise_sleep(sim->flag.time_to_debug);
}


void    refactoring(t_simulation *sim, t_coder *coder)
{
    print_format(REFACTOR, get_elapsed_time(sim->start_time), coder->id);
    precise_sleep(sim->flag.time_to_refactor);
}

void coder_routine(t_simulation *sim, t_coder *coder)
{
    if (take_dongles(sim, coder, get_current_time()))
    {
        compile(sim, coder);
        release_dongles(coder, get_current_time(), sim->flag.dongle_cooldown);
        debug(sim, coder);
        refactoring(sim, coder);
    }
}

void free_coders_dongles(t_simulation *sim)
{
    free(sim->coders);
    free(sim->dongles);
}