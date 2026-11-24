/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   simulation.h                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: hrakoto2 <hrakoto2@student.42antananari    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/16 09:01:31 by hrakoto2          #+#    #+#             */
/*   Updated: 2026/11/24 13:16:17 by hrakoto2         ###   ########.fr       */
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
    pthread_t       scheduler_thread;
    pthread_t       monitor;
    pthread_mutex_t print_mutex;
    pthread_mutex_t state_mutex;
    pthread_mutex_t scheduler_mutex;
    pthread_cond_t  scheduler_cond;
    pthread_cond_t  sleep_cond;
}   t_simulation;

int     init_coders(t_simulation *sim);
int     init_dongle(t_simulation *sim);
void    free_coders_dongles(t_simulation *sim);
void    destroy_coders_mutexes(t_simulation *sim, int count);
void    assign_dongle(t_simulation *sim);

int     take_dongles(t_simulation *sim, t_coder *coder, long current_time);
void    release_dongles(t_simulation *sim, t_coder *coder, long current_time, int dongle_cooldown);
int     can_take_dongles(t_coder *coder, long current_time);

int     compile(t_simulation *sim, t_coder *coder);
void    *coder_routine(void *arg);


int     start_simulation(t_simulation *sim);
int     init_simulation_sync(t_simulation *sim);
int     simulation_stopped(t_simulation *sim);

#endif