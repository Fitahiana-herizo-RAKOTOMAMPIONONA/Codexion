/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   simulation.h                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: hrakoto2 <hrakoto2@student.42antananari    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/16 09:01:31 by hrakoto2          #+#    #+#             */
/*   Updated: 2026/11/18 14:34:57 by hrakoto2         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef SIMULATION_H
# define SIMULATION_H

# include "../flag/flag.h"
# include "../coders/coders.h"
# include "../dongle/dongle.h"
# include "../heap/heap.h"
# include <pthread.h>

typedef struct s_simulation
{
    t_flag          flag;
    t_coder         *coders;
    t_dongle        *dongles;
    long            start_time;
    int             stop;
    t_heap          heap;
    pthread_mutex_t print_mutex;
    pthread_mutex_t state_mutex;
}   t_simulation;

int     init_coders(t_simulation *sim);
int     init_dongle(t_simulation *sim);
void    free_coders_dongles(t_simulation *sim);
void    assign_dongle(t_simulation *sim);

int     take_dongles(t_simulation *sim, t_coder *coder, long current_time);
void    release_dongles(t_coder *coder, long current_time, int dongle_cooldown);
int     can_take_dongles(t_coder *coder, long current_time);

void    compile(t_simulation *sim, t_coder *coder);
void    coder_routine(t_simulation *sim, t_coder *coder);

#endif