/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   init_coders.c                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: hrakoto2 <hrakoto2@student.42antananari    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/16 09:40:45 by hrakoto2          #+#    #+#             */
/*   Updated: 2026/11/17 13:18:55 by hrakoto2         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "coders.h"
#include "../simulation/simulation.h"
#include <stdlib.h>

int init_coders(t_simulation *sim)
{
    int i;

    sim->coders = malloc(sim->flag.number_of_coders * sizeof(t_coder));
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
    
    sim->dongles = malloc(sim->flag.number_of_coders * sizeof(t_dongle));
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

int assign_dongle(t_simulation sim)
{
    int i;

    i = 0;
    while (i < sim.flag.number_of_coders)
    {
        sim.coders[i].left = sim.dongles[i - 1] % sim.flag.number_of_coders;
        sim.coders[i].right = sim.dongles[i]
        i++;
    }
    
}

void free_coders_dongles(t_simulation *sim)
{
    free(sim->coders);
    free(sim->dongles);
}