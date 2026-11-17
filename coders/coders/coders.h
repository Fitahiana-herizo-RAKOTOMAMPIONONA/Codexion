/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   coders.h                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: hrakoto2 <hrakoto2@student.42antananari    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/16 08:29:51 by hrakoto2          #+#    #+#             */
/*   Updated: 2026/11/17 13:25:04 by hrakoto2         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef CODERS_H
# define CODERS_H

#include <pthread.h>
#include "../dongle/dongle.h"

typedef struct s_coder
{
    int             id;
    int             compile_count;
    long            last_compile_start;
    pthread_t       thread;
    t_dongle        *left;
    t_dongle        *right;
}   t_coder;

#endif