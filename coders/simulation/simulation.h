/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   simulation.h                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: hrakoto2 <hrakoto2@student.42antananari    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/16 09:01:31 by hrakoto2          #+#    #+#             */
/*   Updated: 2026/11/17 10:32:39 by hrakoto2         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef SIMULATION_H
# define SIMULATION_H

# include "../flag/flag.h"
# include "../coders/coders.h"
# include "../dongle/dongle.h"
# include <pthread.h>

typedef struct s_simulation
{
    t_flag          flag;
    t_coder         *coders;
    t_dongle        *dongles;
    long            start_time;
    int             stop;
    pthread_mutex_t print_mutex;
    pthread_mutex_t state_mutex;
}   t_simulation;

int     init_coders(t_simulation *sim);
int     init_dongle(t_simulation *sim);
void    free_coders_dongles(t_simulation *sim);

#endif