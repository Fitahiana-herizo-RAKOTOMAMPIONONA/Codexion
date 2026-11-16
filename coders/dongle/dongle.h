/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   dongle.h                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: hrakoto2 <hrakoto>                         +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/16 08:29:47 by hrakoto2          #+#    #+#             */
/*   Updated: 2026/11/16 09:44:04 by hrakoto2         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef DONGLE_H
# define DONGLE_H

#include "../codexion.h"

typedef struct s_dongle
{
    int             id;
    int             available;
    long            available_at;
    pthread_mutex_t mutex;
    pthread_cond_t  cond;
} t_dongle;

#endif