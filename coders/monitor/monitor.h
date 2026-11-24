/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   monitor.h                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: hrakoto2 <hrakoto2@student.42antananari    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/24 10:14:25 by hrakoto2          #+#    #+#             */
/*   Updated: 2026/11/24 10:16:09 by hrakoto2         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef MONITOR_H
#define MONITOR_H

#include "../simulation/simulation.h"
#include "../utils/utils.h"

int     check_burnout(t_simulation *sim, t_coder *coder);
void    *monitor_routine(void *arg);
    
#endif