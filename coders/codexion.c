/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   codexion.c                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: hrakoto2 <hrakoto2@student.42antananari    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/25 08:13:39 by hrakoto2          #+#    #+#             */
/*   Updated: 2026/11/25 08:19:07 by hrakoto2         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include <stdio.h>
#include "utils/utils.h"
#include "header/codexion.h"

int join_simulation(t_simulation *sim)
{
    int i;

    i = 0;
    while (i < sim->flag.number_of_coders)
    {
        pthread_join(sim->coders[i].thread, NULL);
        i++;
    }
    pthread_join(sim->scheduler_thread, NULL);
    return (1);
}

int initilize_simulation(t_simulation *sim)
{
    if (!init_coders(sim))
    {
        printf("Error initialisation coders");
        return (0);
    }
    if (!init_dongle(sim))
    {
        printf("Error initialisation dongle");
        free_coders_dongles(sim);
        return (0);
    }
    assign_dongle(sim);
    init_heap(&sim->heap, sim->flag.number_of_coders);
    return (1);
}


int main(int argc, char **argv)
{
    t_simulation sim;

    if (!parsing_flag(argc, argv, &sim.flag))
        return (1);
    if (!initilize_simulation(&sim))
        return (1);
        
    if (!init_simulation_sync(&sim))
    {
        printf("Error initializing simulation synchronization\n");
        return (1);
    }

    if (!start_simulation(&sim))
        return (1);
    join_simulation(&sim);
    free_coders_dongles(&sim);
    return (0);
}
