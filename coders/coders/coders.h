/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   coders.h                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: hrakoto2 <hrakoto2@student.42antananari    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/16 08:29:51 by hrakoto2          #+#    #+#             */
/*   Updated: 2026/11/19 09:59:32 by hrakoto2         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef CODERS_H
# define CODERS_H

#include <pthread.h>
#include "../dongle/dongle.h"

typedef struct s_simulation t_simulation;

typedef struct s_coder
{
    int             id;
    int             compile_count;
    long            last_compile_start;
    pthread_t       thread;
    t_dongle        *left;
    t_dongle        *right;
    pthread_mutex_t mutex;
    pthread_cond_t  cond;
    int             granted;
    int             waiting;
    t_simulation    *sim;
}   t_coder;

#endif